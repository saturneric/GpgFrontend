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

#include <optional>

#include "core/function/openpgp/OpenPGPContext.h"
#include "core/typedef/GpgTypedef.h"

namespace GpgFrontend {

/**
 * @brief
 *
 * @param ctx
 * @param keys
 */
auto DeleteKeysRpgpImpl(OpenPGPContext& ctx, const GpgAbstractKeyPtrList& keys)
    -> bool;

/**
 * @brief Re-protect the whole key -- primary and every subkey -- under one new
 * passphrase, matching what `gpg --passwd` does.
 *
 * @param ctx
 * @param key
 * @param data_object
 * @return GFError
 */
auto ModifyKeyPassphraseRpgpImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                                 const DataObjectPtr& data_object) -> GFError;

/**
 * @brief Re-protect a single subkey, leaving the primary and every other subkey
 * under their current passphrase.
 *
 * @param ctx
 * @param key
 * @param skey_fpr fingerprint of the subkey to re-protect
 * @param data_object
 * @return GFError
 */
auto ModifySubkeyPassphraseRpgpImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                                    const SubkeyId& skey_fpr,
                                    const DataObjectPtr& data_object)
    -> GFError;

/**
 * @brief
 *
 * @param ctx
 * @param key
 * @param skey_idx
 * @return true if the subkey was deleted
 */
auto DeleteSubKeyRpgpImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                          int skey_idx) -> GFError;

/**
 * @brief
 *
 * @param ctx
 * @param key
 * @param subkey_index
 * @param reason_code
 * @param reason_text
 * @return true
 * @return false
 */
auto RevokeSubKeyRpgpImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                          int subkey_index, int reason_code,
                          const QString& reason_text) -> GFError;

/**
 * @brief
 *
 * @param ctx
 * @param secret_key
 * @param reason_code
 * @param reason_text
 * @return true
 * @return false
 */
auto GenerateRevCertRpgpImpl(OpenPGPContext& ctx_, const GpgKeyPtr& secret_key,
                             const QString& output_path, int reason_code,
                             const QString& reason_text) -> bool;

/**
 * @brief Change the expiration of a primary key or a single subkey.
 *
 * An empty @p skey_fpr (or one equal to the primary key fingerprint) targets
 * the primary key; any other fingerprint targets that subkey. A `std::nullopt`
 * @p expires clears the expiration ("never expires").
 *
 * @param ctx
 * @param key
 * @param skey_fpr fingerprint of the subkey to change, or empty for the primary
 * @param expires absolute expiration time, or nullopt for "never expires"
 * @return GFError
 */
auto SetExpireRpgpImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                       const SubkeyId& skey_fpr,
                       const std::optional<QDateTime>& expires) -> GFError;

/**
 * @brief Certify user IDs of @p key with the given signer keys.
 *
 * Only private keys able to certify, whose primary secret is held, are used
 * as signers; when none is left the call fails with kNO_SECRET_KEY. The
 * engine certifies only the user IDs the key holder self-certified and has not
 * revoked, and refuses a key that is revoked or expired, a signer that may not
 * certify now, and a signer of another key version than @p key (other OpenPGP
 * programs discard such certifications). Earlier certifications are kept; the
 * newest from one signer is the one in force.
 *
 * @param key key to certify
 * @param keys signer keys
 * @param uid exact user ID to certify, empty for every valid one
 * @param expires expiry of the certification, std::nullopt for none
 * @return GFError
 */
auto SignKeyRpgpImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                     const GpgAbstractKeyPtrList& keys, const QString& uid,
                     const std::optional<QDateTime>& expires,
                     const DataObjectPtr& data_object) -> GFError;

/**
 * @brief The third-party certifications on each user ID of @p key, as the
 * engine judges them now: for each signer the newest valid certification,
 * checked against the signer's key in the database. A signer whose key is
 * not in the database gives a certification with status kNO_PUBLIC_KEY; one
 * that does not hold is marked invalid.
 *
 * @param key key whose certifications are listed
 * @return KeyCertifications, empty when the key cannot be read
 */
auto ListCertificationsRpgpImpl(OpenPGPContext& ctx, const GpgKeyPtr& key)
    -> KeyCertifications;

/**
 * @brief Extract the OpenPGP ECDH KDF parameters of the (sub)key @p subkey_fpr
 * from an armored public key block, as the hexified octet-string
 * `03 01 <hash> <cipher>` (the value gpg-agent's `KEYTOCARD <ecdh>` argument
 * expects when moving an ECDH encryption subkey onto a smart card).
 *
 * This only inspects public key material and is engine-independent -- the block
 * may originate from either engine. gpgme does not expose these bytes, so the
 * rPGP parser is used regardless of the key's home engine.
 *
 * @param public_key_block armored public key block containing the (sub)key
 * @param subkey_fpr fingerprint of the ECDH (sub)key
 * @return {an ok GFError, hex} on success; a failed GFError otherwise
 */
auto GF_CORE_EXPORT GetEcdhKdfParamsRpgpImpl(const GFBuffer& public_key_block,
                                             const QString& subkey_fpr)
    -> std::tuple<GFError, QString>;
}  // namespace GpgFrontend