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

#include "plat/common/PlatformBiometric.h"
#include "plat/common/PlatformSecretPrompt.h"

// The Android backends of PlatformSecretPrompt.h and PlatformBiometric.h,
// through com.bktus.gpgfrontend.SecretPromptDialog and BiometricVault
// (src/plat/android/package).
#if defined(Q_OS_ANDROID)

#include <QJniEnvironment>
#include <QJniObject>
#include <array>
#include <map>
#include <mutex>
#include <utility>

#include "plat/android/AndroidJni.h"

namespace GpgFrontend {

namespace {

constexpr auto kPrompt = "com/bktus/gpgfrontend/SecretPromptDialog";
constexpr auto kVault = "com/bktus/gpgfrontend/BiometricVault";

/// Where prompts show: over OpenPgpApiActivity while it asks for another
/// application's call, which is then in front; else GpgFrontend's own.
auto Activity() -> QJniObject {
  auto host = QJniObject::callStaticObjectMethod(
      "com/bktus/gpgfrontend/OpenPgpApiActivity", "host",
      "()Landroid/app/Activity;");
  QJniEnvironment env;
  if (env.checkAndClearExceptions()) host = QJniObject();
  if (host.isValid()) return host;
  return AndroidJni::AppContext();
}

/// The callbacks waiting for Java's answers, by request number. Java answers
/// on Android's main thread; the callbacks run on the application's.
template <typename Callback>
class Pending {
 public:
  auto Add(Callback done) -> int {
    const std::lock_guard<std::mutex> lock(mutex_);
    const auto request = ++last_;
    waiting_.emplace(request, std::move(done));
    return request;
  }

  auto Take(int request) -> Callback {
    const std::lock_guard<std::mutex> lock(mutex_);
    const auto it = waiting_.find(request);
    if (it == waiting_.end()) return {};
    auto done = std::move(it->second);
    waiting_.erase(it);
    return done;
  }

  void Drop() {
    const std::lock_guard<std::mutex> lock(mutex_);
    waiting_.clear();
  }

