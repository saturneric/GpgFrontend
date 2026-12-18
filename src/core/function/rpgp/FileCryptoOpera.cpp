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

#include "FileCryptoOpera.h"

#include "core/GFCoreRust.h"
#include "core/function/ArchiveFileOperator.h"
#include "core/function/openpgp/support/FileCryptoOpSupport.h"
#include "core/function/rpgp/EncryptSignAttribution.h"
#include "core/function/rpgp/KeyStorage.h"
#include "core/function/rpgp/PasswordFetcher.h"
#include "core/function/rpgp/ResultHandler.h"
#include "core/function/rpgp/RpgpContext.h"
#include "core/function/rpgp/RustEngineCallback.h"
#include "core/model/GpgDecryptResult.h"
#include "core/model/GpgEncryptResult.h"
#include "core/model/GpgSignResult.h"
#include "core/model/GpgVerifyResult.h"
#include "core/utils/AsyncUtils.h"
#include "core/utils/CommonUtils.h"
#include "core/utils/RustUtils.h"
#include "utils/GpgUtils.h"

namespace GpgFrontend {

namespace {
/// A folder archive as a file in a private directory beside the destination,
/// which goes with this object on every path: one decrypted and waiting to be
/// unpacked, or one packed and waiting to be encrypted.
///
/// Unpacked as the phone unpacks one, by libarchive under the policy GnuPG's
/// streamed extraction uses, so a tar from the desktop and a zip from the
/// phone are told apart by their bytes and held to the same limits.
class StagedFolderArchive {
 public:
  explicit StagedFolderArchive(const QString& out_path)
      : dir_(QDir(QFileInfo(out_path).absolutePath())
                 .filePath(u".gf-archive-XXXXXX"_s)) {}

  /// Whether the private directory could be made.
  [[nodiscard]] auto Ok() const -> bool { return dir_.isValid(); }

  /// Pack the folder @p in_path into it as @p format, the way GnuPG's
  /// streamed packing and the phone write one.
  [[nodiscard]] auto Pack(const QString& in_path, ArchiveFormat format) const
      -> GFError {
    QFile file(Path());
    if (!file.open(QIODevice::WriteOnly)) return RpgpError(GFErrorCode::kIO);
    const auto err = ArchiveFileOperator::NewArchiveFromDirectoryToSink(
        in_path,
        [&file](const char* data, qint64 size) {
          return file.write(data, size) == size;
        },
        ArchiveCompression::kDEFLATE, format);
    if (err != 0 || !file.flush()) {
      LOG_W() << "could not pack the folder, err:" << err;
      return RpgpError(GFErrorCode::kIO);
    }
    return {};
  }

  /// Where the engine reads or writes the archive.
  [[nodiscard]] auto Path() const -> QString {
    return dir_.filePath(u"archive"_s);
  }

  /// Unpack it into @p out_path; @p in_path is the encrypted file, whose size
  /// bounds what the archive may unpack to. On failure @p detail says why,
  /// for the log.
  auto Unpack(const QString& in_path, const QString& out_path,
              QString& detail) const -> GFError {
    QString reason;
    const auto policy =
        ArchiveExtractPolicy::DecryptedFolder(QFileInfo(in_path).size());
    if (ArchiveFileOperator::ExtractArchiveFromFileSync(
            Path(), out_path, policy, {}, {}, &reason) != 0) {
      LOG_W() << "the decrypted folder archive was refused:" << reason;
      detail = u"decrypted data is not a valid archive: "_s + reason;
      return RpgpError(GFErrorCode::kINVALID_DATA);
    }
    return {};
  }

