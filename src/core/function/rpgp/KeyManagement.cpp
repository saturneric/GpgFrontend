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

#include "KeyManagement.h"

#include <optional>

#include "core/GFCoreRust.h"
#include "core/function/GFKeyDatabase.h"
#include "core/function/openpgp/GpgKeyRepository.h"
#include "core/function/openpgp/KeyGroupRepository.h"
#include "core/function/rpgp/KeyImportExport.h"
#include "core/function/rpgp/KeyStorage.h"
#include "core/function/rpgp/ResultHandler.h"
#include "core/function/rpgp/RustEngineCallback.h"
#include "core/utils/GpgUtils.h"
#include "core/utils/IOUtils.h"

namespace GpgFrontend {

auto DeleteKeysRpgpImpl(OpenPGPContext& ctx, const GpgAbstractKeyPtrList& keys)
    -> bool {
  auto key_db = ctx.KeyDatabase();
  if (key_db == nullptr) {
    LOG_E() << "key database is not initialized";
    return false;
  }

  // Every key is tried, and any one that could not be deleted is a failure:
  // this used to stop at a missing key after deleting the ones before it, and
  // report a key the database refused to delete as deleted.
  auto all_deleted = true;
  for (const auto& key : keys) {
    LOG_D() << "Deleting key: " << key->ID();

    if (key->KeyType() == GpgAbstractKeyType::kGPG_KEYGROUP) {
      KeyGroupRepository::GetInstance(ctx.GetChannel()).Remove(key->ID());
      continue;
    }

    // By the whole fingerprint, and only as a primary key: by the 64-bit key
    // ID, which anyone can collide with, the first key carrying it was
    // deleted, which need not be this one.
    const auto fpr = key->Fingerprint().toUpper();
    if (fpr.isEmpty() ||
        key_db->ResolvePrimaryFpr(fpr).compare(fpr, Qt::CaseInsensitive) != 0) {
      LOG_E() << "key not found in database: " << key->ID();
      all_deleted = false;
      continue;
    }

    if (!key_db->DeleteKey(fpr)) {
      LOG_E() << "failed to delete key from database: " << fpr;
      all_deleted = false;
    }
  }
  return all_deleted;
}

namespace {
/**
 * @brief Change the passphrase of a secret key block and write the result back.
 *
 * An empty target_fpr re-protects the whole key -- primary and every subkey --
 * under one new passphrase; otherwise only the key at target_fpr is touched.
 */
auto modify_key_passphrase(OpenPGPContext& ctx, const GpgKeyPtr& key,
                           const QString& target_fpr) -> GFError {
  const auto target_fpr_utf8 = target_fpr.toUtf8();
  // Reports a rejected passphrase or a cancel as such; collapsing it into a
  // general error would show "General error" for a wrong password.
  return EditSecretKeyRpgp(
      ctx, key->Fingerprint(), "Changing the passphrase",
      [&](const GFKeyMetadata&, const Rust::GfrBuffer& block, char** out) {
        // a null target selects the whole key
        return Rust::gfr_crypto_modify_key_password(
            ctx.GetChannel(), block,
            target_fpr.isEmpty() ? nullptr : target_fpr_utf8.constData(),
            FetchPasswordCallback, out);
      });
}
}  // namespace

auto ModifyKeyPassphraseRpgpImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                                 const DataObjectPtr& data_object) -> GFError {
  return modify_key_passphrase(ctx, key, {});
}

auto ModifySubkeyPassphraseRpgpImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                                    const SubkeyId& skey_fpr,
                                    const DataObjectPtr& data_object)
    -> GFError {
  if (skey_fpr.isEmpty()) {
    LOG_E() << "no subkey fingerprint given for key: " << key->Fingerprint();
    return RpgpError(GFErrorCode::kINVALID_ARGUMENT);
  }

  return modify_key_passphrase(ctx, key, skey_fpr);
}

auto DeleteSubKeyRpgpImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                          int skey_idx) -> GFError {
  return EditSecretKeyRpgp(
      ctx, key->Fingerprint(), "Deleting a subkey",
      [&](const GFKeyMetadata& meta, const Rust::GfrBuffer& block, char** out) {
        if (skey_idx < 0 || skey_idx >= static_cast<int>(meta.subkeys.size())) {
          LOG_E() << "illegal subkey index:" << skey_idx
                  << "for key:" << meta.fpr;
          return Rust::GfrStatus::ErrorInvalidInput;
        }
        return Rust::gfr_crypto_delete_subkey(
            block, meta.subkeys[skey_idx].fpr.toUtf8().constData(), out);
      });
}

auto RevokeSubKeyRpgpImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                          int subkey_index, int reason_code,
                          const QString& reason_text) -> GFError {
  const auto reason_text_utf8 = reason_text.toUtf8();

  auto mapped_reason_code = Rust::GfrRevocationCode::NoReason;
  switch (reason_code) {
    case 1:
      mapped_reason_code = Rust::GfrRevocationCode::Compromised;
      break;
    case 2:
      mapped_reason_code = Rust::GfrRevocationCode::Superseded;
      break;
    case 3:
      mapped_reason_code = Rust::GfrRevocationCode::Retired;
      break;
    default:
      break;
  }

  return EditSecretKeyRpgp(
      ctx, key->Fingerprint(), "Revoking a subkey",
      [&](const GFKeyMetadata& meta, const Rust::GfrBuffer& block, char** out) {
        if (subkey_index < 0 ||
            subkey_index >= static_cast<int>(meta.subkeys.size())) {
          LOG_E() << "illegal subkey index:" << subkey_index
                  << "for key:" << meta.fpr;
          return Rust::GfrStatus::ErrorInvalidInput;
        }
        return Rust::gfr_crypto_revoke_subkey(
            ctx.GetChannel(), block,
            meta.subkeys[subkey_index].fpr.toUtf8().constData(),
            mapped_reason_code, reason_text_utf8.constData(),
            FetchPasswordCallback, out);
      });
}

auto GenerateRevCertRpgpImpl(OpenPGPContext& ctx_, const GpgKeyPtr& key,
                             const QString& output_path, int reason_code,
                             const QString& reason_text) -> bool {
  auto key_db = ctx_.KeyDatabase();
  if (key_db == nullptr) {
    LOG_E() << "key database is not initialized";
    return false;
  }

  auto meta = key_db->GetKeyMetadata(key->Fingerprint());
  if (!meta) {
    LOG_E() << "key metadata not found in database for key: "
            << key->Fingerprint();
    return false;
  }

  auto key_block_data = key_db->GetKeyBlocks(meta->fpr);
  if (!key_block_data) {
    LOG_E() << "key block data not found in database for key with fpr: "
            << meta->fpr;
    return false;
  }

  if (key_block_data->secret_key.Empty()) {
    LOG_E() << "secret key block is empty for key with fpr: " << meta->fpr;
    return false;
  }

  auto key_block_utf8 = key_block_data->secret_key;
  if (key_block_utf8 == nullptr) {
    LOG_E() << "key block data is null for key with fpr: " << meta->fpr;
    return false;
  }

  auto reason_text_utf8 = reason_text.toUtf8();

  int mapped_reason_code = 0;
  switch (reason_code) {
    case 1:
      mapped_reason_code =
          static_cast<int>(Rust::GfrRevocationCode::Compromised);
      break;
    case 2:
      mapped_reason_code =
          static_cast<int>(Rust::GfrRevocationCode::Superseded);
      break;
    case 3:
      mapped_reason_code = static_cast<int>(Rust::GfrRevocationCode::Retired);
      break;
    default:
      mapped_reason_code = 0;
      break;
  }

  auto key_fpr_utf8 = key->Fingerprint().toUtf8();
  char* out_secret_block = nullptr;

  Rust::GfrBuffer key_block_buffer = {
      reinterpret_cast<const uint8_t*>(key_block_utf8.Data()),
      key_block_utf8.Size()};

  auto err = Rust::gfr_crypto_generate_key_rev_cert(
      ctx_.GetChannel(), key_block_buffer,
      static_cast<Rust::GfrRevocationCode>(mapped_reason_code),
      reason_text_utf8.constData(), FetchPasswordCallback, &out_secret_block);

  if (err != Rust::GfrStatus::Success) {
    // Taken, not only logged: left behind, it was reported as the detail of
    // whatever failed next on this thread.
    LOG_E() << "generating a revocation certificate failed:"
            << TakeEngineErrorDetail(err, "generate revocation certificate");
    return false;
  }

  if (out_secret_block == nullptr) {
    LOG_E() << "gfr_crypto_generate_key_rev_cert returned null secret block";
    return false;
  }

  const GFBuffer out_block(out_secret_block, std::strlen(out_secret_block));
  Rust::gfr_crypto_free_string(out_secret_block);
  return WriteFileGFBuffer(output_path, out_block);
}