 private:
  std::mutex mutex_;
  int last_ = 0;
  std::map<int, Callback> waiting_;
};

auto Prompts() -> Pending<SecretPromptCallback>& {
  static Pending<SecretPromptCallback> pending;
  return pending;
}

auto Checks() -> Pending<BiometricCallback>& {
  static Pending<BiometricCallback> pending;
  return pending;
}

void JNICALL OnSecretPromptAnswered(JNIEnv* env, jclass, jint request,
                                    jbyteArray secret, jboolean remember) {
  SecretPromptAnswer answer{AndroidJni::TakeJavaBytes(env, secret),
                            remember != JNI_FALSE};
  auto done = Prompts().Take(static_cast<int>(request));
  if (!done) return;
  AndroidJni::OnAppThread(
      [done = std::move(done), answer = std::move(answer)]() mutable {
        done(std::move(answer));
      });
}

void JNICALL OnBiometricResult(JNIEnv* env, jclass, jint request, jint status,
                               jbyteArray secret) {
  BiometricResult result;
  // BiometricVault's statuses are BiometricStatus's, in its order.
  result.status =
      status >= 0 && status <= static_cast<jint>(BiometricStatus::kUNAVAILABLE)
          ? static_cast<BiometricStatus>(status)
          : BiometricStatus::kUNAVAILABLE;
  if (auto bytes = AndroidJni::TakeJavaBytes(env, secret); bytes.has_value()) {
    result.secret = std::move(*bytes);
  }
  auto done = Checks().Take(static_cast<int>(request));
  if (!done) return;
  AndroidJni::OnAppThread(
      [done = std::move(done), result = std::move(result)]() mutable {
        done(std::move(result));
      });
}

void RegisterNatives() {
  static std::once_flag once;
  std::call_once(once, []() {
    QJniEnvironment env;
    std::array<JNINativeMethod, 1> prompt{{
        {"onSecretPromptAnswered", "(I[BZ)V",
         reinterpret_cast<void*>(OnSecretPromptAnswered)},
    }};
    env.registerNativeMethods(kPrompt, prompt.data(),
                              static_cast<int>(prompt.size()));
    std::array<JNINativeMethod, 1> vault{{
        {"onBiometricResult", "(II[B)V",
         reinterpret_cast<void*>(OnBiometricResult)},
    }};
    env.registerNativeMethods(kVault, vault.data(),
                              static_cast<int>(vault.size()));
  });
}

auto Texts(const BiometricTexts& texts) -> QJniObject {
  return AndroidJni::JavaStringArray(
      {texts.title, texts.subtitle, texts.fallback});
}

}  // namespace

auto HasNativeSecretPrompt() -> bool { return true; }

void ShowSecretPrompt(const SecretPromptSpec& spec, SecretPromptCallback done) {
  RegisterNatives();
  // A dialog still showing is replaced: its answer will not come.
  Prompts().Drop();
  const auto request = Prompts().Add(std::move(done));
  QJniObject::callStaticMethod<void>(
      kPrompt, "show", "(Landroid/app/Activity;I[Ljava/lang/String;)V",
      Activity().object(), static_cast<jint>(request),
      AndroidJni::JavaStringArray(
          {spec.title, spec.purpose, spec.message, spec.error, spec.label,
           spec.show, spec.ok, spec.cancel, spec.remember, spec.key_name,
           spec.key_email, spec.key_id, spec.repeat, spec.mismatch})
          .object<jobjectArray>());
}

void ClearSecretPrompt() {
  QJniObject::callStaticMethod<void>(
      kPrompt, "clear", "(Landroid/app/Activity;)V", Activity().object());
}

void DismissSecretPrompt() {
  Prompts().Drop();
  QJniObject::callStaticMethod<void>(
      kPrompt, "dismiss", "(Landroid/app/Activity;)V", Activity().object());
}

auto BiometricAvailable() -> bool {
  return QJniObject::callStaticMethod<jboolean>(
             kVault, "available", "(Landroid/content/Context;)Z",
             Activity().object()) != JNI_FALSE;
}

auto HasBiometricSecret(const QString& name) -> bool {
  return QJniObject::callStaticMethod<jboolean>(
             kVault, "has", "(Landroid/content/Context;Ljava/lang/String;)Z",
             Activity().object(),
             QJniObject::fromString(name).object<jstring>()) != JNI_FALSE;
}

auto CountBiometricSecrets() -> int {
  return QJniObject::callStaticMethod<jint>(
      kVault, "count", "(Landroid/content/Context;)I", Activity().object());
}

void ForgetBiometricSecret(const QString& name) {
  QJniObject::callStaticMethod<void>(
      kVault, "forget", "(Landroid/content/Context;Ljava/lang/String;)V",
      Activity().object(), QJniObject::fromString(name).object<jstring>());
}

void ForgetAllBiometricSecrets() {
  QJniObject::callStaticMethod<void>(
      kVault, "forgetAll", "(Landroid/content/Context;)V", Activity().object());
}

void SealBiometricSecret(const QString& name, const GFBuffer& secret,
                         const BiometricTexts& texts, BiometricCallback done) {
  RegisterNatives();
  const auto request = Checks().Add(std::move(done));

  // BiometricVault takes a copy; this one is zeroed before it is let go.
  const AndroidJni::ScopedJavaBytes array(secret);
  if (array.Get() == nullptr) {
    if (auto failed = Checks().Take(request); failed) {
      failed({BiometricStatus::kUNAVAILABLE, {}});
    }
    return;
  }
  QJniObject::callStaticMethod<void>(
      kVault, "seal",
      "(Landroid/app/Activity;ILjava/lang/String;[B[Ljava/lang/String;)V",
      Activity().object(), static_cast<jint>(request),
      QJniObject::fromString(name).object<jstring>(), array.Get(),
      Texts(texts).object<jobjectArray>());
}

void OpenBiometricSecret(const QString& name, const BiometricTexts& texts,
                         BiometricCallback done) {
  RegisterNatives();
  const auto request = Checks().Add(std::move(done));
  QJniObject::callStaticMethod<void>(
      kVault, "open",
      "(Landroid/app/Activity;ILjava/lang/String;[Ljava/lang/String;)V",
      Activity().object(), static_cast<jint>(request),
      QJniObject::fromString(name).object<jstring>(),
      Texts(texts).object<jobjectArray>());
}

void CancelBiometricCheck() {
  Checks().Drop();
  QJniObject::callStaticMethod<void>(
      kVault, "cancel", "(Landroid/app/Activity;)V", Activity().object());
}

}  // namespace GpgFrontend

#endif
