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

#include "core/profile/ProfileLoader.h"

namespace GpgFrontend::Mobile {

class InteractionBridge;

/**
 * @brief The profile loader's questions, answered by the person using the app.
 *
 * Called on the startup worker. Each question goes to the interface through
 * the InteractionBridge and blocks only the worker until it is answered; a
 * question the bridge cancels gets the safe answer: quit, never reset.
 *
 * Forcing the profile lock is never decided here. The lock is probed again
 * first -- if its holder has gone since, nothing needs forcing -- and only a
 * person who saw who holds it can choose to break it.
 */
class MobileProfileLoaderDelegate : public ProfileLoaderDelegate {
 public:
  explicit MobileProfileLoaderDelegate(InteractionBridge* bridge);

  auto AskAppKeyPin(const AppKeyPinRequest& request)
      -> AppKeyPinAnswer override;
  auto AskRetryLockedStore(const AppKeyStoreLockedRequest& request)
      -> bool override;
  auto ConfirmForceUnlock(const ProfileLockResult& held) -> bool override;
  auto ConfirmKeyReset(ProfileKeyResetReason reason) -> bool override;
  void Report(const ProfileLoadError& error) override;

  /// A phone profile is a directory, never a package: nothing to ask.
  auto AskPackagePassphrase(const QString& package, bool retry)
      -> std::optional<GFBuffer> override;
  void Note(ProfileLoadNotice notice, const QString& detail) override;

  /// The last failure reported, if any.
  [[nodiscard]] auto LastError() const -> std::optional<ProfileLoadError>;

  /**
   * @brief The profile opened: a PIN the person asked to unlock with
   * biometrics next time is saved now that it has proved right. On the
   * worker; the saving is done on the interface thread.
   */
  void ProfileOpened();

  /**
   * @brief Move the typed PIN out of the sheet's reply.
   *
   * The PIN is removed from @p reply, so the copy converted from it is the
   * only one left on this side and is wiped where it lies.
   *
   * @param reply the sheet's answer; loses its "pin" entry
   * @return the PIN
   */
  static auto TakePin(QVariantMap& reply) -> GFBuffer;

 private:
  InteractionBridge* bridge_;
  std::optional<ProfileLoadError> last_error_;

  /// The last PIN given came from the biometric vault.
  bool pin_from_vault_ = false;
  /// The vault entry for the last PIN typed, and the PIN, to save once the
  /// profile has opened with it.
  struct PendingPin {
    QString entry;
    GFBuffer pin;
  };
  std::optional<PendingPin> pending_pin_;
};

}  // namespace GpgFrontend::Mobile
