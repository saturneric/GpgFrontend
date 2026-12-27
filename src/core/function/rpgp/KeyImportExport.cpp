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

#include "KeyImportExport.h"

#include <optional>

#include "core/GFCoreRust.h"
#include "core/function/rpgp/KeyStorage.h"
#include "core/function/rpgp/ResultHandler.h"
#include "core/function/rpgp/RpgpContext.h"
#include "core/utils/RustUtils.h"

namespace GpgFrontend {

namespace {
/// Whether @p buffer holds a revocation certificate the engine can read.
auto IsRevocationCertificate(const GFBuffer& buffer) -> bool {
  char* out_fpr = nullptr;
  const auto status = Rust::gfr_crypto_extract_rev_cert_target_fpr(
      AsRustBuffer(buffer), &out_fpr);
  if (out_fpr != nullptr) Rust::gfr_crypto_free_string(out_fpr);
  return status == Rust::GfrStatus::Success;
}

auto MergeGFKeyRpgpImpl(const QList<GFKey>& gf_keys, bool secret,
                        bool& check_limit_reached) -> std::optional<GFKey> {
  check_limit_reached = false;
  if (gf_keys.empty()) {
    LOG_E() << "no gf key provided for merging";
    return std::nullopt;
  }

  QList<GFBuffer> blocks_to_merge;
  bool has_any_secret = false;

  for (const auto& gf_key : gf_keys) {
    if (gf_key.metadata.fpr.isEmpty()) continue;

    GFBuffer block;
    if (!gf_key.blocks.secret_key.Empty()) {
      block = gf_key.blocks.secret_key;
      has_any_secret = true;
    } else if (!gf_key.blocks.public_key.Empty()) {
      block = gf_key.blocks.public_key;
    }

    if (!block.Empty()) {
      blocks_to_merge.push_back(block);
    }
  }

  if (secret && !has_any_secret) {
    LOG_E() << "secret merge requested but no secret blocks provided";
    return std::nullopt;
  }

  if (blocks_to_merge.empty()) {
    return std::nullopt;
  }

  GFBuffer current_merged_block = blocks_to_merge.front();

  for (size_t i = 1; i < static_cast<size_t>(blocks_to_merge.size()); ++i) {
    char* out_sec = nullptr;
    char* out_pub = nullptr;

    const auto base_buffer = AsRustBuffer(current_merged_block);
    const auto incoming_buffer = AsRustBuffer(blocks_to_merge[i]);

    bool reached = false;
    auto err = Rust::gfr_crypto_merge_key_blocks(base_buffer,      // base
                                                 incoming_buffer,  // incoming
                                                 &out_sec, &out_pub, &reached);
    check_limit_reached = check_limit_reached || reached;

    if (err != Rust::GfrStatus::Success) {
      LOG_E() << "Merge failed at index " << i
              << " code: " << static_cast<int>(err);
      if (out_sec != nullptr) Rust::gfr_crypto_free_string(out_sec);
      if (out_pub != nullptr) Rust::gfr_crypto_free_string(out_pub);
      return std::nullopt;
    }

    GFBuffer res_armored;
    if (secret && (out_sec != nullptr) && strlen(out_sec) > 0) {
      res_armored = GFBuffer(out_sec);
    } else if ((out_pub != nullptr) && strlen(out_pub) > 0) {
      res_armored = GFBuffer(out_pub);
    }

    if (out_sec != nullptr) Rust::gfr_crypto_free_string(out_sec);
    if (out_pub != nullptr) Rust::gfr_crypto_free_string(out_pub);

    if (res_armored.Empty()) {
      LOG_E() << "Merge resulted in empty string at index " << i;
      return std::nullopt;
    }

    current_merged_block = res_armored;
  }

  auto final_gf_keys = GetGFKeysFromKeyBlock(GFBuffer(current_merged_block));
  if (final_gf_keys.empty()) {
    LOG_E() << "failed to parse final merged key block";
    return std::nullopt;
  }

  return final_gf_keys.front();
}
/**
 * @brief @p gf_key as it may be stored for the first time: canonicalized as
 * sq does on import, without the signatures, User IDs and subkeys its holder
 * never made. @p check_limit_reached says whether it carried more
 * self-claimed signatures than are checked.
 */
auto CanonicalizeGFKeyRpgpImpl(const GFKey& gf_key, bool& check_limit_reached)
    -> std::optional<GFKey> {
  check_limit_reached = false;
  const auto& block = gf_key.blocks.secret_key.Empty()
                          ? gf_key.blocks.public_key
                          : gf_key.blocks.secret_key;
  if (block.Empty()) return std::nullopt;

  char* out_sec = nullptr;
  char* out_pub = nullptr;
  auto err = Rust::gfr_crypto_canonicalize_key_block(
      AsRustBuffer(block), &out_sec, &out_pub, &check_limit_reached);
  if (err != Rust::GfrStatus::Success) {
    LOG_E() << "canonicalizing a key failed, code: " << static_cast<int>(err);
    if (out_sec != nullptr) Rust::gfr_crypto_free_string(out_sec);
    if (out_pub != nullptr) Rust::gfr_crypto_free_string(out_pub);
    return std::nullopt;
  }

  GFBuffer canonical;
  if (out_sec != nullptr) {
    canonical = GFBuffer(out_sec);
  } else if (out_pub != nullptr) {
    canonical = GFBuffer(out_pub);
  }
  if (out_sec != nullptr) Rust::gfr_crypto_free_string(out_sec);
  if (out_pub != nullptr) Rust::gfr_crypto_free_string(out_pub);

  auto gf_keys = GetGFKeysFromKeyBlock(canonical);
  if (gf_keys.empty()) {
    LOG_E() << "failed to parse a canonicalized key block";
    return std::nullopt;
  }
  return gf_keys.front();
}

// gpgme's import status bits, which the import report reads whichever engine
// imported (GPGME_IMPORT_NEW, _UID, _SIG, _SUBKEY, _SECRET).
constexpr int kImportNew = 1;
constexpr int kImportNewUid = 2;
constexpr int kImportNewSig = 4;
constexpr int kImportNewSubkey = 8;
constexpr int kImportSecret = 16;

/// The text of @p uid as the key spells it.
auto UserIdText(const GFUserId& uid) -> QString {
  return uid.raw.isEmpty() ? uid.ToString() : uid.raw;
}

/// The secret parts @p meta holds: "" for the primary key's own, then the
/// fingerprint of every subkey whose secret is held (a GnuPG stub is none,
/// nor is one that names a smart card).
auto HeldSecrets(const GFKeyMetadata& meta) -> QSet<QString> {
  QSet<QString> held;
  if (!meta.has_secret) return held;
  if (meta.primary_has_secret) held.insert(QString());
  for (const auto& sub : meta.subkeys) {
    if (sub.has_secret && !sub.is_card_key &&
        sub.fpr.compare(meta.fpr, Qt::CaseInsensitive) != 0) {
      held.insert(sub.fpr.toUpper());
    }
  }
  return held;
}

/**
 * @brief Count what saving @p saved over @p stored brought in, as GnuPG
 * counts an import, and return the key's status bits. @p incoming is the
 * key as it was read.
 *
 * Every saved key used to count as newly imported, a key already present
 * included, and a failed one was not counted at all. What the merge added is
 * read from the two keys: User IDs and subkeys by identity, a revocation by
 * its flag, and secret parts one by one, so a full secret key imported over
 * one with only stubs counts as imported. The secret counters, as GnuPG's,
 * count secret keys read: a public copy of a key whose secret is held
 * leaves them alone. Any other change to the public key is new signatures;
 * how many is not known here, so it counts as one.
 */
auto CountImport(const std::optional<GFKey>& stored, const GFKey& incoming,
                 const GFKey& saved, GpgImportInformation& info) -> int {
  const bool secret_read = incoming.metadata.has_secret;
  if (secret_read) info.secret_read += 1;

  if (!stored) {
    const bool secret = saved.metadata.has_secret;
    info.imported += 1;
    if (secret) info.secret_imported += 1;
    return kImportNew | (secret ? kImportSecret : 0);
  }

  int status = 0;
  QSet<QString> stored_uids;
  for (const auto& uid : stored->metadata.user_ids) {
    stored_uids.insert(UserIdText(uid));
  }
  for (const auto& uid : saved.metadata.user_ids) {
    if (stored_uids.contains(UserIdText(uid))) continue;
    info.new_user_ids += 1;
    status |= kImportNewUid;
  }

  QSet<QString> stored_subkeys;
  for (const auto& sub : stored->metadata.subkeys) {
    stored_subkeys.insert(sub.fpr.toUpper());
  }
  for (const auto& sub : saved.metadata.subkeys) {
    if (stored_subkeys.contains(sub.fpr.toUpper())) continue;
    info.new_sub_keys += 1;
    status |= kImportNewSubkey;
  }

  const bool newly_revoked =
      saved.metadata.is_revoked && !stored->metadata.is_revoked;
  // A revocation is a signature, and GnuPG's status says so: without the
  // bit a key that was only revoked read as unchanged.
  if (newly_revoked) {
    info.new_revocations += 1;
    status |= kImportNewSig;
  }

  const auto stored_secrets = HeldSecrets(stored->metadata);
  const auto saved_secrets = HeldSecrets(saved.metadata);
  const bool secret_gained =
      !saved_secrets.isEmpty() && !stored_secrets.contains(saved_secrets);
  if (secret_gained) {
    info.secret_imported += 1;
    status |= kImportSecret;
  } else if (secret_read) {
    info.secret_unchanged += 1;
  }

  const bool public_changed = saved.blocks.public_key.ConvertToQByteArray() !=
                              stored->blocks.public_key.ConvertToQByteArray();
  if (public_changed && (status & (kImportNewUid | kImportNewSubkey)) == 0 &&
      !newly_revoked) {
    info.new_signatures += 1;
    status |= kImportNewSig;
  }

  if (status == 0 && !newly_revoked && !public_changed) info.unchanged += 1;
  return status;
}
}  // namespace

auto ImportKeyRpgpImpl(OpenPGPContext& ctx, const GFBuffer& in_buffer)
    -> QSharedPointer<GpgImportInformation> {
  if (in_buffer.Empty()) return {};

  auto key_db = RpgpKeyDatabase(ctx);

  if (key_db == nullptr) {
    LOG_E() << "key database is not initialized";
    return {};
  }

  auto info = QSharedPointer<GpgImportInformation>::create();
  size_t unreadable = 0;
  auto pd_gf_keys = GetGFKeysFromKeyBlock(in_buffer, &unreadable);
  if (pd_gf_keys.empty()) {
    // No key, but perhaps a revocation certificate, which GnuPG imports the
    // same way: a pasted or dropped one read as "No keys found".
    if (IsRevocationCertificate(in_buffer)) {
      return ImportRevCertRpgpImpl(ctx, in_buffer);
    }
    LOG_E() << "failed to extract any keys from the provided key block";
    if (unreadable == 0) return {};
  }
  // Keys the engine cannot read (a v5 key, a damaged packet) are reported as
  // GnuPG reports a key it skips: considered, and not imported.
  if (unreadable != 0) {
    LOG_W() << "left out" << unreadable
            << "key(s) of the block that the engine cannot read";
    info->considered += static_cast<int>(unreadable);
    info->not_imported += static_cast<int>(unreadable);
  }

  for (const auto& pd_gf_key : pd_gf_keys) {
    std::optional<GFKey> final_gf_key;
    std::optional<GFKey> stored_gf_key;
    bool check_limit_reached = false;
    // Read, merge and save as one unit: a concurrent import or edit of the
    // same key between the read and the save would otherwise be lost.
    const bool saved = key_db->RunExclusive([&]() -> bool {
      // By the primary fingerprint alone: a lookup that also matched
      // subkeys found a certificate that had bound this key as its subkey,
      // the merge with it failed, and the real key could never be imported.
      auto db_gf_key = key_db->GetKeyByPrimaryFpr(pd_gf_key.metadata.fpr);
      if (db_gf_key) stored_gf_key = *db_gf_key;
      // should do merge if the key already exists
      if (db_gf_key) {
        LOG_I() << "key with fpr: " << pd_gf_key.metadata.fpr
                << " already exists in database, merging with the imported "
                   "key";
        // The stored key is the base. The first block's secret packets win,
        // so with the imported copy first, re-importing an old backup or an
        // unprotected export replaced the stored secret key and its
        // passphrase protection. Only signatures, user IDs and subkeys the
        // stored key lacks come from the import.
        final_gf_key = MergeGFKeyRpgpImpl(
            {*db_gf_key, pd_gf_key},
            pd_gf_key.metadata.has_secret || db_gf_key->metadata.has_secret,
            check_limit_reached);
      } else {
        // As sq does, a new key is canonicalized before it is stored: what
        // its holder never signed is not kept, listed or exported.
        final_gf_key =
            CanonicalizeGFKeyRpgpImpl(pd_gf_key, check_limit_reached);
      }

      if (!final_gf_key) {
        LOG_E() << "failed to merge key with fpr: " << pd_gf_key.metadata.fpr;
        return false;
      }
      return SaveGFKeyToDatabase(*key_db, *final_gf_key);
    });

    info->considered += 1;
    if (check_limit_reached) {
      // Reported even if the key was not saved: what was refused was refused.
      info->check_limit_reached += 1;
      LOG_W() << "key with fpr: " << pd_gf_key.metadata.fpr
              << " carried more signatures than are checked; those past the "
                 "limit were not stored";
    }
    if (saved) {
      const auto status =
          CountImport(stored_gf_key, pd_gf_key, *final_gf_key, *info);
      info->imported_keys.push_back(
          {final_gf_key->metadata.fpr.toUpper(), status});
    } else {
      // Counted and listed, so the report says which key was left out.
      info->not_imported += 1;
      info->imported_keys.push_back({pd_gf_key.metadata.fpr.toUpper(), 0,
                                     RpgpError(GFErrorCode::kGENERAL)});
      LOG_E() << "failed to import key with fpr: " << pd_gf_key.metadata.fpr;
    }
  }

  // The cache is refreshed by KeyImportExportOperation, for every engine.
  return info;
}

auto ExportKeysRpgpImpl(OpenPGPContext& ctx, const GpgAbstractKeyPtrList& keys,
                        bool secret, bool ascii, bool shortest)
    -> std::tuple<GFError, GFBuffer> {
  auto key_db = RpgpKeyDatabase(ctx);

  if (key_db == nullptr) {
    LOG_E() << "key database is not initialized";
    return {RpgpError(GFErrorCode::kGENERAL), {}};
  }

  QStringList key_ids;
  for (const auto& key : keys) {
    if (!key) continue;
    // A key whose secrets are all on a smart card has none to give out. What
    // is stored of them would pass for a backup.
    if (secret) {
      const auto meta = key_db->GetKeyMetadata(key->Fingerprint());
      if (meta && meta->has_secret && HeldSecrets(*meta).isEmpty()) continue;
    }
    key_ids.push_back(key->Fingerprint());
  }

  auto key_blocks = GetArmoredKeyBlocksForKeys(*key_db, key_ids, secret);
  if (key_blocks.empty()) {
    LOG_E() << "no valid key blocks found for export";
    // As GnuPG says it: none of the keys has a secret part here.
    return {
        RpgpError(secret ? GFErrorCode::kNO_SECRET_KEY : GFErrorCode::kNO_DATA),
        {}};
  }

  // NUL-terminated copies in secure memory: a secret block copied into a
  // QByteArray was freed without being wiped.
  std::vector<GFBuffer> null_terminated_blocks;
  std::vector<char*> key_block_ptrs;
  null_terminated_blocks.reserve(key_blocks.size());
  key_block_ptrs.reserve(key_blocks.size());

  for (const auto& block : key_blocks) {
    GFBuffer terminated(block);
    terminated.Append("\0", 1);
    null_terminated_blocks.push_back(std::move(terminated));
  }
  for (auto& block : null_terminated_blocks) {
    key_block_ptrs.push_back(block.Data());
  }

  // As asked: armored or as plain packets, whole or minimal. Both used to be
  // ignored, so a "minimal" export carried every certification of the key.
  uint8_t* out_data = nullptr;
  size_t out_len = 0;
  auto err = Rust::gfr_export_merged_keys_as(
      key_block_ptrs.data(), key_block_ptrs.size(), secret, ascii, shortest,
      &out_data, &out_len);
  if (err != Rust::GfrStatus::Success) {
    // As the engine said it, not as a general error.
    TakeEngineErrorDetail(err, "gfr_export_merged_keys_as");
    return {FromRpgpStatus(err), {}};
  }

  GFBuffer exported(reinterpret_cast<const char*>(out_data), out_len);
  Rust::gfr_crypto_free_buffer(out_data, out_len);
  return {GFError{}, exported};
}

auto ExportSubkeysRpgpImpl(OpenPGPContext& ctx, const QStringList& subkey_fprs,
                           bool ascii) -> std::tuple<GFError, GFBuffer> {
  auto key_db = RpgpKeyDatabase(ctx);
  if (key_db == nullptr) {
    LOG_E() << "key database is not initialized";
    return {RpgpError(GFErrorCode::kGENERAL), {}};
  }

  QList<QByteArray> fprs;
  for (const auto& fpr : subkey_fprs) {
    auto bare = fpr.endsWith("!") ? fpr.chopped(1) : fpr;
    if (bare.isEmpty()) return {RpgpError(GFErrorCode::kINVALID_ARGUMENT), {}};
    fprs.append(bare.toUtf8());
  }
  if (fprs.isEmpty()) return {RpgpError(GFErrorCode::kINVALID_ARGUMENT), {}};

  // Looked up by the first subkey; the engine checks that every other one
  // belongs to the same key.
  auto blocks = key_db->GetKeyBlocks(QString::fromUtf8(fprs.front()));
  if (!blocks || blocks->secret_key.Empty()) {
    LOG_W() << "no secret key holds subkey" << fprs.front();
    return {RpgpError(GFErrorCode::kNO_SECRET_KEY), {}};
  }

  std::vector<const char*> fpr_ptrs;
  fpr_ptrs.reserve(fprs.size());
  for (const auto& fpr : fprs) fpr_ptrs.push_back(fpr.constData());

  GFBuffer secret_block(blocks->secret_key);
  secret_block.Append("\0", 1);
  uint8_t* out_data = nullptr;
  size_t out_len = 0;
  auto err = Rust::gfr_export_secret_subkeys(secret_block.Data(),
                                             fpr_ptrs.data(), fpr_ptrs.size(),
                                             ascii, &out_data, &out_len);
  if (err != Rust::GfrStatus::Success) {
    TakeEngineErrorDetail(err, "gfr_export_secret_subkeys");
    return {FromRpgpStatus(err), {}};
  }

  GFBuffer exported(reinterpret_cast<const char*>(out_data), out_len);
  Rust::gfr_crypto_free_buffer(out_data, out_len);
  return {GFError{}, exported};
}

auto ExportKeysAsyncRpgpImpl(OpenPGPContext& ctx,
                             const GpgAbstractKeyPtrList& keys, bool secret,
                             bool ascii, bool shortest,
                             const DataObjectPtr& data_object) -> GFError {
  auto [err, buffer] = ExportKeysRpgpImpl(ctx, keys, secret, ascii, shortest);
  data_object->Swap({buffer});
  return err;
}

auto ExportAllKeysRpgpImpl(OpenPGPContext& ctx,
                           const GpgAbstractKeyPtrList& keys, bool secret,
                           bool ascii, const DataObjectPtr& data_object)
    -> GFError {
  if (keys.empty()) return RpgpError(GFErrorCode::kCANCELED);

  auto [err, buffer] = ExportKeysRpgpImpl(ctx, keys, false, ascii, false);
  if (!err.Ok()) return err;

  if (secret) {
    auto [sec_err, sec_buffer] =
        ExportKeysRpgpImpl(ctx, keys, true, ascii, false);
    // None of the keys having a secret part leaves the public keys a complete
    // answer, as on GnuPG.
    if (!sec_err.Ok() && sec_err.code != GFErrorCode::kNO_SECRET_KEY) {
      return sec_err;
    }

    buffer.Append(sec_buffer);
  }

  data_object->Swap({buffer});
  return err;
}

auto ImportRevCertRpgpImpl(OpenPGPContext& ctx, const GFBuffer& in_buffer)
    -> QSharedPointer<GpgImportInformation> {
  if (in_buffer.Empty()) return {};

  LOG_D() << "importing revocation certificate with buffer size: "
          << in_buffer.Size();

  char* out_fpr = nullptr;

  // The bytes as given: the engine takes a binary certificate as well as an
  // armored one, and a binary one read as UTF-8 text was corrupted.
  const auto rev_cert_buffer = AsRustBuffer(in_buffer);

  auto status = Rust::gfr_crypto_extract_rev_cert_target_fpr(
      rev_cert_buffer, &out_fpr);

  if (status != Rust::GfrStatus::Success) {
    LOG_E() << "gfr_crypto_extract_rev_cert_target_fpr failed with status: "
            << static_cast<int>(status);
    return {};
  }

  auto qs_fpr = QString::fromUtf8(out_fpr).toUpper();
  Rust::gfr_crypto_free_string(out_fpr);

  if (qs_fpr.isEmpty()) {
    LOG_E() << "extracted empty fingerprint from revocation certificate";
    return {};
  }

  LOG_D() << "extracted fingerprint from revocation certificate: " << qs_fpr;

  auto key_db = RpgpKeyDatabase(ctx);
  if (!key_db) {
    LOG_E() << "key database is not initialized";
    return {};
  }

  auto db_gf_key = key_db->GetKeyByIdentifier(qs_fpr);
  if (!db_gf_key) {
    LOG_E()
        << "no key found in database matching the fingerprint extracted from "
        << "revocation certificate. fpr: " << qs_fpr;
    return {};
  }

  GFBuffer key_block_utf8;
  if (db_gf_key->metadata.has_secret) {
    if (db_gf_key->blocks.secret_key.Empty()) {
      LOG_E()
          << "key with matching fingerprint does not have a secret key block";
      return {};
    }
    key_block_utf8 = db_gf_key->blocks.secret_key;
  } else {
    if (db_gf_key->blocks.public_key.Empty()) {
      LOG_E()
          << "key with matching fingerprint does not have a public key block";
      return {};
    }
    key_block_utf8 = db_gf_key->blocks.public_key;
  }

  char* out_sec = nullptr;
  char* out_pub = nullptr;

  const auto key_block_buffer = AsRustBuffer(key_block_utf8);

  status = Rust::gfr_crypto_import_rev_cert(
      key_block_buffer, rev_cert_buffer, &out_sec, &out_pub);

  if (status != Rust::GfrStatus::Success) {
    LOG_E() << "gfr_crypto_import_rev_cert failed with status: "
            << static_cast<int>(status);
    return {};
  }

  // Straight into secure memory, never through a QString that is freed
  // without being wiped: the first is the secret key.
  auto take = [](char* block) -> GFBuffer {
    GFBuffer out =
        block != nullptr ? GFBuffer(block, std::strlen(block)) : GFBuffer{};
    if (block != nullptr) Rust::gfr_crypto_free_string(block);
    return out;
  };
  const auto sec_armored = take(out_sec);
  const auto pub_armored = take(out_pub);

  if (sec_armored.Empty() && pub_armored.Empty()) {
    LOG_E() << "both imported public and secret key blocks are empty after "
               "importing revocation certificate";
    return {};
  }

  if (db_gf_key->metadata.has_secret && sec_armored.Empty()) {
    LOG_E() << "imported revocation certificate did not return a secret key "
               "block for a key that has secret key in database";
    return {};
  }

  LOG_D() << "imported revocation certificate, got secret block size: "
          << sec_armored.Size() << ", public block size: " << pub_armored.Size();

  return ImportKeyRpgpImpl(ctx,
                           sec_armored.Empty() ? pub_armored : sec_armored);
}

}  // namespace GpgFrontend