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

#include "crypto/BiometricUnlock.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QThread>
#include <chrono>
#include <future>
#include <memory>

namespace GpgFrontend::Mobile {

namespace {

auto Override() -> std::optional<UnlockPlatform>& {
  static std::optional<UnlockPlatform> platform;
  return platform;
}

}  // namespace

auto UnlockPlatform::System() -> UnlockPlatform {
  return {
      HasNativeSecretPrompt, ShowSecretPrompt,      ClearSecretPrompt,
      DismissSecretPrompt,   BiometricAvailable,    HasBiometricSecret,
      ForgetBiometricSecret, SealBiometricSecret,   OpenBiometricSecret,
      CancelBiometricCheck,  CountBiometricSecrets, ForgetAllBiometricSecrets,
  };
}

auto Unlock() -> const UnlockPlatform& {
  static const UnlockPlatform system = UnlockPlatform::System();
#ifdef GF_BUILD_TESTS
  if (Override().has_value()) return *Override();
#endif
  return system;
}

#ifdef GF_BUILD_TESTS
void SetUnlockPlatformForTest(std::optional<UnlockPlatform> platform) {
  Override() = std::move(platform);
}
#endif

auto PassphraseEntryName(const QString& fpr) -> QString {
  return QStringLiteral("passphrase:") + fpr.toUpper();
}

auto PinEntryName(const QString& key_path) -> QString {
  const auto path = QDir::cleanPath(QDir(key_path).absolutePath());
  return QStringLiteral("pin:") +
         QString::fromLatin1(
             QCryptographicHash::hash(path.toUtf8(), QCryptographicHash::Sha256)
                 .toHex());
}

auto OpenBiometricSecretBlocking(const QString& name,
                                 const BiometricTexts& texts,
                                 const std::function<bool()>& abandoned)
    -> BiometricResult {
  auto* app = QCoreApplication::instance();
  if (app == nullptr || QThread::currentThread() == app->thread()) {
    // Waiting here would hold the very thread the answer comes on.
    return {BiometricStatus::kUNAVAILABLE, {}};
  }

  // Shared: an answer that comes after the wait was given up has somewhere
  // to go.
  auto answer = std::make_shared<std::promise<BiometricResult>>();
  auto result = answer->get_future();
  QMetaObject::invokeMethod(
      app,
      [answer, name, texts]() {
        Unlock().open(name, texts, [answer](BiometricResult opened) {
          answer->set_value(std::move(opened));
        });
      },
      Qt::QueuedConnection);

  while (result.wait_for(std::chrono::milliseconds(200)) !=
         std::future_status::ready) {
    if (abandoned && abandoned()) {
      QMetaObject::invokeMethod(
          app, []() { Unlock().cancel_check(); }, Qt::QueuedConnection);
      return {BiometricStatus::kCANCELLED, {}};
    }
  }
  return result.get();
}

}  // namespace GpgFrontend::Mobile
