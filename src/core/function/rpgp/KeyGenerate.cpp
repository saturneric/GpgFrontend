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

#include "KeyGenerate.h"

#include "core/GFCoreRust.h"
#include "core/function/rpgp/ResultHandler.h"
#include "core/function/rpgp/RustEngineCallback.h"
#include "core/model/GpgGenerateKeyResult.h"
#include "core/utils/RustUtils.h"

namespace GpgFrontend {

namespace {
/// Report a failed key generation: the engine's status mapped as every other
/// rPGP operation maps it, and its human-readable reason on the result.
auto FailKeyGeneration(Rust::GfrStatus err, const char* op,
                       const DataObjectPtr& data_object) -> GFError {
  LOG_E() << op << "failed, engine status:" << static_cast<int>(err);
  data_object->Swap(
      {GpgGenerateKeyResult::Failed(TakeEngineErrorDetail(err, op))});
  return FromRpgpStatus(err);
}

/// Store a freshly generated secret key block. Returns false when nothing was
/// stored, so the caller never reports a key the user cannot find.
auto StoreGeneratedKey(OpenPGPContext& ctx, const GFBuffer& secret_key)
    -> bool {
  auto import_info = KeyImportExportOperation::GetInstance(ctx.GetChannel())
                         .ImportKey(secret_key);
  // Saved, not "newly imported": a generated subkey is merged into a key
  // that is already there, which counts as a new subkey, not a new key.
  return import_info != nullptr && import_info->not_imported == 0 &&
         !import_info->imported_keys.empty();
}
}  // namespace

auto GenerateKeyWithSubkeyRpgpImpl(
    OpenPGPContext& ctx, const QSharedPointer<KeyGenerateInfo>& p_params,
    const QSharedPointer<KeyGenerateInfo>& s_params,
    const DataObjectPtr& data_object) -> GFError {
  Rust::GfrKeyConfig key_config;
  key_config.can_sign = p_params->IsAllowSign();
  key_config.can_encrypt = p_params->IsAllowEncr();
  key_config.can_auth = p_params->IsAllowAuth();
  key_config.has_passphrase = !p_params->IsNoPassPhrase();
  key_config.ver = KeyVersion2GfrKeyVersion(p_params->GetKeyVersion());
  // 0 == never expires; otherwise the absolute Unix time the engine converts
  // into the RFC 9580 KeyExpirationTime subpacket.
  key_config.expiration_epoch_secs =
      p_params->IsNonExpired()
          ? 0
          : static_cast<uint64_t>(p_params->GetExpireTime().toSecsSinceEpoch());

  auto algo = p_params->GetAlgo().Id();

  // For hybrid key generation, the primary key algorithm string is appended
  // with the subkey algorithm string, separated by an underscore.
  if (p_params->SubAlgo().Id() != KeyGenerateInfo::kNoneAlgo.Id() &&
      !p_params->SubAlgo().Id().isEmpty()) {
    algo += "_" + p_params->SubAlgo().Id();
    LOG_D() << "hybrid primary key algo detected: " << algo;
  }

  key_config.algo = KeyAlgoId2GfrKeyAlgo(algo);

  if (key_config.algo == Rust::GfrKeyAlgo::Unknown) {
    LOG_E() << "Unsupported key algorithm: " << p_params->GetAlgo().Id();
    return RpgpError(GFErrorCode::kUNSUPPORTED_ALGORITHM);
  }

  Rust::GfrStatus err = Rust::GfrStatus::Success;
  // Holds the armored secret key: zeroed so a failed call leaves nothing to
  // free, and freed (which wipes it) on every path below.
  Rust::GfrKeyGenerateResult kg_result;
  memset(&kg_result, 0, sizeof(kg_result));

  if (s_params != nullptr) {
    std::array<Rust::GfrKeyConfig, 1> s_key_configs;

    auto algo = s_params->GetAlgo().Id();

    // For hybrid key generation, the primary key algorithm string is appended
    // with the subkey algorithm string, separated by an underscore.
    if (s_params->SubAlgo().Id() != KeyGenerateInfo::kNoneAlgo.Id() &&
        !s_params->SubAlgo().Id().isEmpty()) {
      algo += "_" + s_params->SubAlgo().Id();
      LOG_D() << "hybrid subkey algo detected: " << algo;
    }

    s_key_configs[0].algo = KeyAlgoId2GfrKeyAlgo(algo);

    if (s_key_configs[0].algo == Rust::GfrKeyAlgo::Unknown) {
      LOG_E() << "Unsupported subkey algorithm: " << s_params->GetAlgo().Id();
      return RpgpError(GFErrorCode::kUNSUPPORTED_ALGORITHM);
    }

    s_key_configs[0].can_sign = s_params->IsAllowSign();
    s_key_configs[0].can_encrypt = s_params->IsAllowEncr();
    s_key_configs[0].can_auth = s_params->IsAllowAuth();
    s_key_configs[0].has_passphrase = !s_params->IsNoPassPhrase();
    // Subkeys inherit the primary key's format version; the engine ignores
    // this.
    s_key_configs[0].ver = Rust::GfrOpenPGPKeyVersion::Unknown;
    s_key_configs[0].expiration_epoch_secs =
        s_params->IsNonExpired()
            ? 0
            : static_cast<uint64_t>(
                  s_params->GetExpireTime().toSecsSinceEpoch());

    err = Rust::gfr_crypto_generate_key(
        ctx.GetChannel(), p_params->GetUserid().toUtf8().constData(),
        key_config, s_key_configs.data(), s_key_configs.size(),
        FetchPasswordCallback, &kg_result);
  } else {
    err = Rust::gfr_crypto_generate_key(
        ctx.GetChannel(), p_params->GetUserid().toUtf8().constData(),
        key_config, nullptr, 0, FetchPasswordCallback, &kg_result);
  }

  if (err != Rust::GfrStatus::Success) {
    Rust::gfr_crypto_free_key_generate_result(&kg_result);
    return FailKeyGeneration(err, "Key generation", data_object);
  }

  auto armored_s_key = GFBuffer(kg_result.secret_key);
  auto fingerprint = QString::fromUtf8(kg_result.fingerprint);
  Rust::gfr_crypto_free_key_generate_result(&kg_result);

  if (!StoreGeneratedKey(ctx, armored_s_key)) {
    LOG_E() << "failed to import generated key into database, fpr: "
            << fingerprint;
    data_object->Swap({GpgGenerateKeyResult{}});
    return RpgpError(GFErrorCode::kGENERAL);
  }

  // Match the engine-wide contract (and the GnuPG impl): a primary-only
  // generation yields a single result, a generation that also creates a subkey
  // yields two. rPGP produces both in one shot, so the subkey slot reuses the
  // primary fingerprint.
  DataObject result{GpgGenerateKeyResult{fingerprint}};
  if (s_params != nullptr)
    result.AppendObject(GpgGenerateKeyResult{fingerprint});
  data_object->Swap(std::move(result));
  return GFError{};
}

auto GenerateKeyRpgpImpl(OpenPGPContext& ctx,
                         const QSharedPointer<KeyGenerateInfo>& params,
                         const DataObjectPtr& data_object) -> GFError {
  return GenerateKeyWithSubkeyRpgpImpl(ctx, params, nullptr, data_object);
}

auto GenerateSubKeyRpgpImpl(OpenPGPContext& ctx, const GpgKeyPtr& key,
                            const QSharedPointer<KeyGenerateInfo>& params,
                            const DataObjectPtr& data_object) -> GFError {
  if (key == nullptr) {
    LOG_E() << "primary key is null";
    return RpgpError(GFErrorCode::kGENERAL);
  }

  auto key_db = ctx.KeyDatabase();
  if (key_db == nullptr) {
    LOG_E() << "key database is not initialized";
    return RpgpError(GFErrorCode::kGENERAL);
  }

  auto gf_key = key_db->GetKeyByIdentifier(key->Fingerprint());
  if (!gf_key) {
    LOG_E() << "failed to find key in database for fpr: " << key->Fingerprint();
    return RpgpError(GFErrorCode::kGENERAL);
  }

  if (!gf_key->metadata.has_secret) {
    LOG_E() << "cannot add subkey to a public key, primary key fpr: "
            << key->Fingerprint();
    return RpgpError(GFErrorCode::kUNSUPPORTED_OPERATION);
  }

  auto algo = params->GetAlgo().Id();

  // For hybrid key generation, the primary key algorithm string is appended
  // with the subkey algorithm string, separated by an underscore.
  if (params->SubAlgo().Id() != KeyGenerateInfo::kNoneAlgo.Id() &&
      !params->SubAlgo().Id().isEmpty()) {
    algo += "_" + params->SubAlgo().Id();
    LOG_D() << "hybrid subkey algo detected: " << algo;
  }

  Rust::GfrKeyConfig key_config;
  key_config.algo = KeyAlgoId2GfrKeyAlgo(algo);
  key_config.can_sign = params->IsAllowSign();
  key_config.can_encrypt = params->IsAllowEncr();
  key_config.can_auth = params->IsAllowAuth();
  key_config.has_passphrase = !params->IsNoPassPhrase();
  // A new subkey always adopts the existing primary key's format version.
  key_config.ver = Rust::GfrOpenPGPKeyVersion::Unknown;
  key_config.expiration_epoch_secs =
      params->IsNonExpired()
          ? 0
          : static_cast<uint64_t>(params->GetExpireTime().toSecsSinceEpoch());

  if (key_config.algo == Rust::GfrKeyAlgo::Unknown) {
    LOG_E() << "Unsupported subkey algorithm: " << params->GetAlgo().Id();
    return RpgpError(GFErrorCode::kUNSUPPORTED_ALGORITHM);
  }

  auto key_block_data = gf_key->blocks.secret_key;
  if (key_block_data.Empty()) {
    LOG_E() << "primary key block data is empty, primary key fpr: "
            << key->Fingerprint();
    return RpgpError(GFErrorCode::kGENERAL);
  }

  Rust::GfrBuffer key_block_buffer = {
      reinterpret_cast<const uint8_t*>(key_block_data.Data()),
      key_block_data.Size()};

  // Holds the armored secret key: zeroed so a failed call leaves nothing to
  // free, and freed (which wipes it) on every path below.
  Rust::GfrKeyGenerateResult kg_result;
  memset(&kg_result, 0, sizeof(kg_result));

  auto err = Rust::gfr_crypto_add_subkey(ctx.GetChannel(), key_block_buffer,
                                         key_config, FetchPasswordCallback,
                                         &kg_result);
  if (err != Rust::GfrStatus::Success) {
    Rust::gfr_crypto_free_key_generate_result(&kg_result);
    return FailKeyGeneration(err, "Adding subkey", data_object);
  }

  auto armored_s_key = GFBuffer(kg_result.secret_key);
  auto fingerprint = QString::fromUtf8(kg_result.fingerprint);
  Rust::gfr_crypto_free_key_generate_result(&kg_result);

  if (!StoreGeneratedKey(ctx, armored_s_key)) {
    LOG_E() << "failed to import generated subkey into database";
    data_object->Swap({GpgGenerateKeyResult{}});
    return RpgpError(GFErrorCode::kGENERAL);
  }

  data_object->Swap({GpgGenerateKeyResult{fingerprint}});
  return GFError{};
}

auto FilterKeyAlgoByKeyRpgpImpl(OpenPGPContext& ctx, const GpgKey& key,
                                const QList<KeyAlgo>& algos) -> QList<KeyAlgo> {
  auto key_ver = key.KeyVersion();
  QList<KeyAlgo> filtered_algos;

  if (key_ver == 0) {
    LOG_E() << "invalid primary key version: " << key_ver;
    return {};
  }

  for (const auto& algo : algos) {
    auto algo_id = algo.Id();

    if (algo_id == "none") {
      // "none" algorithm is always allowed, skip the version check.
      filtered_algos.prepend(algo);
      continue;
    }

    if (key_ver == 6) {
      // ED25519-LEGACY is not allowed for subkeys of v6 primary keys, because
      // it is a non-standard variant of Ed25519 and may cause compatibility
      // issues. It is only kept for backward compatibility with old keys, but
      // should not be used for new key generation.
      if (algo_id == "ed25519legacy") continue;
      filtered_algos.append(algo);
      continue;
    }

    // Post-quantum subkeys (Kyber KEM, ML-DSA, SLH-DSA) are offered only for
    // v6 primary keys. RFC 9980 §3.5 also allows an ML-KEM-768+X25519
    // encryption subkey on a v4 key, and the engine accepts one, but the UI
    // keeps PQC to v6. Drive this off the algorithm's intrinsic PQC trait
    // rather than an id list so new variants stay covered.
    if (algo.IsPostQuantum()) continue;

    // For other algorithms, there is no specific limitation based on primary
    // key version
    filtered_algos.append(algo);
  }

  return filtered_algos;
}

}  // namespace GpgFrontend