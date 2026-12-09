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

#include "ModuleSettingsPolicy.h"

#include <QMap>
#include <QRegularExpression>

#include "core/function/SettingCatalog.h"

namespace GpgFrontend::Module {

namespace {

/// The groups modules already had their users' data in. The im group is
/// where the Host kept the instant-messaging settings before the feature
/// became a module.
auto LegacyGroups() -> const QMap<QString, QString>& {
  static const QMap<QString, QString> kGroups = {
      {"com.bktus.gpgfrontend.module.email", "email"},
      {"com.bktus.gpgfrontend.module.im", "im"},
      {"com.bktus.gpgfrontend.module.key_server_sync", "key_server_sync"},
  };
  return kGroups;
}

/// What modules may do with one shared Host setting: every module may read
/// it as far as @c access allows, and only the modules in @c writers may
/// write it.
struct HostSettingRule {
  HostSettingAccess access;
  QStringList writers;
};

/// Host settings a module may share. Each is here for a stated reason.
auto HostAllowlist() -> const QMap<QString, HostSettingRule>& {
  static const QMap<QString, HostSettingRule> kAllowlist = {
      // Whether the user wants update checks at all. Asked by the setup
      // wizard and honoured by the update-check module, which also offers it
      // in its own settings page -- one switch, not two that drift apart.
      // Only that module may change it: anyone else turning it back on would
      // be network access the user did not choose. Its id is reserved for
      // the modules that come with the application.
      {SettingItems::kProhibitUpdateCheck.Key(),
       {HostSettingAccess::kREAD_WRITE,
        {u"com.bktus.gpgfrontend.module.version_checking"_s}}},
  };
  return kAllowlist;
}

}  // namespace

auto ModuleSettingsGroup(const QString& module_id) -> QString {
  const auto legacy = LegacyGroups().value(module_id);
  if (!legacy.isEmpty()) return legacy;
  return u"modules/"_s + module_id;
}

auto HostSettingAccessFor(const QString& key) -> HostSettingAccess {
  const auto rule = HostAllowlist().constFind(key);
  if (rule == HostAllowlist().constEnd()) return HostSettingAccess::kNONE;
  return rule->access;
}

auto HostSettingAccessFor(const QString& module_id, const QString& key)
    -> HostSettingAccess {
  const auto rule = HostAllowlist().constFind(key);
  if (rule == HostAllowlist().constEnd()) return HostSettingAccess::kNONE;
  if (rule->access == HostSettingAccess::kREAD_WRITE &&
      !rule->writers.contains(module_id)) {
    return HostSettingAccess::kREAD;
  }
  return rule->access;
}

auto IsValidModuleSettingKey(const QString& key) -> bool {
  static const QRegularExpression kSegment(u"^[A-Za-z0-9_.\\-]+$"_s);
  if (key.isEmpty() || key.size() > 256) return false;
  for (const auto& segment : key.split('/')) {
    if (segment.isEmpty() || segment == "." || segment == "..") return false;
    if (!kSegment.match(segment).hasMatch()) return false;
  }
  return true;
}

auto ResolveModuleSettingKey(const QString& module_id, ModuleSettingScope scope,
                             const QString& key, bool write) -> QString {
  if (module_id.isEmpty() || !IsValidModuleSettingKey(key)) return {};
  switch (scope) {
    case ModuleSettingScope::kMODULE:
      return ModuleSettingsGroup(module_id) + "/" + key;
    case ModuleSettingScope::kHOST: {
      const auto access = HostSettingAccessFor(module_id, key);
      if (access == HostSettingAccess::kNONE) return {};
      if (write && access != HostSettingAccess::kREAD_WRITE) return {};
      return key;
    }
  }
  return {};
}

}  // namespace GpgFrontend::Module
