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

#include "plat/common/PlatformSecretPrompt.h"

// The Android backend of PlatformSecretPrompt.h, through
// com.bktus.gpgfrontend.SecretPromptDialog (src/plat/android/package).
#if defined(Q_OS_ANDROID)

#include <QJniEnvironment>
#include <QJniObject>
#include <array>
#include <map>
#include <mutex>
#include <utility>

#include "core/utils/MemoryUtils.h"

namespace GpgFrontend {

namespace {

constexpr auto kPrompt = "com/bktus/gpgfrontend/SecretPromptDialog";

auto Activity() -> QJniObject {
  return QJniObject(QNativeInterface::QAndroidApplication::context());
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

/// What @p bytes holds, copied out and zeroed in the Java heap.
auto TakeBytes(JNIEnv* env, jbyteArray bytes) -> std::optional<GFBuffer> {
  if (bytes == nullptr) return std::nullopt;
  const auto length = env->GetArrayLength(bytes);
  auto* data = env->GetPrimitiveArrayCritical(bytes, nullptr);
  if (data == nullptr) return std::nullopt;
  GFBuffer secret(static_cast<const char*>(data), static_cast<size_t>(length));
  SecureWipeMemory(data, static_cast<size_t>(length));
  env->ReleasePrimitiveArrayCritical(bytes, data, 0);
  return secret;
}

/// Run @p work on the application's thread.
template <typename Work>
void OnAppThread(Work work) {
  auto* app = QCoreApplication::instance();
  if (app == nullptr) return;
  QMetaObject::invokeMethod(app, std::move(work), Qt::QueuedConnection);
}

void JNICALL OnSecretPromptAnswered(JNIEnv* env, jclass, jint request,
                                    jbyteArray secret, jboolean remember) {
  SecretPromptAnswer answer{TakeBytes(env, secret), remember != JNI_FALSE};
  auto done = Prompts().Take(static_cast<int>(request));
  if (!done) return;
  OnAppThread([done = std::move(done), answer = std::move(answer)]() mutable {
    done(std::move(answer));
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
  });
}

/// @p texts as a Java String[].
auto StringArray(const QStringList& texts) -> QJniObject {
  QJniEnvironment env;
  auto* strings = env.findClass("java/lang/String");
  auto* array =
      env->NewObjectArray(static_cast<jsize>(texts.size()), strings, nullptr);
  for (qsizetype i = 0; i < texts.size(); ++i) {
    const auto text = QJniObject::fromString(texts.at(i));
    env->SetObjectArrayElement(array, static_cast<jsize>(i),
                               text.object<jstring>());
  }
  return QJniObject::fromLocalRef(array);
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
      StringArray({spec.title, spec.message, spec.error, spec.label, spec.show,
                   spec.ok, spec.cancel, spec.remember})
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

}  // namespace GpgFrontend

#endif
