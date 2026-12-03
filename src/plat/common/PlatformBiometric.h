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

#include <cstdint>
#include <functional>

#include "core/model/GFBuffer.h"

/**
 * @file PlatformBiometric.h
 * @brief Secrets the person opens with biometrics.
 *
 * Each secret is sealed by a key of the platform's secure hardware that
 * works only right after a strong biometric check, and that is gone when
 * the enrolled biometrics change. Sealing asks for the check too: turning
 * biometric unlock on is confirmed. Names are the caller's; the platform
 * keeps no record of them in the clear.
 */

namespace GpgFrontend {

enum class BiometricStatus : std::uint8_t {
  kOK,
  kCANCELLED,     ///< the person turned the check down
  kUSE_FALLBACK,  ///< the person asked to type the secret instead
  kINVALIDATED,   ///< enrolled biometrics changed: the entry is gone
  kABSENT,        ///< no such entry
  kUNAVAILABLE,   ///< no biometrics now (locked out, none enrolled, ...)
};

/// The words of the system's check, translated by the caller.
struct BiometricTexts {
  QString title;
  QString subtitle;
  QString fallback;  ///< the button that turns the check down
};

struct BiometricResult {
  BiometricStatus status = BiometricStatus::kUNAVAILABLE;
  GFBuffer secret;  ///< set for an opened entry
};

using BiometricCallback = std::function<void(BiometricResult)>;

/// Whether strong biometrics are enrolled and can seal secrets now.
auto BiometricAvailable() -> bool;

/// Whether an entry named @p name exists.
auto HasBiometricSecret(const QString& name) -> bool;

/// How many entries there are.
auto CountBiometricSecrets() -> int;

/// Delete the entry named @p name, if there is one.
void ForgetBiometricSecret(const QString& name);

/// Delete every entry.
void ForgetAllBiometricSecrets();

/// Seal @p secret as @p name after a biometric check; @p done on the
/// interface thread.
void SealBiometricSecret(const QString& name, const GFBuffer& secret,
                         const BiometricTexts& texts, BiometricCallback done);

/// Open the entry named @p name after a biometric check; @p done on the
/// interface thread.
void OpenBiometricSecret(const QString& name, const BiometricTexts& texts,
                         BiometricCallback done);

/// Take a biometric check still on screen away; its callback is not called.
void CancelBiometricCheck();

}  // namespace GpgFrontend
