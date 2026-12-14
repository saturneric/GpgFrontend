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

#include "core/model/GpgKey.h"
#include "core/typedef/GpgTypedef.h"

/**
 * @file ApiKeys.h
 * @brief Keys as the OpenPGP API names them: by a 64-bit key id, the primary
 * key's, and by the mail addresses of their user IDs.
 */

namespace GpgFrontend::Mobile {

/// The API's id of @p key: its primary key's 64-bit key id.
auto ApiKeyId(const GpgKey& key) -> qint64;

/// The key id a signature's or a request's fingerprint names, as
/// Shell::KeyIdOfFingerprint() takes it from a v4 or v6 fingerprint, or a key
/// id as it is; upper-case, and empty for anything that is not one of the
/// three in hex.
auto KeyIdOfFingerprint(const QString& fpr) -> QString;

/// @p id as the API carries it.
auto ApiKeyIdOf(const QString& key_id_hex) -> qint64;

/// The mail address in @p user_id ("Name <a@b>" or "a@b"), lower-case;
/// empty when it holds none.
auto AddressOf(const QString& user_id) -> QString;

/// Whether @p key may be encrypted to: valid, with a usable encryption key.
auto CanEncryptTo(const GpgKey& key) -> bool;

/// Whether @p key may sign: one's own, valid, with a usable signing key.
auto CanSignWith(const GpgKey& key) -> bool;

/// The keys of @p keys that have a valid user ID with @p address and pass
/// @p usable; newest first.
auto KeysOfAddress(const GpgKeyPtrList& keys, const QString& address,
                   bool (*usable)(const GpgKey&)) -> GpgKeyPtrList;

/// The key whose primary key, or one of whose subkeys, has the id @p id.
auto KeyOfApiId(const GpgKeyPtrList& keys, qint64 id) -> GpgKeyPtr;

/// The key whose primary key or subkey has the fingerprint (or key id) @p fpr.
auto KeyOfFingerprint(const GpgKeyPtrList& keys, const QString& fpr)
    -> GpgKeyPtr;

/// The user IDs of @p key, as written, primary first; revoked and invalid ones
/// left out.
auto UserIdsOf(const GpgKey& key) -> QStringList;

/// One line naming @p key for a choice: its first user ID and its key id.
auto KeyLabel(const GpgKey& key) -> QString;

}  // namespace GpgFrontend::Mobile
