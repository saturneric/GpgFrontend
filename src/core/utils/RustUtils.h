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

#include "core/model/GFBuffer.h"
#include "core/typedef/CoreTypedef.h"

namespace GpgFrontend {

/**
 * @brief Configure the rPGP passphrase cache timeouts (in seconds) and apply
 * them immediately to the running engine.
 *
 * Declared unconditionally so it is callable from targets (e.g. the UI) that
 * are not compiled with HAS_RUST_SUPPORT.
 *
 * @param ttl_secs sliding idle window, renewed on each cache hit; a value of 0
 * leaves the engine's current timeouts untouched
 * @param max_ttl_secs absolute cap measured from first entry; clamped up to at
 * least @p ttl_secs
 */
void GF_CORE_EXPORT SetRpgpPasswordCacheTtl(uint64_t ttl_secs,
                                            uint64_t max_ttl_secs);

/**
 * @brief Put the stored rPGP passphrase cache times into effect.
 *
 * The longest a passphrase stays is never shorter than how long it stays
 * unused: a stored maximum below the idle time is raised to it, in @p settings
 * too, so what is stored is what the engine does. Used at start and by both
 * settings pages.
 *
 * @param settings the profile's settings, read and possibly written
 */
void GF_CORE_EXPORT ApplyRpgpPasswordCacheSettings(QSettings& settings);

/**
 * @brief Argon2id String-to-Key parameters for passphrase (symmetric)
 * encryption, as RFC 9580 section 3.7.1.4 encodes them.
 */
struct RpgpArgon2Params {
  quint8 t;      ///< number of passes
  quint8 p;      ///< degree of parallelism
  quint8 m_enc;  ///< exponent of the memory size in KiB (memory is 2^m_enc KiB)
};

/// RFC 9106 section 4 first recommendation: t=1, p=4, 2 GiB. The default.
inline constexpr auto kRpgpArgon2ProfileHighMemory = "high_memory";

/// RFC 9106 section 4 second recommendation: t=3, p=4, 64 MiB.
inline constexpr auto kRpgpArgon2ProfileLowMemory = "low_memory";

/**
 * @brief Resolve a stored profile token to its Argon2id parameters.
 *
 * The single mapping from token to octets, shared by the startup path and the
 * settings page so the two can never disagree.
 *
 * @param profile one of the kRpgpArgon2Profile* tokens; anything else, an empty
 * string included, resolves to the high-memory default
 */
auto GF_CORE_EXPORT RpgpArgon2ParamsOfProfile(const QString& profile)
    -> RpgpArgon2Params;

/**
 * @brief Configure the Argon2id S2K parameters the rPGP engine uses when
 * encrypting with a passphrase, and apply them immediately.
 *
 * Only affects messages created from now on; a message already made carries the
 * parameters it was made with. Declared unconditionally.
 *
 * @param params parameters to install; a triple the engine would reject leaves
 * the current ones in place
 */
void GF_CORE_EXPORT SetRpgpArgon2S2kParams(RpgpArgon2Params params);

/**
 * @brief Build-time details of the embedded Rust (rPGP) engine, suitable for
 * display in the About dialog.
 */
struct RpgpEngineInfo {
  QString engine_version;  ///< Rust engine crate (gf-rust) version
  QString rustc_version;   ///< Compiler used to build the engine
  QString target;          ///< Target triple the engine was built for
  QString profile;         ///< Cargo build profile (e.g. "release")

