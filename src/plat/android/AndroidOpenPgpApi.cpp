/**
 * Copyright (C) 2021-2024 Saturneric <eric@bktus.com>
 *
 * This file is part of GpgFrontend.
 *
 * GpgFrontend is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * GpgFrontend is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with GpgFrontend. If not, see <https://www.gnu.org/licenses/>.
 *
 * The initial version of the source code is inherited from
 * the gpg4usb project, which is under GPL-3.0-or-later.
 *
 * All the source code of GpgFrontend was modified and released by
 * Saturneric <eric@bktus.com> starting on May 12, 2021.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 */

#include <QCoreApplication>

#include "plat/common/PlatformOpenPgpApi.h"

// The Android backend of PlatformOpenPgpApi.h: OpenPgpApiService.java reads
// a call into an OpenPgpApiCall object and hands it here on a binder thread;
// OpenPgpApiActivity.java asks the person (src/plat/android/package).
#if defined(Q_OS_ANDROID)

#include <QJniEnvironment>
#include <QJniObject>
#include <array>
#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>

namespace GpgFrontend {

namespace {

constexpr auto kService = "com/bktus/gpgfrontend/OpenPgpApiService";
constexpr auto kActivity = "com/bktus/gpgfrontend/OpenPgpApiActivity";

/// How long stopping waits for the calls being served.
constexpr auto kCallsEndWait = std::chrono::seconds(10);

std::mutex g_hooks_mutex;
std::condition_variable g_calls_ended;
std::shared_ptr<const OpenPgpApiHooks> g_hooks;
/// Calls being served with g_hooks (Call below).
int g_calls = 0;

auto Hooks() -> std::shared_ptr<const OpenPgpApiHooks> {
  const std::lock_guard<std::mutex> lock(g_hooks_mutex);
  return g_hooks;
}

/// One call served with the hooks, counted while it runs: stopping waits for
/// it, as the hooks refer to what is torn down after.
class Call {
 public:
  Call() {
    const std::lock_guard<std::mutex> lock(g_hooks_mutex);
    hooks_ = g_hooks;
    if (hooks_ != nullptr) ++g_calls;
  }
  ~Call() {
    if (hooks_ == nullptr) return;
    hooks_.reset();
    const std::lock_guard<std::mutex> lock(g_hooks_mutex);
    if (--g_calls == 0) g_calls_ended.notify_all();
  }

  Call(const Call&) = delete;
  auto operator=(const Call&) -> Call& = delete;

  [[nodiscard]] auto Hooks() const -> const OpenPgpApiHooks* {
    return hooks_.get();
  }

 private:
  std::shared_ptr<const OpenPgpApiHooks> hooks_;
};

/// @p value as a QString: UTF-16 as Java holds it, not JNI's modified UTF-8.
auto FromJava(JNIEnv* env, jstring value) -> QString {
  if (value == nullptr) return {};
  const auto length = env->GetStringLength(value);
  const auto* chars = env->GetStringChars(value, nullptr);
  if (chars == nullptr) return {};
  QString text(reinterpret_cast<const QChar*>(chars), length);
  env->ReleaseStringChars(value, chars);
  return text;
}

auto ToJava(JNIEnv* env, const QString& value) -> jstring {
  return env->NewString(reinterpret_cast<const jchar*>(value.utf16()),
                        static_cast<jsize>(value.size()));
}

/// Run @p work on the application's thread.
template <typename Work>
void OnAppThread(Work work) {
  auto* app = QCoreApplication::instance();
  if (app == nullptr) return;
  QMetaObject::invokeMethod(app, std::move(work), Qt::QueuedConnection);
}

/**
 * The fields of one OpenPgpApiCall object, read and written with the JNI
 * environment of the thread the call came in on.
 *
 * A JNI call that fails (no memory for an array, a field that is not there)
 * leaves an exception pending, and while one is pending JNI allows only the
 * calls that deal with it. The first failure is therefore remembered and
 * every read or write after it skipped. Failed() says whether one failed;
 * Recover() clears the exception, so that the call can still be answered.
 */
class CallFields {
 public:
  CallFields(JNIEnv* env, jobject call)
      : env_(env), call_(call), class_(env->GetObjectClass(call)) {}
  ~CallFields() { env_->DeleteLocalRef(class_); }

