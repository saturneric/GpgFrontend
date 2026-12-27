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

#include "RustUtils.h"

#include <array>
#include <cstddef>

#include "core/function/GFKeyDatabase.h"
#include "core/function/SettingCatalog.h"
#include "core/function/rpgp/KeyStorage.h"

namespace GpgFrontend {

auto GF_CORE_EXPORT RustEngineVersion() -> QString {
  char* c_str = Rust::gfr_rust_engine_version();
  if (c_str == nullptr) {
    LOG_E() << "Failed to get Rust engine version.";
    return {};
  }

  auto version = QString::fromUtf8(c_str);
  Rust::gfr_crypto_free_string(c_str);
  return version;
}

void SetRpgpPasswordCacheTtl(uint64_t ttl_secs, uint64_t max_ttl_secs) {
  Rust::gfr_set_password_cache_ttl(ttl_secs, max_ttl_secs);
  LOG_I() << "applied rPGP password cache ttl:" << ttl_secs
          << "s, max ttl:" << max_ttl_secs << "s";
}

void ApplyRpgpPasswordCacheSettings(QSettings& settings) {
  const auto ttl = SettingItems::kPasswordCacheTtl.Read(settings);
  auto max_ttl = SettingItems::kPasswordCacheMaxTtl.Read(settings);
  if (max_ttl < ttl) {
    max_ttl = ttl;
    SettingItems::kPasswordCacheMaxTtl.Write(settings, max_ttl);
  }
  SetRpgpPasswordCacheTtl(static_cast<uint64_t>(ttl),
                          static_cast<uint64_t>(max_ttl));
}

auto RpgpArgon2ParamsOfProfile(const QString& profile) -> RpgpArgon2Params {
  // RFC 9106 section 4 names exactly two parameter choices; anything else,
  // including a token written by a newer version, falls back to the stronger
  // of the two rather than silently weakening the derivation.
  if (profile == kRpgpArgon2ProfileLowMemory) return {3, 4, 16};
  return {1, 4, 21};
}

void SetRpgpArgon2S2kParams(RpgpArgon2Params params) {
  Rust::gfr_set_argon2_s2k_params(params.t, params.p, params.m_enc);
  // Cast the octets: QDebug renders a quint8 as a character, not a number.
  LOG_I() << "applied rPGP argon2 s2k parameters: t="
          << static_cast<int>(params.t) << "p=" << static_cast<int>(params.p)
          << "m_enc=" << static_cast<int>(params.m_enc) << "("
          << (1ULL << params.m_enc) << "KiB)";
}

auto GF_CORE_EXPORT RustEngineBuildInfo() -> RpgpEngineInfo {
  RpgpEngineInfo info;

  char* c_str = Rust::gfr_rust_engine_build_info();
  if (c_str == nullptr) {
    LOG_E() << "Failed to get Rust engine build info.";
    return info;
  }

  auto raw = QString::fromUtf8(c_str);
  Rust::gfr_crypto_free_string(c_str);

  const auto lines = raw.split('\n', Qt::SkipEmptyParts);
  for (const auto& line : lines) {
    const auto sep = line.indexOf('\t');
    if (sep < 0) continue;

    const auto key = line.left(sep);
    const auto value = line.mid(sep + 1);

    if (key == "engine") {
      info.engine_version = value;
    } else if (key == "rustc") {
      info.rustc_version = value;
    } else if (key == "target") {
      info.target = value;
    } else if (key == "profile") {
      info.profile = value;
    } else if (key.startsWith("dep:")) {
      info.dependencies.append({key.mid(4), value});
    }
  }

  return info;
}

auto RustAbiLayoutMismatches() -> QStringList {
  struct Layout {
    const char* name;
    std::size_t size;
    std::size_t align;
  };
  // Every type rust/src/types.rs gives a C layout; the engine's own test
  // checks that its table names them all.
#define GF_RUST_ABI_LAYOUT(T) \
  Layout { #T, sizeof(Rust::T), alignof(Rust::T) }
  const std::array kLayouts{
      GF_RUST_ABI_LAYOUT(GfrStatus),
      GF_RUST_ABI_LAYOUT(GfrBuffer),
      GF_RUST_ABI_LAYOUT(GfrOpenPGPKeyVersion),
      GF_RUST_ABI_LAYOUT(GfrKeyAlgo),
      GF_RUST_ABI_LAYOUT(GfrSignMode),
      GF_RUST_ABI_LAYOUT(GfrRevocationCode),
      GF_RUST_ABI_LAYOUT(GfrKeyConfig),
      GF_RUST_ABI_LAYOUT(GfrKeyGenerateResult),
      GF_RUST_ABI_LAYOUT(GfrSubkeyMetadataC),
      GF_RUST_ABI_LAYOUT(GfrUserIdC),
      GF_RUST_ABI_LAYOUT(GfrKeyMetadataC),
      GF_RUST_ABI_LAYOUT(GfrSignatureStatus),
      GF_RUST_ABI_LAYOUT(GfrSignatureResultC),
      GF_RUST_ABI_LAYOUT(GfrRecipientStatus),
      GF_RUST_ABI_LAYOUT(GfrRecipientResultC),
      GF_RUST_ABI_LAYOUT(GfrInvalidRecipientC),
      GF_RUST_ABI_LAYOUT(GfrSignMetadataC),
      GF_RUST_ABI_LAYOUT(GfrEncryptMetadataC),
      GF_RUST_ABI_LAYOUT(GfrDecryptMetadataC),
      GF_RUST_ABI_LAYOUT(GfrVerifyMetadataC),
      GF_RUST_ABI_LAYOUT(GfrEncryptResultC),
      GF_RUST_ABI_LAYOUT(GfrDecryptResultC),
      GF_RUST_ABI_LAYOUT(GfrSignResultC),
      GF_RUST_ABI_LAYOUT(GfrVerifyResultC),
      GF_RUST_ABI_LAYOUT(GfrEncryptAndSignResultC),
      GF_RUST_ABI_LAYOUT(GfrDecryptAndVerifyResultC),
      GF_RUST_ABI_LAYOUT(GfrPassphraseState),
      GF_RUST_ABI_LAYOUT(GfrPasswordFetchStatus),
      GF_RUST_ABI_LAYOUT(GfrCardCode),
      GF_RUST_ABI_LAYOUT(GfrCardPrompt),
      GF_RUST_ABI_LAYOUT(GfrCardConnection),
      GF_RUST_ABI_LAYOUT(GfrCardHost),
      GF_RUST_ABI_LAYOUT(GfrKeypackProtection),
      GF_RUST_ABI_LAYOUT(GfrKeypackHeaderC),
      GF_RUST_ABI_LAYOUT(GfrKeypackWriteResultC),
      GF_RUST_ABI_LAYOUT(GfrKeypackKeyC),
      GF_RUST_ABI_LAYOUT(GfrPipeStore),
      GF_RUST_ABI_LAYOUT(GfrPipeAsk),
      GF_RUST_ABI_LAYOUT(GfrPipeHost),
  };
#undef GF_RUST_ABI_LAYOUT

  QStringList mismatches;
  for (const auto& layout : kLayouts) {
    uintptr_t size = 0;
    uintptr_t align = 0;
    if (!Rust::gfr_abi_type_layout(layout.name, &size, &align) ||
        size != layout.size || align != layout.align) {
      LOG_E() << "the engine header and the engine disagree on" << layout.name
              << "header size" << layout.size << "align" << layout.align
              << "engine size" << size << "align" << align;
      mismatches << QString::fromLatin1(layout.name);
    }
  }
  return mismatches;
}

auto KeyAlgoId2GfrKeyAlgo(const QString& algo_id) -> Rust::GfrKeyAlgo {
  if (algo_id == "ed25519") return Rust::GfrKeyAlgo::ED25519;
  if (algo_id == "cv25519") return Rust::GfrKeyAlgo::CV25519;
  if (algo_id == "nistp256") return Rust::GfrKeyAlgo::NISTP256;
  if (algo_id == "nistp384") return Rust::GfrKeyAlgo::NISTP384;
  if (algo_id == "nistp521") return Rust::GfrKeyAlgo::NISTP521;
  if (algo_id == "brainpoolp256r1") return Rust::GfrKeyAlgo::BRAINPOOLP256;
  if (algo_id == "brainpoolp384r1") return Rust::GfrKeyAlgo::BRAINPOOLP384;
  if (algo_id == "brainpoolp512r1") return Rust::GfrKeyAlgo::BRAINPOOLP512;
  if (algo_id == "rsa2048") return Rust::GfrKeyAlgo::RSA2048;
  if (algo_id == "rsa3072") return Rust::GfrKeyAlgo::RSA3072;
  if (algo_id == "rsa4096") return Rust::GfrKeyAlgo::RSA4096;
  if (algo_id == "secp256k1") return Rust::GfrKeyAlgo::SECP256K1;
  if (algo_id == "ed448") return Rust::GfrKeyAlgo::ED448;
  if (algo_id == "x448") return Rust::GfrKeyAlgo::X448;
  if (algo_id == "rsa") return Rust::GfrKeyAlgo::RSA2048;
  if (algo_id == "dsa1024") return Rust::GfrKeyAlgo::DSA1024;
  if (algo_id == "dsa2048") return Rust::GfrKeyAlgo::DSA2048;
  if (algo_id == "dsa3072") return Rust::GfrKeyAlgo::DSA3072;
  if (algo_id == "dsa") return Rust::GfrKeyAlgo::DSA2048;
  if (algo_id == "ed25519legacy") return Rust::GfrKeyAlgo::ED25519LEGACY;
  if (algo_id == "kyber768_cv25519") return Rust::GfrKeyAlgo::KYBER768X25519;
  if (algo_id == "kyber1024_x448") return Rust::GfrKeyAlgo::KYBER1024X448;
  if (algo_id == "ky768_cv25519") return Rust::GfrKeyAlgo::KYBER768X25519;
  if (algo_id == "ky1024_x448") return Rust::GfrKeyAlgo::KYBER1024X448;
  if (algo_id == "mldsa65_ed25519") return Rust::GfrKeyAlgo::MLDSA65ED25519;
  if (algo_id == "mldsa87_ed448") return Rust::GfrKeyAlgo::MLDSA87ED448;
  if (algo_id == "slhdsashake128s") return Rust::GfrKeyAlgo::SLHDSASHAKE128S;
  if (algo_id == "slhdsashake128f") return Rust::GfrKeyAlgo::SLHDSASHAKE128F;
  if (algo_id == "slhdsashake256s") return Rust::GfrKeyAlgo::SLHDSASHAKE256S;

  LOG_W() << "Unknown key algo id: " << algo_id;
  return Rust::GfrKeyAlgo::Unknown;
}

auto KeyVersion2GfrKeyVersion(int version) -> Rust::GfrOpenPGPKeyVersion {
  switch (version) {
    case 4:
      return Rust::GfrOpenPGPKeyVersion::V4;
    case 5:
      return Rust::GfrOpenPGPKeyVersion::V5;
    case 6:
      return Rust::GfrOpenPGPKeyVersion::V6;
    default:
      return Rust::GfrOpenPGPKeyVersion::Unknown;
  }
}

auto DetectKeyVersionByRpgp(const GFBuffer& key_block) -> int {
  if (key_block.Empty()) return 0;

  auto ver = Rust::GfrOpenPGPKeyVersion::Unknown;
  const auto buffer = AsRustBuffer(key_block);

  auto err = Rust::gfr_crypto_detect_key_version(buffer, &ver);
  if (err != Rust::GfrStatus::Success) {
    LOG_W() << "rust ffi detect_key_version failed: " << static_cast<int>(err);
    return 0;
  }

  // the enum discriminants are the wire version octets, so this is the
  // identity mapping; Unknown is 0, which is what callers read as "no answer".
  return static_cast<int>(ver);
}

auto RevocationCertificateTarget(const GFBuffer& rev_cert) -> QString {
  if (rev_cert.Empty()) return {};
  const auto buffer = AsRustBuffer(rev_cert);
  char* out = nullptr;
  if (Rust::gfr_crypto_extract_rev_cert_target_fpr(buffer, &out) !=
          Rust::GfrStatus::Success ||
      out == nullptr) {
    return {};
  }
  const auto target = QString::fromUtf8(out).toUpper();
  Rust::gfr_crypto_free_string(out);
  return target;
}

auto FilterRequestedPublicKeys(const GFBuffer& key_block,
                               const QStringList& wanted, int* dropped)
    -> GFBuffer {
  if (dropped != nullptr) *dropped = 0;
  if (key_block.Empty() || wanted.isEmpty()) return {};

  const auto wanted_utf8 = wanted.join('\n').toUtf8();
  const auto block = AsRustBuffer(key_block);
  Rust::GfrBuffer ids = {
      reinterpret_cast<const uint8_t*>(wanted_utf8.constData()),
      static_cast<uintptr_t>(wanted_utf8.size()),
  };

  char* out = nullptr;
  uintptr_t left_out = 0;
  const auto err =
      Rust::gfr_crypto_filter_public_keys(block, ids, &out, &left_out);
  if (err != Rust::GfrStatus::Success) {
    LOG_W() << "rust ffi filter_public_keys failed: " << static_cast<int>(err);
    return {};
  }
  if (dropped != nullptr) *dropped = static_cast<int>(left_out);
  if (out == nullptr) return {};

  GFBuffer kept{QByteArray(out)};
  Rust::gfr_crypto_free_string(out);
  return kept;
}

namespace {

// One PKESK recipient as the packet spelled it, before anything is looked up.
struct SniffedRecipient {
  QString key_id;
  QString pub_algo;
};

// The shared half of the two public sniffing entry points: run the packet
// parse and copy the results out of Rust-owned memory. Kept in one place so
// the FFI ownership rules are stated once rather than at every call site.
auto SniffRecipientsRaw(const GFBuffer& in_buffer) -> QList<SniffedRecipient> {
  // Nothing to sniff, and no pointer to hand the engine for it.
  if (in_buffer.Empty()) return {};

  Rust::GfrRecipientResultC* out_recipients = nullptr;
  size_t recipient_count = 0;
  auto err = Rust::gfr_crypto_get_recipients(
      reinterpret_cast<const uint8_t*>(in_buffer.Data()), in_buffer.Size(),
      &out_recipients, &recipient_count);

  // The engine reports a message without recipients as invalid data. Every
  // signed or password-only message, plain text and key sniffed lands there,
  // and the SDK sniffs whatever a module asks it to, so it is not an error.
  if (err == Rust::GfrStatus::ErrorInvalidData) {
    LOG_D() << "no recipients to sniff";
    return {};
  }
  if (err != Rust::GfrStatus::Success || out_recipients == nullptr) {
    LOG_E() << "Rust FFI get_recipients failed.";
    return {};
  }

  QList<SniffedRecipient> sniffed;
  for (size_t i = 0; i < recipient_count; ++i) {
    const auto& rec = out_recipients[i];
    sniffed.push_back(SniffedRecipient{
        QString::fromUtf8(rec.key_id).toUpper(),
        QString::fromUtf8(rec.pub_algo),
    });
  }

  // The recipient array (and its per-entry key_id/pub_algo C strings) is heap
  // owned by the Rust engine; free it through the dedicated FFI routine.
  Rust::gfr_crypto_free_recipients(out_recipients, recipient_count);

  return sniffed;
}

}  // namespace

auto SniffSignerIssuers(const GFBuffer& in_buffer) -> QStringList {
  if (in_buffer.Empty()) return {};

  char* out = nullptr;
  auto err = Rust::gfr_crypto_get_signature_issuers(
      reinterpret_cast<const uint8_t*>(in_buffer.Data()), in_buffer.Size(),
      &out);
  if (err != Rust::GfrStatus::Success || out == nullptr) {
    LOG_E() << "Rust FFI get_signature_issuers failed.";
    return {};
  }
  const auto joined = QString::fromUtf8(out);
  Rust::gfr_crypto_free_string(out);
  return joined.split('\n', Qt::SkipEmptyParts);
}

auto SniffRecipientKeyIds(const GFBuffer& in_buffer) -> QStringList {
  if (in_buffer.Empty()) return {};

  QStringList key_ids;
  for (const auto& rec : SniffRecipientsRaw(in_buffer)) {
    key_ids.append(rec.key_id);
  }
  return key_ids;
}

auto GF_CORE_EXPORT GfrKeyAlgo2KeyAlgoName(Rust::GfrKeyAlgo algo) -> QString {
  switch (algo) {
    case Rust::GfrKeyAlgo::ED25519:
      return "ED25519";
    case Rust::GfrKeyAlgo::CV25519:
      return "CV25519";
    case Rust::GfrKeyAlgo::NISTP256:
      return "NIST P-256";
    case Rust::GfrKeyAlgo::NISTP384:
      return "NIST P-384";
    case Rust::GfrKeyAlgo::NISTP521:
      return "NIST P-521";
    case Rust::GfrKeyAlgo::RSA2048:
      return "RSA 2048";
    case Rust::GfrKeyAlgo::RSA3072:
      return "RSA 3072";
    case Rust::GfrKeyAlgo::RSA4096:
      return "RSA 4096";
    case Rust::GfrKeyAlgo::BRAINPOOLP256:
      return "Brainpool P-256";
    case Rust::GfrKeyAlgo::BRAINPOOLP384:
      return "Brainpool P-384";
    case Rust::GfrKeyAlgo::BRAINPOOLP512:
      return "Brainpool P-512";
    case Rust::GfrKeyAlgo::ED448:
      return "ED448";
    case Rust::GfrKeyAlgo::X448:
      return "X448";
    case Rust::GfrKeyAlgo::SECP256K1:
      return "SECP256K1";
    case Rust::GfrKeyAlgo::DSA1024:
      return "DSA 1024";
    case Rust::GfrKeyAlgo::DSA2048:
      return "DSA 2048";
    case Rust::GfrKeyAlgo::DSA3072:
      return "DSA 3072";
    case Rust::GfrKeyAlgo::ED25519LEGACY:
      return "ED25519";
    case Rust::GfrKeyAlgo::KYBER768X25519:
      return "Kyber768_X25519";
    case Rust::GfrKeyAlgo::KYBER1024X448:
      return "Kyber1024_X448";
    case Rust::GfrKeyAlgo::MLDSA65ED25519:
      return "ML-DSA-65_ED25519";
    case Rust::GfrKeyAlgo::MLDSA87ED448:
      return "ML-DSA-87_ED448";
    case Rust::GfrKeyAlgo::SLHDSASHAKE128S:
      return "SLH-DSA-SHAKE-128S";
    case Rust::GfrKeyAlgo::SLHDSASHAKE128F:
      return "SLH-DSA-SHAKE-128F";
    case Rust::GfrKeyAlgo::SLHDSASHAKE256S:
      return "SLH-DSA-SHAKE-256S";
    default:
      return "Unknown";
  }
}

auto GfrKeyAlgo2KeyAlgoId(Rust::GfrKeyAlgo algo) -> QString {
  switch (algo) {
    case Rust::GfrKeyAlgo::ED25519:
    case Rust::GfrKeyAlgo::ED25519LEGACY:
      return "ed25519";
    case Rust::GfrKeyAlgo::CV25519:
      return "cv25519";
    case Rust::GfrKeyAlgo::NISTP256:
      return "nistp256";
    case Rust::GfrKeyAlgo::NISTP384:
      return "nistp384";
    case Rust::GfrKeyAlgo::NISTP521:
      return "nistp521";
    case Rust::GfrKeyAlgo::RSA2048:
      return "rsa2048";
    case Rust::GfrKeyAlgo::RSA3072:
      return "rsa3072";
    case Rust::GfrKeyAlgo::RSA4096:
      return "rsa4096";
    case Rust::GfrKeyAlgo::BRAINPOOLP256:
      return "brainpoolp256r1";
    case Rust::GfrKeyAlgo::BRAINPOOLP384:
      return "brainpoolp384r1";
    case Rust::GfrKeyAlgo::BRAINPOOLP512:
      return "brainpoolp512r1";
    case Rust::GfrKeyAlgo::ED448:
      return "ed448";
    case Rust::GfrKeyAlgo::X448:
      return "x448";
    case Rust::GfrKeyAlgo::SECP256K1:
      return "secp256k1";
    case Rust::GfrKeyAlgo::DSA1024:
      return "dsa1024";
    case Rust::GfrKeyAlgo::DSA2048:
      return "dsa2048";
    case Rust::GfrKeyAlgo::DSA3072:
      return "dsa3072";
    case Rust::GfrKeyAlgo::KYBER768X25519:
      return "ky768_cv25519";
    case Rust::GfrKeyAlgo::KYBER1024X448:
      return "kyber1024_x448";
    case Rust::GfrKeyAlgo::MLDSA65ED25519:
      return "mldsa65_ed25519";
    case Rust::GfrKeyAlgo::MLDSA87ED448:
      return "mldsa87_ed448";
    case Rust::GfrKeyAlgo::SLHDSASHAKE128S:
      return "slhdsashake128s";
    case Rust::GfrKeyAlgo::SLHDSASHAKE128F:
      return "slhdsashake128f";
    case Rust::GfrKeyAlgo::SLHDSASHAKE256S:
      return "slhdsashake256s";
    default:
      return {};
  }
}

auto SniffRecipients(GFKeyDatabase& key_db, const GFBuffer& in_buffer)
    -> QList<GFRecipient> {
  QList<GFRecipient> recipients;
  for (const auto& rec : SniffRecipientsRaw(in_buffer)) {
    auto recipient = GFRecipient{rec.key_id, rec.pub_algo};

    // No usable secret key for this recipient: NO_SECKEY, as GnuPG reports.
    auto gf_key = GetKeyByKeyIdsForDecryption(key_db, {recipient.key_id});
    recipient.status =
        !gf_key ? GFError{GFErrorCode::kNO_SECRET_KEY, GFErrorOrigin::kRPGP, 0}
                : GFError{};

    recipients.push_back(recipient);
  }
  return recipients;
}

auto InspectOpenPGPData(const GFBuffer& in_buffer) -> QByteArray {
  const auto buffer = AsRustBuffer(in_buffer);

  char* out_json = nullptr;
  auto err = Rust::gfr_pgp_inspect(buffer, &out_json);
  if (err != Rust::GfrStatus::Success || out_json == nullptr) {
    LOG_E() << "rust ffi pgp_inspect failed: " << static_cast<int>(err);
    return {};
  }

  auto json = QByteArray(out_json);
  Rust::gfr_crypto_free_string(out_json);
  return json;
}

auto IsPasswordOnlyMessage(const GFBuffer& in_buffer) -> bool {
  const auto buffer = AsRustBuffer(in_buffer);

  bool password_only = false;
  auto err = Rust::gfr_crypto_is_password_only_message(buffer, &password_only);
  return err == Rust::GfrStatus::Success && password_only;
}

auto TakesPassword(const GFBuffer& in_buffer) -> bool {
  return Rust::gfr_crypto_takes_password(AsRustBuffer(in_buffer));
}

auto GetArmoredKeyBlocksForKeys(GFKeyDatabase& key_db,
                                const QStringList& key_ids, bool secret)
    -> QList<GFBuffer> {
  QList<GFBuffer> key_blocks;

  for (const auto& key_id : key_ids) {
    auto key_block = key_db.GetKeyBlocks(key_id);
    if (!key_block) {
      LOG_E() << "failed to get key block for fpr: " << key_id;
      continue;
    }

    if (secret && key_block->secret_key.Empty()) {
      LOG_W() << "requested secret key export, but secret key block is empty "
                 "for fpr: "
              << key_id;
      continue;
    }

    if (!secret && key_block->public_key.Empty()) {
      if (key_block->secret_key.Empty()) {
        LOG_W() << "requested public key export, but public key block is empty "
                   "for fpr: "
                << key_id;
        continue;
      }

      auto secret_key_block = key_block->secret_key;
      char* public_key = nullptr;

      const auto key_block_buffer = AsRustBuffer(secret_key_block);

      auto err =
          Rust::gfr_crypto_extract_public_key(key_block_buffer, &public_key);

      if (err != Rust::GfrStatus::Success) {
        LOG_E() << "gfr_crypto_extract_public_key error, code: "
                << static_cast<int>(err) << ", fpr: " << key_id;
        continue;
      }

      auto public_key_qs = GFBuffer(public_key);
      key_blocks.push_back(public_key_qs);
      Rust::gfr_crypto_free_string(public_key);
      continue;
    }

    key_blocks.push_back(
        (secret ? key_block->secret_key : key_block->public_key));
  }

  return key_blocks;
}

}  // namespace GpgFrontend
