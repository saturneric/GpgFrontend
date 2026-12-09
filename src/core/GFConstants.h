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

namespace GpgFrontend {

constexpr int kNonRestartCode = 0;
constexpr int kRestartCode = 1000;      ///< only refresh ui
constexpr int kDeepRestartCode = 1001;  // refresh core and ui
constexpr int kCrashCode = ~0;          ///< application crash

constexpr int kSecBufferSize = 4 * 1024;                // 4KB
constexpr int kSecBufferSizeForFile = 4 * 1024 * 1024;  // 4MB

// Channels
constexpr int kGpgFrontendDefaultChannel = 0;   ///<
constexpr int kGpgFrontendNonAsciiChannel = 2;  ///<

// HEADER
constexpr const char* kPgpMessageBegin = "-----BEGIN PGP MESSAGE-----";  ///<
constexpr const char* kPgpSignedBegin =
    "-----BEGIN PGP SIGNED MESSAGE-----";  ///<
constexpr const char* kPgpSignatureBegin =
    "-----BEGIN PGP SIGNATURE-----";                                     ///<
constexpr const char* kPgpSignatureEnd = "-----END PGP SIGNATURE-----";  ///<
constexpr const char* kPgpPublicKeyBegin =
    "-----BEGIN PGP PUBLIC KEY BLOCK-----";  ///<
constexpr const char* kPgpPrivateKeyBegin =
    "-----BEGIN PGP PRIVATE KEY BLOCK-----";  ///<

constexpr const char* kGpgMinimalSupportVersion =
    "2.2.0";  ///< minimum required version of GPG

/// Shortest secret accepted when choosing one, on the desktop and the phone.
/// The strength meter stays advice, but a floor keeps a two-character secret
/// from being offered as real protection.
inline constexpr int kMinSecretLength = 8;

// The values startup resolved (deployment override, else the user's setting,
// else the default), kept as qApp dynamic properties for the rest of the
// process. Named once: a misspelt literal reads an invalid QVariant, which is
// secure level 0 or no key protection, without a word.
inline constexpr const char* kAppPropSecureLevel = "GFSecureLevel";
inline constexpr const char* kAppPropAppKeyProtection = "GFAppKeyProtection";
// Whether a layer, or the portability rule, stated that protection rather than
// it being the platform's default.
inline constexpr const char* kAppPropAppKeyProtectionDecided =
    "GFAppKeyProtectionDecided";
inline constexpr const char* kAppPropLogLevel = "GFLogLevel";
inline constexpr const char* kAppPropLogRingBufferCapacity =
    "GFLogRingBufferCapacity";
inline constexpr const char* kAppPropEnvLockedKeys = "GFEnvLockedKeys";

}  // namespace GpgFrontend