  CallFields(const CallFields&) = delete;
  auto operator=(const CallFields&) -> CallFields& = delete;

  [[nodiscard]] auto Failed() -> bool { return !Fine(); }

  void Recover() {
    env_->ExceptionClear();
    failed_ = false;
  }

  auto String(const char* name) -> QString {
    auto* value = static_cast<jstring>(Object(name, "Ljava/lang/String;"));
    if (value == nullptr) return {};
    auto text = FromJava(env_, value);
    env_->DeleteLocalRef(value);
    return Fine() ? text : QString();
  }

  auto Strings(const char* name) -> QStringList {
    auto* array =
        static_cast<jobjectArray>(Object(name, "[Ljava/lang/String;"));
    QStringList texts;
    if (array == nullptr) return texts;
    const auto size = env_->GetArrayLength(array);
    for (jsize i = 0; i < size && Fine(); ++i) {
      auto* value = static_cast<jstring>(env_->GetObjectArrayElement(array, i));
      if (value == nullptr) continue;
      texts.append(FromJava(env_, value));
      env_->DeleteLocalRef(value);
    }
    env_->DeleteLocalRef(array);
    return texts;
  }

  auto Longs(const char* name) -> std::optional<QList<qint64>> {
    auto* array = static_cast<jlongArray>(Object(name, "[J"));
    if (array == nullptr) return std::nullopt;
    const auto size = env_->GetArrayLength(array);
    QList<qint64> values(size);
    env_->GetLongArrayRegion(array, 0, size,
                             reinterpret_cast<jlong*>(values.data()));
    env_->DeleteLocalRef(array);
    return values;
  }

  auto Bytes(const char* name) -> std::optional<GFBuffer> {
    auto* array = static_cast<jbyteArray>(Object(name, "[B"));
    if (array == nullptr) return std::nullopt;
    const auto size = env_->GetArrayLength(array);
    auto* data = env_->GetPrimitiveArrayCritical(array, nullptr);
    std::optional<GFBuffer> bytes;
    if (data != nullptr) {
      bytes =
          GFBuffer(static_cast<const char*>(data), static_cast<size_t>(size));
      env_->ReleasePrimitiveArrayCritical(array, data, JNI_ABORT);
    } else {
      failed_ = true;
    }
    env_->DeleteLocalRef(array);
    return bytes;
  }

  auto Long(const char* name) -> qint64 {
    const auto field = Field(name, "J");
    return field != nullptr ? env_->GetLongField(call_, field) : 0;
  }

  auto Int(const char* name) -> int {
    const auto field = Field(name, "I");
    return field != nullptr ? env_->GetIntField(call_, field) : 0;
  }

  auto Bool(const char* name) -> bool {
    const auto field = Field(name, "Z");
    return field != nullptr && env_->GetBooleanField(call_, field) != JNI_FALSE;
  }

  void SetInt(const char* name, int value) {
    if (const auto field = Field(name, "I"); field != nullptr) {
      env_->SetIntField(call_, field, value);
    }
  }

  void SetLong(const char* name, qint64 value) {
    if (const auto field = Field(name, "J"); field != nullptr) {
      env_->SetLongField(call_, field, value);
    }
  }

  void SetBool(const char* name, bool value) {
    if (const auto field = Field(name, "Z"); field != nullptr) {
      env_->SetBooleanField(call_, field, value ? JNI_TRUE : JNI_FALSE);
    }
  }

  void SetString(const char* name, const QString& value) {
    if (value.isNull() || !Fine()) return;
    auto* text = ToJava(env_, value);
    if (Made(text)) Put(name, "Ljava/lang/String;", text);
    if (text != nullptr) env_->DeleteLocalRef(text);
  }

