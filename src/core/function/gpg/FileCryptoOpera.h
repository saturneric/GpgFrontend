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

#include "core/function/ArchiveFileOperator.h"
#include "core/function/openpgp/OpenPGPContext.h"
#include "core/typedef/GpgErrorTypedef.h"
#include "core/typedef/GpgTypedef.h"

namespace GpgFrontend {

/**
 * @brief
 *
 * @param ctx_
 * @param keys
 * @param in_path
 * @param ascii
 * @param out_path
 * @param data_object
 * @return GpgError
 */
auto EncryptFileGnuPGImpl(OpenPGPContext& ctx_,
                          const GpgAbstractKeyPtrList& keys,
                          const QString& in_path, bool ascii,
                          const QString& out_path,
                          const DataObjectPtr& data_object) -> GpgError;

/**
 * @brief
 *
 * @param channel
 * @param ctx
 * @param keys
 * @param in_path
 * @param ascii
 * @param out_path
 * @param cb
 */
auto EncryptDirGnuPGImpl(OpenPGPContext& ctx, const GpgAbstractKeyPtrList& keys,
                         const QString& in_path, bool ascii,
                         const QString& out_path, ArchiveFormat format,
                         const GFOperationCallback& cb) -> GpgError;

/**
 * @brief Encrypt a file symmetrically.
 *
 * @param ctx_
 * @param in_path
 * @param ascii
 * @param out_path
 * @param passphrase the password to encrypt with; empty asks through the
 * agent's pinentry as usual
 * @param data_object
 * @return GpgError
 */
auto EncryptSymmetricFileGnuPGImpl(OpenPGPContext& ctx_, const QString& in_path,
                                   bool ascii, const QString& out_path,
                                   const GFBuffer& passphrase,
                                   const DataObjectPtr& data_object)
    -> GpgError;

/**
 * @brief Pack and encrypt a directory symmetrically.
 *
 * @param ctx
 * @param in_path
 * @param ascii
 * @param out_path
 * @param passphrase the password to encrypt with; empty asks through the
 * agent's pinentry as usual
 * @param cb
 * @return GpgError
 */
auto EncryptSymmetricDirGnuPGImpl(OpenPGPContext& ctx, const QString& in_path,
                                  bool ascii, const QString& out_path,
                                  const GFBuffer& passphrase,
                                  ArchiveFormat format,
                                  const GFOperationCallback& cb) -> GpgError;

/**
 * @brief
 *
 * @param ctx_
 * @param in_path
 * @param out_path
 * @param data_object
 * @return GpgError
 */
auto DecryptVerifyFileGnuPGImpl(OpenPGPContext& ctx_, const QString& in_path,
                                const QString& out_path,
                                const DataObjectPtr& data_object) -> GpgError;

/**
 * @brief
 *
 * @param ctx_
 * @param in_path
 * @param out_path
 * @param cb
 * @return GpgError
 */
auto DecryptVerifyArchiveGnuPGImpl(OpenPGPContext& ctx_, const QString& in_path,
                                   const QString& out_path,
                                   const GFOperationCallback& cb) -> GpgError;

/**
 * @brief
 *
 * @param ctx_
 * @param in_path
 * @param out_path
 * @param data_object
 * @return GpgError
 */
auto DecryptFileGnuPGImpl(OpenPGPContext& ctx_, const QString& in_path,
                          const QString& out_path,
                          const DataObjectPtr& data_object) -> GpgError;

/**
 * @brief
 *
 * @param ctx_
 * @param in_path
 * @param out_path
 * @param cb
 * @return GpgError
 */
auto DecryptArchiveGnuPGImpl(OpenPGPContext& ctx_, const QString& in_path,
                             const QString& out_path,
                             const GFOperationCallback& cb) -> GpgError;

/**
 * @brief
 *
 * @param ctx_
 * @param keys
 * @param in_path
 * @param ascii
 * @param out_path
 * @param data_object
 * @return GpgError
 */
auto SignFileGnuPGImpl(OpenPGPContext& ctx_, const GpgAbstractKeyPtrList& keys,
                       const QString& in_path, bool ascii,
                       const QString& out_path,
                       const DataObjectPtr& data_object) -> GpgError;

/**
 * @brief
 *
 * @param ctx_
 * @param data_path
 * @param sign_path
 * @param data_object
 * @return GpgError
 */
auto VerifyFileGnuPGImpl(OpenPGPContext& ctx_, const QString& data_path,
                         const QString& sign_path,
                         const DataObjectPtr& data_object) -> GpgError;

/**
 * @brief
 *
 * @param ctx_
 * @param keys
 * @param signer_keys
 * @param in_path
 * @param ascii
 * @param out_path
 * @param data_object
 * @return GpgError
 */
auto EncryptSignFileGnuPGImpl(OpenPGPContext& ctx_,
                              const GpgAbstractKeyPtrList& keys,
                              const GpgAbstractKeyPtrList& signer_keys,
                              const QString& in_path, bool ascii,
                              const QString& out_path,
                              const DataObjectPtr& data_object) -> GpgError;

/**
 * @brief
 *
 * @param ctx
 * @param keys
 * @param signer_keys
 * @param in_path
 * @param ascii
 * @param out_path
 * @param cb
 * @return GpgError
 */
auto EncryptSignDirGnuPGImpl(OpenPGPContext& ctx,
                             const GpgAbstractKeyPtrList& keys,
                             const GpgAbstractKeyPtrList& signer_keys,
                             const QString& in_path, bool ascii,
                             const QString& out_path, ArchiveFormat format,
                             const GFOperationCallback& cb) -> GpgError;
}  // namespace GpgFrontend
