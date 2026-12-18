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
#include "FileCryptoOperation.h"

#include "core/function/openpgp/helper/Async.h"
#include "core/function/openpgp/helper/RecipientGuard.h"
#include "core/function/openpgp/traits/FileCryptoTraits.h"
#include "core/model/GpgSignResult.h"
#include "core/model/GpgVerifyResult.h"
#include "core/utils/CommonUtils.h"

namespace GpgFrontend {

namespace {

/// UsableRecipientsGuard() for encrypting a file or a directory, whose data
/// object holds the result alone.
auto EncryptGuard(int channel, const GpgAbstractKeyPtrList& keys) -> OpGuard {
  return UsableRecipientsGuard(
      channel, keys,
      [](const DataObjectPtr& data_object, const GpgEncryptResult& result) {
        data_object->Swap({result});
      });
}

/// UsableRecipientsGuard() for encrypting and signing a file or a directory.
auto EncryptSignGuard(int channel, const GpgAbstractKeyPtrList& keys)
    -> OpGuard {
  return UsableRecipientsGuard(
      channel, keys,
      [](const DataObjectPtr& data_object, const GpgEncryptResult& result) {
        data_object->Swap({result, GpgSignResult(GFSignResult{})});
      });
}

/**
 * @brief Refuses verifying a file that carries its signature when there is
 * text outside the signed block; see the message verification's guard.
 *
 * A file that cannot be read is left to the verification to report.
 */
auto SignedFileGuard(const QString& data_path, const QString& sign_path)
    -> OpGuard {
  return [data_path, sign_path](const DataObjectPtr& data_object) -> GFError {
    if (!sign_path.isEmpty() || !HasTextOutsideSignedArmorInFile(data_path)) {
      return {};
    }
    LOG_W() << "refusing to verify: the file has text outside its signature";
    data_object->Swap({GpgVerifyResult(GFVerifyResult{})});
    return GFError::Application(GFErrorCode::kBAD_DATA);
  };
}

}  // namespace

FileCryptoOperation::FileCryptoOperation(int channel)
    : SingletonFunctionObject<FileCryptoOperation>(channel) {}

void FileCryptoOperation::EncryptFile(const GpgAbstractKeyPtrList& keys,
                                      const QString& in_path, bool ascii,
                                      const QString& out_path,
                                      const GFOperationCallback& cb) {
  RunGuardedAsync<FileEncryptOpTag>(ctx_, cb, EncryptGuard(GetChannel(), keys),
                                    keys, in_path, ascii, out_path);
}

auto FileCryptoOperation::EncryptFileSync(const GpgAbstractKeyPtrList& keys,
                                          const QString& in_path, bool ascii,
                                          const QString& out_path)
    -> std::tuple<GFError, DataObjectPtr> {
  return RunGuardedSync<FileEncryptOpTag>(
      ctx_, EncryptGuard(GetChannel(), keys), keys, in_path, ascii, out_path);
}

void FileCryptoOperation::EncryptDirectory(const GpgAbstractKeyPtrList& keys,
                                           const QString& in_path, bool ascii,
                                           const QString& out_path,
                                           const GFOperationCallback& cb,
                                           ArchiveFormat format) {
  RunGuardedForward<DirEncryptOpTag>(ctx_, cb, EncryptGuard(GetChannel(), keys),
                                     keys, in_path, ascii, out_path, format);
}

void FileCryptoOperation::DecryptFile(const QString& in_path,
                                      const QString& out_path,
                                      const GFOperationCallback& cb) {
  RunRegisteredAsync<FileDecryptOpTag>(ctx_, cb, in_path, out_path);
}

auto FileCryptoOperation::DecryptFileSync(const QString& in_path,
                                          const QString& out_path)
    -> std::tuple<GFError, DataObjectPtr> {
  return RunRegisteredSync<FileDecryptOpTag>(ctx_, in_path, out_path);
}

void FileCryptoOperation::DecryptArchive(const QString& in_path,
                                         const QString& out_path,
                                         const GFOperationCallback& cb) {
  RunRegisteredForward<ArchiveDecryptOpTag>(ctx_, in_path, out_path, cb);
}

void FileCryptoOperation::SignFile(const GpgAbstractKeyPtrList& keys,
                                   const QString& in_path, bool ascii,
                                   const QString& out_path,
                                   const GFOperationCallback& cb) {
  RunRegisteredAsync<FileSignOpTag>(ctx_, cb, keys, in_path, ascii, out_path);
}

auto FileCryptoOperation::SignFileSync(const GpgAbstractKeyPtrList& keys,
                                       const QString& in_path, bool ascii,
                                       const QString& out_path)
    -> std::tuple<GFError, DataObjectPtr> {
  return RunRegisteredSync<FileSignOpTag>(ctx_, keys, in_path, ascii, out_path);
}

void FileCryptoOperation::VerifyFile(const QString& data_path,
                                     const QString& sign_path,
                                     const GFOperationCallback& cb) {
  RunGuardedAsync<FileVerifyOpTag>(
      ctx_, cb, SignedFileGuard(data_path, sign_path), data_path, sign_path);
}

auto FileCryptoOperation::VerifyFileSync(const QString& data_path,
                                         const QString& sign_path)
    -> std::tuple<GFError, DataObjectPtr> {
  return RunGuardedSync<FileVerifyOpTag>(
      ctx_, SignedFileGuard(data_path, sign_path), data_path, sign_path);
}

void FileCryptoOperation::EncryptSignFile(
    const GpgAbstractKeyPtrList& keys, const GpgAbstractKeyPtrList& signer_keys,
    const QString& in_path, bool ascii, const QString& out_path,
    const GFOperationCallback& cb) {
  RunGuardedAsync<FileEncryptSignOpTag>(
      ctx_, cb, EncryptSignGuard(GetChannel(), keys), keys, signer_keys,
      in_path, ascii, out_path);
}

auto FileCryptoOperation::EncryptSignFileSync(
    const GpgAbstractKeyPtrList& keys, const GpgAbstractKeyPtrList& signer_keys,
    const QString& in_path, bool ascii, const QString& out_path)
    -> std::tuple<GFError, DataObjectPtr> {
  return RunGuardedSync<FileEncryptSignOpTag>(
      ctx_, EncryptSignGuard(GetChannel(), keys), keys, signer_keys, in_path,
      ascii, out_path);
}

void FileCryptoOperation::EncryptSignDirectory(
    const GpgAbstractKeyPtrList& keys, const GpgAbstractKeyPtrList& signer_keys,
    const QString& in_path, bool ascii, const QString& out_path,
    const GFOperationCallback& cb, ArchiveFormat format) {
  RunGuardedForward<DirEncryptSignOpTag>(
      ctx_, cb, EncryptSignGuard(GetChannel(), keys), keys, signer_keys,
      in_path, ascii, out_path, format);
}

void FileCryptoOperation::DecryptVerifyFile(const QString& in_path,
                                            const QString& out_path,
                                            const GFOperationCallback& cb) {
  RunRegisteredAsync<FileDecryptVerifyOpTag>(ctx_, cb, in_path, out_path);
}

auto FileCryptoOperation::DecryptVerifyFileSync(const QString& in_path,
                                                const QString& out_path)
    -> std::tuple<GFError, DataObjectPtr> {
  return RunRegisteredSync<FileDecryptVerifyOpTag>(ctx_, in_path, out_path);
}

void FileCryptoOperation::DecryptVerifyArchive(const QString& in_path,
                                               const QString& out_path,
                                               const GFOperationCallback& cb) {
  RunRegisteredForward<ArchiveDecryptVerifyOpTag>(ctx_, in_path, out_path, cb);
}

void FileCryptoOperation::EncryptFileSymmetric(const QString& in_path,
                                               bool ascii,
                                               const QString& out_path,
                                               const GFOperationCallback& cb) {
  EncryptFileSymmetric(in_path, ascii, out_path, GFBuffer{}, cb);
}

void FileCryptoOperation::EncryptFileSymmetric(const QString& in_path,
                                               bool ascii,
                                               const QString& out_path,
                                               const GFBuffer& passphrase,
                                               const GFOperationCallback& cb) {
  RunRegisteredAsync<FileEncryptSymmetricOpTag>(ctx_, cb, in_path, ascii,
                                                out_path, passphrase);
}

auto FileCryptoOperation::EncryptFileSymmetricSync(const QString& in_path,
                                                   bool ascii,
                                                   const QString& out_path)
    -> std::tuple<GFError, DataObjectPtr> {
  return EncryptFileSymmetricSync(in_path, ascii, out_path, GFBuffer{});
}

auto FileCryptoOperation::EncryptFileSymmetricSync(const QString& in_path,
                                                   bool ascii,
                                                   const QString& out_path,
                                                   const GFBuffer& passphrase)
    -> std::tuple<GFError, DataObjectPtr> {
  return RunRegisteredSync<FileEncryptSymmetricOpTag>(ctx_, in_path, ascii,
                                                      out_path, passphrase);
}

void FileCryptoOperation::EncryptDirectorySymmetric(
    const QString& in_path, bool ascii, const QString& out_path,
    const GFOperationCallback& cb, ArchiveFormat format) {
  EncryptDirectorySymmetric(in_path, ascii, out_path, GFBuffer{}, cb, format);
}

void FileCryptoOperation::EncryptDirectorySymmetric(
    const QString& in_path, bool ascii, const QString& out_path,
    const GFBuffer& passphrase, const GFOperationCallback& cb,
    ArchiveFormat format) {
  RunRegisteredForward<DirEncryptSymmetricOpTag>(ctx_, in_path, ascii, out_path,
                                                 passphrase, format, cb);
}

}  // namespace GpgFrontend