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
#include "core/typedef/GpgTypedef.h"

namespace GpgFrontend {

/**
 * @brief Encrypt the file (or folder) @p in_path to @p keys and write the
 * result to @p out_path. A folder is packed into a tar archive first.
 *
 * @param ctx_ the context of the key database to use
 * @param keys the recipients
 * @param in_path the file or folder to encrypt
 * @param ascii write ASCII armor instead of binary
 * @param out_path where the encrypted file is written
 * @param data_object receives the operation's result object (GpgEncryptResult)
 * @return the operation's error; an Ok() GFError on success
 */
auto EncryptFileRpgpImpl(OpenPGPContext& ctx_,
                         const GpgAbstractKeyPtrList& keys,
                         const QString& in_path, bool ascii,
                         const QString& out_path,
                         const DataObjectPtr& data_object) -> GFError;

/**
 * @brief Encrypt the folder @p in_path as a tar archive to @p keys, in the
 * background.
 *
 * @param ctx_ the context of the key database to use
 * @param keys the recipients
 * @param in_path the folder to encrypt
 * @param ascii write ASCII armor instead of binary
 * @param out_path where the encrypted archive is written
 * @param cb called with the error and the result object (GpgEncryptResult) when
 * the operation ends, delivered as RunGpgOperaAsync() delivers it
 * @return an Ok() GFError: the operation runs in the background and its
 * outcome reaches @p cb only
 */
auto EncryptDirRpgpImpl(OpenPGPContext& ctx_, const GpgAbstractKeyPtrList& keys,
                        const QString& in_path, bool ascii,
                        const QString& out_path, ArchiveFormat format,
                        const GFOperationCallback& cb) -> GFError;

/**
 * @brief Decrypt @p in_path into the file @p out_path.
 *
 * @param ctx_ the context of the key database to use
 * @param in_path the encrypted file
 * @param out_path where the decrypted file is written
 * @param data_object receives the operation's result object (GpgDecryptResult)
 * @return the operation's error; an Ok() GFError on success
 */
auto DecryptFileRpgpImpl(OpenPGPContext& ctx_, const QString& in_path,
                         const QString& out_path,
                         const DataObjectPtr& data_object) -> GFError;

/**
 * @brief Decrypt an encrypted tar archive and extract it into the folder
 * @p out_path, in the background.
 *
 * @param ctx_ the context of the key database to use
 * @param in_path the encrypted archive
 * @param out_path the folder the archive is extracted into
 * @param cb called with the error and the result object (GpgDecryptResult) when
 * the operation ends, delivered as RunGpgOperaAsync() delivers it
 * @return an Ok() GFError: the operation runs in the background and its
 * outcome reaches @p cb only
 */
auto DecryptArchiveRpgpImpl(OpenPGPContext& ctx_, const QString& in_path,
                            const QString& out_path,
                            const GFOperationCallback& cb) -> GFError;

/**
 * @brief Make a detached signature of @p in_path with @p key.
 *
 * @param ctx_ the context of the key database to use
 * @param key the signing keys
 * @param in_path the file to sign
 * @param ascii write ASCII armor instead of binary
 * @param out_path where the signature is written
 * @param data_object receives the operation's result object (GpgSignResult)
 * @return the operation's error; an Ok() GFError on success
 */
auto SignFileRpgpImpl(OpenPGPContext& ctx_, const GpgAbstractKeyPtrList& key,
                      const QString& in_path, bool ascii,
                      const QString& out_path, const DataObjectPtr& data_object)
    -> GFError;

/**
 * @brief Verify the detached signature @p sign_path over the file
 * @p data_path.
 *
 * @param ctx_ the context of the key database to use
 * @param data_path the signed file
 * @param sign_path the detached signature
 * @param data_object receives the operation's result object (GpgVerifyResult)
 * @return the operation's error; an Ok() GFError on success
 */
auto VerifyFileRpgpImpl(OpenPGPContext& ctx_, const QString& data_path,
                        const QString& sign_path,
                        const DataObjectPtr& data_object) -> GFError;

/**
 * @brief Sign the file (or folder) @p in_path with @p sign_keys and encrypt
 * it to @p enc_keys. A folder is packed into a tar archive first.
 *
 * @param ctx the context of the key database to use
 * @param enc_keys the recipients
 * @param sign_keys the signing keys
 * @param in_path the file or folder
 * @param ascii write ASCII armor instead of binary
 * @param out_path where the result is written
 * @param data_object receives the operation's result object (GpgEncryptResult
 * and GpgSignResult)
 * @return the operation's error; an Ok() GFError on success
 */
auto EncryptSignFileRpgpImpl(OpenPGPContext& ctx,
                             const GpgAbstractKeyPtrList& enc_keys,
                             const GpgAbstractKeyPtrList& sign_keys,
                             const QString& in_path, bool ascii,
                             const QString& out_path,
                             const DataObjectPtr& data_object) -> GFError;

/**
 * @brief Sign and encrypt the folder @p in_path as a tar archive, in the
 * background.
 *
 * @param ctx the context of the key database to use
 * @param enc_keys the recipients
 * @param sign_keys the signing keys
 * @param in_path the folder
 * @param ascii write ASCII armor instead of binary
 * @param out_path where the result is written
 * @param cb called with the error and the result object (GpgEncryptResult and
 * GpgSignResult) when the operation ends, delivered as RunGpgOperaAsync()
 * delivers it
 * @return an Ok() GFError: the operation runs in the background and its
 * outcome reaches @p cb only
 */
auto EncryptSignDirRpgpImpl(OpenPGPContext& ctx,
                            const GpgAbstractKeyPtrList& enc_keys,
                            const GpgAbstractKeyPtrList& sign_keys,
                            const QString& in_path, bool ascii,
                            const QString& out_path, ArchiveFormat format,
                            const GFOperationCallback& cb) -> GFError;

/**
 * @brief Decrypt @p in_path into @p out_path and verify the signatures inside.
 *
 * @param ctx the context of the key database to use
 * @param in_path the encrypted (and signed) file
 * @param out_path where the decrypted file is written
 * @param data_object receives the operation's result object (GpgDecryptResult
 * and GpgVerifyResult)
 * @return the operation's error; an Ok() GFError on success
 */
auto DecryptVerifyFileRpgpImpl(OpenPGPContext& ctx, const QString& in_path,
                               const QString& out_path,
                               const DataObjectPtr& data_object) -> GFError;

/**
 * @brief Decrypt and verify an encrypted tar archive and extract it into the
 * folder @p out_path, in the background.
 *
 * @param ctx the context of the key database to use
 * @param in_path the encrypted archive
 * @param out_path the folder the archive is extracted into
 * @param cb called with the error and the result object (GpgDecryptResult and
 * GpgVerifyResult) when the operation ends, delivered as RunGpgOperaAsync()
 * delivers it
 * @return an Ok() GFError: the operation runs in the background and its
 * outcome reaches @p cb only
 */
auto DecryptVerifyArchiveRpgpImpl(OpenPGPContext& ctx, const QString& in_path,
                                  const QString& out_path,
                                  const GFOperationCallback& cb) -> GFError;

/**
 * @brief Encrypt the file (or folder) @p in_path with a passphrase only.
 *
 * @param ctx_ the context of the key database to use
 * @param in_path the file or folder to encrypt
 * @param ascii write ASCII armor instead of binary
 * @param out_path where the encrypted file is written
 * @param passphrase the password to encrypt with; empty asks for one as usual
 * @param data_object receives the operation's result object (GpgEncryptResult)
 * @return the operation's error; an Ok() GFError on success
 */
auto EncryptSymmetricFileRpgpImpl(OpenPGPContext& ctx_, const QString& in_path,
                                  bool ascii, const QString& out_path,
                                  const GFBuffer& passphrase,
                                  const DataObjectPtr& data_object) -> GFError;

/**
 * @brief Encrypt the folder @p in_path as a tar archive with a passphrase
 * only, in the background.
 *
 * @param ctx_ the context of the key database to use
 * @param in_path the folder to encrypt
 * @param ascii write ASCII armor instead of binary
 * @param out_path where the encrypted archive is written
 * @param passphrase the password to encrypt with; empty asks for one as usual
 * @param cb called with the error and the result object (GpgEncryptResult) when
 * the operation ends, delivered as RunGpgOperaAsync() delivers it
 * @return an Ok() GFError: the operation runs in the background and its
 * outcome reaches @p cb only
 */
auto EncryptSymmetricDirRpgpImpl(OpenPGPContext& ctx_, const QString& in_path,
                                 bool ascii, const QString& out_path,
                                 const GFBuffer& passphrase,
                                 ArchiveFormat format,
                                 const GFOperationCallback& cb) -> GFError;

}  // namespace GpgFrontend