  /// Key dependency versions as (crate name, version) pairs, in display order.
  QList<QPair<QString, QString>> dependencies;
};

/**
 * @brief Return build-time details of the embedded Rust engine.
 *
 * Declared unconditionally so it is callable from targets (e.g. the UI) that
 * are not compiled with HAS_RUST_SUPPORT.
 */
auto GF_CORE_EXPORT RustEngineBuildInfo() -> RpgpEngineInfo;

/**
 * @brief The types of the generated engine header (core/GFCoreRust.h) whose
 * size or alignment is not what the linked engine gives them.
 *
 * The header is generated at build time, so a build tree can link an engine
 * built from other sources than the header it compiled against; every result
 * struct handed across would then be read at the wrong offsets. A type the
 * engine does not know at all is listed as well. Declared unconditionally.
 *
 * @return the header names of the types that disagree; empty when all agree
 */
auto GF_CORE_EXPORT RustAbiLayoutMismatches() -> QStringList;

/**
 * @brief Report the OpenPGP packet version of the primary key in an armored
 * key block, using the Rust engine's parser.
 *
 * The inverse direction of KeyVersion2GfrKeyVersion(): it exists so engines
 * that cannot report a key version themselves (GPGME) can borrow rPGP's
 * parser.
 *
 * Declared unconditionally so it is callable from targets that are not
 * compiled with HAS_RUST_SUPPORT.
 *
 * @param key_block armored key block; only the first armor block is inspected.
 * Must be armored ASCII, not a binary export — the Rust side requires valid
 * UTF-8.
 * @return 4, 5 (LibrePGP) or 6; 0 if the block cannot be parsed or carries a
 * version the engine does not model (v2/v3)
 */
auto GF_CORE_EXPORT DetectKeyVersionByRpgp(const GFBuffer& key_block) -> int;

/**
 * @brief Keep only the certificates in @p key_block whose primary key is one
 * of @p wanted.
 *
 * @p wanted holds full fingerprints or 16-hex-digit key IDs; shorter IDs never
 * match. Used on what a key server sends back, which may be any keys at all.
 * Declared unconditionally.
 *
 * @param key_block armored key material
 * @param wanted identifiers the caller asked for
 * @param dropped set to how many certificates were left out, when given
 * @return the kept certificates, armored; empty when none matched or the
 * block could not be read
 */
auto GF_CORE_EXPORT FilterRequestedPublicKeys(const GFBuffer& key_block,
                                              const QStringList& wanted,
                                              int* dropped = nullptr)
    -> GFBuffer;

/**
 * @brief The key a revocation certificate revokes: its fingerprint, or its
 * key ID when the certificate names only that; upper-cased, empty when
 * @p rev_cert is not a key revocation certificate.
 *
 * Read with rPGP whichever engine imports it. Declared unconditionally.
 */
auto GF_CORE_EXPORT RevocationCertificateTarget(const GFBuffer& rev_cert)
    -> QString;

/**
 * @brief Extract the recipient key IDs of an encrypted buffer.
 *
 * Reads only the PKESK packets of the OpenPGP envelope, so it answers who the
 * message was encrypted to without recovering a session key or touching any
 * key database. A v3 PKESK names the key by its 8-byte key ID, a v6 PKESK by
 * the full fingerprint; both are returned upper-cased, exactly as the packet
 * spelled them.
 *
 * An all-zero identifier is a deliberately anonymous recipient
 * (`--hidden-recipient`) and is returned as-is: it is unidentifiable, which is
 * not the same as absent.
 *
 * Declared unconditionally so it is callable from targets that are not
 * compiled with HAS_RUST_SUPPORT.
 *
 * @param in_buffer encrypted data buffer to analyse
 * @return one identifier per PKESK packet, in the order they appear
 */
auto GF_CORE_EXPORT SniffRecipientKeyIds(const GFBuffer& in_buffer)
    -> QStringList;

/**
 * @brief Who signed @p in_buffer, without verifying anything.
 *
 * The issuer each signature names: an upper-cased fingerprint, or a key ID
 * when the signature carries no fingerprint. A detached signature, a signed or
 * cleartext-signed message, armored or binary, and one cut short all work, so
 * a caller can learn the signer from the head of a message before deciding
 * whether verifying it is worth reading the rest.
 *
 * Declared unconditionally, like SniffRecipientKeyIds; empty when the Rust
 * engine is not built in.
 *
 * @return one identifier per signer, in order, without repeats; empty when
 * nothing names a signer
 */
auto GF_CORE_EXPORT SniffSignerIssuers(const GFBuffer& in_buffer)
    -> QStringList;

/**
 * @brief Whether @p in_buffer is an encrypted message only a password opens.
 *
 * Armored or binary: one or more password (SKESK) packets and no public-key
 * (PKESK) one, read with rPGP whichever engine is in use. Nothing is
 * decrypted. False for anything else, and without the Rust engine.
 */
auto GF_CORE_EXPORT IsPasswordOnlyMessage(const GFBuffer& in_buffer) -> bool;

/**
 * @brief Whether a password is one of the ways to open the encrypted message
 * @p in_buffer, of which the start is enough. Nothing is decrypted.
 */
auto GF_CORE_EXPORT TakesPassword(const GFBuffer& in_buffer) -> bool;

/**
 * @brief Describe the packet structure of an OpenPGP blob as JSON.
 *
 * Accepts anything: armored or binary, message, detached signature,
 * certificate or cleartext-signed text. Encrypted payloads are never
 * decrypted; compressed payloads are recursed into. Input that is not OpenPGP
 * at all is not an error: the document says so in its `errors` array.
 *
 * @param in_buffer the data to inspect
 * @return a UTF-8 JSON document, or an empty array when the engine is absent
 */
auto GF_CORE_EXPORT InspectOpenPGPData(const GFBuffer& in_buffer) -> QByteArray;

}  // namespace GpgFrontend

#ifdef HAS_RUST_SUPPORT

#include <cstring>

#include "core/GFCoreRust.h"
#include "core/function/GFKeyDatabase.h"
#include "core/typedef/GFTypedef.h"

namespace GpgFrontend {

/**
 * @brief View @p buffer as a Rust::GfrBuffer for an FFI call.
 *
 * The view borrows: @p buffer must outlive every use of it.
 */
inline auto AsRustBuffer(const GFBuffer& buffer) -> Rust::GfrBuffer {
  return {reinterpret_cast<const uint8_t*>(buffer.Data()),
          static_cast<uintptr_t>(buffer.Size())};
}

/**
 * @brief An engine result struct, zeroed for the engine to fill and handed to
 * @p Free when it goes out of scope, so every path frees (and wipes) it.
 *
 * @tparam T the result struct, e.g. Rust::GfrEncryptResultC
 * @tparam Free its free function, e.g. Rust::gfr_crypto_free_encrypt_result,
 * which must accept a struct the engine never filled
 */
template <typename T, void (*Free)(T*)>
class RustResult {
 public:
  RustResult() { std::memset(&value_, 0, sizeof(value_)); }
  ~RustResult() { Free(&value_); }

