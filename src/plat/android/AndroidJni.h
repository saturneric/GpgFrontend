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

#pragma once

/**
 * @file AndroidJni.h
 * @brief What every Android backend here does with JNI the same way: hand
 * work from Android's threads to the application's, find the application's
 * context, and move secrets between the Java heap and GFBuffer without
 * leaving a copy behind there. Android only; include it inside a
 * Q_OS_ANDROID block.
 */

#include <QCoreApplication>
#include <QJniEnvironment>
#include <QJniObject>
#include <optional>

#include "core/model/GFBuffer.h"
#include "core/utils/MemoryUtils.h"

namespace GpgFrontend::AndroidJni {

/// Run @p work on the application's thread; nothing once it has gone.
template <typename Work>
void OnAppThread(Work work) {
  auto* app = QCoreApplication::instance();
  if (app == nullptr) return;
  QMetaObject::invokeMethod(app, std::move(work), Qt::QueuedConnection);
}

/// The application's context: GpgFrontend's own activity.
inline auto AppContext() -> QJniObject {
  return QJniObject(QNativeInterface::QAndroidApplication::context());
}

/// What @p bytes holds, copied out and zeroed where it lies in the Java
/// heap; nothing for no array or one that cannot be read.
inline auto TakeJavaBytes(JNIEnv* env, jbyteArray bytes)
    -> std::optional<GFBuffer> {
  if (bytes == nullptr) return std::nullopt;
  const auto length = env->GetArrayLength(bytes);
  auto* data = env->GetPrimitiveArrayCritical(bytes, nullptr);
  if (data == nullptr) return std::nullopt;
  GFBuffer secret(static_cast<const char*>(data), static_cast<size_t>(length));
  SecureWipeMemory(data, static_cast<size_t>(length));
  env->ReleasePrimitiveArrayCritical(bytes, data, 0);
  return secret;
}

/**
 * @brief A Java byte[] holding a copy of a secret for one call, zeroed and
 * let go when this goes. Get() is null when there was no memory for it; the
 * exception that leaves is cleared.
 */
class ScopedJavaBytes {
 public:
  explicit ScopedJavaBytes(const GFBuffer& secret) : size_(secret.Size()) {
    array_ = env_->NewByteArray(static_cast<jsize>(size_));
    if (array_ == nullptr) {
      env_.checkAndClearExceptions();
      return;
    }
    env_->SetByteArrayRegion(array_, 0, static_cast<jsize>(size_),
                             reinterpret_cast<const jbyte*>(secret.Data()));
  }

  ~ScopedJavaBytes() {
    if (array_ == nullptr) return;
    // The callee took a copy if it needed one; this one is zeroed.
    if (auto* bytes = env_->GetPrimitiveArrayCritical(array_, nullptr);
        bytes != nullptr) {
      SecureWipeMemory(bytes, size_);
      env_->ReleasePrimitiveArrayCritical(array_, bytes, 0);
    }
    env_->DeleteLocalRef(array_);
  }

  ScopedJavaBytes(const ScopedJavaBytes&) = delete;
  auto operator=(const ScopedJavaBytes&) -> ScopedJavaBytes& = delete;

  [[nodiscard]] auto Get() const -> jbyteArray { return array_; }

 private:
  QJniEnvironment env_;
  size_t size_;
  jbyteArray array_ = nullptr;
};

/// @p texts as a Java String[]; invalid when there was no memory for it,
/// with the exception that leaves cleared.
inline auto JavaStringArray(const QStringList& texts) -> QJniObject {
  QJniEnvironment env;
  auto* strings = env.findClass("java/lang/String");
  auto* array = strings == nullptr
                    ? nullptr
                    : env->NewObjectArray(static_cast<jsize>(texts.size()),
                                          strings, nullptr);
  if (array == nullptr) {
    env.checkAndClearExceptions();
    return {};
  }
  for (qsizetype i = 0; i < texts.size(); ++i) {
    const auto text = QJniObject::fromString(texts.at(i));
    env->SetObjectArrayElement(array, static_cast<jsize>(i),
                               text.object<jstring>());
  }
  return QJniObject::fromLocalRef(array);
}

}  // namespace GpgFrontend::AndroidJni
