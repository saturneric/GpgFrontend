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

#include "openpgpapi/ApiKeys.h"

#include <QRegularExpression>
#include <algorithm>

#include "core/model/GpgSubKey.h"
#include "core/model/GpgUID.h"
#include "shell/present/KeyPresentation.h"
#include "shell/rules/RecipientRules.h"

namespace GpgFrontend::Mobile {

namespace {

auto IsHex(const QString& text) -> bool {
  static const QRegularExpression kHex(QStringLiteral("^[0-9A-Fa-f]+$"));
  return kHex.match(text).hasMatch();
}

auto Usable(const GpgKey& key) -> bool {
  return key.IsGood() && !key.IsExpired() && !key.IsRevoked() &&
         !key.IsDisabled();
}

}  // namespace

auto KeyIdOfFingerprint(const QString& fpr) -> QString {
  const auto hex = fpr.trimmed().toUpper().remove(' ');
  if (!IsHex(hex)) return {};
  // A key id, a v4 fingerprint or a v6 one; where the id sits in each is the
  // shell's to say.
  if (hex.size() != 16 && hex.size() != 40 && hex.size() != 64) return {};
  return Shell::KeyIdOfFingerprint(hex);
}

auto ApiKeyIdOf(const QString& key_id_hex) -> qint64 {
  bool ok = false;
  const auto id = key_id_hex.toULongLong(&ok, 16);
  return ok ? static_cast<qint64>(id) : 0;
}

auto ApiKeyId(const GpgKey& key) -> qint64 {
  const auto id = KeyIdOfFingerprint(key.ID());
  return ApiKeyIdOf(id.isEmpty() ? KeyIdOfFingerprint(key.Fingerprint()) : id);
}

auto AddressOf(const QString& user_id) -> QString {
  auto text = user_id.trimmed();
  const auto open = text.lastIndexOf('<');
  const auto close = text.lastIndexOf('>');
  if (open >= 0 && close > open) text = text.mid(open + 1, close - open - 1);
  text = text.trimmed().toLower();
  return text.contains('@') && !text.contains(' ') ? text : QString();
}

auto CanEncryptTo(const GpgKey& key) -> bool {
  return Usable(key) && key.IsHasEncrCap();
}

auto CanSignWith(const GpgKey& key) -> bool {
  // Not a key that signs on a smart card only: the mail application is
  // waiting, and nobody is asked to fetch a card for it.
  const auto parts = key.SubKeys();
  return Usable(key) && key.IsPrivateKey() &&
         std::any_of(parts.cbegin(), parts.cend(), [](const GpgSubKey& part) {
           return IsUsableSigningSubkey(part) && !part.IsCardKey();
         });
}

auto UserIdsOf(const GpgKey& key) -> QStringList {
  QStringList ids;
  for (const auto& uid : key.UIDs()) {
    if (uid.GetRevoked() || uid.GetInvalid()) continue;
    ids.append(uid.GetUID());
  }
  return ids;
}

auto KeysOfAddress(const GpgKeyPtrList& keys, const QString& address,
                   bool (*usable)(const GpgKey&)) -> GpgKeyPtrList {
  const auto wanted = AddressOf(address);
  GpgKeyPtrList found;
  if (wanted.isEmpty()) return found;
  for (const auto& key : keys) {
    if (key == nullptr || !usable(*key)) continue;
    const auto ids = UserIdsOf(*key);
    if (std::any_of(ids.begin(), ids.end(), [&wanted](const QString& id) {
          return AddressOf(id) == wanted;
        })) {
      found.append(key);
    }
  }
  std::stable_sort(found.begin(), found.end(),
                   [](const GpgKeyPtr& a, const GpgKeyPtr& b) {
                     return a->CreationTime() > b->CreationTime();
                   });
  return found;
}

auto KeyOfApiId(const GpgKeyPtrList& keys, qint64 id) -> GpgKeyPtr {
  for (const auto& key : keys) {
    if (key == nullptr) continue;
    if (ApiKeyId(*key) == id) return key;
  }
  for (const auto& key : keys) {
    if (key == nullptr) continue;
    for (const auto& subkey : key->SubKeys()) {
      if (ApiKeyIdOf(KeyIdOfFingerprint(subkey.ID())) == id) return key;
    }
  }
  return {};
}

auto KeyOfFingerprint(const GpgKeyPtrList& keys, const QString& fpr)
    -> GpgKeyPtr {
  const auto wanted = fpr.trimmed().toUpper();
  if (wanted.isEmpty()) return {};
  const auto wanted_id = KeyIdOfFingerprint(wanted);
  for (const auto& key : keys) {
    if (key == nullptr) continue;
    for (const auto& subkey : key->SubKeys()) {
      const auto subkey_fpr = subkey.Fingerprint().toUpper();
      if (subkey_fpr == wanted ||
          (wanted.size() == 16 &&
           KeyIdOfFingerprint(subkey_fpr) == wanted_id)) {
        return key;
      }
    }
    if (key->Fingerprint().toUpper() == wanted) return key;
  }
  return {};
}

auto KeyLabel(const GpgKey& key) -> QString {
  const auto ids = UserIdsOf(key);
  const auto name = ids.isEmpty() ? key.Fingerprint() : ids.first();
  return name + QStringLiteral(" · ") + KeyIdOfFingerprint(key.ID());
}

}  // namespace GpgFrontend::Mobile