  void SetStrings(const char* name, const QStringList& values) {
    if (!Fine()) return;
    auto* strings = env_->FindClass("java/lang/String");
    if (!Made(strings)) return;
    auto* array = env_->NewObjectArray(static_cast<jsize>(values.size()),
                                       strings, nullptr);
    if (Made(array)) {
      for (qsizetype i = 0; i < values.size(); ++i) {
        auto* text = ToJava(env_, values.at(i));
        if (!Made(text)) break;
        env_->SetObjectArrayElement(array, static_cast<jsize>(i), text);
        env_->DeleteLocalRef(text);
      }
      Put(name, "[Ljava/lang/String;", array);
      env_->DeleteLocalRef(array);
    }
    env_->DeleteLocalRef(strings);
  }

  void SetLongs(const char* name, const QList<qint64>& values) {
    if (!Fine()) return;
    auto* array = env_->NewLongArray(static_cast<jsize>(values.size()));
    if (!Made(array)) return;
    env_->SetLongArrayRegion(array, 0, static_cast<jsize>(values.size()),
                             reinterpret_cast<const jlong*>(values.data()));
    Put(name, "[J", array);
    env_->DeleteLocalRef(array);
  }

  void SetBools(const char* name, const QList<bool>& values) {
    if (!Fine()) return;
    auto* array = env_->NewBooleanArray(static_cast<jsize>(values.size()));
    if (!Made(array)) return;
    for (qsizetype i = 0; i < values.size(); ++i) {
      const jboolean value = values.at(i) ? JNI_TRUE : JNI_FALSE;
      env_->SetBooleanArrayRegion(array, static_cast<jsize>(i), 1, &value);
    }
    Put(name, "[Z", array);
    env_->DeleteLocalRef(array);
  }

  void SetBytes(const char* name, const GFBuffer& value) {
    if (!Fine()) return;
    auto* array = env_->NewByteArray(static_cast<jsize>(value.Size()));
    if (!Made(array)) return;
    env_->SetByteArrayRegion(array, 0, static_cast<jsize>(value.Size()),
                             reinterpret_cast<const jbyte*>(value.Data()));
    Put(name, "[B", array);
    env_->DeleteLocalRef(array);
  }

 private:
  JNIEnv* env_;
  jobject call_;
  jclass class_;
  bool failed_ = false;

  /// Whether no JNI call has failed yet, noting one that just did.
  auto Fine() -> bool {
    if (!failed_ && env_->ExceptionCheck() != JNI_FALSE) failed_ = true;
    return !failed_;
  }

  /// Fine(), after a call that returns null when it fails: @p made is what
  /// it returned.
  auto Made(const void* made) -> bool {
    if (made == nullptr) failed_ = true;
    return Fine();
  }

  auto Field(const char* name, const char* signature) -> jfieldID {
    if (!Fine()) return nullptr;
    const auto field = env_->GetFieldID(class_, name, signature);
    return Made(field) ? field : nullptr;
  }

  auto Object(const char* name, const char* signature) -> jobject {
    const auto field = Field(name, signature);
    return field != nullptr ? env_->GetObjectField(call_, field) : nullptr;
  }