 private:
  QTemporaryDir dir_;
};

/// Run @p encrypt on @p in_path. A folder going out as a zip is packed first
/// and the zip encrypted as a file; a tar is still packed by the engine.
auto EncryptFolderAs(const QString& in_path, const QString& out_path,
                     ArchiveFormat format,
                     const std::function<GFError(const QString&)>& encrypt)
    -> GFError {
  if (format != ArchiveFormat::kZIP || !QFileInfo(in_path).isDir()) {
    return encrypt(in_path);
  }
  const StagedFolderArchive archive(out_path);
  if (!archive.Ok()) return RpgpError(GFErrorCode::kIO);
  if (auto err = archive.Pack(in_path, format); !err.Ok()) return err;
  return encrypt(archive.Path());
}

}  // namespace

auto EncryptFileRpgpImpl(OpenPGPContext& ctx_,
                         const GpgAbstractKeyPtrList& keys,
                         const QString& in_path, bool ascii,
                         const QString& out_path,
                         const DataObjectPtr& data_object) -> GFError {
  auto key_db = RpgpKeyDatabase(ctx_);
  if (!key_db) {
    LOG_E() << "Failed to get key database from context";
    return RpgpError(GFErrorCode::kGENERAL);
  }

  // Disabled keys and missing group members were refused before the engine
  // was asked (FileCryptoOperation's guard).
  auto recipients = Convert2GpgKeyList(ctx_.GetChannel(), keys);

  auto key_blocks_utf8 =
      GetPublicKeysByKeyIdsForEncryption(*key_db, recipients);
  if (key_blocks_utf8.empty()) {
    LOG_E() << "No valid recipients found for encryption.";
    data_object->Swap({GpgEncryptResult(NoUsableRecipientsResult(recipients))});
    return RpgpError(GFErrorCode::kNO_PUBLIC_KEY);
  }

  // 2. Vector to hold the GfrBuffer structs to pass to Rust FFI
  std::vector<Rust::GfrBuffer> recipient_buffers;
  recipient_buffers.reserve(key_blocks_utf8.size());
  for (const auto& ba : key_blocks_utf8) {
    recipient_buffers.push_back(AsRustBuffer(ba));
  }

  auto in_file_path_utf8 = in_path.toUtf8();
  auto out_file_path_utf8 = out_path.toUtf8();

  Rust::GfrStatus status;
  RustEncryptResult encrypt_result;

  auto is_directory = QFileInfo(in_path).isDir();
  if (is_directory) {
    // The Rust FFI packs the directory into a tar archive, spooled beside the
    // output, and encrypts that.
    status = Rust::gfr_crypto_encrypt_directory(
        ctx_.GetChannel(), in_file_path_utf8.constData(),
        out_file_path_utf8.constData(), recipient_buffers.data(),
        recipient_buffers.size(), ascii, encrypt_result.Out());
  } else {
    // The paths cross as NUL-terminated UTF-8; the data is never a C string.
    status = Rust::gfr_crypto_encrypt_file(
        ctx_.GetChannel(), in_file_path_utf8.constData(),
        out_file_path_utf8.constData(), recipient_buffers.data(),
        recipient_buffers.size(), ascii, encrypt_result.Out());
  }

  auto [gf_err, result] = HandleEncryptResult(status, *encrypt_result);

  data_object->Swap({GpgEncryptResult(result)});
  return gf_err;
}

auto EncryptDirRpgpImpl(OpenPGPContext& ctx_, const GpgAbstractKeyPtrList& keys,
                        const QString& in_path, bool ascii,
                        const QString& out_path, ArchiveFormat format,
                        const GFOperationCallback& cb) -> GFError {
  RunGpgOperaAsync(
      ctx_.GetChannel(),
      [ctx_ptr = &ctx_, keys, in_path, ascii, out_path,
       format](const DataObjectPtr& data_object) -> GFError {
        return EncryptFolderAs(
            in_path, out_path, format, [&](const QString& path) {
              return EncryptFileRpgpImpl(*ctx_ptr, keys, path, ascii, out_path,
                                         data_object);
            });
      },
      cb, OpSupportTraits<DirEncryptOpTag>::kOpName,
      OpSupportTraits<DirEncryptOpTag>::Versions());
  return GFError{};  // The actual result will be delivered via callback
}

namespace {
/// How much of an encrypted file to read when listing its recipients. The
/// PKESK packets lead the message, so this covers dozens of recipients even
/// with large RSA keys and armor, without reading a multi-GB payload.
constexpr qint64 kRecipientSniffWindow = 1024 * 1024;

/// The leading bytes of an encrypted file, for SniffRecipients when the
/// decryption failed; message decryption passes the whole input instead.
/// Only read on a failure other than a cancel, so a normal decryption never
/// pays for it.
auto ReadRecipientSniffWindow(Rust::GfrStatus err, const QString& path)
    -> GFBuffer {
  if (err == Rust::GfrStatus::Success ||
      err == Rust::GfrStatus::ErrorCanceled) {
    return {};
  }

  QFile file(path);
  if (!file.open(QIODevice::ReadOnly)) {
    LOG_W() << "cannot open encrypted file to list its recipients: " << path;
    return {};
  }
  return GFBuffer(file.read(kRecipientSniffWindow));
}

/// How much of a signed file to read when telling a cleartext signed message
/// from an inline signed one. The armor header leads the file, after at most
/// some leading whitespace.
constexpr qint64 kSignedHeadWindow = 4096;

/// Whether the file at @p path is a cleartext signed message ("BEGIN PGP SIGNED
/// MESSAGE"), judged by its leading bytes only.
auto IsCleartextSignedFile(const QString& path) -> bool {
  QFile file(path);
  if (!file.open(QIODevice::ReadOnly)) return false;
  return file.read(kSignedHeadWindow).trimmed().startsWith(kPgpSignedBegin);
}

auto DecryptFileGeneralRpgpImpl(OpenPGPContext& ctx_, bool is_archive,
                                const QString& in_path, const QString& out_path,
                                const DataObjectPtr& data_object) -> GFError {
  auto key_db = RpgpKeyDatabase(ctx_);
  if (!key_db) {
    LOG_E() << "Failed to get key database from context";
    return RpgpError(GFErrorCode::kGENERAL);
  }

  // A folder archive is decrypted as a file first, then unpacked.
  std::optional<StagedFolderArchive> archive;
  if (is_archive) {
    archive.emplace(out_path);
    if (!archive->Ok()) {
      LOG_E() << "cannot stage the decrypted archive beside:" << out_path;
      return RpgpError(GFErrorCode::kIO);
    }
  }

  auto in_file_path_utf8 = in_path.toUtf8();
  auto out_file_path_utf8 = (archive ? archive->Path() : out_path).toUtf8();

  RustDecryptResult decrypt_result;
  const auto err = Rust::gfr_crypto_decrypt_file(
      ctx_.GetChannel(), in_file_path_utf8.constData(),
      out_file_path_utf8.constData(), false, FetchSecretKeyCallback,
      FetchPasswordCallback, key_db.data(), decrypt_result.Out());

  auto [gf_err, result] = HandleDecryptResult(
      *key_db, ReadRecipientSniffWindow(err, in_path), err, *decrypt_result);
  if (archive && gf_err.Ok()) {
    gf_err = archive->Unpack(in_path, out_path, result.error_detail);
  }

  data_object->Swap({GpgDecryptResult(result)});
  return gf_err;
}
}  // namespace

auto DecryptFileRpgpImpl(OpenPGPContext& ctx_, const QString& in_path,
                         const QString& out_path,
                         const DataObjectPtr& data_object) -> GFError {
  return DecryptFileGeneralRpgpImpl(ctx_, false, in_path, out_path,
                                    data_object);
}

auto DecryptArchiveRpgpImpl(OpenPGPContext& ctx_, const QString& in_path,
                            const QString& out_path,
                            const GFOperationCallback& cb) -> GFError {
  RunGpgOperaAsync(
      ctx_.GetChannel(),
      [ctx_ptr = &ctx_, in_path,
       out_path](const DataObjectPtr& data_object) -> GFError {
        return DecryptFileGeneralRpgpImpl(*ctx_ptr, true, in_path, out_path,
                                          data_object);
      },
      cb, OpSupportTraits<ArchiveDecryptOpTag>::kOpName,
      OpSupportTraits<ArchiveDecryptOpTag>::Versions());
  return GFError{};  // The actual result will be delivered via callback
}

auto SignFileRpgpImpl(OpenPGPContext& ctx_, const GpgAbstractKeyPtrList& keys,
                      const QString& in_path, bool ascii,
                      const QString& out_path, const DataObjectPtr& data_object)
    -> GFError {
  // No signer is the caller's mistake, said as the message and the
  // encrypt-and-sign paths say it, with an empty result to read.
  if (keys.empty()) {
    LOG_E() << "No signing key provided.";
    data_object->Swap({GpgSignResult(GFSignResult{})});
    return RpgpError(GFErrorCode::kINVALID_ARGUMENT);
  }

  auto key_db = RpgpKeyDatabase(ctx_);
  if (!key_db) {
    LOG_E() << "Failed to get key database from context";
    return RpgpError(GFErrorCode::kGENERAL);
  }

  auto key_block_utf8 = GetSecretKeysByKeyIdForSigning(*key_db, keys);
  if (key_block_utf8.isEmpty()) {
    LOG_E() << "Failed to retrieve secret key for signing.";
    data_object->Swap({GpgSignResult(GFSignResult{})});
    return RpgpError(GFErrorCode::kNO_SECRET_KEY);
  }

  std::vector<Rust::GfrBuffer> key_block_buffers;
  for (const auto& ba : key_block_utf8) {
    key_block_buffers.push_back(AsRustBuffer(ba));
  }

  auto in_file_path_utf8 = in_path.toUtf8();
  auto out_file_path_utf8 = out_path.toUtf8();
  RustSignResult sign_result;

  auto status = Rust::gfr_crypto_sign_file(
      ctx_.GetChannel(), in_file_path_utf8.constData(),
      out_file_path_utf8.constData(), key_block_buffers.data(),
      key_block_buffers.size(), FetchPasswordCallback,
      Rust::GfrSignMode::Detached, ascii, sign_result.Out());

  auto [gf_err, result] = HandleSignResult(status, *sign_result);

  data_object->Swap({GpgSignResult(result)});
  return gf_err;
}

auto VerifyFileRpgpImpl(OpenPGPContext& ctx_, const QString& data_path,
                        const QString& sign_path,
                        const DataObjectPtr& data_object) -> GFError {
  auto key_db = RpgpKeyDatabase(ctx_);
  if (!key_db) {
    LOG_E() << "Failed to get key database from context";
    return RpgpError(GFErrorCode::kGENERAL);
  }

  auto data_file_path_utf8 = data_path.toUtf8();
  auto sign_file_path_utf8 = sign_path.toUtf8();

  RustVerifyResult verify_result;

  // Without a separate signature the file carries its own: either an inline
  // signed message or a cleartext signed one. Only the latter is ClearText,
  // told apart by its armor header, as message verification does.
  Rust::GfrSignMode mode = Rust::GfrSignMode::Detached;
  if (sign_path.isEmpty()) {
    mode = IsCleartextSignedFile(data_path) ? Rust::GfrSignMode::ClearText
                                            : Rust::GfrSignMode::Inline;
  }

  auto err = Rust::gfr_crypto_verify_file(
      ctx_.GetChannel(), data_file_path_utf8.constData(),
      sign_file_path_utf8.constData(), nullptr, FetchPublicKeyCallback,
      key_db.data(), mode, verify_result.Out());

  auto [gf_err, result] = HandleVerifyResult(err, *verify_result);

  LOG_D() << "Verification result: "
          << (result.is_verified ? "VALID" : "INVALID")
          << ", Signatures found: " << result.signatures.size();

  data_object->Swap({GpgVerifyResult{result}});
  return gf_err;
}

auto EncryptSignFileRpgpImpl(OpenPGPContext& ctx,
                             const GpgAbstractKeyPtrList& enc_keys,
                             const GpgAbstractKeyPtrList& sign_keys,
                             const QString& in_path, bool ascii,
                             const QString& out_path,
                             const DataObjectPtr& data_object) -> GFError {
  auto key_db = RpgpKeyDatabase(ctx);
  if (!key_db) {
    LOG_E() << "Failed to get key database from context";
    return RpgpError(GFErrorCode::kGENERAL);
  }

  if (sign_keys.isEmpty() || enc_keys.isEmpty())
    return RpgpError(GFErrorCode::kINVALID_ARGUMENT);

  auto recipients = Convert2GpgKeyList(ctx.GetChannel(), enc_keys);

  QList<GFBuffer> key_blocks_utf8 =
      GetPublicKeysByKeyIdsForEncryption(*key_db, recipients);
  if (key_blocks_utf8.empty()) {
    LOG_E() << "No valid recipients found for encryption.";
    data_object->Swap({
        GpgEncryptResult(NoUsableRecipientsResult(recipients)),
        GpgSignResult(GFSignResult{}),
    });
    return RpgpError(GFErrorCode::kNO_PUBLIC_KEY);
  }

  std::vector<Rust::GfrBuffer> recipient_buffers;
  recipient_buffers.reserve(key_blocks_utf8.size());
  for (const auto& ba : key_blocks_utf8) {
    recipient_buffers.push_back(AsRustBuffer(ba));
  }

  auto skey_utf8_list = GetSecretKeysByKeyIdForSigning(*key_db, sign_keys);
  if (skey_utf8_list.empty()) {
    LOG_E() << "No secret key found for any of the signers.";
    data_object->Swap({
        GpgEncryptResult(GFEncryptResult{}),
        GpgSignResult(GFSignResult{}),
    });
    return RpgpError(GFErrorCode::kNO_SECRET_KEY);
  }

  std::vector<Rust::GfrBuffer> c_skeys;

  // Fetch key blocks and safely store memory

  // Extract GfrBuffer structs
  c_skeys.reserve(skey_utf8_list.size());
  for (const auto& i : skey_utf8_list) {
    c_skeys.push_back(AsRustBuffer(i));
  }

  Rust::GfrStatus err;
  QString name;
  RustEncryptAndSignResult encrypt_sign_result;

  bool is_directory = QFileInfo(in_path).isDir();
  if (is_directory) {
    err = Rust::gfr_crypto_encrypt_and_sign_directory(
        ctx.GetChannel(), in_path.toUtf8().constData(),
        out_path.toUtf8().constData(), recipient_buffers.data(),
        recipient_buffers.size(), c_skeys.data(), c_skeys.size(),
        FetchPasswordCallback, ascii, encrypt_sign_result.Out());
  } else {
    err = Rust::gfr_crypto_encrypt_and_sign_file(
        ctx.GetChannel(), in_path.toUtf8().constData(),
        out_path.toUtf8().constData(), recipient_buffers.data(),
        recipient_buffers.size(), c_skeys.data(), c_skeys.size(),
        FetchPasswordCallback, ascii, encrypt_sign_result.Out());
  }

  auto [gf_err, encrypt_result] =
      HandleEncryptResult(err,
                          Rust::GfrEncryptResultC{
                              .data = encrypt_sign_result->data,
                              .data_len = encrypt_sign_result->data_len,
                              .meta = encrypt_sign_result->encrypt_meta,
                          });

  auto [gf_err_2, sign_result] = HandleSignResult(
      err,
      Rust::GfrSignResultC{.data = encrypt_sign_result->data,
                           .data_len = encrypt_sign_result->data_len,
                           .meta = encrypt_sign_result->sign_meta});

  AttributeUnusableKey(err == Rust::GfrStatus::ErrorUnusableKey, encrypt_result,
                       gf_err, gf_err_2);

  // Both halves share one engine status, and the first handler drained the
  // engine's error detail; hand the same reason to the second.
  if (sign_result.error_detail.isEmpty()) {
    sign_result.error_detail = encrypt_result.error_detail;
  }

  data_object->Swap({
      GpgEncryptResult(encrypt_result),
      GpgSignResult(sign_result),
  });

  return !gf_err.Ok() ? gf_err : gf_err_2;
}

auto EncryptSignDirRpgpImpl(OpenPGPContext& ctx,
                            const GpgAbstractKeyPtrList& enc_keys,
                            const GpgAbstractKeyPtrList& sign_keys,
                            const QString& in_path, bool ascii,
                            const QString& out_path, ArchiveFormat format,
                            const GFOperationCallback& cb) -> GFError {
  RunGpgOperaAsync(
      ctx.GetChannel(),
      [ctx_ptr = &ctx, enc_keys, sign_keys, in_path, ascii, out_path,
       format](const DataObjectPtr& data_object) -> GFError {
        return EncryptFolderAs(
            in_path, out_path, format, [&](const QString& path) {
              return EncryptSignFileRpgpImpl(*ctx_ptr, enc_keys, sign_keys,
                                             path, ascii, out_path,
                                             data_object);
            });
      },
      cb, OpSupportTraits<DirEncryptSignOpTag>::kOpName,
      OpSupportTraits<DirEncryptSignOpTag>::Versions());
  return GFError{};  // The actual result will be delivered via callback
}

namespace {
auto DecryptVerifyFileGeneralRpgpImpl(OpenPGPContext& ctx, bool is_archive,
                                      const QString& in_path,
                                      const QString& out_path,
                                      const DataObjectPtr& data_object)
    -> GFError {
  auto key_db = RpgpKeyDatabase(ctx);
  if (!key_db) {
    LOG_E() << "Failed to get key database from context";
    return RpgpError(GFErrorCode::kGENERAL);
  }

  // A folder archive is decrypted as a file first, then unpacked.
  std::optional<StagedFolderArchive> archive;
  if (is_archive) {
    archive.emplace(out_path);
    if (!archive->Ok()) {
      LOG_E() << "cannot stage the decrypted archive beside:" << out_path;
      return RpgpError(GFErrorCode::kIO);
    }
  }

  auto in_file_path_utf8 = in_path.toUtf8();
  auto out_file_path_utf8 = (archive ? archive->Path() : out_path).toUtf8();

  RustDecryptAndVerifyResult decrypt_verify_result;
  const auto err = Rust::gfr_crypto_decrypt_and_verify_file(
      ctx.GetChannel(), in_file_path_utf8.constData(),
      out_file_path_utf8.constData(), false, FetchSecretKeyCallback,
      FetchPasswordCallback, FetchPublicKeyCallback, key_db.data(),
      decrypt_verify_result.Out());

  auto [gf_err, decrypt_result] =
      HandleDecryptResult(*key_db, ReadRecipientSniffWindow(err, in_path), err,
                          Rust::GfrDecryptResultC{
                              .data = decrypt_verify_result->data,
                              .data_len = decrypt_verify_result->data_len,
                              .meta = decrypt_verify_result->decrypt_meta,
                          });

  auto [gf_err_2, verify_result] = HandleVerifyResult(
      err,
      Rust::GfrVerifyResultC{.meta = decrypt_verify_result->verify_meta});

  if (archive && gf_err.Ok()) {
    gf_err = archive->Unpack(in_path, out_path, decrypt_result.error_detail);
  }

  // Both halves share one engine status, and the first handler drained the
  // engine's error detail; hand the same reason to the second.
  if (verify_result.error_detail.isEmpty()) {
    verify_result.error_detail = decrypt_result.error_detail;
  }

  data_object->Swap(
      {GpgDecryptResult(decrypt_result), GpgVerifyResult(verify_result)});

  return !gf_err.Ok() ? gf_err : gf_err_2;
}
}  // namespace

auto DecryptVerifyFileRpgpImpl(OpenPGPContext& ctx, const QString& in_path,
                               const QString& out_path,
                               const DataObjectPtr& data_object) -> GFError {
  return DecryptVerifyFileGeneralRpgpImpl(ctx, false, in_path, out_path,
                                          data_object);
}

auto DecryptVerifyArchiveRpgpImpl(OpenPGPContext& ctx, const QString& in_path,
                                  const QString& out_path,
                                  const GFOperationCallback& cb) -> GFError {
  RunGpgOperaAsync(
      ctx.GetChannel(),
      [ctx_ptr = &ctx, in_path,
       out_path](const DataObjectPtr& data_object) -> GFError {
        return DecryptVerifyFileGeneralRpgpImpl(*ctx_ptr, true, in_path,
                                                out_path, data_object);
      },
      cb, OpSupportTraits<ArchiveDecryptVerifyOpTag>::kOpName,
      OpSupportTraits<ArchiveDecryptVerifyOpTag>::Versions());
  return GFError{};  // The actual result will be delivered via callback
}

auto EncryptSymmetricFileRpgpImpl(OpenPGPContext& ctx_, const QString& in_path,
                                  bool ascii, const QString& out_path,
                                  const GFBuffer& passphrase,
                                  const DataObjectPtr& data_object) -> GFError {
  auto in_file_path_utf8 = in_path.toUtf8();
  auto out_file_path_utf8 = out_path.toUtf8();

  Rust::GfrStatus status;
  RustEncryptResult encrypt_result;

  // The engine asks for the password on this thread, inside the call below.
  std::optional<ScopedSymmetricPassphrase> given;
  if (!passphrase.Empty()) given.emplace(passphrase);

  auto is_directory = QFileInfo(in_path).isDir();
  if (is_directory) {
    // The Rust FFI packs the directory into a tar archive, spooled beside the
    // output, and encrypts that.
    status = Rust::gfr_crypto_encrypt_directory_symmetric(
        ctx_.GetChannel(), in_file_path_utf8.constData(),
        out_file_path_utf8.constData(), ascii, FetchPasswordCallback,
        encrypt_result.Out());
  } else {
    // The paths cross as NUL-terminated UTF-8; the data is never a C string.
    status = Rust::gfr_crypto_encrypt_file_symmetric(
        ctx_.GetChannel(), in_file_path_utf8.constData(),
        out_file_path_utf8.constData(), ascii, FetchPasswordCallback,
        encrypt_result.Out());
  }

  auto [gf_err, result] = HandleEncryptResult(status, *encrypt_result);

  data_object->Swap({GpgEncryptResult(result)});
  return gf_err;
}

auto EncryptSymmetricDirRpgpImpl(OpenPGPContext& ctx, const QString& in_path,
                                 bool ascii, const QString& out_path,
                                 const GFBuffer& passphrase,
                                 ArchiveFormat format,
                                 const GFOperationCallback& cb) -> GFError {
  RunGpgOperaAsync(
      ctx.GetChannel(),
      [ctx_ptr = &ctx, in_path, ascii, out_path, passphrase,
       format](const DataObjectPtr& data_object) -> GFError {
        return EncryptFolderAs(
            in_path, out_path, format, [&](const QString& path) {
              return EncryptSymmetricFileRpgpImpl(
                  *ctx_ptr, path, ascii, out_path, passphrase, data_object);
            });
      },
      cb, OpSupportTraits<DirEncryptSymmetricOpTag>::kOpName,
      OpSupportTraits<DirEncryptSymmetricOpTag>::Versions());

  return GFError{};  // The actual result will be delivered via callback
}

}  // namespace GpgFrontend