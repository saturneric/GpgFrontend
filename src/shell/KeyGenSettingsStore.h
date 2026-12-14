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

#include "GFShellExport.h"
#include "shell/rules/KeyGenProfile.h"

namespace GpgFrontend {

// Where the key generation settings are kept: reading and writing the
// settings object. What they mean is decided in shell/rules/KeyGenProfile.

/// The settings object the key generation settings are stored under.
inline constexpr const char* kKeyGenSettingsObject = "key_gen_settings";

/// The profiles a profile stores, and the one Quick Generate uses.
struct StoredKeyGenProfiles {
  QList<KeyGenProfile> profiles;
  QString default_profile;  ///< a profile's stored name; empty: the built-in
};

/**
 * @brief The key generation profiles stored in kKeyGenSettingsObject, or the
 * defaults when it holds none.
 *
 * Read only, profiles never written coming from the old cache as
 * LoadKeyGenSettings() finds them: an interface that just generates keys uses
 * what is there, and leaves the migration to the settings that write back.
 */
auto GF_SHELL_EXPORT LoadStoredKeyGenProfiles() -> StoredKeyGenProfiles;

/// The durable cache the profiles lived in before they moved to Settings.
inline constexpr const char* kLegacyKeyGenProfileCache =
    "key_gen_easy_mode_config";

/**
 * @brief The key generation settings, migrating them on first use.
 */
auto GF_SHELL_EXPORT LoadKeyGenSettings() -> KeyGenSO;

/**
 * @brief Store the key generation settings. Keys a newer build added are
 * kept.
 */
void GF_SHELL_EXPORT StoreKeyGenSettings(const KeyGenSO& settings);

/**
 * @brief Remember whether the key dialogs open in Expert Mode.
 *
 * Only that one value: a dialog holding an older copy of the settings must not
 * write the rest of it back.
 */
void GF_SHELL_EXPORT StoreKeyGenExpertMode(bool on);

}  // namespace GpgFrontend
