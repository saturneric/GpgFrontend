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

#include "KeyStorage.h"

#include <QElapsedTimer>
#include <optional>

#include "core/GFCoreRust.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/OpenPGPContext.h"
#include "core/utils/BuildInfoUtils.h"

namespace GpgFrontend {

namespace {
auto ParseGfrMetadata(const Rust::GfrKeyMetadataC& gfr_meta) -> GFKey {
  GFKey key;
  GFKeyMetadata& meta = key.metadata;
  meta.key_ver = static_cast<int>(gfr_meta.ver);
  meta.fpr = QString::fromUtf8(gfr_meta.fpr);
  meta.key_id = QString::fromUtf8(gfr_meta.key_id);
  meta.created_at = static_cast<qint64>(gfr_meta.created_at);
  meta.expires_at = static_cast<qint64>(gfr_meta.expires_at);
  meta.has_secret = gfr_meta.has_secret;
  meta.primary_has_secret = gfr_meta.primary_has_secret;
  meta.is_revoked = gfr_meta.is_revoked;
  // GpgFrontend itself will be responsible for handling disabled keys
  meta.is_disabled = false;
  meta.algo = static_cast<int>(gfr_meta.algo);
  meta.key_length = static_cast<unsigned int>(gfr_meta.key_length);

  for (size_t i = 0; i < gfr_meta.user_id_count; ++i) {
    const auto& user_id = gfr_meta.user_ids[i];
    const auto text = QString::fromUtf8(user_id.user_id);
    auto uid = GFUserId(text);
    // As the key spells it: the parts, trimmed and reassembled, need not
    // give the same text back, and an edit by User ID needs that text.
    uid.raw = text;

    uid.is_primary = user_id.is_primary;
    uid.is_revoked = user_id.is_revoked;
    meta.user_ids.push_back(uid);
  }

  meta.can_sign = gfr_meta.can_sign;
  meta.can_encrypt = gfr_meta.can_encrypt;
  meta.can_auth = gfr_meta.can_auth;
  meta.can_certify = gfr_meta.can_certify;

  for (size_t i = 0; i < gfr_meta.subkey_count; ++i) {
    const auto& subkey_meta = gfr_meta.subkeys[i];
    GFSubKeyMetadata sub_meta;
    sub_meta.key_ver = static_cast<int>(subkey_meta.ver);
    sub_meta.fpr = QString::fromUtf8(subkey_meta.fpr);
    sub_meta.key_id = QString::fromUtf8(subkey_meta.key_id);
    sub_meta.created_at = static_cast<qint64>(subkey_meta.created_at);
    sub_meta.expires_at = static_cast<qint64>(subkey_meta.expires_at);
    sub_meta.has_secret = subkey_meta.has_secret;
    sub_meta.algo = static_cast<int>(subkey_meta.algo);
    sub_meta.key_length = static_cast<unsigned int>(subkey_meta.key_length);
    sub_meta.can_sign = subkey_meta.can_sign;
    sub_meta.can_encrypt = subkey_meta.can_encrypt;
    sub_meta.can_auth = subkey_meta.can_auth;
    sub_meta.can_certify = subkey_meta.can_certify;
    sub_meta.can_renc = subkey_meta.can_renc;
    sub_meta.is_revoked = subkey_meta.is_revoked;

    meta.subkeys.push_back(sub_meta);
  }

  GFKeyBlocks& blocks = key.blocks;
  if (meta.has_secret) {
    blocks.secret_key = GFBuffer(gfr_meta.secret_key_block);
  }
  blocks.public_key = GFBuffer(gfr_meta.public_key_block);

  return key;
}
}  // namespace

auto GetGFKeysFromKeyBlock(const GFBuffer& buffer) -> QList<GFKey> {
  size_t out_meta_count = 0;
  Rust::GfrKeyMetadataC* out_meta_array = nullptr;
  // Read in place: the block may be a secret key, and a QByteArray copy of
  // it was freed without being wiped.
  Rust::GfrBuffer key_block_buffer = {
      reinterpret_cast<const uint8_t*>(buffer.Data()),
      static_cast<uintptr_t>(buffer.Size())};

  auto err = Rust::gfr_crypto_extract_metadata(
      key_block_buffer, &out_meta_array, &out_meta_count);
  if (err != Rust::GfrStatus::Success) {
    LOG_E() << "gfr_crypto_extract_metadata error: " << static_cast<int>(err);
    return {};  // Return an empty container on error
  }

  QList<GFKey> keys;

  for (size_t i = 0; i < out_meta_count; ++i) {
    const auto& out_metadata = out_meta_array[i];

    auto key = ParseGfrMetadata(out_metadata);

    LOG_D() << "Extracted key: " << key.metadata.fpr
            << " has_sk: " << key.metadata.has_secret;
    keys.push_back(key);
  }

  Rust::gfr_free_metadata_array(out_meta_array, out_meta_count);
  return keys;
}

auto SaveGFKeyToDatabase(GFKeyDatabase& key_db, const GFKey& key) -> bool {
  if (key.metadata.fpr.isEmpty()) {
    LOG_E() << "key metadata must contain a valid fingerprint";
    return false;
  }

  if (key.metadata.key_id.isEmpty()) {
    LOG_E() << "key metadata must contain a valid key ID";
    return false;
  }

  if (key.blocks.public_key.Empty()) {
    LOG_E() << "key blocks must contain a valid public key block";
    return false;
  }

  if (key.metadata.algo <= 0) {
    LOG_E() << "key metadata must contain a valid algorithm identifier, algo: "
            << key.metadata.algo;
    return false;
  }

  if (!key_db.SaveKey(key.metadata, key.blocks)) {
    LOG_E() << "failed to save key with fpr: " << key.metadata.fpr;
    return false;
  }
  return true;
}

auto CreateOrUpdateGFKeyInDatabase(int channel, const GFKey& key) -> bool {
  auto key_db = OpenPGPContext::GetInstance(channel).KeyDatabase();
  if (key_db == nullptr) {
    LOG_E() << "key database is not initialized";
    return false;
  }

  if (!SaveGFKeyToDatabase(*key_db, key)) return false;

  GpgKeyRepository::GetInstance(channel).FlushKeyCache();
  return true;
}

auto ReplaceKeyInDatabaseRpgp(int channel, const GFBuffer& in_buffer,
                              const GFKeyBlocks& before) -> bool {
  if (in_buffer.Empty()) {
    LOG_E() << "cannot replace key with an empty key block";
    return false;
  }

  auto gf_keys = GetGFKeysFromKeyBlock(in_buffer);
  if (gf_keys.empty()) {
    LOG_E() << "failed to extract any keys from the provided key block";
    return false;
  }

  auto key_db = OpenPGPContext::GetInstance(channel).KeyDatabase();
  if (key_db == nullptr) {
    LOG_E() << "key database is not initialized";
    return false;
  }

  const bool ok = key_db->RunExclusive([&]() -> bool {
    for (const auto& gf_key : gf_keys) {
      const auto current = key_db->GetKeyBlocks(gf_key.metadata.fpr);
      if (!current || current->public_key != before.public_key ||
          current->secret_key != before.secret_key) {
        LOG_E() << "key was changed by another operation since this edit "
                   "read it, not overwriting it, fpr: "
                << gf_key.metadata.fpr;
        return false;
      }
    }

    bool saved = true;
    for (const auto& gf_key : gf_keys) {
      if (!SaveGFKeyToDatabase(*key_db, gf_key)) {
        LOG_E() << "failed to replace key with fpr: " << gf_key.metadata.fpr;
        saved = false;
      }
    }
    return saved;
  });

  GpgKeyRepository::GetInstance(channel).FlushKeyCache();
  return ok;
}

auto GetKeyByKeyIdsForDecryption(GFKeyDatabase& key_db,
                                 const QStringList& key_ids)
    -> std::optional<GFKey> {
  // Variables to store our target key for decryption
  std::optional<GFKey> result;
  bool found_usable_secret = false;

  // 2. Iterate through all sniffed recipient IDs to find a USABLE secret key
  for (const auto& key_id : key_ids) {
    // Fetch the full metadata tree (Primary + Subkeys)
    auto meta_opt = key_db.GetKeyMetadata(key_id);
    if (!meta_opt) continue;

    // Check if the recipient ID matches the primary key itself
    // (Rare for encryption, but possible with older RSA keys)
    if (meta_opt->key_id.toUpper() == key_id.toUpper() ||
        meta_opt->fpr.toUpper() == key_id.toUpper()) {
      if (meta_opt->has_secret) {
        found_usable_secret = true;
      }
    } else {
      // Check if the recipient ID matches a subkey, and IF THAT SUBKEY HAS A
      // SECRET
      for (const auto& subkey : meta_opt->subkeys) {
        if (subkey.key_id.toUpper() == key_id.toUpper() ||
            subkey.fpr.toUpper() == key_id.toUpper()) {
          if (subkey.has_secret) {
            found_usable_secret = true;
          } else {
            LOG_W() << "Subkey " << key_id
                    << " matched, but its secret is stripped/offline.";
          }
          break;  // Stop searching subkeys for this specific recipient_id
        }
      }
    }

    // If we found a usable secret key, fetch the actual key block and stop
    // searching
    if (found_usable_secret) {
      auto key = key_db.GetKeyByIdentifier(meta_opt->fpr);
      if (key && !key->blocks.secret_key.Empty()) {
        result = *key;
        break;
      }
      // Fallback in case DB is inconsistent
      found_usable_secret = false;
    }
  }

  // 3. Handle the result of our search
  if (!found_usable_secret) {
    LOG_E() << "No USABLE secret key found in local database to decrypt this "
               "message. "
            << "Keys might be offline or on a smartcard.";
    return {};
  }

  return result;
}

auto PinMarkedSubkey(const GpgKey& key, const GFBuffer& key_block) -> GFBuffer {
  for (const auto& sub : key.SubKeys()) {
    if (!sub.IsMarked()) continue;
    // The primary marked is the key itself, as a picker returns a key picked
    // as a whole: the engine chooses the subkey, as GnuPG does. Pinned, it
    // failed on a key whose primary may not sign.
    if (sub.Fingerprint() == key.Fingerprint()) return key_block;
    LOG_D() << "Using marked subkey with fpr: " << sub.Fingerprint()
            << " instead of auto-selecting for key with fpr: "
            << key.Fingerprint();
    GFBuffer data;
    data.Combine({GFBuffer(sub.Fingerprint().toUtf8() + "!\n"), key_block});
    return data;
  }
  return key_block;
}

auto PinMarkedSubkey(const GpgAbstractKey& key, const GFBuffer& key_block)
    -> GFBuffer {
  const auto* gpg_key = dynamic_cast<const GpgKey*>(&key);
  return gpg_key != nullptr ? PinMarkedSubkey(*gpg_key, key_block) : key_block;
}

auto GetPublicKeysByKeyIdsForEncryption(GFKeyDatabase& key_db,
                                        const GpgKeyList& keys)
    -> QList<GFBuffer> {
  QList<GFBuffer> result;

  for (const auto& key : keys) {
    auto key_block = key_db.GetKeyBlocks(key.Fingerprint());
    // All or none: a recipient skipped here was missing from the result, so
    // the report said only the intended recipients could decrypt while one of
    // them could not. Empty is what every caller refuses on.
    if (!key_block || key_block->public_key.Empty()) {
      LOG_W() << "No valid public key block found for key with fpr: "
              << key.Fingerprint();
      return {};
    }

    // Honor a user-pinned encryption subkey instead of auto-selecting.
    result.push_back(PinMarkedSubkey(key, key_block->public_key));
  }

  return result;
}

auto GetSecretKeysByKeyIdForSigning(GFKeyDatabase& key_db,
                                    const GpgAbstractKeyPtrList& key)
    -> QList<GFBuffer> {
  QList<GFBuffer> result;

  for (const auto& k : key) {
    auto key_block = key_db.GetKeyBlocks(k->Fingerprint());
    // All or none, as for recipients: a signer skipped here meant signing
    // with fewer keys than asked while reporting success.
    if (!key_block || key_block->secret_key.Empty()) {
      LOG_W() << "No valid secret key block found for key with fpr: "
              << k->Fingerprint();
      return {};
    }

    // Honor a user-pinned signing subkey instead of auto-selecting.
    result.push_back(PinMarkedSubkey(*k, key_block->secret_key));
  }

  return result;
}

auto RefreshKeyMetaInDatabase(GFKeyDatabase& key_db, const QString& key_id)
    -> bool {
  auto key = key_db.GetKeyByIdentifier(key_id);
  if (!key) {
    LOG_E() << "cannot find key with id: " << key_id
            << " in database to refresh";
    return false;
  }

  auto disable_and_err = [&key_db, key, key_id]() -> bool {
    if (!key_db.DisableKey(key->metadata.fpr)) {
      LOG_E() << "failed to disable key with id: " << key_id;
    }
    return false;
  };

  auto key_blocks = key->blocks;
  auto key_block = key_blocks.secret_key.Empty() ? key_blocks.public_key
                                                 : key_blocks.secret_key;
  if (key_block.Empty()) {
    LOG_E() << "no valid key block found for key with id: " << key_id
            << " to refresh metadata";
    return disable_and_err();
  }

  auto keys = GetGFKeysFromKeyBlock(key_block);
  if (keys.empty()) {
    LOG_E() << "cannot parse key blocks for key with id: " << key_id
            << " to refresh metadata";
    return disable_and_err();
  }

  const auto& final_key = keys.front();

  if (final_key.metadata.fpr.toUpper() != key->metadata.fpr.toUpper()) {
    LOG_E()
        << "fingerprint mismatch when refreshing key metadata for key with id: "
        << key_id;
    return disable_and_err();
  }

  if (!key_db.SaveKey(final_key.metadata, final_key.blocks, false)) {
    LOG_E() << "failed to refresh key metadata for key with id: " << key_id;
    return disable_and_err();
  }

  LOG_D() << "successfully refreshed key metadata for key with id: " << key_id;
  return true;
}

auto FlushKeyCacheRpgpImpl(
    OpenPGPContext& ctx, const QSharedPointer<GpgKeyPtrList>& keys_cache,
    const QSharedPointer<QMap<QString, GpgAbstractKeyPtr>>& keys_search_cache)
    -> bool {
  auto key_db = ctx.KeyDatabase();
  if (key_db == nullptr) {
    LOG_E() << "key database is not initialized";
    return false;
  }

  auto key_meta_list = key_db->GetMetadataList();

  for (const auto& meta : key_meta_list) {
    auto key = QSharedPointer<GpgKey>::create(meta);
    if (key == nullptr) {
      LOG_W() << "cannot get key with fpr: " << meta.fpr;
      continue;
    }

    keys_cache->push_back(key);
    keys_search_cache->insert(key->Fingerprint(), key);
    keys_search_cache->insert(key->ID(), key);

    for (const auto& s_key : key->SubKeys()) {
      if (s_key.ID() == key->ID()) continue;

      // don't add adsk key or it will cause bugs
      if (s_key.IsADSK()) continue;

      // subkeys should be weaker than primary key
      if (keys_search_cache->contains(s_key.ID())) continue;

      auto p_s_key = SecureCreateSharedObject<GpgSubKey>(s_key);
      keys_search_cache->insert(s_key.ID(), p_s_key);
      keys_search_cache->insert(s_key.Fingerprint(), p_s_key);
    }
  }

  return true;
}

auto GetKeyPtrRpgpImpl(OpenPGPContext& ctx, const QString& key_id, bool secret)
    -> GpgKeyPtr {
  auto key_db = ctx.KeyDatabase();
  if (key_db == nullptr) {
    LOG_E() << "cannot get key database for channel: " << ctx.GetChannel();
    return nullptr;
  }

  std::optional<GFKeyMetadata> meta_list;
  if (key_id.endsWith("!")) {
    auto real_key_id = key_id.left(key_id.length() - 1);
    meta_list = key_db->GetKeyMetadata(real_key_id);

    if (!meta_list.has_value()) {
      LOG_W() << "cannot get key metadata for key id: " << real_key_id;
      return nullptr;
    }

    // mark the subkey metadata as marked if the key_id is a subkey id
    for (auto& sub : meta_list->subkeys) {
      if (!real_key_id.isEmpty() &&
          sub.fpr.contains(real_key_id, Qt::CaseInsensitive)) {
        LOG_D() << "mark subkey with key id: " << real_key_id << " as marked";
        sub.marked = true;
        break;
      }
    }

  } else {
    meta_list = key_db->GetKeyMetadata(key_id);
  }

  LOG_D() << "GetKeyPtrRpgpImpl for key_id: " << key_id
          << ", secret: " << secret
          << ", found metadata: " << (meta_list.has_value() ? "yes" : "no");

  if (!meta_list.has_value()) {
    LOG_W() << "cannot get key metadata for key id: " << key_id;
    return nullptr;
  }

  if (secret && !meta_list->has_secret) {
    LOG_W() << "key with fpr: " << key_id
            << " does not have secret key, but requested to get secret key";
    return GetKeyPtrRpgpImpl(ctx, key_id, false);
  }

  return SecureCreateSharedObject<GpgKey>(meta_list.value());
}

auto GetKeyVersionRpgpImpl(OpenPGPContext& ctx, const QString& fpr) -> int {
  auto key = GetKeyPtrRpgpImpl(ctx, fpr, false);
  if (key == nullptr) return 0;

  return key->KeyVersion();
}

auto FlushKeyDatabaseRpgpImpl(OpenPGPContext& ctx) -> bool {
  auto key_db = ctx.KeyDatabase();
  if (key_db == nullptr) {
    LOG_E() << "key database is not initialized";
    return false;
  }

  RefreshKeyMetadataIfStale(*key_db);
  return true;
}

auto RefreshKeyMetadataIfStale(GFKeyDatabase& key_db) -> int {
  // What a key's metadata holds is derived from its key blocks by this
  // build's parser. Derived again for every key only when another build (an
  // older one, or the other application on a synced profile) may have
  // derived it: on every start, a thousand keys took the phone a quarter of
  // a minute, every time it opened.
  const auto stamp = KeyMetadataStamp();
  if (key_db.GetMeta(kKeyMetadataStampName) == stamp) return 0;

  QElapsedTimer timer;
  timer.start();
  int refreshed = 0;
  for (const auto& meta : key_db.GetMetadataList()) {
    // Read, re-parse and save as one unit, so a concurrent edit of the same
    // key is not overwritten with what was read before it.
    ++refreshed;
    if (!key_db.RunExclusive(
            [&]() { return RefreshKeyMetaInDatabase(key_db, meta.fpr); })) {
      LOG_W() << "refresh key meta in database failed, fpr: " << meta.fpr;
    }
  }

  if (!key_db.SetMeta(kKeyMetadataStampName, stamp)) {
    LOG_W() << "cannot record which build refreshed the key metadata";
  }
  LOG_I() << "key metadata derived again for" << refreshed << "keys in"
          << timer.elapsed() << "ms (new build)";
  return refreshed;
}

auto KeyMetadataStamp() -> QString {
  return QStringList{GetProjectBuildVersion(), GetProjectBuildGitCommitHash(),
                     GetProjectBuildTimestamp().toString(Qt::ISODate)}
      .join(QLatin1Char('|'));
}

}  // namespace GpgFrontend