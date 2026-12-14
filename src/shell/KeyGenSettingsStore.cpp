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

#include "shell/KeyGenSettingsStore.h"

#include "core/model/CacheObject.h"
#include "core/model/SettingsObject.h"

namespace GpgFrontend {

namespace {

/// The old cache's profiles, read only while the settings have none.
auto LegacyKeyGenProfiles(const QJsonObject& stored) -> QJsonArray {
  if (stored.contains("profiles")) return {};
  const CacheObject cache(QString::fromLatin1(kLegacyKeyGenProfileCache));
  return cache.isArray() ? cache.array() : QJsonArray{};
}

/// Store @p json, keeping the keys a newer build added rather than dropping
/// them.
void StoreKeepingUnknownKeys(SettingsObject& so, QJsonObject json) {
  for (auto it = so.constBegin(); it != so.constEnd(); ++it) {
    if (!json.contains(it.key())) json[it.key()] = it.value();
  }
  so.Store(json);
}

}  // namespace

auto LoadStoredKeyGenProfiles() -> StoredKeyGenProfiles {
  const SettingsObject so(QString::fromLatin1(kKeyGenSettingsObject));
  const auto settings = KeyGenSettingsFromStored(so, LegacyKeyGenProfiles(so));
  return {settings.profiles, settings.default_profile};
}

auto LoadKeyGenSettings() -> KeyGenSO {
  SettingsObject so(QString::fromLatin1(kKeyGenSettingsObject));

  auto settings = KeyGenSettingsFromStored(so, LegacyKeyGenProfiles(so));
  if (so.LoadFailed()) return settings;

  if (!settings.profiles_stored) {
    // Written once, so the old cache is read only the first time. The cache is
    // left alone: a downgraded build still finds its profiles there.
    settings.profiles_stored = true;
    StoreKeepingUnknownKeys(so, settings.ToJson());
  } else if (settings.profiles_migrated) {
    if (settings.unreadable_profiles > 0) {
      // Writing would drop them: the upgrade stays in memory until the user
      // saves the settings.
      LOG_W() << "not storing the upgraded key generation profiles:"
              << settings.unreadable_profiles << "stored ones are unreadable";
    } else {
      StoreKeepingUnknownKeys(so, settings.ToJson());
    }
  }
  return settings;
}

void StoreKeyGenSettings(const KeyGenSO& settings) {
  SettingsObject so(QString::fromLatin1(kKeyGenSettingsObject));
  StoreKeepingUnknownKeys(so, settings.ToJson());
}

void StoreKeyGenExpertMode(bool on) {
  auto settings = LoadKeyGenSettings();
  if (settings.expert_mode == on) return;
  settings.expert_mode = on;
  StoreKeyGenSettings(settings);
}

}  // namespace GpgFrontend