  RustResult(const RustResult&) = delete;
  auto operator=(const RustResult&) -> RustResult& = delete;
  RustResult(RustResult&&) = delete;
  auto operator=(RustResult&&) -> RustResult& = delete;

  /// Where the engine writes its result.
  auto Out() -> T* { return &value_; }

  auto operator*() -> T& { return value_; }
  auto operator->() -> T* { return &value_; }

 private:
  T value_;
};

using RustEncryptResult =
    RustResult<Rust::GfrEncryptResultC, Rust::gfr_crypto_free_encrypt_result>;
using RustDecryptResult =
    RustResult<Rust::GfrDecryptResultC, Rust::gfr_crypto_free_decrypt_result>;
using RustSignResult =
    RustResult<Rust::GfrSignResultC, Rust::gfr_crypto_free_sign_result>;
using RustVerifyResult =
    RustResult<Rust::GfrVerifyResultC, Rust::gfr_crypto_free_verify_result>;
using RustEncryptAndSignResult =
    RustResult<Rust::GfrEncryptAndSignResultC,
               Rust::gfr_crypto_free_encrypt_and_sign_result>;
using RustDecryptAndVerifyResult =
    RustResult<Rust::GfrDecryptAndVerifyResultC,
               Rust::gfr_crypto_free_decrypt_and_verify_result>;
using RustKeyGenerateResult =
    RustResult<Rust::GfrKeyGenerateResult,
               Rust::gfr_crypto_free_key_generate_result>;

/**
 * @brief Return the version string of the embedded Rust crypto engine.
 * @return Rust engine version string
 */
auto GF_CORE_EXPORT RustEngineVersion() -> QString;

/**
 * @brief Convert an algorithm identifier string to the corresponding Rust
 * GfrKeyAlgo enum value.
 *
 * @param algo_id algorithm identifier string (e.g. "Ed25519")
 * @return corresponding Rust::GfrKeyAlgo enum value
 */
auto GF_CORE_EXPORT KeyAlgoId2GfrKeyAlgo(const QString& algo_id)
    -> Rust::GfrKeyAlgo;

/**
 * @brief Convert a key format version integer to the Rust GfrOpenPGPKeyVersion
 * enum value.
 *
 * @param version key version (4 or 6); any other value maps to Unknown,
 * letting the engine pick its default.
 * @return corresponding Rust::GfrOpenPGPKeyVersion enum value
 */
auto GF_CORE_EXPORT KeyVersion2GfrKeyVersion(int version)
    -> Rust::GfrOpenPGPKeyVersion;

/**
 * @brief Convert a Rust GfrKeyAlgo enum value to a human-readable algorithm
 * name.
 *
 * @param algo GfrKeyAlgo enum value
 * @return human-readable algorithm name string
 */
auto GF_CORE_EXPORT GfrKeyAlgo2KeyAlgoName(Rust::GfrKeyAlgo algo) -> QString;

/**
 * @brief The canonical KeyAlgo id of a Rust GfrKeyAlgo value, the inverse of
 * KeyAlgoId2GfrKeyAlgo(): a hybrid joins its algorithm and component ids
 * ("ky768_cv25519"). Resolve it with KeyGenerateInfo::SearchKeyAlgoByAlgoId().
 *
 * @param algo GfrKeyAlgo enum value
 * @return the id, or an empty string for an unknown value
 */
auto GF_CORE_EXPORT GfrKeyAlgo2KeyAlgoId(Rust::GfrKeyAlgo algo) -> QString;

/**
 * @brief Analyse an encrypted buffer to identify the intended recipients.
 *
 * Uses the Rust engine to parse recipient key IDs from @p in_buffer and
 * look them up in @p key_db.
 *
 * Each recipient carries kNO_SECRET_KEY when @p key_db holds no secret key
 * that can decrypt for it, and no error otherwise.
 *
 * @param key_db key database to resolve recipient key IDs against
 * @param in_buffer encrypted data buffer to analyse
 * @return one GFRecipient per PKESK packet, in order; empty for an empty
 * buffer or one the engine cannot parse
 */
auto GF_CORE_EXPORT SniffRecipients(GFKeyDatabase& key_db,
                                    const GFBuffer& in_buffer)
    -> QList<GFRecipient>;

/**
 * @brief Retrieve armored key blocks for the given key IDs.
 *
 * @param key_db key database to look up keys in
 * @param key_ids list of key IDs to retrieve
 * @param secret if true, include secret key material; otherwise return only
 * public keys
 * @return list of armored key blocks (one per found key)
 */
auto GF_CORE_EXPORT GetArmoredKeyBlocksForKeys(GFKeyDatabase& key_db,
                                               const QStringList& key_ids,
                                               bool secret) -> QList<GFBuffer>;

}  // namespace GpgFrontend

#endif  // HAS_RUST_SUPPORT