auto SetExpireRpgpImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                       const SubkeyId& skey_fpr,
                       const std::optional<QDateTime>& expires) -> GFError {
  // A null target selects the primary key. The GnuPG impl treats an empty
  // fingerprint or one matching the primary the same way, so mirror that here.
  const auto target_is_primary =
      skey_fpr.isEmpty() || skey_fpr == key->Fingerprint();
  const auto target_fpr_utf8 = skey_fpr.toUtf8();

  // 0 means "never expires"; otherwise pass the absolute Unix time. Unlike the
  // GnuPG impl (which uses seconds-from-now), the rPGP engine takes an absolute
  // epoch and derives the duration from the key's creation time internally.
  const auto expires_epoch =
      expires.has_value() ? static_cast<uint64_t>(expires->toSecsSinceEpoch())
                          : 0;

  return EditSecretKeyRpgp(
      ctx, key->Fingerprint(), "Changing the expiration",
      [&](const GFKeyMetadata&, const Rust::GfrBuffer& block, char** out) {
        return Rust::gfr_crypto_update_key_expiration(
            ctx.GetChannel(), block,
            target_is_primary ? nullptr : target_fpr_utf8.constData(),
            expires_epoch, FetchPasswordCallback, out);
      });
}

auto SignKeyRpgpImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                     const GpgAbstractKeyPtrList& keys, const QString& uid,
                     const std::optional<QDateTime>& expires,
                     const DataObjectPtr&) -> GFError {
  if (key == nullptr) return RpgpError(GFErrorCode::kINVALID_ARGUMENT);

  // Refused here by name, as the GnuPG engine does; the engine checks again
  // against the key itself.
  if (key->IsRevoked()) return RpgpError(GFErrorCode::kKEY_REVOKED);
  if (key->IsExpired()) return RpgpError(GFErrorCode::kKEY_EXPIRED);

  // The engine takes an absolute time; 0 is no expiry.
  std::uint64_t expires_epoch = 0;
  if (expires.has_value()) {
    if (*expires <= QDateTime::currentDateTime()) {
      return RpgpError(GFErrorCode::kINVALID_VALUE);
    }
    expires_epoch = static_cast<std::uint64_t>(expires->toSecsSinceEpoch());
  }

  auto key_db = ctx.KeyDatabase();
  if (key_db == nullptr) {
    LOG_E() << "key database is not initialized";
    return RpgpError(GFErrorCode::kGENERAL);
  }

  // A certification needs the certify capability and the primary's own
  // secret; a signer left out here is never silently replaced by another.
  QList<GFBuffer> signer_blocks;
  for (const auto& signer : ConvertKey2GpgKeyList(ctx.GetChannel(), keys)) {
    if (!signer->IsGood() || !signer->IsPrivateKey() ||
        !signer->IsHasCertCap() || !signer->IsHasMasterKey()) {
      continue;
    }
    auto blocks = key_db->GetKeyBlocks(signer->Fingerprint());
    if (!blocks || blocks->secret_key.Empty()) continue;
    signer_blocks.push_back(blocks->secret_key);
  }
  if (signer_blocks.isEmpty()) return RpgpError(GFErrorCode::kNO_SECRET_KEY);

  std::vector<Rust::GfrBuffer> signer_buffers;
  signer_buffers.reserve(signer_blocks.size());
  for (const auto& block : signer_blocks) {
    signer_buffers.push_back(
        {reinterpret_cast<const uint8_t*>(block.Data()), block.Size()});
  }

  const auto uid_utf8 = uid.toUtf8();
  return EditKeyRpgp(
      ctx, key->Fingerprint(), "Certifying a key",
      [&](const GFKeyMetadata&, const Rust::GfrBuffer& block, char** out) {
        return Rust::gfr_crypto_certify_user_ids(
            ctx.GetChannel(), block, signer_buffers.data(),
            signer_buffers.size(),
            uid.isEmpty() ? nullptr : uid_utf8.constData(), expires_epoch,
            FetchPasswordCallback, out);
      });
}

