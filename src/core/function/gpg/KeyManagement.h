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
#include "core/typedef/GpgErrorTypedef.h"
#include "core/typedef/GpgTypedef.h"

namespace GpgFrontend {

/**
 * @brief
 *
 * @param ctx
 * @param keys
 */
auto DeleteKeysGnuPGImpl(OpenPGPContext& ctx, const GpgAbstractKeyPtrList& keys)
    -> bool;

/**
 * @brief
 *
 * @param ctx
 * @param key
 * @param skey_fpr
 * @param expires
 * @return GpgError
 */
auto SetExpireGnuPGImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                        const SubkeyId& skey_fpr,
                        const std::optional<QDateTime>& expires) -> GpgError;
/**
 * @brief
 *
 * @param ctx_
 * @param key
 * @param output_path
 * @param revocation_reason_code
 * @param revocation_reason_text
 */
auto GenerateRevCertGnuPGImpl(OpenPGPContext& ctx_, const GpgKeyPtr& key,
                              const QString& output_path, int reason_code,
                              const QString& reason_text) -> bool;

/**
 * @brief Change the passphrase of the whole key -- gpgme_op_passwd re-protects
 * the primary and every subkey together.
 *
 * @param ctx
 * @param key
 * @return GpgError
 */
auto ModifyKeyPassphraseGnuPGImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                                  const DataObjectPtr& data_object) -> GpgError;

/**
 * @brief Change the passphrase of a single subkey.
 *
 * gpgme has no per-subkey passwd operation -- neither gpgme_op_passwd nor
 * `--edit-key`'s `passwd` honours a subkey selection, both always re-protect
 * the whole key. The only route that addresses one key on its own is the
 * gpg-agent Assuan `PASSWD <keygrip>` command, which is what this uses.
 *
 * @param ctx
 * @param key
 * @param skey_fpr fingerprint of the subkey to re-protect
 * @param data_object
 * @return GpgError
 */
auto ModifySubkeyPassphraseGnuPGImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                                     const SubkeyId& skey_fpr,
                                     const DataObjectPtr& data_object)
    -> GpgError;

/**
 * @brief
 *
 * @param ctx
 * @param key
 * @param skey_index
 * @return true
 * @return false
 */
auto DeleteSubKeyGnuPGImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                           int skey_index) -> GFError;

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
auto RevokeSubKeyGnuPGImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                           int subkey_index, int reason_code,
                           const QString& reason_text) -> GFError;
/**
 * @brief
 *
 * @param ctx
 * @param key
 * @param adsk
 * @param data_object
 * @return GpgError
 */
auto AddADSKGnuPGIImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                       const GpgSubKey& adsk, const DataObjectPtr& data_object)
    -> GpgError;

/**
 * @brief Certify user IDs of a key with the given signer keys.
 *
 * Only private keys able to certify are used as signers. When none is left the
 * operation fails instead of letting gpg fall back to its default key.
 *
 * @param ctx
 * @param key key to certify
 * @param keys signer keys
 * @param uid exact user ID to certify, empty for all user IDs
 * @param expires expiry of the certification, std::nullopt for none
 * @param data_object
 * @return GpgError
 */
auto SignKeyGnuPGImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                      const GpgAbstractKeyPtrList& keys, const QString& uid,
                      const std::optional<QDateTime>& expires,
                      const DataObjectPtr& data_object) -> GpgError;

/**
 * @brief The certifications on each user ID of @p key, as gpgme listed them
 * with the key.
 *
 * @param ctx
 * @param key certified key
 * @return KeyCertifications
 */
auto ListCertificationsGnuPGImpl(OpenPGPContext& ctx, const GpgKeyPtr& key)
    -> KeyCertifications;

/**
 * @brief Revoke certifications on a key.
 *
 * @param ctx
 * @param key certified key
 * @param signature_id pairs of (signer key id, user ID on key)
 * @param data_object
 * @return GpgError
 */
auto RevKeySignatureGnuPGImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                              const SignIdArgsList& signature_id,
                              const DataObjectPtr& data_object) -> GpgError;

/**
 * @brief
 *
 * @param ctx
 * @param key
 * @param trust_level
 * @return true
 * @return false
 */
auto SetOwnerTrustLevelGnuPGImpl(OpenPGPContext& ctx,
                                 const GpgAbstractKeyPtr& key, int trust_level)
    -> bool;
}  // namespace GpgFrontend
