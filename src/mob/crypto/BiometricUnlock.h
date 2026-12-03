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

#include <functional>
#include <optional>

#include "plat/common/PlatformBiometric.h"
#include "plat/common/PlatformSecretPrompt.h"

namespace GpgFrontend::Mobile {

/**
 * @brief The platform's passphrase dialog and biometric vault
 * (PlatformSecretPrompt.h, PlatformBiometric.h), as functions a test can
 * stand in for.
 */
struct UnlockPlatform {
  std::function<bool()> has_native_prompt;
  std::function<void(const SecretPromptSpec&, SecretPromptCallback)>
      show_prompt;
  std::function<void()> clear_prompt;
  std::function<void()> dismiss_prompt;

  std::function<bool()> biometric_available;
  std::function<bool(const QString&)> has_secret;
  std::function<void(const QString&)> forget_secret;
  std::function<void(const QString&, const GFBuffer&, const BiometricTexts&,
                     BiometricCallback)>
      seal;
  std::function<void(const QString&, const BiometricTexts&, BiometricCallback)>
      open;
  std::function<void()> cancel_check;

  /// The platform's own.
  static auto System() -> UnlockPlatform;
};

/// The platform in use: the system's, unless a test stands in for it.
auto Unlock() -> const UnlockPlatform&;

#ifdef GF_BUILD_TESTS
/// Use @p platform instead of the system's; none goes back to it.
void SetUnlockPlatformForTest(std::optional<UnlockPlatform> platform);
#endif

/// The vault's entry for the passphrase of the key with fingerprint @p fpr,
/// named as gfpipe names its key store entries.
auto PassphraseEntryName(const QString& fpr) -> QString;

/// The vault's entry for the PIN of the application key at @p key_path: by
/// a digest, so the vault's names say nothing of where profiles live.
auto PinEntryName(const QString& key_path) -> QString;

/**
 * @brief Open the entry @p name from a worker thread, waiting for the
 * person's biometric check on the interface thread.
 *
 * @param abandoned asked now and then while it waits; true gives up, as
 * kCANCELLED (nobody will take the answer: the application is closing)
 */
auto OpenBiometricSecretBlocking(const QString& name,
                                 const BiometricTexts& texts,
                                 const std::function<bool()>& abandoned)
    -> BiometricResult;

}  // namespace GpgFrontend::Mobile
