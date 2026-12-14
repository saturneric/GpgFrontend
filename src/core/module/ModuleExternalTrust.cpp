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

#include "core/module/ModuleExternalTrust.h"

#include <QDateTime>
#include <QMutex>
#include <QMutexLocker>

#include "core/function/DataObjectOperator.h"
#include "core/model/SettingsObject.h"
#include "core/profile/ProfileSession.h"
#include "core/struct/settings_object/ModuleTrustSO.h"
#include "core/utils/CommonUtils.h"

namespace GpgFrontend::Module {

namespace {

/// The canonical spelling a decision is stored and matched under -- the same
/// one the externalize tool prints, so what a publisher publishes and what a
/// user's store records are the same string.
auto KeyText(const QByteArray& publisher_key) -> QString {
  return ModulePublisherKeyText(publisher_key);
}

/// Load a list object, refusing to proceed if it exists and could not be read.
///
/// The distinction matters more here than anywhere else this pattern is used:
/// an unreadable trust store read as "empty" is indistinguishable from a user
/// who has trusted nothing, and the repair -- writing a fresh empty object --
/// would destroy every decision they had made. So a failed load is reported
/// and nothing is written.
template <typename T>
auto LoadList(const char* name, T& out) -> bool {
  SettingsObject so(name);
  if (so.LoadFailed()) {
    LOG_W() << "module trust store could not be read:" << name
            << "-- refusing to treat it as empty";
    return false;
  }
  out = T(so);
  return true;
}

template <typename T>
auto StoreList(const char* name, const T& value) -> bool {
  SettingsObject so(name);
  if (so.LoadFailed()) {
    LOG_W() << "module trust store could not be read:" << name
            << "-- refusing to overwrite it";
    return false;
  }
  // Written now: the answer is the trust decision, and it must not read as
  // made while it lives only in memory.
  return so.Store(value.ToJson()) && so.Commit();
}

auto NowUtc() -> QString {
  return QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
}

/// Held across every read-modify-write of the authorization list. The loader
/// prepares modules concurrently and records each one's security epoch, and
/// two unguarded rewrites of one list object lose each other's change.
auto AuthorizationsMutex() -> QMutex& {
  static QMutex mutex;
  return mutex;
}

}  // namespace

auto ListTrustedModulePublisherKeys() -> QList<ModuleTrustedPublisherKey> {
  ModuleTrustedPublisherKeyListSO stored;
  if (!LoadList(kModuleTrustedPublisherKeysObject, stored)) return {};

  QList<ModuleTrustedPublisherKey> keys;
  keys.reserve(stored.keys.size());
  for (const auto& k : stored.keys) {
    keys.append({QByteArray::fromHex(k.publisher_key.toLatin1()), k.label,
                 k.first_trusted});
  }
  return keys;
}

auto IsModulePublisherKeyTrusted(const QByteArray& publisher_key) -> bool {
  // An empty key is never trusted, and never "matches the empty record".
  // Without this an unreadable or absent key would compare equal to a stored
  // blank and admit whatever carried it.
  if (publisher_key.size() != 32) return false;

  ModuleTrustedPublisherKeyListSO stored;
  if (!LoadList(kModuleTrustedPublisherKeysObject, stored)) return false;

  const auto text = KeyText(publisher_key);
  for (const auto& k : stored.keys) {
    if (!k.publisher_key.isEmpty() && k.publisher_key == text) return true;
  }
  return false;
}

auto TrustModulePublisherKey(const QByteArray& publisher_key,
                             const QString& label) -> bool {
  if (publisher_key.size() != 32) return false;

  ModuleTrustedPublisherKeyListSO stored;
  if (!LoadList(kModuleTrustedPublisherKeysObject, stored)) return false;

  const auto text = KeyText(publisher_key);
  for (auto& k : stored.keys) {
    if (k.publisher_key == text) {
      // Already trusted. The label may be updated; first_trusted may not,
      // because it records when the decision was made and re-confirming is
      // not making it again.
      k.label = label;
      return StoreList(kModuleTrustedPublisherKeysObject, stored);
    }
  }

  ModuleTrustedPublisherKeySO fresh;
  fresh.publisher_key = text;
  fresh.label = label;
  fresh.first_trusted = NowUtc();
  stored.keys.append(fresh);
  return StoreList(kModuleTrustedPublisherKeysObject, stored);
}

auto RevokeModulePublisherKey(const QByteArray& publisher_key) -> bool {
  if (publisher_key.size() != 32) return false;

  ModuleTrustedPublisherKeyListSO stored;
  if (!LoadList(kModuleTrustedPublisherKeysObject, stored)) return false;

  const auto text = KeyText(publisher_key);
  QList<ModuleTrustedPublisherKeySO> kept;
  for (const auto& k : stored.keys) {
    if (k.publisher_key != text) kept.append(k);
  }
  stored.keys = kept;

  // The authorizations granted under it are deliberately NOT deleted. They
  // are gated on the key, so they are already inert; deleting them would mean
  // re-trusting the key later silently re-enabled a set of modules the user
  // would not be shown again.
  return StoreList(kModuleTrustedPublisherKeysObject, stored);
}

auto IsExternalModuleEnabled(const QString& module_id,
                             const QByteArray& publisher_key) -> bool {
  if (module_id.isEmpty() || publisher_key.size() != 32) return false;

  ModuleAuthorizationListSO stored;
  if (!LoadList(kModuleAuthorizationsObject, stored)) return false;

  const auto text = KeyText(publisher_key);
  for (const auto& a : stored.authorizations) {
    // Both, and the key half is what stops an approval being inherited by a
    // module re-signed under a different publisher key.
    if (a.module_id == module_id && a.publisher_key == text) return a.enabled;
  }
  return false;
}

auto SetExternalModuleEnabled(const QString& module_id,
                              const QByteArray& publisher_key, bool enabled)
    -> bool {
  if (module_id.isEmpty() || publisher_key.size() != 32) return false;

  const QMutexLocker lock(&AuthorizationsMutex());
  ModuleAuthorizationListSO stored;
  if (!LoadList(kModuleAuthorizationsObject, stored)) return false;

  const auto text = KeyText(publisher_key);
  for (auto& a : stored.authorizations) {
    if (a.module_id == module_id && a.publisher_key == text) {
      a.enabled = enabled;
      a.approved_at = enabled ? NowUtc() : QString();
      // Enabling is the decision a held downgrade asks for: the release
      // installed now is accepted, and the next load records its epoch.
      if (enabled) a.security_epoch = 0;
      return StoreList(kModuleAuthorizationsObject, stored);
    }
  }

  ModuleAuthorizationSO fresh;
  fresh.module_id = module_id;
  fresh.publisher_key = text;
  fresh.enabled = enabled;
  fresh.approved_at = enabled ? NowUtc() : QString();
  stored.authorizations.append(fresh);
  return StoreList(kModuleAuthorizationsObject, stored);
}

auto ExternalModuleSecurityEpoch(const QString& module_id,
                                 const QByteArray& publisher_key) -> int {
  if (module_id.isEmpty() || publisher_key.size() != 32) return 0;

  ModuleAuthorizationListSO stored;
  if (!LoadList(kModuleAuthorizationsObject, stored)) return 0;

  const auto text = KeyText(publisher_key);
  for (const auto& a : stored.authorizations) {
    if (a.module_id == module_id && a.publisher_key == text) {
      return a.security_epoch;
    }
  }
  return 0;
}

auto RaiseExternalModuleSecurityEpoch(const QString& module_id,
                                      const QByteArray& publisher_key,
                                      int security_epoch) -> bool {
  if (module_id.isEmpty() || publisher_key.size() != 32) return false;

  const QMutexLocker lock(&AuthorizationsMutex());
  ModuleAuthorizationListSO stored;
  if (!LoadList(kModuleAuthorizationsObject, stored)) return false;

  const auto text = KeyText(publisher_key);
  for (auto& a : stored.authorizations) {
    if (a.module_id != module_id || a.publisher_key != text) continue;
    if (!a.enabled) return false;
    if (a.security_epoch >= security_epoch) return true;
    a.security_epoch = security_epoch;
    return StoreList(kModuleAuthorizationsObject, stored);
  }
  return false;
}

auto ExternalModuleAuthorization(const QString& module_id,
                                 const QByteArray& publisher_key)
    -> ModuleAuthorizationState {
  if (!IsModulePublisherKeyTrusted(publisher_key)) {
    return ModuleAuthorizationState::kPUBLISHER_UNTRUSTED;
  }
  if (!IsExternalModuleEnabled(module_id, publisher_key)) {
    return ModuleAuthorizationState::kNOT_ENABLED;
  }
  return ModuleAuthorizationState::kTRUSTED_AND_ENABLED;
}

auto ModuleAuthorizationStateToString(ModuleAuthorizationState state) -> const
    char* {
  switch (state) {
    case ModuleAuthorizationState::kTRUSTED_AND_ENABLED:
      return "trusted and enabled";
    case ModuleAuthorizationState::kPUBLISHER_UNTRUSTED:
      return "its publisher key has not been trusted";
    case ModuleAuthorizationState::kNOT_ENABLED:
      return "it has not been enabled";
  }
  return "unknown";
}

auto ForgetCarriedModuleTrust() -> bool {
  auto& session = ProfileSession::Instance();
  if (!session.Marker().reset_module_trust) return true;

  auto& store = DataObjectOperator::GetInstance();
  const bool removed = store.RemoveDataObj(kModuleTrustedPublisherKeysObject) &&
                       store.RemoveDataObj(kModuleAuthorizationsObject);
  if (!removed) {
    // Left pending: the next start tries again, and until then no module the
    // package named is loaded, since its files never left the package.
    LOG_W() << "the module trust a profile package carried could not be "
               "removed; trying again at the next start";
    return false;
  }

  LOG_I() << "removed the module trust a profile package carried";
  return session.UpdateMarker(
      [](ProfileMarker& marker) { marker.reset_module_trust = false; });
}

}  // namespace GpgFrontend::Module
