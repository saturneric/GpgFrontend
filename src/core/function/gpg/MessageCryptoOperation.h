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

#include "core/function/openpgp/OpenPGPContext.h"
#include "core/model/GFBuffer.h"
#include "core/typedef/GpgErrorTypedef.h"
#include "core/typedef/GpgTypedef.h"

namespace GpgFrontend {

/**
 * @brief Set signers for the context
 *
 * @param ctx_
 * @param signers
 * @param ascii
 */
auto SetSignersGnuPGImpl(OpenPGPContext& ctx_,
                         const GpgAbstractKeyPtrList& signers, bool ascii)
    -> GpgError;

/**
 * @brief Refuse to decrypt what only a smart card opens while the user leaves
 * smart cards to the rPGP engine.
 *
 * Our agents talk to no card then, but gpg would still ask for this one to be
 * inserted, and wait for a card it never sees. SetSignersGnuPGImpl() refuses a
 * signer for the same reason.
 *
 * @param ctx_ the context to decrypt with
 * @param message the encrypted message, or the start of a long one
 * @return GPG_ERR_NO_SCDAEMON to refuse, GPG_ERR_NO_ERROR to go on
 */
auto GF_CORE_EXPORT RefuseCardRecipientsGnuPG(OpenPGPContext& ctx_,
                                              const GFBuffer& message)
    -> GpgError;

/**
 * @brief
 *
 * @param ctx_
 * @param keys
 * @param in_buffer
 * @param ascii
 * @param data_object
 * @return GpgError
 */
auto EncryptGnuPGImpl(OpenPGPContext& ctx_, const GpgAbstractKeyPtrList& keys,
                      const GFBuffer& in_buffer, bool ascii,
                      const DataObjectPtr& data_object) -> GpgError;

/**
 * @brief
 *
 * @param ctx
 * @param in_buffer
 * @param ascii
 * @param data_object
 * @return GpgError
 */
auto EncryptSymmetricGnuPGImpl(OpenPGPContext& ctx, const GFBuffer& in_buffer,
                               bool ascii, const DataObjectPtr& data_object)
    -> GpgError;

/**
 * @brief
 *
 * @param ctx_
 * @param in_buffer
 * @param data_object
 * @return GpgError
 */
auto DecryptGnuPGImpl(OpenPGPContext& ctx_, const GFBuffer& in_buffer,
                      const DataObjectPtr& data_object) -> GpgError;

/**
 * @brief Decrypt a message encrypted only with a password, with @p passphrase
 * given up front instead of asked for.
 *
 * gpg is asked through loopback once; a wrong passphrase fails the
 * decryption without a second inquiry.
 */
auto DecryptSymmetricGnuPGImpl(OpenPGPContext& ctx_, const GFBuffer& in_buffer,
                               const GFBuffer& passphrase,
                               const DataObjectPtr& data_object) -> GpgError;

/**
 * @brief
 *
 * @param ctx_
 * @param signers
 * @param in_buffer
 * @param mode
 * @param ascii
 * @param data_object
 * @return GpgError
 */
auto SignGnuPGImpl(OpenPGPContext& ctx_, const GpgAbstractKeyPtrList& signers,
                   const GFBuffer& in_buffer, GpgSignMode mode, bool ascii,
                   const DataObjectPtr& data_object) -> GpgError;

/**
 * @brief
 *
 * @param ctx_
 * @param in_buffer
 * @param sig_buffer
 * @param data_object
 * @return GpgError
 */
auto VerifyGnuPGImpl(OpenPGPContext& ctx_, const GFBuffer& in_buffer,
                     const GFBuffer& sig_buffer,
                     const DataObjectPtr& data_object) -> GpgError;

/**
 * @brief
 *
 * @param ctx_
 * @param keys
 * @param signers
 * @param in_buffer
 * @param ascii
 * @param data_object
 * @return GpgError
 */
auto EncryptSignGnuPGImpl(OpenPGPContext& ctx_,
                          const GpgAbstractKeyPtrList& keys,
                          const GpgAbstractKeyPtrList& signers,
                          const GFBuffer& in_buffer, bool ascii,
                          const DataObjectPtr& data_object) -> GpgError;

/**
 * @brief
 *
 * @param ctx_
 * @param in_buffer
 * @param data_object
 * @return GpgError
 */
auto DecryptVerifyGnuPGImpl(OpenPGPContext& ctx_, const GFBuffer& in_buffer,
                            const DataObjectPtr& data_object) -> GpgError;

}  // namespace GpgFrontend