namespace {
/// One certification as the engine listed it, in GpgFrontend's terms.
auto ParseListedCertification(int channel, const QJsonObject& obj)
    -> GFKeySignature {
  GFKeySignature sig;
  sig.key_id = obj.value(u"issuer_key_id"_s).toString();
  sig.pubkey_algo = obj.value(u"pubkey_algo"_s).toString();
  sig.created = obj.value(u"created"_s).toInteger();
  sig.expires = obj.value(u"expires"_s).toInteger();
  sig.exportable = obj.value(u"exportable"_s).toBool();
  sig.revoked = obj.value(u"revoked"_s).toBool();
  sig.expired = obj.value(u"expired"_s).toBool();

  const auto status = obj.value(u"status"_s).toString();
  if (status == u"no_key"_s) {
    sig.status = RpgpError(GFErrorCode::kNO_PUBLIC_KEY);
    return sig;
  }
  if (status != u"good"_s) {
    sig.invalid = true;
    sig.status = RpgpError(GFErrorCode::kBAD_SIGNATURE);
  }

  // Who certified, as the signer's own key names itself.
  const auto issuer_fpr = obj.value(u"issuer_fpr"_s).toString();
  const auto signer = GpgKeyRepository::GetInstance(channel).GetKeyPtr(
      issuer_fpr.isEmpty() ? sig.key_id : issuer_fpr);
  if (signer != nullptr && signer->IsGood()) {
    sig.name = signer->Name();
    sig.email = signer->Email();
    sig.comment = signer->Comment();
    sig.uid =
        signer->UIDs().isEmpty() ? QString{} : signer->UIDs().front().GetUID();
  }
  return sig;
}
}  // namespace

auto ListCertificationsRpgpImpl(OpenPGPContext& ctx, const GpgKeyPtr& key)
    -> KeyCertifications {
  if (key == nullptr) return {};

  auto key_db = ctx.KeyDatabase();
  if (key_db == nullptr) {
    LOG_E() << "key database is not initialized";
    return {};
  }
  const auto blocks = key_db->GetKeyBlocks(key->Fingerprint());
  if (!blocks || blocks->public_key.Empty()) {
    LOG_W() << "no public key block to list certifications of:"
            << key->Fingerprint();
    return {};
  }

  const Rust::GfrBuffer block{
      reinterpret_cast<const uint8_t*>(blocks->public_key.Data()),
      blocks->public_key.Size()};
  char* out_json = nullptr;
  const auto err = Rust::gfr_crypto_list_certifications(
      block, FetchPublicKeyCallback, key_db.data(), &out_json);
  if (err != Rust::GfrStatus::Success || out_json == nullptr) {
    LOG_E() << "listing certifications failed:"
            << TakeEngineErrorDetail(err, "list certifications");
    if (out_json != nullptr) Rust::gfr_crypto_free_string(out_json);
    return {};
  }
  const auto json = QByteArray(out_json);
  Rust::gfr_crypto_free_string(out_json);

  KeyCertifications result;
  for (const auto& entry : QJsonDocument::fromJson(json).array()) {
    const auto obj = entry.toObject();
    QList<GpgKeySignature> sigs;
    for (const auto& cert : obj.value(u"certifications"_s).toArray()) {
      sigs.push_back(GpgKeySignature(
          ParseListedCertification(ctx.GetChannel(), cert.toObject())));
    }
    // A user ID listed twice keeps the certifications of both.
    result[obj.value(u"uid"_s).toString()].append(sigs);
  }
  return result;
}

auto GetEcdhKdfParamsRpgpImpl(const GFBuffer& public_key_block,
                              const QString& subkey_fpr)
    -> std::tuple<GFError, QString> {
  if (public_key_block.Empty() || subkey_fpr.isEmpty()) {
    return {RpgpError(GFErrorCode::kINVALID_ARGUMENT), {}};
  }

  Rust::GfrBuffer block_buffer = {
      reinterpret_cast<const uint8_t*>(public_key_block.Data()),
      public_key_block.Size()};

  char* out_hex = nullptr;
  auto err = Rust::gfr_crypto_get_ecdh_kdf_params(
      block_buffer, subkey_fpr.toUtf8().constData(), &out_hex);

  if (err != Rust::GfrStatus::Success) {
    LOG_E() << "gfr_crypto_get_ecdh_kdf_params error, code: "
            << static_cast<int>(err);
    // the caller only distinguishes "not an ECDH key we can handle" from
    // "malformed request"; collapse the Rust status into that.
    if (err == Rust::GfrStatus::ErrorInvalidInput) {
      return {RpgpError(GFErrorCode::kINVALID_ARGUMENT, err), {}};
    }
    return {RpgpError(GFErrorCode::kWRONG_KEY_USAGE, err), {}};
  }

  if (out_hex == nullptr) {
    LOG_E() << "gfr_crypto_get_ecdh_kdf_params returned null";
    return {RpgpError(GFErrorCode::kGENERAL), {}};
  }

  auto hex = QString::fromUtf8(out_hex);
  Rust::gfr_crypto_free_string(out_hex);
  return {GFError{}, hex};
}
}  // namespace GpgFrontend