  void Put(const char* name, const char* signature, jobject value) {
    if (const auto field = Field(name, signature); field != nullptr) {
      env_->SetObjectField(call_, field, value);
    }
  }
};

auto ReadCall(CallFields& fields) -> OpenPgpApiCall {
  OpenPgpApiCall call;
  call.action = fields.String("action");
  call.caller = fields.String("caller");
  call.caller_label = fields.String("callerLabel");
  call.caller_cert = fields.String("callerCert");
  call.user_ids = fields.Strings("userIds");
  call.key_ids = fields.Longs("keyIds").value_or(QList<qint64>{});
  call.key_ids_selected = fields.Longs("keyIdsSelected");
  if (fields.Bool("hasSignKeyId")) call.sign_key_id = fields.Long("signKeyId");
  if (fields.Bool("hasPreselectKeyId")) {
    call.preselect_key_id = fields.Long("preselectKeyId");
  }
  call.user_id = fields.String("userId");
  if (fields.Bool("hasKeyId")) call.key_id = fields.Long("keyId");
  if (const auto armor = fields.Int("armor"); armor >= 0) {
    call.armor = armor != 0;
  }
  call.original_filename = fields.String("originalFilename");
  call.opportunistic = fields.Bool("opportunistic");
  call.minimize = fields.Bool("minimize");
  call.minimize_user_id = fields.String("minimizeUserId");
  call.detached_signature = fields.Bytes("detachedSignature");
  call.sender_address = fields.String("senderAddress");
  call.passphrase = fields.Bytes("passphrase");
  call.input = fields.Bytes("input");
  call.has_output = fields.Bool("hasOutput");
  return call;
}

void WriteSignature(CallFields& fields, const OpenPgpApiSignatureResult& sig) {
  fields.SetInt("sigResult", static_cast<int>(sig.result));
  fields.SetString("sigPrimaryUserId", sig.primary_user_id);
  fields.SetLong("sigKeyId", sig.key_id);
  fields.SetStrings("sigUserIds", sig.user_ids);
  fields.SetStrings("sigConfirmedUserIds", sig.confirmed_user_ids);
  fields.SetInt("sigSenderStatus", static_cast<int>(sig.sender_status));
  fields.SetLong("sigTime", sig.time_ms);
}

void WriteReply(CallFields& fields, const OpenPgpApiReply& reply) {
  fields.SetInt("resultCode", static_cast<int>(reply.code));
  fields.SetInt("errorId", static_cast<int>(reply.error));
  fields.SetString("errorMessage", reply.error_message);
  if (reply.output.has_value()) fields.SetBytes("output", *reply.output);

  fields.SetInt("interaction", static_cast<int>(reply.interaction));
  if (reply.interaction != OpenPgpApiInteraction::kNONE) {
    fields.SetStrings("texts", reply.texts);
    fields.SetLongs("choiceIds", reply.choice_ids);
    fields.SetStrings("choiceLabels", reply.choice_labels);
    fields.SetBools("choiceChecked", reply.choice_checked);
    fields.SetString("unlockFpr", reply.unlock_fpr);
  }

  if (reply.sign_key_id.has_value()) {
    fields.SetBool("hasResultSignKeyId", true);
    fields.SetLong("resultSignKeyId", *reply.sign_key_id);
    fields.SetString("primaryUserId", reply.primary_user_id);
    fields.SetLong("keyCreationTime", reply.key_creation_ms);
  }
  if (reply.key_ids.has_value())
    fields.SetLongs("resultKeyIds", *reply.key_ids);
  if (reply.detached_signature.has_value()) {
    fields.SetBytes("resultDetachedSignature", *reply.detached_signature);
    fields.SetString("micalg", reply.micalg);
  }
  if (reply.signature.has_value()) WriteSignature(fields, *reply.signature);
  if (reply.decryption.has_value()) {
    fields.SetInt("decryption", static_cast<int>(*reply.decryption));
  }
  if (reply.metadata.has_value()) {
    fields.SetBool("hasMetadata", true);
    fields.SetString("metaFilename", reply.metadata->filename);
    fields.SetString("metaMime", reply.metadata->mime_type);
    fields.SetLong("metaTime", reply.metadata->modification_time_ms);
    fields.SetLong("metaSize", reply.metadata->original_size);
  }
  if (reply.autocrypt_status.has_value()) {
    fields.SetInt("autocryptStatus", *reply.autocrypt_status);
    fields.SetBool("keysConfirmed", reply.keys_confirmed);
  }
  if (!reply.addresses.isEmpty()) {
    QStringList addresses;
    QStringList user_ids;
    QList<qint64> statuses;
    for (const auto& row : reply.addresses) {
      addresses.append(row.address);
      user_ids.append(row.user_id);
      statuses.append(row.status);
    }
    fields.SetStrings("rowAddresses", addresses);
    fields.SetStrings("rowUserIds", user_ids);
    fields.SetLongs("rowStatus", statuses);
  }
}

auto Failure(const char* message) -> OpenPgpApiReply {
  OpenPgpApiReply reply;
  reply.code = OpenPgpApiResultCode::kERROR;
  reply.error = OpenPgpApiError::kGENERIC;
  reply.error_message = QString::fromLatin1(message);
  return reply;
}

void JNICALL NativeExecute(JNIEnv* env, jclass, jobject object) {
  CallFields fields(env, object);
  OpenPgpApiReply reply;
  const Call call;
  if (const auto* hooks = call.Hooks(); hooks != nullptr && hooks->execute) {
    const auto request = ReadCall(fields);
    if (fields.Failed()) {
      // No memory for a copy of the input, most likely: not served with
      // part of what it asked for.
      fields.Recover();
      reply = Failure("The request could not be read");
    } else {
      reply = hooks->execute(request);
    }
  } else {
    // Stopped serving meanwhile: GpgFrontend is to be opened again.
    reply.code = OpenPgpApiResultCode::kINTERACTION;
    reply.interaction = OpenPgpApiInteraction::kSTART;
  }
  WriteReply(fields, reply);
  if (fields.Failed()) {
    // No memory for the output, most likely: the caller hears that the call
    // failed, not that it succeeded with nothing in it.
    fields.Recover();
    WriteReply(fields, Failure("Not enough memory for the reply"));
  }
  env->ExceptionClear();
}

void Unlocked(int request, bool ok) {
  QJniObject::callStaticMethod<void>(kActivity, "unlocked", "(IZ)V",
                                     static_cast<jint>(request),
                                     ok ? JNI_TRUE : JNI_FALSE);
}

void JNICALL NativeUnlock(JNIEnv* env, jclass, jstring fpr, jstring caller,
                          jstring action, jint request) {
  OnAppThread([fpr = FromJava(env, fpr), caller = FromJava(env, caller),
               action = FromJava(env, action),
               request = static_cast<int>(request)]() {
    const auto hooks = Hooks();
    if (hooks == nullptr || !hooks->unlock) {
      Unlocked(request, false);
      return;
    }
    hooks->unlock(fpr, caller, action,
                  [request](bool ok) { Unlocked(request, ok); });
  });
}

void JNICALL NativeAllow(JNIEnv* env, jclass, jstring caller, jstring cert,
                         jstring label) {
  OnAppThread([caller = FromJava(env, caller), cert = FromJava(env, cert),
               label = FromJava(env, label)]() {
    const auto hooks = Hooks();
    if (hooks != nullptr && hooks->allow) hooks->allow(caller, cert, label);
  });
}

void RegisterNatives() {
  static std::once_flag once;
  std::call_once(once, []() {
    QJniEnvironment env;
    std::array<JNINativeMethod, 1> service{{
        {"nativeExecute", "(Lcom/bktus/gpgfrontend/OpenPgpApiCall;)V",
         reinterpret_cast<void*>(NativeExecute)},
    }};
    env.registerNativeMethods(kService, service.data(),
                              static_cast<int>(service.size()));
    std::array<JNINativeMethod, 2> activity{{
        {"nativeUnlock",
         "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;I)V",
         reinterpret_cast<void*>(NativeUnlock)},
        {"nativeAllow",
         "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)V",
         reinterpret_cast<void*>(NativeAllow)},
    }};
    env.registerNativeMethods(kActivity, activity.data(),
                              static_cast<int>(activity.size()));
  });
}

}  // namespace

auto HasOpenPgpApi() -> bool { return true; }

auto ServeOpenPgpApi(std::optional<OpenPgpApiHooks> hooks) -> bool {
  const bool serving = hooks.has_value();
  if (serving) RegisterNatives();
  {
    const std::lock_guard<std::mutex> lock(g_hooks_mutex);
    g_hooks = serving
                  ? std::make_shared<const OpenPgpApiHooks>(std::move(*hooks))
                  : nullptr;
  }
  QJniObject::callStaticMethod<void>(kService, "setServing", "(Z)V",
                                     serving ? JNI_TRUE : JNI_FALSE);
  if (serving) return true;

  // No call starts with the hooks from here on; those running end first.
  std::unique_lock<std::mutex> lock(g_hooks_mutex);
  return g_calls_ended.wait_for(lock, kCallsEndWait,
                                []() { return g_calls == 0; });
}

}  // namespace GpgFrontend

#endif
