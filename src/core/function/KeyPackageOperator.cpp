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

#include "KeyPackageOperator.h"

#include "core/function/AESCryptoHelper.h"
#include "core/function/GlobalSettingStation.h"
#include "core/function/KeyPackageOperator.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/KeyImportExportOperation.h"
#include "core/function/rpgp/KeyStorage.h"
#include "core/model/GpgImportInformation.h"
#include "core/model/GpgKey.h"
#include "core/utils/GpgUtils.h"
#include "core/utils/IOUtils.h"
#include "plat/common/PlatformEnv.h"

#ifdef HAS_RUST_SUPPORT
#include "core/GFCoreRust.h"
#include "core/function/rpgp/RustEngineCallback.h"
#include "core/utils/AsyncUtils.h"
#include "core/utils/RustUtils.h"
#endif

namespace GpgFrontend {

namespace {

/// How every version 3 (and later) package starts; rust/src/keypack MAGIC.
constexpr std::string_view kKeyPackageV3Magic = "GFKPK3\n";

/// Whether the file starts like a version 3 package, whatever follows.
auto StartsLikeV3(const QString& path) -> bool {
  QFile file(path);
  if (!file.open(QIODevice::ReadOnly)) return false;
  const auto head = file.read(static_cast<qint64>(kKeyPackageV3Magic.size()));
  return head == QByteArray::fromRawData(
                     kKeyPackageV3Magic.data(),
                     static_cast<qsizetype>(kKeyPackageV3Magic.size()));
}

#ifdef HAS_RUST_SUPPORT

/// The engine's own reason for the last failure on this thread, if it gave
/// one.
auto RustErrorDetail(const QString& fallback) -> QString {
  char* msg = Rust::gfr_get_last_error_msg();
  if (msg == nullptr) return fallback;
  auto detail = QString::fromUtf8(msg);
  Rust::gfr_crypto_free_string(msg);
  return detail.isEmpty() ? fallback : detail;
}

auto InfoFromHeader(const Rust::GfrKeypackHeaderC& header) -> KeyPackageInfo {
  KeyPackageInfo info;
  info.version = static_cast<int>(header.version);
  switch (header.protection) {
    case Rust::GfrKeypackProtection::Plain:
      info.protection = KeyPackageProtection::kPLAIN;
      break;
    case Rust::GfrKeypackProtection::PublicOnly:
      info.protection = KeyPackageProtection::kPUBLIC_ONLY;
      break;
    case Rust::GfrKeypackProtection::PinFile:
    default:
      info.protection = KeyPackageProtection::kPIN_FILE;
      break;
  }
  info.secrets_unprotected = header.secrets_unprotected;
  info.package_id =
      QByteArray(reinterpret_cast<const char*>(header.package_id),
                 static_cast<qsizetype>(sizeof(header.package_id)))
          .toHex();
  info.generated_at = static_cast<qint64>(header.generated_at);
  info.key_count = static_cast<int>(header.key_count);
  return info;
}

/// Serves the engine's reads of a key package from the host's file: the
/// engine asks for the header, the index and then single key blocks, so the
/// file is never loaded whole.
auto ReadKeyPackage(void* user_data, uint64_t offset, uint8_t* buf,
                    uintptr_t len) -> int64_t {
  auto* file = static_cast<QFile*>(user_data);
  if (!file->seek(static_cast<qint64>(offset))) return -1;
  return file->read(reinterpret_cast<char*>(buf), static_cast<qint64>(len));
}

/// The header of a version 3 package, read from its first bytes only;
/// nullopt when the file is something else. A file that starts like one but
/// whose header cannot be read is a damaged package, not a version 2 one.
auto ReadV3Header(const QString& path) -> std::optional<KeyPackageInfo> {
  QFile file(path);
  if (!file.open(QIODevice::ReadOnly)) return {};
  Rust::GfrKeypackHeaderC header{};
  const auto status =
      Rust::gfr_keypack_read_header(ReadKeyPackage, &file, &header);
  RustErrorDetail({});
  if (status == Rust::GfrStatus::ErrorUnsupportedFeature) {
    KeyPackageInfo info;
    info.version = 3;
    info.too_new = true;
    return info;
  }
  if (status != Rust::GfrStatus::Success) {
    if (!StartsLikeV3(path)) return {};
    KeyPackageInfo info;
    info.version = 3;
    info.damaged = true;
    return info;
  }
  return InfoFromHeader(header);
}

/// Open a version 3 package. Exactly one of (pin, key_file) and secret is
/// given, or none for a package of public keys only. The engine reads the
/// header and index, then one key at a time.
auto OpenV3(const QString& path, const GFBuffer& pin, const GFBuffer& key_file,
            const GFBuffer& secret) -> std::tuple<QString, GFBuffer> {
  QFile file(path);
  if (!file.open(QIODevice::ReadOnly)) {
    return {QString{kKeyPackageReadError}, {}};
  }

  Rust::GfrKeypackHeaderC header{};
  Rust::GfrKeypack* pack = nullptr;
  const auto status = Rust::gfr_keypack_open(
      ReadKeyPackage, &file, AsRustBuffer(pin), AsRustBuffer(key_file),
      AsRustBuffer(secret), &header, &pack);
  // Closed before the file it reads from.
  const auto close = qScopeGuard([&pack]() { Rust::gfr_keypack_close(pack); });
  if (status != Rust::GfrStatus::Success) {
    // The stage, never the engine's sentence: the import wizards match the
    // stage to say it in their words, and an engine sentence matched none.
    LOG_W() << "cannot open the key package:"
            << RustErrorDetail(u"no detail"_s);
    // A wrong PIN or key reads the same as with version 2, so the import
    // wizard asks for it again where it was typed.
    if (status == Rust::GfrStatus::ErrorWrongPassword) {
      return {QString{kKeyPackageKeyFileDecryptError}, {}};
    }
    if (status == Rust::GfrStatus::ErrorDataCorrupted) {
      return {QString{kKeyPackageContentDamagedError}, {}};
    }
    return {QString{kKeyPackageDecryptError}, {}};
  }

  // Every key, binary and back to back, as one keyring: listing and
  // importing read it as they read a version 2 package's content.
  GFBuffer key_data;
  for (uint32_t i = 0; i < header.key_count; ++i) {
    Rust::GfrKeypackKeyC key{};
    const auto read = Rust::gfr_keypack_read_key(pack, i, &key);
    if (read == Rust::GfrStatus::Success) {
      key_data.Append(reinterpret_cast<const char*>(key.key_data),
                      static_cast<ssize_t>(key.key_data_len));
    }
    Rust::gfr_keypack_free_key(&key);
    if (read != Rust::GfrStatus::Success) {
      // The package opened, so what does not read is its content.
      LOG_W() << "cannot read key" << i
              << "of the key package:" << RustErrorDetail(u"no detail"_s);
      return {QString{kKeyPackageContentDamagedError}, {}};
    }
  }
  return {QString{}, key_data};
}

/// Copy gfpipe beside a written package, ready to run. An error message, or
/// empty.
auto SetUpGfPipe(const KeyPackageV3Request& request, KeyPackageV3Written& out)
    -> QString {
  const QDir folder = QFileInfo(request.package_path).absoluteDir();
  const QFileInfo program(request.gfpipe_program);
  out.gfpipe_path = folder.filePath(program.fileName());
  if (QFileInfo(out.gfpipe_path).canonicalFilePath() !=
      program.canonicalFilePath()) {
    // QFile::copy() does not replace.
    QFile::remove(out.gfpipe_path);
    if (!QFile::copy(program.absoluteFilePath(), out.gfpipe_path)) {
      return u"Copy gfpipe Failed"_s;
    }
  }
  QFile::setPermissions(out.gfpipe_path,
                        QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner |
                            QFile::ReadGroup | QFile::ExeGroup |
                            QFile::ReadOther | QFile::ExeOther);
  return {};
}

/// A key a plain package cannot carry: gfpipe, which reads plain packages,
/// cannot use version 5 keys. Its ID, or empty when there is none.
auto KeyGfPipeCannotRead(int channel, const KeyPackageV3Request& request)
    -> QString {
  auto& repository = GpgKeyRepository::GetInstance(channel);
  for (const auto& key : request.keys) {
    if (key == nullptr) continue;
    if (repository.GetKeyVersion(key->Fingerprint()) ==
        kKeyPackageGfPipeUnreadableKeyVersion) {
      return key->ID();
    }
  }
  return {};
}

/// One binary key each: the secret key where it goes into the package,
/// without its passphrase when asked, the public certificate otherwise.
auto ExportBlocksForPackage(int channel, const KeyPackageV3Request& request)
    -> std::tuple<QString, QList<GFBuffer>> {
  auto& exporter = KeyImportExportOperation::GetInstance(channel);

  QList<GFBuffer> blocks;
  for (const auto& key : request.keys) {
    if (key == nullptr) continue;
    const bool with_secret = request.secret && key->IsPrivateKey();

    // Binary: the package keeps keys as binary OpenPGP.
    auto [err, block] = exporter.ExportKey(key, with_secret, false, false);
    if (!err.Ok() || block.Empty()) {
      return {u"Export Key Data Failed: "_s + key->ID(), {}};
    }

    if (with_secret && request.remove_passphrase) {
      uint8_t* open = nullptr;
      uintptr_t open_len = 0;
      const auto status = Rust::gfr_keypack_remove_key_password(
          channel, AsRustBuffer(block), FetchPasswordCallback, &open,
          &open_len);
      if (status != Rust::GfrStatus::Success || open == nullptr) {
        Rust::gfr_crypto_free_buffer(open, open_len);
        return {
            RustErrorDetail(u"Remove the Passphrase Failed: "_s + key->ID()),
            {}};
      }
      block = GFBuffer(reinterpret_cast<const char*>(open),
                       static_cast<size_t>(open_len));
      Rust::gfr_crypto_free_buffer(open, open_len);
    }
    blocks.append(block);
  }
  return {QString{}, blocks};
}

#endif

}  // namespace

KeyPackageOperator::KeyPackageOperator(int channel)
    : GpgFrontend::SingletonFunctionObject<KeyPackageOperator>(channel) {}

void KeyPackageOperator::GenerateKeyPackage(const QString& key_package_path,
                                            const QString& key_path,
                                            const GpgAbstractKeyPtrList& keys,
                                            const GFBuffer& pin, bool secret,
                                            const OperationCallback& cb) {
  KeyImportExportOperation::GetInstance(GetChannel())
      .ExportAllKeys(
          keys, secret, true, [=](GFError err, const DataObjectPtr& data_obj) {
            LOG_D() << "ExportAllKeys callback called, err: "
                    << DescribeGFError(err).second;
            if (!err.Ok()) {
              cb(-1, TransferParams(QString{"Export Key Data Failed: "} +
                                    DescribeGFError(err).second));
              return;
            }

            if (data_obj == nullptr || !data_obj->Check<GFBuffer>()) {
              cb(-1, TransferParams(QString{"Fetch Key Data Failed"}));
              return;
            }

            auto gf_buffer = ExtractParams<GFBuffer>(data_obj, 0);

            auto p = gb_fac_.RandomGpgPassphase(256);
            if (!p) {
              cb(-1, TransferParams(QString{"Generate Passphase Failed"}));
              return;
            }

            // XChaCha20-Poly1305 under an Argon2id key (GFSEC2).
            auto encrypted = GFBufferFactory::Encrypt(*p, gf_buffer);
            if (!encrypted) {
              cb(-1, TransferParams(QString{"Encrypt Key Data Failed"}));
              return;
            }

            auto encrypted_phrase = GFBufferFactory::Encrypt(pin, *p);
            if (!encrypted_phrase) {
              cb(-1, TransferParams(QString{"Encrypt Passphase Failed"}));
              return;
            }

            // Both are sealed: on a file system without permissions (FAT on
            // a USB stick) they are written all the same, and the dialog
            // tells the user the folder is readable by others.
            bool owner_only = false;
            auto succ = WriteFileGFBufferOwnerOnlyIfPossible(
                key_package_path, *encrypted, owner_only);
            if (!succ) {
              cb(-1, TransferParams(QString{"Write Key Package Failed"}));
              return;
            }

            succ = WriteFileGFBufferOwnerOnlyIfPossible(
                key_path, *encrypted_phrase, owner_only);
            if (!succ) {
              // A package without its key cannot be opened by anyone.
              QFile::remove(key_package_path);
              cb(-1, TransferParams(
                         QString{"Write the Key of Key Package Failed"}));
              return;
            }

            cb(0, TransferParams(QString{}));
            return;
          });
}

auto KeyPackageOperator::ImportKeyPackage(const QString& key_package_path,
                                          const QString& key_path,
                                          const GFBuffer& pin)
    -> std::tuple<QString, QSharedPointer<GpgImportInformation>> {
  auto [err, key_data] = OpenKeyPackage(key_package_path, key_path, pin);
  if (!err.isEmpty()) return {err, {}};

  auto p_info =
      KeyImportExportOperation::GetInstance(GetChannel()).ImportKey(key_data);
  if (!p_info) return {QString{kKeyPackageImportKeysError}, {}};

  return {QString{}, p_info};
}

auto KeyPackageOperator::OpenKeyPackage(const QString& key_package_path,
                                        const QString& key_path,
                                        const GFBuffer& pin)
    -> std::tuple<QString, GFBuffer> {
#ifdef HAS_RUST_SUPPORT
  if (const auto info = ReadV3Header(key_package_path);
      info && !info->NeedsKey()) {
    return OpenV3(key_package_path, {}, {}, {});
  }
#endif

  auto [succ_p, encrypted_passphrase] = ReadFileGFBuffer(key_path);
  if (!succ_p || encrypted_passphrase.Empty()) {
    return {QString{kKeyPackageKeyFileReadError}, {}};
  }

#ifdef HAS_RUST_SUPPORT
  if (const auto info = ReadV3Header(key_package_path)) {
    // Not handed to the version 2 reader, which would only say the PIN is
    // wrong however often it is typed.
    if (info->damaged) return {QString{kKeyPackageDamagedError}, {}};
    return OpenV3(key_package_path, pin, encrypted_passphrase, {});
  }
#else
  if (StartsLikeV3(key_package_path)) {
    return {u"Key package version 3 needs the rPGP engine"_s, {}};
  }
#endif

  auto [succ_e, encrypted] = ReadFileGFBuffer(key_package_path);
  if (!succ_e || encrypted.Empty()) return {QString{kKeyPackageReadError}, {}};

  auto passphrase = GFBufferFactory::Decrypt(pin, encrypted_passphrase);
  if (!passphrase) return {QString{kKeyPackageKeyFileDecryptError}, {}};

  auto key_data = GFBufferFactory::Decrypt(*passphrase, encrypted);
  if (!key_data) return {QString{kKeyPackageDecryptError}, {}};

  return {QString{}, *key_data};
}

auto KeyPackageOperator::ListKeyPackageKeys(const GFBuffer& key_data)
    -> QList<KeyPackageKey> {
  QList<KeyPackageKey> keys;

  for (const auto& gf_key : GetGFKeysFromKeyBlock(key_data)) {
    const auto& meta = gf_key.metadata;
    if (meta.fpr.isEmpty()) continue;

    auto it = std::find_if(keys.begin(), keys.end(), [&](const auto& key) {
      return key.fpr.compare(meta.fpr, Qt::CaseInsensitive) == 0;
    });
    // A secret block of stubs only (a card key, `sec#` with no secret
    // subkey) carries no secret that signs or decrypts.
    const bool has_secret =
        meta.has_secret &&
        (meta.primary_has_secret ||
         std::any_of(meta.subkeys.begin(), meta.subkeys.end(),
                     [](const auto& sub) {
                       return sub.has_secret && !sub.is_card_key;
                     }));
    if (it != keys.end()) {
      it->has_secret = it->has_secret || has_secret;
      continue;
    }

    KeyPackageKey key;
    key.fpr = meta.fpr.toUpper();
    key.key_id = meta.key_id.toUpper();
    key.has_secret = has_secret;

    // The primary user ID names the key; the first stands in without one.
    const auto primary =
        std::find_if(meta.user_ids.begin(), meta.user_ids.end(),
                     [](const auto& uid) { return uid.is_primary; });
    const auto* uid = primary != meta.user_ids.end() ? &*primary
                      : meta.user_ids.isEmpty()      ? nullptr
                                                     : &meta.user_ids.front();
    if (uid != nullptr) {
      key.name = uid->name;
      key.email = uid->email;
    }

    keys.append(key);
  }

  return keys;
}

auto KeyPackageOperator::ImportKeyPackageKeys(const GFBuffer& key_data,
                                              const QStringList& fprs)
    -> std::tuple<QString, QSharedPointer<GpgImportInformation>> {
  // Every block of every chosen key, public and secret, joined into one
  // armored key block that either engine imports as usual. Blocks of keys
  // left out never reach the engine.
  GFBuffer selected;
  for (const auto& gf_key : GetGFKeysFromKeyBlock(key_data)) {
    if (!fprs.contains(gf_key.metadata.fpr, Qt::CaseInsensitive)) continue;

    for (const auto* block :
         {&gf_key.blocks.public_key, &gf_key.blocks.secret_key}) {
      if (block->Empty()) continue;
      selected.Append(*block);
      selected.Append("\n", 1);
    }
  }
  if (selected.Empty()) return {QString{kKeyPackageNoSelectedKeyError}, {}};

  auto p_info =
      KeyImportExportOperation::GetInstance(GetChannel()).ImportKey(selected);
  if (!p_info) return {QString{kKeyPackageImportKeysError}, {}};

  return {QString{}, p_info};
}

auto KeyPackageOperator::GenerateKeyPackageV3Sync(
    const KeyPackageV3Request& request) -> KeyPackageV3Written {
#ifndef HAS_RUST_SUPPORT
  (void)request;
  return {u"Key package version 3 needs the rPGP engine"_s, {}, {}};
#else
  KeyPackageV3Written out;
  if (request.keys.empty()) {
    out.error = u"No Key to Export"_s;
    return out;
  }
  if (request.protection == KeyPackageProtection::kPUBLIC_ONLY &&
      request.secret &&
      std::any_of(request.keys.begin(), request.keys.end(),
                  [](const auto& key) {
                    return key != nullptr && key->IsPrivateKey();
                  })) {
    out.error = u"A Key Package Without a Key Holds Only Public Keys"_s;
    return out;
  }
  if (request.protection == KeyPackageProtection::kPLAIN ||
      !request.gfpipe_program.isEmpty()) {
    if (const auto id = KeyGfPipeCannotRead(GetChannel(), request);
        !id.isEmpty()) {
      out.error = u"gfpipe Cannot Use Version 5 Keys: "_s + id;
      return out;
    }
  }

  auto [export_error, blocks] = ExportBlocksForPackage(GetChannel(), request);
  if (!export_error.isEmpty()) {
    out.error = export_error;
    return out;
  }

  std::vector<Rust::GfrBuffer> rust_blocks;
  rust_blocks.reserve(blocks.size());
  for (const auto& block : blocks) rust_blocks.push_back(AsRustBuffer(block));

  const auto protection = [&]() {
    switch (request.protection) {
      case KeyPackageProtection::kPLAIN:
        return Rust::GfrKeypackProtection::Plain;
      case KeyPackageProtection::kPUBLIC_ONLY:
        return Rust::GfrKeypackProtection::PublicOnly;
      case KeyPackageProtection::kPIN_FILE:
      default:
        return Rust::GfrKeypackProtection::PinFile;
    }
  }();

  Rust::GfrKeypackWriteResultC written{};
  const auto status = Rust::gfr_keypack_write(
      rust_blocks.data(), rust_blocks.size(), protection,
      AsRustBuffer(request.pin),
      static_cast<uint64_t>(QDateTime::currentSecsSinceEpoch()), &written);
  const auto release = qScopeGuard(
      [&written]() { Rust::gfr_keypack_free_write_result(&written); });
  if (status != Rust::GfrStatus::Success) {
    out.error = RustErrorDetail(u"Write the Key Package Failed"_s);
    return out;
  }

  const auto info = InfoFromHeader(written.header);
  out.package_id = info.package_id;
  // The writer leaves out a key it cannot read rather than refuse them all;
  // the header counts the ones it kept.
  out.left_out = std::max(0, static_cast<int>(blocks.size()) - info.key_count);

  // Every file is meant for its owner only. A file system without
  // permissions (FAT on a USB stick) cannot do that; the files are written
  // all the same, and the caller tells the user when it was a key. On Windows
  // the bits do not restrict reading at all
  // (Platform::OwnerOnlyPermissionsAreEnforced()): the ACL of the folder the
  // user picked decides, as it does for every file there.
  bool owner_only = false;
  if (!WriteFileGFBufferOwnerOnlyIfPossible(
          request.package_path,
          GFBuffer(reinterpret_cast<const char*>(written.package),
                   written.package_len),
          owner_only)) {
    out.error = u"Write Key Package Failed"_s;
    return out;
  }
  if (written.key_file != nullptr) {
    if (!WriteFileGFBufferOwnerOnlyIfPossible(
            request.key_path,
            GFBuffer(reinterpret_cast<const char*>(written.key_file),
                     written.key_file_len),
            owner_only)) {
      out.error = u"Write the Key of Key Package Failed"_s;
      return out;
    }
    if (!owner_only) out.key_not_owner_only = true;
  }

  if (written.plain_key != nullptr) {
    out.plain_key = GFBuffer(written.plain_key, std::strlen(written.plain_key));
    if (!request.key_path.isEmpty()) {
      if (!WriteFileGFBufferOwnerOnlyIfPossible(request.key_path, out.plain_key,
                                                owner_only)) {
        out.error = u"Write the Key of Key Package Failed"_s;
        return out;
      }
      if (!owner_only) {
        LOG_W() << "cannot make the key package's key owner-only:"
                << request.key_path;
        out.key_not_owner_only = true;
      }
    }
  }

  if (!request.gfpipe_program.isEmpty()) {
    out.error = SetUpGfPipe(request, out);
  }
  return out;
#endif
}

void KeyPackageOperator::GenerateKeyPackageV3(
    const KeyPackageV3Request& request,
    const std::function<void(KeyPackageV3Written)>& cb) {
  auto result = QSharedPointer<KeyPackageV3Written>::create();
  RunOperaAsync(
      [this, request, result](const DataObjectPtr&) -> GFOperaStatus {
        *result = GenerateKeyPackageV3Sync(request);
        return 0;
      },
      [cb, result](GFOperaStatus, const DataObjectPtr&) { cb(*result); },
      u"generate_key_package_v3"_s);
}

auto KeyPackageOperator::InspectKeyPackage(const QString& key_package_path)
    -> KeyPackageInfo {
#ifdef HAS_RUST_SUPPORT
  if (auto info = ReadV3Header(key_package_path)) return *info;
#endif

#ifndef HAS_RUST_SUPPORT
  if (StartsLikeV3(key_package_path)) {
    // Not readable here, which is what "too new" tells the user.
    KeyPackageInfo info;
    info.version = 3;
    info.too_new = true;
    return info;
  }
#endif

  QFile file(key_package_path);
  if (!file.open(QIODevice::ReadOnly)) return {};
  // Version 2 is one GFSEC2 container; its header is well under 1 KiB.
  if (AESCryptoHelper::IsEncryptedBuffer(GFBuffer(file.read(1024)))) {
    KeyPackageInfo info;
    info.version = 2;
    return info;
  }
  return {};
}

auto KeyPackageOperator::BundledGfPipe() -> QString {
  const auto path =
      Platform::BundledHelperPath(GetGSS().GetAppDir(), u"gfpipe"_s);
  const QFileInfo info(path);
  return info.isFile() && info.isExecutable() ? info.canonicalFilePath()
                                              : QString{};
}

auto KeyPackageOperator::OpenKeyPackageWithSecret(
    const QString& key_package_path, const GFBuffer& secret)
    -> std::tuple<QString, GFBuffer> {
#ifndef HAS_RUST_SUPPORT
  (void)key_package_path;
  (void)secret;
  return {u"Key package version 3 needs the rPGP engine"_s, {}};
#else
  if (secret.Empty()) return OpenPublicKeyPackage(key_package_path);
  return OpenV3(key_package_path, {}, {}, secret);
#endif
}

auto KeyPackageOperator::OpenPublicKeyPackage(const QString& key_package_path)
    -> std::tuple<QString, GFBuffer> {
#ifndef HAS_RUST_SUPPORT
  (void)key_package_path;
  return {u"Key package version 3 needs the rPGP engine"_s, {}};
#else
  const auto info = ReadV3Header(key_package_path);
  if (!info) return {QString{kKeyPackageReadError}, {}};
  if (info->damaged) return {QString{kKeyPackageDamagedError}, {}};
  if (info->NeedsKey()) return {u"The Key Package Needs Its Key"_s, {}};
  return OpenV3(key_package_path, {}, {}, {});
#endif
}

auto KeyPackageOperator::HasExportableSecret(const GpgAbstractKey& key)
    -> bool {
  const auto* gpg_key = dynamic_cast<const GpgKey*>(&key);
  if (gpg_key == nullptr || !gpg_key->IsPrivateKey()) return false;
  const auto subkeys = gpg_key->SubKeys();
  return std::any_of(subkeys.begin(), subkeys.end(), [](const GpgSubKey& sub) {
    return sub.IsPrivateKey() && !sub.IsCardKey();
  });
}

auto KeyPackageOperator::GenerateKeyPackageName() -> QString {
  return generate_key_package_name();
}

/**
 * @brief generate key package name
 *
 * @return QString key package name
 */
auto KeyPackageOperator::generate_key_package_name() -> QString {
  auto random = gb_fac_.RandomGpgZBasePassphase();
  if (!random) {
    LOG_E()
        << "generate random passphrase failed when generating key package name";
    return QString{"KeyPackage"};
  }

  return QString("KeyPackage_%1").arg(random->Left(8).ConvertToQString());
}

}  // namespace GpgFrontend
