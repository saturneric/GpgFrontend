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

#include "core/GFCoreRust.h"
#include "core/function/GFKeyDatabase.h"
#include "core/model/GFBuffer.h"
#include "core/model/GpgKey.h"
#include "core/typedef/GFError.h"
#include "core/typedef/GFTypedef.h"

namespace GpgFrontend {

class OpenPGPContext;

/**
 * @brief An rPGP engine status in GpgFrontend's terms.
 *
 * The status any operation can report; the engine's own value is kept as the
 * native one. Success is no error.
 *
 * @param err the rPGP engine status
 * @return GFError
 */
auto FromRpgpStatus(Rust::GfrStatus err) -> GFError;

/**
 * @brief A failure of an rPGP operation, named by GpgFrontend.
 *
 * For what an operation decides from the engine's answer, or before asking
 * it; @p status is the engine's own, kept as the native value, when there was
 * one.
 */
inline auto RpgpError(GFErrorCode code,
                      Rust::GfrStatus status = Rust::GfrStatus::Success)
    -> GFError {
  return {code, GFErrorOrigin::kRPGP, static_cast<std::int32_t>(status)};
}

/**
 * @brief Drain the engine's error detail for a failed operation on this
 * thread, logging it under @p op.
 *
 * Call it right after the failing FFI call returns. A cancellation yields an
 * empty detail (it is the user's choice, not a failure needing a reason), but
 * the slot is drained either way so it cannot leak into a later operation.
 *
 * @param err the failed operation's engine status
 * @param op operation name for the log
 * @return QString the detail, possibly empty
 */
auto TakeEngineErrorDetail(Rust::GfrStatus err, const char* op) -> QString;

/// Runs one engine edit on a secret key block: given the key's metadata and
/// its secret block, sets the out pointer to the edited block, which the
/// engine allocated.
using SecretKeyEdit = std::function<Rust::GfrStatus(
    const GFKeyMetadata&, const Rust::GfrBuffer&, char**)>;

/**
 * @brief Edit a secret key in place and store the result.
 *
 * Replaced, not merged: a merge with the stored key would bring back what the
 * edit removed -- a deleted UID or subkey, a superseded self-signature.
 *
 * @param fpr the key to edit
 * @param what the edit, for the log and the engine's error detail
 * @return an Ok() GFError, the engine's own error for a refused edit, or
 * kGENERAL when there is no secret key to edit or storing failed
 */
auto EditSecretKeyRpgp(OpenPGPContext& ctx, const QString& fpr,
                       const char* what, const SecretKeyEdit& edit) -> GFError;

/// Runs one engine edit on a key block, secret or public: given the key's
/// metadata and the block, sets the out pointer to the edited block of the
/// same kind, which the engine allocated.
using KeyEdit = SecretKeyEdit;

/**
 * @brief Edit a key in place and store the result, as EditSecretKeyRpgp()
 * does, on its secret block when the database holds one and on its public
 * block otherwise.
 *
 * For an edit that adds to the key without its own secret, such as another
 * key's certification: a key whose secret is held is edited as its secret
 * block, so the stored public and secret blocks stay in step.
 *
 * @param fpr the key to edit
 * @param what the edit, for the log and the engine's error detail
 * @return an Ok() GFError, the engine's own error for a refused edit, or
 * kGENERAL when the key is not stored or storing failed
 */
auto EditKeyRpgp(OpenPGPContext& ctx, const QString& fpr, const char* what,
                 const KeyEdit& edit) -> GFError;

/**
 * @brief The encrypt result for an encryption that never reached the engine
 * because none of the recipients has a public key block in the key database.
 *
 * Every recipient is listed as invalid with GPG_ERR_NO_PUBKEY, so the GUI can
 * say which keys were missing instead of showing an unexplained failure.
 *
 * @param recipients the recipients that were asked for
 * @return GFEncryptResult
 */
auto NoUsableRecipientsResult(const QList<GpgKey>& recipients)
    -> GFEncryptResult;

/**
 * @brief
 *
 * @param r
 * @return GFEncryptResult
 */
auto GF_CORE_EXPORT GfrEncryptResultC2GFEncryptResult(
    const Rust::GfrEncryptResultC& r) -> GFEncryptResult;

/**
 * @brief
 *
 * @param r
 * @return GFDecryptResult
 */
auto GF_CORE_EXPORT GfrDecryptResultC2GFDecryptResult(
    const Rust::GfrDecryptResultC& r) -> GFDecryptResult;
/**
 * @brief
 * @param r
 * @return GFSignResult
 */
auto GF_CORE_EXPORT GfrSignResultC2GFSignResult(const Rust::GfrSignResultC& r)
    -> GFSignResult;

/**
 * @brief
 *
 * @param r
 * @return GFVerifyResult
 */
auto GF_CORE_EXPORT GfrVerifyResultC2GFVerifyResult(
    const Rust::GfrVerifyResultC& r) -> GFVerifyResult;

/**
 * @brief
 *
 * @param r
 * @return GFEncryptAndSignResult
 */
auto GF_CORE_EXPORT GfrEncryptAndSignResultC2GFEncryptAndSignResult(
    const Rust::GfrEncryptAndSignResultC& r) -> GFEncryptAndSignResult;

/**
 * @brief
 *
 * @param r
 * @return GFDecryptAndVerifyResult
 */
auto GF_CORE_EXPORT GfrDecryptAndVerifyResultC2GFDecryptAndVerifyResult(
    const Rust::GfrDecryptAndVerifyResultC& r) -> GFDecryptAndVerifyResult;

/**
 * @brief Turn an encryption's engine status and metadata into a result.
 *
 * Failures take FromRpgpStatus's code; ErrorUnusableKey also keeps the
 * refused recipients with their reasons.
 *
 * @param err the engine status
 * @param gfr_result the engine's result, read only on success or
 * ErrorUnusableKey
 * @return std::tuple<GFError, GFEncryptResult>
 */
auto HandleEncryptResult(Rust::GfrStatus err,
                         Rust::GfrEncryptResultC gfr_result)
    -> std::tuple<GFError, GFEncryptResult>;

/**
 * @brief Turn a decryption's engine status and metadata into a result.
 *
 * Failures take FromRpgpStatus's code, except ErrorNoKey: the recipients
 * sniffed from @p in_buffer decide between kUNUSABLE_SECRET_KEY and
 * kNO_SECRET_KEY. Every failure but a cancel lists those recipients.
 *
 * @param key_db the database the recipients are looked up in
 * @param in_buffer the start of the encrypted input, read only on a failure
 * other than a cancel
 * @param err the engine status
 * @param gfr_result the engine's result, read only on success
 * @return std::tuple<GFError, GFDecryptResult>
 */
auto HandleDecryptResult(GFKeyDatabase& key_db, const GFBuffer& in_buffer,
                         Rust::GfrStatus err,
                         Rust::GfrDecryptResultC gfr_result)
    -> std::tuple<GFError, GFDecryptResult>;

/**
 * @brief Turn a signing's engine status and metadata into a result.
 *
 * Failures take FromRpgpStatus's code, except ErrorUnusableKey, which is the
 * signer's key here and so kUNUSABLE_SECRET_KEY.
 *
 * @param err the engine status
 * @param gfr_result the engine's result, read only on success
 * @return std::tuple<GFError, GFSignResult>
 */
auto HandleSignResult(Rust::GfrStatus err, Rust::GfrSignResultC gfr_result)
    -> std::tuple<GFError, GFSignResult>;

/**
 * @brief Turn a verification's engine status and metadata into a result.
 *
 * Failures take FromRpgpStatus's code and convert no metadata.
 *
 * @param err the engine status
 * @param gfr_result the engine's result, read only on success
 * @return std::tuple<GFError, GFVerifyResult>
 */
auto HandleVerifyResult(Rust::GfrStatus err, Rust::GfrVerifyResultC gfr_result)
    -> std::tuple<GFError, GFVerifyResult>;

}  // namespace GpgFrontend