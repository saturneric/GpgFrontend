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

#include <gpgme.h>

#include "core/model/GpgDecryptResult.h"
#include "core/model/GpgEncryptResult.h"
#include "core/model/GpgGenerateKeyResult.h"
#include "core/model/GpgImportInformation.h"
#include "core/model/GpgKey.h"
#include "core/model/GpgSignResult.h"
#include "core/model/GpgVerifyResult.h"
#include "core/typedef/GFTypedef.h"

namespace GpgFrontend {

/**
 * @brief What gpgme lists, as GpgFrontend's own model data.
 *
 * The GnuPG backend's side of the model: gpgme's structures stay here, and
 * the models hold only what these return.
 */
auto GF_CORE_EXPORT ConvertKeySignature(gpgme_key_sig_t sig) -> GFKeySignature;

auto GF_CORE_EXPORT ConvertTofuInfo(gpgme_tofu_info_t info) -> GFTofuInfo;

auto GF_CORE_EXPORT ConvertUserId(gpgme_user_id_t uid) -> GFUserId;

auto GF_CORE_EXPORT ConvertSubKey(gpgme_subkey_t s_key) -> GFSubKeyMetadata;

/**
 * @brief A gpgme key as GpgFrontend's model data, taking over the caller's
 * reference: the key is released when the last copy of the data is gone.
 */
auto GF_CORE_EXPORT AdoptGpgmeKey(gpgme_key_t key) -> GFKeyMetadata;

auto GF_CORE_EXPORT ConvertSignature(gpgme_signature_t sig) -> GFSignature;

/// gpgme's result of the sign operation just run, or a result that is not
/// good when there was none.
auto GF_CORE_EXPORT SignResultOf(gpgme_sign_result_t result) -> GpgSignResult;

/// gpgme's result of the verify operation just run, or a result that is not
/// good when there was none.
auto GF_CORE_EXPORT VerifyResultOf(gpgme_verify_result_t result)
    -> GpgVerifyResult;

auto GF_CORE_EXPORT ConvertRecipient(gpgme_recipient_t r) -> GFRecipient;

/// gpgme's result of the encrypt operation just run, or a result that is not
/// good when there was none.
auto GF_CORE_EXPORT EncryptResultOf(gpgme_encrypt_result_t result)
    -> GpgEncryptResult;

/// gpgme's result of the decrypt operation just run, or a result that is not
/// good when there was none.
auto GF_CORE_EXPORT DecryptResultOf(gpgme_decrypt_result_t result)
    -> GpgDecryptResult;

/// gpgme's result of the key generation just run, or a result that is not
/// good when there was none.
auto GF_CORE_EXPORT GenerateKeyResultOf(gpgme_genkey_result_t result)
    -> GpgGenerateKeyResult;

/// gpgme's import counters and the status of every key it considered.
auto GF_CORE_EXPORT ImportInformationOf(gpgme_import_result_t result)
    -> GpgImportInformation;

/// The gpgme key a model key listed by GnuPG carries, for gpgme calls.
auto GF_CORE_EXPORT GpgmeKeyOf(const GpgKey& key) -> gpgme_key_t;

/// @p expires as the seconds from now that gpgme takes for an expiry, or
/// std::nullopt when that moment is not in the future (gpgme reads 0 as
/// "never", and a past date came out negative and wrapped to decades away).
/// Measured against the real clock, which is the one gpg reads.
auto GF_CORE_EXPORT GpgmeSecondsFromNow(const QDateTime& expires)
    -> std::optional<unsigned long>;

/// @p expires as the whole days from now gpg's "Key is valid for?" prompt
/// takes, rounded up so a moment later today is one day rather than 0, which
/// gpg reads as "never". std::nullopt when it is not in the future, as for
/// GpgmeSecondsFromNow().
auto GF_CORE_EXPORT GnuPGDaysFromNow(const QDateTime& expires)
    -> std::optional<qint64>;

/// The null-terminated key array gpgme's encrypt and export calls take. It
/// borrows from @p keys, which must outlive it.
auto GF_CORE_EXPORT GpgmeKeyArray(const QList<GpgKey>& keys)
    -> QList<gpgme_key_t>;

}  // namespace GpgFrontend
