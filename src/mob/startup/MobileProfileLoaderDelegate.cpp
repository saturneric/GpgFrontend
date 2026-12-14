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

#include "startup/MobileProfileLoaderDelegate.h"

#include <QCoreApplication>

#include "core/utils/MemoryUtils.h"
#include "crypto/BiometricUnlock.h"
#include "shell/present/ProfileLoadErrorText.h"
#include "startup/InteractionBridge.h"

namespace GpgFrontend::Mobile {

namespace {

auto ResetReasonName(ProfileKeyResetReason reason) -> QString {
  switch (reason) {
    case ProfileKeyResetReason::kKEYCHAIN_SECRET_LOST:
      return QStringLiteral("keychain_secret_lost");
    case ProfileKeyResetReason::kPIN_FORGOTTEN:
      return QStringLiteral("pin_forgotten");
    case ProfileKeyResetReason::kKEY_FILE_MISSING:
      return QStringLiteral("key_file_missing");
  }
  return {};
}

}  // namespace

auto MobileProfileLoaderDelegate::TakePin(QVariantMap& reply) -> GFBuffer {
  // Taken out of the reply, and the variant that held it let go, before the
  // string is converted and wiped. Read in place it shares its characters with
  // the reply, and the wipe would detach and clear a private copy while the
  // PIN stayed behind in the map (the interface's own copy is wiped by the
  // sheet).
  auto held = reply.take(QStringLiteral("pin"));
  auto pin = held.toString();
  held.clear();

  GFBuffer buffer(pin);
  WipeString(pin);
  return buffer;
}

MobileProfileLoaderDelegate::MobileProfileLoaderDelegate(
    InteractionBridge* bridge)
    : bridge_(bridge) {}

auto MobileProfileLoaderDelegate::AskAppKeyPin(const AppKeyPinRequest& request)
    -> AppKeyPinAnswer {
  const auto abandoned = [this]() { return bridge_->Cancelled(); };
  const auto entry =
      request.key_path.isEmpty() ? QString() : PinEntryName(request.key_path);
  // Asked again: the PIN given last was not the one.
  pending_pin_.reset();

  // A PIN from the vault that was wrong: changed since, on another device,
  // say. Typed now, and saved again only if the person asks.
  if (pin_from_vault_ && request.failures > 0 && !entry.isEmpty()) {
    CallOnInterfaceThread<bool>(
        [entry]() {
          Unlock().forget_secret(entry);
          return true;
        },
        abandoned);
  }
  pin_from_vault_ = false;

  // What biometrics can do for this PIN: {usable at all, PIN saved}.
  const auto vault =
      entry.isEmpty()
          ? std::nullopt
          : CallOnInterfaceThread<std::pair<bool, bool>>(
                [entry]() {
                  const auto& platform = Unlock();
                  const bool usable = platform.biometric_available();
                  return std::pair{usable,
                                   usable && platform.has_secret(entry)};
                },
                abandoned);
  const bool biometric = vault.has_value() && vault->first;

  if (vault.has_value() && vault->second && !request.creating &&
      request.failures == 0) {
    auto opened = OpenBiometricSecretBlocking(
        entry,
        {QCoreApplication::translate("MobileProfileLoaderDelegate",
                                     "Unlock your profile"),
         {},
         QCoreApplication::translate("MobileProfileLoaderDelegate", "Use PIN")},
        abandoned);
    if (bridge_->Cancelled()) return {};
    if (opened.status == BiometricStatus::kOK) {
      pin_from_vault_ = true;
      AppKeyPinAnswer answer;
      answer.action = AppKeyPinAnswer::Action::kUsePin;
      answer.pin = std::move(opened.secret);
      return answer;
    }
    // Turned down, or biometrics changed: the PIN is typed.
  }

  auto reply = bridge_
                   ->Ask(InteractionBridge::Kind::kAPP_KEY_PIN,
                         {{QStringLiteral("creating"), request.creating},
                          {QStringLiteral("failures"), request.failures},
                          {QStringLiteral("biometric"), biometric}})
                   .toMap();

  AppKeyPinAnswer answer;  // kQuit unless the person chose otherwise
  const auto action = reply.value(QStringLiteral("action")).toString();
  if (action == QStringLiteral("pin")) {
    answer.action = AppKeyPinAnswer::Action::kUsePin;
    answer.pin = TakePin(reply);
    if (biometric && reply.value(QStringLiteral("remember")).toBool()) {
      pending_pin_ = PendingPin{entry, answer.pin};
    }
  } else if (action == QStringLiteral("reset")) {
    // Confirmed here, as on the desktop: the loader takes a reset as decided.
    // Declined, the PIN is asked again, without counting a wrong attempt.
    answer.action = ConfirmKeyReset(ProfileKeyResetReason::kPIN_FORGOTTEN)
                        ? AppKeyPinAnswer::Action::kResetKey
                        : AppKeyPinAnswer::Action::kRetry;
  }
  return answer;
}

void MobileProfileLoaderDelegate::ProfileOpened() {
  if (!pending_pin_.has_value()) return;
  auto save = std::move(*pending_pin_);
  pending_pin_.reset();
  auto* app = QCoreApplication::instance();
  if (app == nullptr) return;
  QMetaObject::invokeMethod(
      app,
      [save = std::move(save)]() {
        Unlock().seal(
            save.entry, save.pin,
            {QCoreApplication::translate("MobileProfileLoaderDelegate",
                                         "Turn on biometric unlock"),
             QCoreApplication::translate(
                 "MobileProfileLoaderDelegate",
                 "Open your profile with biometrics instead of the PIN"),
             QCoreApplication::translate("MobileProfileLoaderDelegate",
                                         "Not now")},
            {});
      },
      Qt::QueuedConnection);
}

auto MobileProfileLoaderDelegate::AskRetryLockedStore(
    const AppKeyStoreLockedRequest& request) -> bool {
  // Retry or quit, never reset: the store did not answer, which says nothing
  // about whether the secret is still in it. A cancelled question (the
  // application closing) reads as quit.
  return bridge_
      ->Ask(InteractionBridge::Kind::kSTORE_LOCKED,
            {{QStringLiteral("device_locked"), request.device_locked},
             {QStringLiteral("attempts"), request.attempts},
             {QStringLiteral("detail"), request.detail}})
      .toBool();
}

auto MobileProfileLoaderDelegate::ConfirmForceUnlock(
    const ProfileLockResult& held) -> bool {
  // Always asked: a "yes" here is a force. A holder that has gone by then is
  // found by the loader itself, which tries once more before forcing. In the
  // desktop's words, from the shell.
  const auto texts = BuildProfileLockConflictTexts(held);
  QVariantList rows;
  for (const auto& row : texts.rows) {
    rows.append(QVariantMap{{QStringLiteral("caption"), row.caption},
                            {QStringLiteral("value"), row.value}});
  }
  return bridge_
      ->Ask(InteractionBridge::Kind::kCONFIRM_FORCE_UNLOCK,
            {{QStringLiteral("pid"), held.pid},
             {QStringLiteral("host"), held.host},
             {QStringLiteral("application"), held.application},
             {QStringLiteral("text"), texts.subtitle},
             {QStringLiteral("rows"), rows},
             {QStringLiteral("note"), texts.note}})
      .toBool();
}

auto MobileProfileLoaderDelegate::ConfirmKeyReset(ProfileKeyResetReason reason)
    -> bool {
  QVariantMap request{{QStringLiteral("reason"), ResetReasonName(reason)}};
  // Why, in the desktop's words for each: what to do instead differs (put
  // the file back, unlock the keychain), not only what resetting costs. A
  // forgotten PIN has none; the sheet says what resetting costs.
  if (const auto words = DescribeProfileKeyReset(reason)) {
    request.insert(QStringLiteral("text"), words->text);
    request.insert(QStringLiteral("informative"), words->informative);
    request.insert(QStringLiteral("detail"), words->detail);
  }
  if (!bridge_->Ask(InteractionBridge::Kind::kCONFIRM_KEY_RESET, request)
           .toBool()) {
    return false;
  }
  // Asked a second time, as the desktop asks: it cannot be undone. In the
  // desktop's words for the last step.
  return bridge_
      ->Ask(InteractionBridge::Kind::kCONFIRM_KEY_RESET,
            {{QStringLiteral("reason"), ResetReasonName(reason)},
             {QStringLiteral("again"), true},
             {QStringLiteral("text"),
              QObject::tr("Everything the application has encrypted with the "
                          "current key will be permanently unreadable.")}})
      .toBool();
}

void MobileProfileLoaderDelegate::Report(const ProfileLoadError& error) {
  last_error_ = error;
  qCritical().noquote() << "profile load failed:" << error.subject << "-"
                        << error.detail;
}

auto MobileProfileLoaderDelegate::LastError() const
    -> std::optional<ProfileLoadError> {
  return last_error_;
}

auto MobileProfileLoaderDelegate::AskPackagePassphrase(const QString& package,
                                                       bool)
    -> std::optional<GFBuffer> {
  qWarning() << "no one to ask for the passphrase of" << package;
  return std::nullopt;
}

void MobileProfileLoaderDelegate::Note(ProfileLoadNotice,
                                       const QString& detail) {
  qInfo().noquote() << "profile note:" << detail;
}

}  // namespace GpgFrontend::Mobile
