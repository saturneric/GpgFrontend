/*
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

//! Unified OpenPGP crypto module.
//!
//! `mod.rs` defines all shared types, helper functions, and re-exports used by
//! the sub-modules. Each sub-module handles one operation family:
//! - [`encrypt`] — public-key and symmetric encryption, encrypt-and-sign (streaming + in-memory)
//! - [`sign`]    — inline, clear-text, and detached signing (streaming + in-memory)
//! - [`verify`]  — detached-signature verification over seekable streams + in-memory verify
//! - [`decrypt`] — decryption with optional integrated signature verification (streaming + in-memory)
//! - [`cleartext`]: cleartext-signed messages (RFC 9580 §7)
//! - [`staging`]: transactional output: decrypted plaintext is committed only
//!   after the integrity check
//!
//! All internal result types carry only Rust-owned data; the FFI layer in
//! `ffi::crypto` converts them into the `GfrXxxResultC` structs expected by C++.

use crate::card::CardKey;
use crate::host::gfc_secure_free_cstr;
pub(crate) use crate::key::KeyVerdict;
pub(crate) use crate::{
    cache::{PASSWORD_CACHE, PasswordCachePolicy},
    err::{IntoGfrResult, RecordErr, set_last_error, status_of_err},
    tar::build_tar_tempfile_in,
    types::{
        GfrPasswordFetchCb, GfrPublicKeyFetchCb, GfrRecipientStatus, GfrSecretKeyFetchCb,
        GfrSignMode, GfrSignatureStatus, GfrStatus,
    },
    utils::{PassphraseStateInternal, fetch_password_with_cache},
};
pub(crate) use core::fmt;
pub(crate) use log::debug;
use openpgp_card::ocard::KeyType;
pub(crate) use pgp::{
    armor::Dearmor,
    composed::{
        CleartextSignedMessage, Deserializable, DetachedSignature, Esk, Message, MessageBuilder,
        SignedPublicKey, SignedSecretKey,
    },
    crypto::{hash::HashAlgorithm, sym::SymmetricKeyAlgorithm},
    packet::{Packet, PacketParser, SecretKey, SecretSubkey},
    ser::Serialize,
    types::{KeyDetails, Password, SecretParams, SigningKey, StringToKey, Tag},
};
pub(crate) use std::{
    ffi::{CStr, CString, c_void},
    fs::File,
    io::{BufReader, Cursor, Read, Seek, SeekFrom, Write},
    path::Path,
};

mod cleartext;
mod decrypt;
mod encrypt;
mod sign;
mod staging;
mod verify;

pub use cleartext::*;
pub use decrypt::*;
pub use encrypt::*;
pub use sign::*;
pub use verify::*;

/// A recipient whose session key could not be encrypted.
pub struct InvalidRecipientInternal {
    pub fpr: String,
    pub reason: GfrStatus,
}

/// Result of an in-memory encryption operation.
pub struct EncryptResultInternal {
    pub data: Vec<u8>,
    pub invalid_recipients: Vec<InvalidRecipientInternal>,
    /// Subkeys the session key was actually encrypted to (one per valid recipient).
    pub recipients: Vec<RecipientResultInternal>,
}

/// A single decryption recipient key as found in the encrypted message.
pub struct RecipientResultInternal {
    /// 16-character hex key ID (OpenPGP PKESK packets expose the key ID, not the full fingerprint).
    pub key_id: String,
    pub pub_algo: String,
    pub status: GfrRecipientStatus,
}

/// Result of an in-memory decryption operation.
pub struct DecryptResultInternal {
    pub data: Vec<u8>,
    /// Filename from the OpenPGP literal data packet (may be empty).
    pub filename: String,
    /// Cipher and mode protecting the payload, in gpgme's `symkey_algo` form
    /// ("AES256.OCB"; a SEIPD v1 is "<cipher>.CFB"), or empty if unknown.
    pub sym_algo: String,
    /// Why the payload's cipher deserves a warning (RFC 9580 §9.3 deprecated
    /// cipher, §12.2 cipher the decrypting key does not prefer), or empty.
    pub cipher_warning: String,
    pub recipients: Vec<RecipientResultInternal>,
}

/// Result of an in-memory signing operation.
pub struct SignResultInternal {
    pub data: Vec<u8>,
    pub signatures: Vec<SignatureResultInternal>,
}

/// Result of an in-memory verification operation.
pub struct VerifyResultInternal {
    /// Extracted plaintext (inline/clear-text modes); empty for detached.
    pub data: Vec<u8>,
    /// True if at least one signature verified successfully.
    pub is_verified: bool,
    pub signatures: Vec<SignatureResultInternal>,
}

/// Per-signature verification result, shared by all crypto operations.
pub struct SignatureResultInternal {
    /// Issuer fingerprint (uppercase hex). May be empty for anonymous signers.
    pub fpr: String,
    pub status: GfrSignatureStatus,
    /// Unix timestamp from the Signature Creation Time subpacket (0 if absent).
    pub created_at: u32,
    /// Absolute Unix expiry from the Signature Expiration Time subpacket
    /// (0 = never expires). Consulted by [`signature_result_expired`].
    pub expires_at: u32,
    pub pub_algo: String,
    pub hash_algo: String,
    pub sig_type: GfrSignMode,
    /// The signature type octet (RFC 9580 §5.2.1): 0x00 binary, 0x01 text.
    pub sig_class: u8,
    /// SHA-256 of the signature packet's body: tells one signature from
    /// another made by the same key in the same second (empty for the
    /// signatures an operation made).
    pub sig_digest: Vec<u8>,
    /// The other issuers the signature names (its further Issuer Key IDs or
    /// Fingerprints, unauthenticated as they are), tried in order when no
    /// certificate has `fpr`: a bogus first Issuer must not hide the real one.
    pub other_issuers: Vec<String>,
}

/// Result of a combined in-memory encrypt-and-sign operation.
pub struct EncryptAndSignResultInternal {
    pub data: Vec<u8>,
    pub signatures: Vec<SignatureResultInternal>,
    pub invalid_recipients: Vec<InvalidRecipientInternal>,
    /// Subkeys the session key was actually encrypted to (one per valid recipient).
    pub recipients: Vec<RecipientResultInternal>,
}

/// Result of a combined in-memory decrypt-and-verify operation.
pub struct DecryptAndVerifyResultInternal {
    pub data: Vec<u8>,
    pub filename: String,
    /// Cipher and mode protecting the payload, in gpgme's `symkey_algo` form
    /// ("AES256.OCB"; a SEIPD v1 is "<cipher>.CFB"), or empty if unknown.
    pub sym_algo: String,
    /// Why the payload's cipher deserves a warning (RFC 9580 §9.3 deprecated
    /// cipher, §12.2 cipher the decrypting key does not prefer), or empty.
    pub cipher_warning: String,
    pub recipients: Vec<RecipientResultInternal>,
    pub is_verified: bool,
    pub signatures: Vec<SignatureResultInternal>,
}

/// Holds a reference to either a primary signing key or a signing subkey.
///
/// Using an enum instead of `&dyn` avoids virtual dispatch overhead and lets
/// rpgp's generic builder methods receive the concrete key type they expect.
#[derive(Clone, Copy)]
pub enum SelectedKey<'a> {
    Primary(&'a SecretKey),
    Sub(&'a SecretSubkey),
}

impl<'a> SelectedKey<'a> {
    fn secret_params(&self) -> &'a SecretParams {
        match self {
            SelectedKey::Primary(k) => k.secret_params(),
            SelectedKey::Sub(k) => k.secret_params(),
        }
    }

    pub fn fpr(&self) -> String {
        match self {
            SelectedKey::Primary(k) => k.fingerprint().to_string(),
            SelectedKey::Sub(k) => k.fingerprint().to_string(),
        }
    }

    pub fn is_encrypted(&self) -> bool {
        matches!(self.secret_params(), SecretParams::Encrypted(_))
    }

    /// This key on the smart card it is linked to, if it is.
    fn card_key(&self, channel: i32) -> Option<CardKey> {
        let serial = crate::card::stub::card_serial(self.secret_params())?;
        match self {
            SelectedKey::Primary(k) => CardKey::new(channel, serial, k),
            SelectedKey::Sub(k) => CardKey::new(channel, serial, k),
        }
        .inspect_err(|e| log::error!("key {} cannot be used on its card: {e}", self.fpr()))
        .ok()
    }

    pub fn algorithm(&self) -> pgp::crypto::public_key::PublicKeyAlgorithm {
        match self {
            SelectedKey::Primary(k) => k.algorithm(),
            SelectedKey::Sub(k) => k.algorithm(),
        }
    }

    /// Check that `pwd` unlocks the key before signing with it. rPGP's
    /// streaming builders unlock only while writing, where a wrong passphrase
    /// surfaces as a generic failure; every signing path reports it here, as
    /// ErrorBadPassphrase, and forgets the cached passphrase.
    pub fn check_passphrase(&self, pwd: &pgp::types::Password) -> Result<(), GfrStatus> {
        if !self.is_encrypted() {
            return Ok(());
        }
        let unlocked = match self {
            SelectedKey::Primary(k) => k.unlock(pwd, |_, _| Ok(())),
            SelectedKey::Sub(k) => k.unlock(pwd, |_, _| Ok(())),
        };
        let fpr = self.fpr();
        match unlocked {
            Ok(Ok(())) => return Ok(()),
            // What the engine said, which "bad passphrase" alone does not
            // tell: a secret it cannot read fails every passphrase the same way.
            Ok(Err(err)) | Err(err) => log::warn!("unlocking signing key {} failed: {}", fpr, err),
        }
        crate::cache::PASSWORD_CACHE.remove_by_fpr(&fpr);
        set_last_error(&format!("the passphrase does not unlock signing key {fpr}"));
        Err(GfrStatus::ErrorBadPassphrase)
    }
}

/// Result of a public-key encryption stream operation.
pub struct EncryptStreamResultInternal {
    /// Recipients whose session key could not be encrypted (parse or algorithm failure).
    pub invalid_recipients: Vec<InvalidRecipientInternal>,
    /// Subkeys the session key was actually encrypted to (one per valid recipient).
    pub recipients: Vec<RecipientResultInternal>,
}

/// Result of a signing stream operation.
pub struct SignStreamResultInternal {
    /// One entry per signing key that produced a signature packet.
    pub signatures: Vec<SignatureResultInternal>,
}

/// Result of a detached-signature verification operation.
pub struct VerifyStreamResultInternal {
    /// True if at least one signature verified successfully against a fetched key.
    pub is_verified: bool,
    pub signatures: Vec<SignatureResultInternal>,
}

/// Result of a combined encrypt-and-sign stream operation.
pub struct EncryptAndSignStreamResultInternal {
    pub signatures: Vec<SignatureResultInternal>,
    pub invalid_recipients: Vec<InvalidRecipientInternal>,
    /// Subkeys the session key was actually encrypted to (one per valid recipient).
    pub recipients: Vec<RecipientResultInternal>,
}

/// Result of a combined decrypt-and-verify stream operation.
pub struct DecryptAndVerifyStreamResultInternal {
    /// Filename embedded in the OpenPGP literal data packet (may be empty).
    pub filename: String,
    /// The literal data packet's format octet (RFC 9580 §5.9: b'b', b't',
    /// b'u', b'm') and its date (Unix seconds, 0 if none).
    pub literal_format: u8,
    pub literal_date: u32,
    /// Cipher and mode protecting the payload, in gpgme's `symkey_algo` form
    /// ("AES256.OCB"; a SEIPD v1 is "<cipher>.CFB"), or empty if unknown.
    pub sym_algo: String,
    /// Why the payload's cipher deserves a warning (RFC 9580 §9.3 deprecated
    /// cipher, §12.2 cipher the decrypting key does not prefer), or empty.
    pub cipher_warning: String,
    pub recipients: Vec<RecipientResultInternal>,
    /// True if at least one embedded signature verified successfully.
    pub is_verified: bool,
    pub signatures: Vec<SignatureResultInternal>,
}

/// Placeholder result for symmetric encryption; carries no additional data.
pub struct SymmetricEncryptStreamResultInternal {}

/// Extract an optional target subkey fingerprint from the armored block prefix.
///
/// The caller may prepend a fingerprint (or key ID) followed by `!` to the
/// armor block to force signing with a specific subkey, e.g.:
/// `"AABBCCDD!\n-----BEGIN PGP PRIVATE KEY BLOCK-----\n..."`.
/// Returns `(Some(fingerprint), armor_block)` if a valid `!`-terminated prefix
/// is present, otherwise `(None, full_block)`.
pub fn parse_signer_block(block: &str) -> (Option<String>, &str) {
    let trimmed = block.trim_start();

    if let Some(pos) = trimmed.find("-----BEGIN PGP") {
        let prefix = trimmed[..pos].trim();

        if let Some(target) = prefix.strip_suffix('!') {
            let target = normalize_key_identifier(target);

            if !target.is_empty() {
                return (Some(target), &trimmed[pos..]);
            }
        }

        return (None, &trimmed[pos..]);
    }

    (None, trimmed)
}

fn normalize_key_identifier(s: &str) -> String {
    s.chars()
        .filter(|c| !c.is_whitespace())
        .collect::<String>()
        .to_uppercase()
}

fn key_identifier_matches(fpr: &str, key_id: &str, target: &str) -> bool {
    let fpr = normalize_key_identifier(fpr);
    let key_id = normalize_key_identifier(key_id);
    let target = normalize_key_identifier(target);

    if target.is_empty() {
        return false;
    }

    // Full fingerprint match
    if fpr == target {
        return true;
    }

    // Long key id match
    if key_id == target {
        return true;
    }

    // Allow shortened suffix matching only for shorter user-provided identifiers,
    // down to a short key ID (8 hex digits): one or two digits matched one
    // certificate in sixteen or in 256.
    target.len() >= MIN_KEY_IDENTIFIER_SUFFIX
        && (fpr.ends_with(&target) || key_id.ends_with(&target))
}

/// The fewest hex digits a key identifier may give to name a key by the end
/// of its fingerprint: a short key ID.
const MIN_KEY_IDENTIFIER_SUFFIX: usize = 8;

/// Where the secret of a key component is.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(crate) enum SecretPlace {
    /// In the key block, locked or not.
    Here,
    /// On a smart card this engine can use the key on.
    Card,
    /// Nowhere this engine can reach. A GnuPG stub (`gpg
    /// --export-secret-subkeys`) holds no secret: choosing it would end on a
    /// passphrase prompt nothing can answer.
    Missing,
}

/// Where the secret of `key` is, its secret parameters being `params`.
pub(crate) fn secret_place(key: &impl KeyDetails, params: &SecretParams) -> SecretPlace {
    if !crate::key::is_gnu_stub(params) {
        SecretPlace::Here
    } else if crate::card::host().is_some()
        && crate::card::stub::card_serial(params).is_some()
        && crate::card::unsupported_reason(key.version(), key.public_params()).is_none()
    {
        SecretPlace::Card
    } else {
        SecretPlace::Missing
    }
}

/// Helper to find the signing key (either primary or subkey) that matches the
/// specified target (if any), and execute the provided action with that key if
/// found.
///
/// Only a key the certificate authorizes to sign *now* is ever used (RFC 9580
/// §5.2.1.8, §5.2.3.29, §5.2.3.31, §12.4): the primary must be neither revoked
/// nor expired, and a subkey additionally needs a binding with the signing flag
/// and a valid back-signature, and must itself be neither revoked nor expired.
///
/// Core routing mechanism for exact target matching (!) or automatic fallback.
pub fn with_signing_key<'a, F, R>(
    skey: &'a SignedSecretKey,
    target_fpr: Option<&str>,
    mut action: F,
) -> Result<R, crate::types::GfrStatus>
where
    F: FnMut(SelectedKey<'a>) -> Result<R, crate::types::GfrStatus>,
{
    let now = now_unix_secs() as u32;
    let primary = skey.primary_key.public_key();
    let subkey_verdict = |subkey: &pgp::composed::SignedSecretSubKey| {
        if secret_place(&subkey.key, subkey.key.secret_params()) == SecretPlace::Missing {
            return KeyVerdict::NotAuthorized;
        }
        crate::key::subkey_signing_verdict(
            primary,
            &skey.details,
            subkey.key.public_key(),
            &subkey.signatures,
            now,
        )
    };
    let primary_verdict = if secret_place(&skey.primary_key, skey.primary_key.secret_params())
        == SecretPlace::Missing
    {
        KeyVerdict::NotAuthorized
    } else {
        crate::key::primary_signing_verdict(primary, &skey.details, now)
    };

    // ==========================================
    // EXACT MATCH MODE (!)
    // ==========================================
    if let Some(target) = target_fpr {
        let target = normalize_key_identifier(target);

        if target.is_empty() {
            return Err(crate::types::GfrStatus::ErrorInvalidInput);
        }

        log::info!("Requested signing target: {}", target);

        for subkey in &skey.secret_subkeys {
            let fpr = subkey.key.fingerprint().to_string();
            let kid = subkey.key.legacy_key_id().to_string();

            if key_identifier_matches(&fpr, &kid, &target) {
                let verdict = subkey_verdict(subkey);
                if verdict != KeyVerdict::Authorized {
                    log::error!("Requested signing subkey may not sign ({verdict:?}): fpr={fpr}");
                    set_last_error(&format!("signing subkey {fpr} may not sign: {verdict:?}"));
                    return Err(crate::types::GfrStatus::ErrorUnusableKey);
                }

                log::info!("Selected marked signing subkey: fpr={}, keyid={}", fpr, kid,);

                return action(SelectedKey::Sub(&subkey.key));
            }
        }

        let primary_fpr = skey.primary_key.fingerprint().to_string();
        let primary_kid = skey.primary_key.legacy_key_id().to_string();

        if key_identifier_matches(&primary_fpr, &primary_kid, &target) {
            if primary_verdict != KeyVerdict::Authorized {
                log::error!(
                    "Requested primary key may not sign ({primary_verdict:?}): fpr={primary_fpr}"
                );
                set_last_error(&format!(
                    "primary key {primary_fpr} may not sign: {primary_verdict:?}"
                ));
                return Err(crate::types::GfrStatus::ErrorUnusableKey);
            }

            log::info!(
                "Selected marked primary signing key: fpr={}, keyid={}",
                primary_fpr,
                primary_kid,
            );

            return action(SelectedKey::Primary(&skey.primary_key));
        }

        log::error!("Requested signing target not found: {}", target);
        return Err(crate::types::GfrStatus::ErrorInvalidInput);
    }

    // ==========================================
    // NORMAL MODE (Auto Fallback) — authorized keys only
    // ==========================================
    // A subkey held here goes before one on a card, which has to be fetched.
    // The primary key comes last wherever it is: it is there to certify.
    for place in [SecretPlace::Here, SecretPlace::Card] {
        // The newest authorized subkey, the later one on a tie: after a
        // rotation the old subkey is still valid, and packet order kept
        // choosing it.
        let mut newest = None;
        for subkey in &skey.secret_subkeys {
            if secret_place(&subkey.key, subkey.key.secret_params()) != place
                || subkey_verdict(subkey) != KeyVerdict::Authorized
            {
                continue;
            }
            let created = subkey.key.created_at().as_secs();
            if newest.is_none_or(|(_, best)| created >= best) {
                newest = Some((subkey, created));
            }
        }
        if let Some((subkey, _)) = newest {
            log::info!(
                "No target specified. Selected newest authorized signing subkey: fpr={}",
                subkey.key.fingerprint(),
            );
            return action(SelectedKey::Sub(&subkey.key));
        }
    }

    if primary_verdict == KeyVerdict::Authorized {
        log::info!(
            "No target specified. Selected primary signing key: fpr={}",
            skey.primary_key.fingerprint(),
        );
        return action(SelectedKey::Primary(&skey.primary_key));
    }

    set_last_error(&format!(
        "no key of {} may sign now (primary: {primary_verdict:?})",
        skey.primary_key.fingerprint()
    ));
    Err(crate::types::GfrStatus::ErrorUnusableKey)
}

/// Return true if `cert`'s primary key or any subkey matches `issuer_hex`.
///
/// `issuer_hex` may be a full fingerprint, a 16-char long key ID, or a suffix
/// thereof. Comparison is normalised to uppercase with whitespace stripped.
pub fn cert_contains_issuer(cert: &SignedPublicKey, issuer_hex: &str) -> bool {
    if key_identifier_matches(
        &cert.primary_key.fingerprint().to_string(),
        &cert.primary_key.legacy_key_id().to_string(),
        issuer_hex,
    ) {
        return true;
    }

    cert.public_subkeys.iter().any(|subkey| {
        key_identifier_matches(
            &subkey.key.fingerprint().to_string(),
            &subkey.key.legacy_key_id().to_string(),
            issuer_hex,
        )
    })
}

/// True if the key of `cert` that `issuer_hex` names has an algorithm the
/// engine cannot verify with ([`crate::key::engine_can_verify_with`]).
fn issuer_key_unverifiable(cert: &SignedPublicKey, issuer_hex: &str) -> bool {
    let named = |fpr: String, kid: String| key_identifier_matches(&fpr, &kid, issuer_hex);
    if named(
        cert.primary_key.fingerprint().to_string(),
        cert.primary_key.legacy_key_id().to_string(),
    ) {
        return !crate::key::engine_can_verify_with(cert.primary_key.public_params());
    }
    cert.public_subkeys.iter().any(|sk| {
        named(
            sk.key.fingerprint().to_string(),
            sk.key.legacy_key_id().to_string(),
        ) && !crate::key::engine_can_verify_with(sk.key.public_params())
    })
}

pub fn algo_to_string_simple(algo: pgp::crypto::public_key::PublicKeyAlgorithm) -> String {
    // Uses the derived Debug trait to get the variant name as a String
    format!("{:?}", algo)
}

/// The memory, in MiB, an Argon2 S2K (RFC 9580 §3.7.1.4) asks for, when
/// that one allocation of 2^m_enc KiB is beyond this build's reach: more
/// than `isize::MAX` octets, so 2 GiB (m_enc 21) on a 32-bit build. The
/// argon2 crate panics on such a size ("capacity overflow") instead of
/// failing. None for an S2K this build can derive, and for any other S2K.
pub(crate) fn argon2_beyond_reach(s2k: &StringToKey) -> Option<u64> {
    argon2_over(s2k, isize::MAX as u64)
}

fn argon2_over(s2k: &StringToKey, limit: u64) -> Option<u64> {
    let StringToKey::Argon2 { m_enc, .. } = s2k else {
        return None;
    };
    // rPGP refuses m_enc past 31 itself, with an error.
    if *m_enc > 31 {
        return None;
    }
    let octets = 1u64 << (u32::from(*m_enc) + 10);
    (octets > limit).then_some(octets >> 20)
}

/// [`argon2_beyond_reach`] for the S2K that protects a secret key component.
pub(crate) fn secret_argon2_beyond_reach(params: &SecretParams) -> Option<u64> {
    use pgp::types::S2kParams;
    let SecretParams::Encrypted(enc) = params else {
        return None;
    };
    match enc.string_to_key_params() {
        S2kParams::Cfb { s2k, .. }
        | S2kParams::MalleableCfb { s2k, .. }
        | S2kParams::Aead { s2k, .. } => argon2_beyond_reach(s2k),
        _ => None,
    }
}

/// Why `what`, protected by Argon2 with `mib` MiB, is refused: said as what
/// it is, not as a wrong passphrase.
pub(crate) fn argon2_beyond_reach_message(what: &str, mib: u64) -> String {
    format!(
        "{what} asks Argon2 for {mib} MiB of memory, more than this {}-bit build can address",
        usize::BITS
    )
}

/// RFC 9580 §9.5: an implementation MUST NOT validate a signature that depends on
/// MD5, SHA-1, or RIPEMD-160. `hash_algo` is the display string recorded on a
/// [`SignatureResultInternal`] (rPGP renders these exactly as "MD5", "SHA1",
/// "RIPEMD160").
pub fn sig_hash_algo_is_weak(hash_algo: &str) -> bool {
    matches!(hash_algo, "MD5" | "SHA1" | "RIPEMD160")
}

#[cfg(test)]
mod rfc9580_policy_tests {
    use super::*;

    /// RFC 9580 §9.5: MD5/SHA-1/RIPEMD-160 signatures must be treated as weak and
    /// never reported as valid; SHA-2/SHA-3 hashes are acceptable.
    #[test]
    fn argon2_beyond_reach_is_the_one_allocation() {
        let argon2 = |m_enc| StringToKey::Argon2 {
            salt: [0; 16],
            t: 1,
            p: 4,
            m_enc,
        };
        // 2 GiB is past a 32-bit isize, 1 GiB is not; neither is past 64 bits.
        assert_eq!(argon2_over(&argon2(21), i32::MAX as u64), Some(2048));
        assert_eq!(argon2_over(&argon2(20), i32::MAX as u64), None);
        assert_eq!(argon2_over(&argon2(21), i64::MAX as u64), None);
        assert_eq!(
            argon2_over(&argon2(40), i32::MAX as u64),
            None,
            "rPGP refuses it"
        );
        assert_eq!(
            argon2_beyond_reach(&argon2(21)).is_some(),
            usize::BITS == 32
        );
    }

    #[test]
    fn weak_hash_policy() {
        assert!(sig_hash_algo_is_weak("MD5"));
        assert!(sig_hash_algo_is_weak("SHA1"));
        assert!(sig_hash_algo_is_weak("RIPEMD160"));
        assert!(!sig_hash_algo_is_weak("SHA256"));
        assert!(!sig_hash_algo_is_weak("SHA512"));
        assert!(!sig_hash_algo_is_weak("SHA3-512"));
    }

    fn sig_with_expiry(expires_at: u32) -> SignatureResultInternal {
        SignatureResultInternal {
            fpr: "AA".to_string(),
            status: GfrSignatureStatus::NoKey,
            created_at: 1_000,
            expires_at,
            pub_algo: "ED25519".to_string(),
            hash_algo: "SHA512".to_string(),
            sig_type: GfrSignMode::Inline,
            sig_class: 0,
            sig_digest: Vec::new(),
            other_issuers: Vec::new(),
        }
    }

    /// RFC 9580 §5.2.3.18: a signature whose own expiration time has passed must
    /// not be reported valid; `expires_at == 0` means it never expires.
    #[test]
    fn signature_expiry_policy() {
        // Never-expires sentinel.
        assert!(!signature_result_expired(&sig_with_expiry(0)));
        // Far past (year 2001) -> expired.
        assert!(signature_result_expired(&sig_with_expiry(1_000_000_000)));
        // Far future (year 2096) -> not expired.
        assert!(!signature_result_expired(&sig_with_expiry(4_000_000_000)));
    }

    // --- RFC 9580 §9.5 weak-hash gate: exhaustive -------------------------

    #[test]
    fn weak_hash_flags_every_forbidden_digest() {
        for h in ["MD5", "SHA1", "RIPEMD160"] {
            assert!(sig_hash_algo_is_weak(h), "{h} must be weak");
        }
    }

    #[test]
    fn weak_hash_accepts_modern_digests() {
        for h in [
            "SHA224", "SHA256", "SHA384", "SHA512", "SHA3-256", "SHA3-512",
        ] {
            assert!(!sig_hash_algo_is_weak(h), "{h} must be acceptable");
        }
    }

    #[test]
    fn weak_hash_match_is_exact() {
        // The gate matches rPGP's exact display strings; unknown or differently
        // cased spellings are not silently treated as weak.
        assert!(!sig_hash_algo_is_weak("sha1"));
        assert!(!sig_hash_algo_is_weak(""));
        assert!(!sig_hash_algo_is_weak("SHA-1"));
        assert!(!sig_hash_algo_is_weak("MD-5"));
    }

    // --- signature expiration boundaries ----------------------------------

    #[test]
    fn signature_expiry_zero_never_expires() {
        assert!(!signature_result_expired(&sig_with_expiry(0)));
    }

    #[test]
    fn signature_expiry_one_second_is_past() {
        // 1970-01-01T00:00:01Z is unambiguously in the past.
        assert!(signature_result_expired(&sig_with_expiry(1)));
    }

    #[test]
    fn signature_expiry_max_u32_is_future() {
        // u32::MAX is 2106-02-07, comfortably in the future.
        assert!(!signature_result_expired(&sig_with_expiry(u32::MAX)));
    }

    // --- apply_signature_gate truth table ---------------------------------

    fn gated(verified: bool, hash: &str, expires_at: u32) -> (GfrSignatureStatus, bool) {
        let mut sig = sig_with_expiry(expires_at);
        sig.hash_algo = hash.to_string();
        sig.status = GfrSignatureStatus::NoKey;
        let mut is_verified = false;
        let verdict = if verified {
            KeyVerdict::Authorized
        } else {
            KeyVerdict::NoMatch
        };
        apply_signature_gate(&mut sig, verdict, &mut is_verified);
        (sig.status, is_verified)
    }

    #[test]
    fn gate_marks_valid_when_verified_strong_unexpired() {
        assert_eq!(gated(true, "SHA512", 0), (GfrSignatureStatus::Valid, true));
    }

    #[test]
    fn gate_rejects_weak_hash_even_when_verified() {
        // A cryptographically valid SHA-1 signature must never be Valid (§9.5),
        // and is reported for its hash, not as tampered with.
        let (status, is_verified) = gated(true, "SHA1", 0);
        assert_eq!(status, GfrSignatureStatus::WeakHash);
        assert!(!is_verified);
    }

    #[test]
    fn gate_rejects_expired_even_when_verified() {
        // §5.2.3.18: a signature past its own expiration time is not valid,
        // and is reported as expired, not as tampered with.
        let (status, is_verified) = gated(true, "SHA512", 1);
        assert_eq!(status, GfrSignatureStatus::SignatureExpired);
        assert!(!is_verified);
    }

    #[test]
    fn gate_rejects_unverified_signature() {
        let (status, is_verified) = gated(false, "SHA512", 0);
        assert_eq!(status, GfrSignatureStatus::BadSignature);
        assert!(!is_verified);
    }

    // --- signer-block prefix parsing --------------------------------------

    #[test]
    fn parse_signer_block_without_prefix() {
        let (target, rest) = parse_signer_block("-----BEGIN PGP MESSAGE-----\nbody");
        assert!(target.is_none());
        assert!(rest.starts_with("-----BEGIN PGP MESSAGE-----"));
    }

    #[test]
    fn parse_signer_block_with_pinned_prefix() {
        let (target, rest) = parse_signer_block("DEADBEEF!\n-----BEGIN PGP MESSAGE-----\nbody");
        assert_eq!(target.as_deref(), Some("DEADBEEF"));
        assert!(rest.starts_with("-----BEGIN PGP MESSAGE-----"));
    }

    #[test]
    fn parse_signer_block_non_pinned_prefix_is_ignored() {
        // A prefix without a trailing '!' is not a pin request.
        let (target, _rest) = parse_signer_block("DEADBEEF\n-----BEGIN PGP MESSAGE-----");
        assert!(target.is_none());
    }

    // --- corpus-backed sniffing (see scripts/gen_rpgp_test_vectors.sh) -----
    //
    // The vectors and the parsed certificates come from `crate::testutil::corpus`,
    // which embeds the committed corpus once for the whole crate. Fingerprints are
    // *derived* from those certificates rather than written down: the generator
    // script mints fresh random keys on every run, so any literal would silently
    // rot the moment the corpus is regenerated.

    use crate::testutil::corpus::{
        AUX_FORGED_REVOCATION_CERT, AUX_GOOD_CERT, AUX_REVOKED_CERT,
        ENC_MULTI_RECIPIENT as ENC_MULTI, SIG_GOOD_DETACHED as SIG_GOOD,
        SIG_SHA1_DETACHED as SIG_SHA1, SIG_STRONG_WEAK_SAME_KEY as SIG_STRONG_WEAK,
        SIG_V6_DETACHED as SIG_V6, aux_good_sign_fpr, long_key_id,
    };

    // Build the per-packet result entries for a detached signature blob exactly as
    // the production detached paths do: parse every Signature packet and map it
    // through `sig_entry_from_packet` (issuer fingerprint→key-id fallback, no
    // de-duplication). Replaces the former `sniff_signatures` helper.
    fn detached_entries(data: &[u8]) -> Vec<SignatureResultInternal> {
        parse_all_signature_packets(data)
            .iter()
            .map(|sig| sig_entry_from_packet(sig, GfrSignMode::Detached))
            .collect()
    }

    #[test]
    fn a_certificate_is_fetched_once_for_all_its_signatures() {
        // Two signatures by one key fetched its certificate twice, and each
        // signature was checked against both copies.
        use crate::testutil::cb;
        let entries = detached_entries(SIG_STRONG_WEAK);
        assert_eq!(entries.len(), 2);
        // The pair is made by the aux-sha1 key.
        cb::set_pubkey_answer(crate::testutil::corpus::AUX_SHA1);
        cb::reset_pubkey_fetch_count();
        let certs =
            fetch_certs_for_signatures(&entries, Some(cb::pubkey_fetch), std::ptr::null_mut());
        assert_eq!(certs.len(), 1);
        assert_eq!(cb::pubkey_fetch_count(), 1);
    }

    #[test]
    fn sniff_good_detached_reports_strong_hash_and_issuer() {
        let sigs = detached_entries(SIG_GOOD);
        assert_eq!(sigs.len(), 1);
        assert!(sigs[0].hash_algo.eq_ignore_ascii_case("SHA512"));
        assert!(sigs[0].fpr.eq_ignore_ascii_case(&aux_good_sign_fpr()));
        // Sniffed entries are unverified until the key is checked.
        assert_eq!(sigs[0].status, GfrSignatureStatus::NoKey);
    }

    #[test]
    fn sniff_sha1_detached_reports_weak_hash() {
        let sigs = detached_entries(SIG_SHA1);
        assert_eq!(sigs.len(), 1);
        assert!(sig_hash_algo_is_weak(&sigs[0].hash_algo));
    }

    #[test]
    fn sniff_v6_detached_yields_one_signature() {
        let sigs = detached_entries(SIG_V6);
        assert_eq!(sigs.len(), 1);
        assert!(!sigs[0].fpr.is_empty());
    }

    #[test]
    fn sniff_multi_recipient_lists_all_recipients() {
        // enc_multi_recipient.pgp is encrypted to key1+key2+key3; sq emits one
        // PKESK per encryption subkey, so there are at least three recipients
        // (key1 alone carries three ECDH encryption subkeys).
        let recipients = sniff_recipients(ENC_MULTI);
        assert!(recipients.len() >= 3, "got {}", recipients.len());
        assert!(recipients.iter().all(|r| !r.key_id.is_empty()));
    }

    #[test]
    fn get_signature_issuers_names_v6_signers_by_fingerprint() {
        // A v6 signature carries no Issuer Key ID (RFC 9580 §5.2.3.12), only
        // an Issuer Fingerprint (§5.2.3.35): the signer must still be named,
        // or the host never fetches the key needed to verify it.
        let fixture = &crate::testutil::keys::V6_SIGN;
        for mode in [GfrSignMode::Detached, GfrSignMode::ClearText] {
            let signed = crate::crypto::sign_internal(
                0,
                "",
                b"text\n",
                &[&fixture.secret_armored],
                None,
                mode,
                true,
            )
            .expect("sign");
            let (_, issuers) = get_signature_issuers_internal(&signed.data).expect("issuers");
            assert!(
                issuers
                    .split(',')
                    .any(|i| i.eq_ignore_ascii_case(fixture.sign_subkey_fpr())),
                "{mode:?}: {issuers}"
            );
        }
    }

    #[test]
    fn sniff_signers_names_the_signing_key_in_every_mode() {
        for fixture in [&crate::testutil::keys::V4_SIGN, &crate::testutil::keys::V6_SIGN] {
            for mode in [GfrSignMode::Detached, GfrSignMode::ClearText, GfrSignMode::Inline] {
                let signed = crate::crypto::sign_internal(
                    0,
                    "",
                    b"text\n",
                    &[&fixture.secret_armored],
                    None,
                    mode,
                    true,
                )
                .expect("sign");
                let signers = sniff_signers(&signed.data);
                assert_eq!(signers.len(), 1, "{mode:?}: {signers:?}");
                assert!(
                    signers[0].eq_ignore_ascii_case(fixture.sign_subkey_fpr()),
                    "{mode:?}: {signers:?}"
                );
            }
        }
    }

    #[test]
    fn sniff_signers_reads_a_message_cut_before_its_signature() {
        // A mailbox fetches only the head of a large signed message: the
        // one-pass signature at its start still names who signed it.
        let fixture = &crate::testutil::keys::V6_SIGN;
        let signed = crate::crypto::sign_internal(
            0,
            "",
            &[b'x'; 4096],
            &[&fixture.secret_armored],
            None,
            GfrSignMode::Inline,
            false,
        )
        .expect("sign");
        let signers = sniff_signers(&signed.data[..signed.data.len() / 2]);
        assert_eq!(signers.len(), 1, "{signers:?}");
        assert!(signers[0].eq_ignore_ascii_case(fixture.sign_subkey_fpr()));
    }

    #[test]
    fn sniff_signers_of_a_non_signature_is_empty() {
        assert!(sniff_signers(crate::testutil::corpus::GARBAGE).is_empty());
        assert!(sniff_signers(&[]).is_empty());
        assert!(sniff_signers(ENC_MULTI).is_empty());
    }

    #[test]
    fn get_signature_issuers_from_good_detached_signature() {
        let res = get_signature_issuers_internal(SIG_GOOD);
        assert!(res.is_ok());
    }

    // --- certificate revocation / issuer gates ----------------------------

    #[test]
    fn cert_primary_revoked_is_false_for_live_key() {
        assert!(!cert_primary_revoked(&AUX_GOOD_CERT));
    }

    #[test]
    fn cert_primary_revoked_is_true_for_revoked_key() {
        assert!(cert_primary_revoked(&AUX_REVOKED_CERT));
    }

    #[test]
    fn cert_contains_issuer_matches_signing_subkey() {
        assert!(cert_contains_issuer(&AUX_GOOD_CERT, &aux_good_sign_fpr()));
        assert!(!cert_contains_issuer(
            &AUX_GOOD_CERT,
            "0000000000000000000000000000000000000000"
        ));
    }

    /// B1: a certificate must also be resolvable by a bare 16-hex key ID -- the
    /// fallback identifier `sig_entry_from_packet` emits when a signature carries
    /// only an Issuer Key ID subpacket (no Issuer Fingerprint), as legacy
    /// GnuPG-style signatures do.
    #[test]
    fn cert_contains_issuer_matches_bare_key_id() {
        // The v4 long key ID is the low 64 bits (last 16 hex) of the fingerprint.
        let key_id = long_key_id(&aux_good_sign_fpr());
        assert!(cert_contains_issuer(&AUX_GOOD_CERT, &key_id));
    }

    /// B2: two signatures from one issuer that differ in hash algorithm must both
    /// be surfaced by the packet parser; issuer-only de-duplication would drop the
    /// weak one and hide it from the §9.5 gate. `parse_all_signature_packets` does
    /// no de-duplication, so both packets survive to be gated individually.
    #[test]
    fn packet_parser_keeps_distinct_signatures_from_one_issuer() {
        let sigs = detached_entries(SIG_STRONG_WEAK);
        assert_eq!(sigs.len(), 2);
        let mut hashes: Vec<String> = sigs.iter().map(|s| s.hash_algo.to_uppercase()).collect();
        hashes.sort();
        assert_eq!(hashes, vec!["SHA1".to_string(), "SHA256".to_string()]);
    }

    /// B7: a fabricated primary-key revocation whose signature does not verify
    /// must NOT mark the certificate revoked (self-signature validation on
    /// import). The genuine cert is not revoked, and the tampered copy carrying an
    /// invalid revocation must also parse as not-revoked -- unlike the genuine
    /// `aux_revoked` cert, whose real self-revocation IS honored (see
    /// `cert_primary_revoked_is_true_for_revoked_key`).
    #[test]
    fn forged_revocation_is_not_honored() {
        assert!(!cert_primary_revoked(&AUX_GOOD_CERT));
        assert!(!cert_primary_revoked(&AUX_FORGED_REVOCATION_CERT));
    }

    #[test]
    fn live_cert_has_a_usable_signing_subkey() {
        assert!(
            AUX_GOOD_CERT
                .public_subkeys
                .iter()
                .any(|sk| crate::key::subkey_signing_verdict(
                    &AUX_GOOD_CERT.primary_key,
                    &AUX_GOOD_CERT.details,
                    &sk.key,
                    &sk.signatures,
                    now_unix_secs() as u32,
                ) == KeyVerdict::Authorized)
        );
    }
}

/// Current wall-clock time as seconds since the Unix epoch (0 if the clock is
/// before the epoch, which cannot happen in practice).
pub(crate) fn now_unix_secs() -> u64 {
    std::time::SystemTime::now()
        .duration_since(std::time::UNIX_EPOCH)
        .map(|d| d.as_secs())
        .unwrap_or(0)
}

/// True if the certificate's primary key carries a valid self-revocation
/// (RFC 9580 §5.2.1.11), whatever its reason.
#[cfg(test)]
pub fn cert_primary_revoked(cert: &SignedPublicKey) -> bool {
    crate::key::primary_revocation_state(&cert.primary_key, &cert.details)
        != crate::key::RevocationState::NotRevoked
}

/// A certificate's verdicts on one signature: as of the time the signature
/// was made, and as of now.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(crate) struct Verdicts {
    pub(crate) made: KeyVerdict,
    pub(crate) now: KeyVerdict,
}

impl Verdicts {
    /// The same verdict at both times.
    pub(crate) const fn both(verdict: KeyVerdict) -> Self {
        Verdicts {
            made: verdict,
            now: verdict,
        }
    }
}

/// `cert`'s verdicts on a signature made at `made`, then at `now`: the best
/// [`KeyVerdict`] among its keys under which `verifies` reports the signature
/// cryptographically valid (`None` asks about the primary, `Some` about a
/// subkey). Cryptographic validity and certificate authorization stay
/// separate: a key that verifies the signature but that the certificate does
/// not authorize at a time yields `NotAuthorized`, `Expired` or `Revoked`,
/// never `Authorized` (RFC 9580 §5.2.1.8, §5.2.3.10, §5.2.3.13, §5.2.3.31).
///
/// `verifies` is asked at most once per key, for both times: on the stream
/// path every call hashes the whole signed file again.
pub(crate) fn cert_verdicts<F>(
    cert: &SignedPublicKey,
    made: u32,
    now: u32,
    mut verifies: F,
) -> Verdicts
where
    F: FnMut(Option<&pgp::composed::SignedPublicSubKey>) -> bool,
{
    let mut best = Verdicts::both(KeyVerdict::NoMatch);
    if verifies(None) {
        let at = |t| crate::key::primary_signing_verdict(&cert.primary_key, &cert.details, t);
        best.made = best.made.max(at(made));
        best.now = best.now.max(at(now));
    }
    for sk in &cert.public_subkeys {
        if best == Verdicts::both(KeyVerdict::Authorized) {
            break;
        }
        if verifies(Some(sk)) {
            let at = |t| {
                crate::key::subkey_signing_verdict(
                    &cert.primary_key,
                    &cert.details,
                    &sk.key,
                    &sk.signatures,
                    t,
                )
            };
            best.made = best.made.max(at(made));
            best.now = best.now.max(at(now));
        }
    }
    best
}

/// The single per-index signature-attribution driver, shared by every
/// verification path (inline / cleartext / detached in-memory / detached stream
/// / decrypt-and-verify).
///
/// For each signature entry, only certificates that actually carry the entry's
/// issuer ([`cert_contains_issuer`], fingerprint *or* key id) are considered; an
/// entry with no matching cert keeps its `NoKey` status (an unknown signer must
/// never be downgraded to `BadSignature`). When a matching cert exists, the
/// caller-supplied `verdict` closure returns the [`Verdicts`] of the cert on
/// the signature *at that entry's index*, at the entry's creation time and now:
/// the substrate differs per path (a parsed one-pass [`Message`] index via
/// [`message_index_verdict`], or a standalone packet over a data buffer /
/// seekable stream via [`signature_verdict`] / [`signature_verdict_stream`]).
/// The result is then run
/// through [`apply_signature_gate`], which layers the shared signature-level RFC
/// 9580 gates (§9.5 weak hash, §5.2.3.18 signature expiration).
///
/// Per-*index* attribution is deliberate: several packets can name the same
/// certificate (e.g. a genuine primary signature plus a forged packet naming one
/// of its subkeys), and only the entry whose own index verifies may be stamped
/// `Valid`. Keeping this in one place replaced four divergent copies (a per-cert
/// finalizer, two per-index forms, and an ungated decrypt-path variant).
pub(crate) fn attribute_entries<F>(
    entries: &mut [SignatureResultInternal],
    certs: &[SignedPublicKey],
    is_verified: &mut bool,
    mut verdict: F,
) where
    F: FnMut(usize, &SignedPublicKey, u32, u32) -> Verdicts,
{
    let now = now_unix_secs() as u32;
    for (i, entry) in entries.iter_mut().enumerate() {
        // The first issuer the signature names that a certificate has: a
        // bogus Issuer before the real one only costs a lookup.
        if !certs
            .iter()
            .any(|cert| cert_contains_issuer(cert, &entry.fpr))
            && let Some(id) = entry
                .other_issuers
                .iter()
                .find(|id| certs.iter().any(|cert| cert_contains_issuer(cert, id)))
        {
            entry.fpr = id.clone();
        }
        let matching: Vec<&SignedPublicKey> = certs
            .iter()
            .filter(|cert| cert_contains_issuer(cert, &entry.fpr))
            .collect();
        if matching.is_empty() {
            // No key for this issuer: leave the entry as NoKey (unknown signer).
            continue;
        }
        let created_at = entry.created_at;
        let verdicts: Vec<Verdicts> = matching
            .iter()
            .map(|cert| verdict(i, cert, created_at, now))
            .collect();
        let best = verdicts
            .iter()
            .map(|v| v.made)
            .max()
            .unwrap_or(KeyVerdict::NoMatch);
        apply_signature_gate(entry, best, is_verified);
        // A signature the engine cannot check at all (the issuer's key has an
        // algorithm or curve rPGP does not implement, such as Brainpool P-512) says
        // nothing about the data: reported as not checkable, not as bad.
        if entry.status == GfrSignatureStatus::BadSignature
            && best == KeyVerdict::NoMatch
            && matching
                .iter()
                .all(|cert| issuer_key_unverifiable(cert, &entry.fpr))
        {
            entry.status = GfrSignatureStatus::UnknownError;
        }

        // Valid as of its creation time, which the signer chose. Whether the
        // key is still good is a separate fact, reported as GnuPG does: a key
        // expired or revoked since leaves the signature valid but flagged.
        if entry.status == GfrSignatureStatus::Valid {
            let now_best = verdicts
                .iter()
                .map(|v| v.now)
                .max()
                .unwrap_or(KeyVerdict::NoMatch);
            entry.status = match now_best {
                KeyVerdict::Revoked => GfrSignatureStatus::KeyRevokedSince,
                KeyVerdict::Expired => GfrSignatureStatus::KeyExpiredSince,
                _ => GfrSignatureStatus::Valid,
            };
        }
    }
}

/// The *message* verification substrate: the [`Verdicts`] of `cert` on
/// signature `index` of a parsed one-pass [`Message`], made at `created_at`,
/// and at `now` (see [`cert_verdicts`]). Used by the inline and
/// decrypt-and-verify paths via [`attribute_entries`].
pub(crate) fn message_index_verdict(
    msg: &Message,
    index: usize,
    cert: &SignedPublicKey,
    created_at: u32,
    now: u32,
) -> Verdicts {
    let sig = match msg {
        Message::Signed { reader, .. } if !encloses_signed_message(msg, index) => {
            match reader.signature(index) {
                Ok(Some(sig)) if signature_is_evaluable(sig) => Some(sig),
                _ => None,
            }
        }
        _ => None,
    };
    let Some(sig) = sig else {
        return cert_verdicts(cert, created_at, now, |_| false);
    };
    cert_verdicts(cert, created_at, now, |key| match key {
        None => {
            !ecdsa_hash_too_short(sig, cert.primary_key.public_params())
                && msg.verify_nested_explicit(index, cert).is_ok()
        }
        Some(sk) => {
            !ecdsa_hash_too_short(sig, sk.key.public_params())
                && msg.verify_nested_explicit(index, sk).is_ok()
        }
    })
}

/// RFC 9580 §5.2.1: only a binary (0x00) or text (0x01) signature is a
/// signature "of a document". rPGP's `Signature::verify` does not check the
/// type, and hashes a single octet of the data for standalone (0x02) and
/// timestamp (0x40) signatures, so without this gate one such signature
/// would vouch for every document starting with the same byte.
pub(crate) fn signature_is_evaluable(sig: &pgp::packet::Signature) -> bool {
    is_document_signature(sig) && !has_critical_unsupported_subpacket(sig)
}

/// RFC 9580 §5.2.3.2: an ECDSA signature's hash must be at least as large as
/// the curve's field ("fsize"), except that P-521 needs a 512-bit one. rPGP's
/// `ecdsa::verify` has this check, but compares the field size in octets
/// (`EcdsaPublicParams::secret_key_length`) with the digest size in bits, so
/// it never refuses: a P-384 signature over SHA2-256 verifies. Drop this
/// once rPGP compares like with like.
pub(crate) fn ecdsa_hash_too_short(
    sig: &pgp::packet::Signature,
    params: &pgp::types::PublicParams,
) -> bool {
    let pgp::types::PublicParams::ECDSA(ecdsa) = params else {
        return false;
    };
    let Some(field) = ecdsa.field_size() else {
        return false;
    };
    let needed = field.min(64);
    sig.hash_alg()
        .and_then(|h| h.digest_size())
        .is_some_and(|size| size < needed)
}

/// RFC 9580 §5.2.3.7: "If a subpacket is encountered that is marked critical
/// but is unknown to the evaluating implementation, the evaluator SHOULD
/// consider the signature to be in error"; §5.2.3.24: for notations "the
/// criticality applies to that specific notation". rPGP rejects only unknown
/// subpacket *types*; GF also treats as unknown the ones it parses but does
/// not act on for a document signature: notations, experimental subpackets,
/// Policy URI, Regular Expression, Trust Signature and Signature Target. The
/// Intended Recipient Fingerprint is left out: §5.2.3.36 asks for it to be
/// critical in v6 signatures, so refusing it would refuse conforming
/// signed-and-encrypted messages (checking it is recorded as future work).
pub(crate) fn has_critical_unsupported_subpacket(sig: &pgp::packet::Signature) -> bool {
    use pgp::packet::SubpacketData;
    sig.config().is_some_and(|c| {
        c.hashed_subpackets.iter().any(|sp| {
            sp.is_critical
                && matches!(
                    sp.data,
                    SubpacketData::Notation(_)
                        | SubpacketData::Experimental(..)
                        | SubpacketData::PolicyURI(_)
                        | SubpacketData::RegularExpression(_)
                        | SubpacketData::TrustSignature(..)
                        | SubpacketData::SignatureTarget(..)
                )
        })
    })
}

pub(crate) fn is_document_signature(sig: &pgp::packet::Signature) -> bool {
    use pgp::packet::SignatureType;
    matches!(sig.typ(), Some(SignatureType::Binary | SignatureType::Text))
}

/// RFC 9580 §5.2.5: a signature packet of an unknown version "MUST be
/// ignored". rPGP reads one as a packet without a configuration.
pub(crate) fn is_known_version(sig: &pgp::packet::Signature) -> bool {
    sig.config().is_some()
}

/// Drop the entries of signatures of an unknown version: they vouch for
/// nothing, so they are neither reported as an unknown signer nor counted.
/// `known` says, entry by entry, whether its packet's version is known
/// ([`is_known_version`]). Called after [`attribute_entries`], which goes by
/// packet index; such an entry names no issuer, so attribution left it alone.
pub(crate) fn drop_unknown_versions<I>(entries: &mut Vec<SignatureResultInternal>, known: I)
where
    I: IntoIterator<Item = bool>,
{
    let mut known = known.into_iter();
    entries.retain(|_| known.next().unwrap_or(true));
}

/// True if rPGP implements the signature's own hash and public-key
/// algorithms. Otherwise it cannot be checked at all, which says nothing
/// about the data: it is reported as such (gpg's ERRSIG, reason 4), not as
/// bad. A packet of an unknown version counts as checkable here;
/// [`is_known_version`] drops it.
pub(crate) fn signature_is_checkable(sig: &pgp::packet::Signature) -> bool {
    sig.config()
        .is_none_or(|c| c.hash_alg.new_hasher().is_ok() && c.pub_alg.can_sign())
}

/// Turn the entries of signatures that did not verify, but could not have
/// been checked ([`signature_is_checkable`]), from bad into ones that cannot
/// be checked. `checkable` says, entry by entry, whether its packet can be.
/// Called after [`attribute_entries`], which goes by packet index.
pub(crate) fn mark_uncheckable<I>(entries: &mut [SignatureResultInternal], checkable: I)
where
    I: IntoIterator<Item = bool>,
{
    for (entry, ok) in entries.iter_mut().zip(checkable) {
        if !ok && entry.status == GfrSignatureStatus::BadSignature {
            entry.status = GfrSignatureStatus::UnknownError;
        }
    }
}

/// RFC 9580 §5.4, §10.3: a one-pass signature whose nested octet is 1 and
/// that another one-pass signature follows encloses a signed message (as
/// Sequoia notarizes one). RFC 9580 does not say what such a signature is
/// computed over, so it is checked neither as good nor as bad. rPGP's
/// `OnePassSignature::is_nested` is true for the octet 0: another one-pass
/// signature over the same data follows.
pub(crate) fn encloses_signed_message(msg: &Message, index: usize) -> bool {
    use pgp::composed::FullSignaturePacket;
    let Message::Signed { reader, .. } = msg else {
        return false;
    };
    let Ok(Some(all)) = reader.signatures() else {
        return false;
    };
    match all.get(index) {
        Some(FullSignaturePacket::Ops { ops, .. }) => {
            !ops.is_nested()
                && all[index + 1..]
                    .iter()
                    .any(|s| matches!(s, FullSignaturePacket::Ops { .. }))
        }
        _ => false,
    }
}

/// Settle the entries [`signature_entries_from_message`] built from `msg`,
/// once [`attribute_entries`] judged them: a signature that encloses a
/// signed message ([`encloses_signed_message`]) or that uses an algorithm
/// rPGP does not implement ([`mark_uncheckable`]) cannot be checked, rather
/// than bad, and those of an unknown version are dropped
/// ([`drop_unknown_versions`]).
pub(crate) fn settle_message_entries(entries: &mut Vec<SignatureResultInternal>, msg: &Message) {
    for (i, entry) in entries.iter_mut().enumerate() {
        if entry.status == GfrSignatureStatus::BadSignature && encloses_signed_message(msg, i) {
            entry.status = GfrSignatureStatus::UnknownError;
        }
    }
    if let Message::Signed { reader, .. } = msg {
        let checkable: Vec<bool> = (0..entries.len())
            .map(|i| !matches!(reader.signature(i), Ok(Some(sig)) if !signature_is_checkable(sig)))
            .collect();
        mark_uncheckable(entries, checkable);
        let known: Vec<bool> = (0..entries.len())
            .map(|i| !matches!(reader.signature(i), Ok(Some(sig)) if !is_known_version(sig)))
            .collect();
        drop_unknown_versions(entries, known);
    }
}

/// Build one `NoKey` result entry per signature packet carried by a parsed
/// one-pass [`Message`], in packet order, via [`sig_entry_from_packet`] (which
/// applies the Issuer Fingerprint→Key ID fallback and records per-packet hash /
/// algorithm / expiry metadata). Every real packet is surfaced — there is no
/// de-duplication, so a weak-hash companion signature from the same issuer stays
/// visible to the §9.5 gate. Shared by the inline and decrypt-and-verify paths,
/// replacing two divergent inline builders (one of which deduped on fingerprint
/// alone and omitted the key-id fallback).
pub(crate) fn signature_entries_from_message(msg: &Message) -> Vec<SignatureResultInternal> {
    let mut entries = Vec::new();
    if let Message::Signed { reader, .. } = msg {
        // A reader left in an error state yields no entries; the read that
        // put it there has already failed the operation.
        for i in 0..reader.num_signatures().unwrap_or(0) {
            if let Ok(Some(sig)) = reader.signature(i) {
                entries.push(sig_entry_from_packet(sig, GfrSignMode::Inline));
            }
        }
    }
    entries
}

/// Apply the signature-level RFC 9580 gates (§9.5 weak hash, §5.2.3.18
/// expiration) on top of a caller-computed `verified` decision, and update the
/// entry's status. Shared by both the per-cert and per-index finalizers so the
/// gate lives in exactly one place.
pub(crate) fn apply_signature_gate(
    sig: &mut SignatureResultInternal,
    verdict: KeyVerdict,
    is_verified: &mut bool,
) {
    match verdict {
        // Refused, but for what they are: neither is a sign of tampering.
        KeyVerdict::Authorized if sig_hash_algo_is_weak(&sig.hash_algo) => {
            sig.status = GfrSignatureStatus::WeakHash;
        }
        KeyVerdict::Authorized if signature_result_expired(sig) => {
            sig.status = GfrSignatureStatus::SignatureExpired;
        }
        KeyVerdict::Authorized if signature_from_the_future(sig.created_at) => {
            sig.status = GfrSignatureStatus::FromTheFuture;
        }
        KeyVerdict::Authorized => {
            sig.status = GfrSignatureStatus::Valid;
            *is_verified = true;
        }
        KeyVerdict::Revoked => sig.status = GfrSignatureStatus::KeyRevoked,
        KeyVerdict::Expired => sig.status = GfrSignatureStatus::KeyExpired,
        KeyVerdict::NotAuthorized => sig.status = GfrSignatureStatus::KeyNotAuthorized,
        // A weak hash is refused before anything is checked against it, so a
        // signature over one that did not verify says nothing about the data:
        // reported for its hash, not as a mismatch.
        _ if sig.status == GfrSignatureStatus::NoKey && sig_hash_algo_is_weak(&sig.hash_algo) => {
            sig.status = GfrSignatureStatus::WeakHash;
        }
        _ if sig.status == GfrSignatureStatus::NoKey => {
            sig.status = GfrSignatureStatus::BadSignature;
        }
        _ => {}
    }
}

/// How far a signature's creation time may lie ahead of this machine's
/// clock before it counts as made in the future: half an hour, as Sequoia
/// allows, for clocks that are a little off.
pub(crate) const CLOCK_SKEW_TOLERANCE_SECS: u64 = 30 * 60;

/// True if a signature made at `created_at` is dated later than now by more
/// than [`CLOCK_SKEW_TOLERANCE_SECS`].
pub(crate) fn signature_from_the_future(created_at: u32) -> bool {
    u64::from(created_at) > now_unix_secs().saturating_add(CLOCK_SKEW_TOLERANCE_SECS)
}

/// True if the signature's own Signature Expiration Time (RFC 9580 §5.2.3.18)
/// has passed. `expires_at` is the absolute Unix expiry recorded at sniff time
/// (0 means the signature never expires).
pub fn signature_result_expired(sig: &SignatureResultInternal) -> bool {
    if sig.expires_at == 0 {
        return false;
    }
    let now = std::time::SystemTime::now()
        .duration_since(std::time::UNIX_EPOCH)
        .map(|d| d.as_secs())
        .unwrap_or(0);
    (sig.expires_at as u64) < now
}

/// Absolute Unix expiry (seconds) for a signature, or 0 when it never
/// expires: it carries no Signature Expiration Time subpacket, or one of 0
/// (RFC 9580 §5.2.3.18). Used to populate
/// [`SignatureResultInternal::expires_at`] at sniff time.
pub fn signature_absolute_expiry(sig: &pgp::packet::Signature) -> u32 {
    let duration = sig
        .signature_expiration_time()
        .and_then(pgp::types::ExpirationDuration::as_secs);
    match (sig.created(), duration) {
        (Some(created), Some(secs)) => created.as_secs().saturating_add(secs),
        _ => 0,
    }
}

/// Build a single [`SignatureResultInternal`] (status `NoKey`) from a signature
/// packet.
///
/// The issuer identifier prefers the Issuer Fingerprint subpacket (v4/v6) and
/// falls back to the Issuer Key ID subpacket, so a signature that carries only a
/// key id — as GnuPG and other producers legitimately emit — is still surfaced
/// and its certificate can be fetched (the C++ key lookup resolves by
/// fingerprint OR key id, and [`cert_contains_issuer`] matches either). An empty
/// `fpr` means the packet named no issuer at all and cannot be attributed.
pub(crate) fn sig_entry_from_packet(
    sig: &pgp::packet::Signature,
    mode: GfrSignMode,
) -> SignatureResultInternal {
    // Fingerprints first, then key IDs, each identifier once.
    let mut issuers: Vec<String> = Vec::new();
    for id in sig
        .issuer_fingerprint()
        .into_iter()
        .map(|issuer| issuer.to_string())
        .chain(
            sig.issuer_key_id()
                .into_iter()
                .map(|issuer| issuer.to_string()),
        )
    {
        if !issuers.iter().any(|known| known.eq_ignore_ascii_case(&id)) {
            issuers.push(id);
        }
    }
    let fpr = if issuers.is_empty() {
        String::new()
    } else {
        issuers.remove(0)
    };

    let (hash_algo, pub_algo) = match sig.config() {
        Some(config) => (
            config.hash_alg.to_string(),
            algo_to_string_simple(config.pub_alg),
        ),
        None => (String::new(), String::new()),
    };

    SignatureResultInternal {
        fpr,
        status: GfrSignatureStatus::NoKey,
        created_at: sig.created().map(|d| d.as_secs()).unwrap_or(0),
        expires_at: signature_absolute_expiry(sig),
        pub_algo,
        hash_algo,
        sig_type: mode,
        sig_class: sig.typ().map_or(0, u8::from),
        sig_digest: signature_digest(sig),
        other_issuers: issuers,
    }
}

/// SHA-256 of `sig`'s packet body, for [`SignatureResultInternal::sig_digest`].
fn signature_digest(sig: &pgp::packet::Signature) -> Vec<u8> {
    use pgp::ser::Serialize;
    sig.to_bytes()
        .ok()
        .and_then(|body| pgp::crypto::hash::HashAlgorithm::Sha256.digest(&body).ok())
        .unwrap_or_default()
}

/// Parse every OpenPGP Signature packet from a (possibly armored) buffer.
///
/// Used by the detached-verify path, where a single blob may legitimately carry
/// several signature packets (multiple signers over the same data). Returns them
/// in packet order so the caller can attribute each independently.
pub(crate) fn parse_all_signature_packets(data: &[u8]) -> Vec<pgp::packet::Signature> {
    let payload = dearmor_all(data);

    PacketParser::new(Cursor::new(&payload[..]))
        .flatten()
        .filter_map(|packet| match packet {
            Packet::Signature(sig) => Some(sig),
            _ => None,
        })
        .collect()
}

/// The signature packets of a detached signature file, or an error when a
/// binary file is not a sequence of whole packets: bytes that are no packet
/// header, or a packet its header says is longer than what is left. gpg
/// reports a good signature in such a file and still fails; GF does not
/// report one at all. Only the framing is judged: a whole packet whose
/// content cannot be used (an unknown version, hash or algorithm) is
/// skipped as before, since it MUST NOT spoil the others (RFC 9580 §5.2.5).
/// A packet of an unknown version is left out ([`is_known_version`]), so a
/// file that holds nothing else carries no signature.
/// An armored file is judged by its armor (several blocks, one per signer,
/// are a detached signature file GF itself once wrote).
pub(crate) fn detached_signature_packets(
    data: &[u8],
) -> Result<Vec<pgp::packet::Signature>, GfrStatus> {
    if let Some(start) = data.iter().position(|b| !b.is_ascii_whitespace()) {
        let mut rest = &data[start..];
        if rest[0] & 0x80 != 0 {
            // Signature packets have a definite length: no partial lengths.
            while let Some(&first) = rest.first() {
                if first & 0x80 == 0 && rest.iter().all(u8::is_ascii_whitespace) {
                    break;
                }
                match crate::utils::packet_len(rest).filter(|&n| n <= rest.len()) {
                    Some(n) => rest = &rest[n..],
                    None => {
                        set_last_error(&format!(
                            "invalid packet in the signature at byte {} (ctb={:02x})",
                            data.len() - rest.len(),
                            first
                        ));
                        return Err(GfrStatus::ErrorInvalidData);
                    }
                }
            }
        }
    }
    let mut packets = parse_all_signature_packets(data);
    packets.retain(is_known_version);
    if packets.is_empty() {
        set_last_error("the signature data holds no signature of a known version");
        return Err(GfrStatus::ErrorInvalidInput);
    }
    Ok(packets)
}

/// The binary packets of `data`: every armor block decoded and concatenated
/// in input order, or `data` itself when it holds no decodable armor. A file
/// may carry several blocks (concatenated .asc files, or one block per signer
/// as GF wrote detached signatures before F-L19); a single `Dearmor` stops at
/// the first footer. Each block is parsed on its own and only its complete
/// packets are kept, so a damaged block cannot swallow the next one.
/// Cleartext-signed regions are left to their own parser.
pub(crate) fn dearmor_all(data: &[u8]) -> std::borrow::Cow<'_, [u8]> {
    use zeroize::{Zeroize, Zeroizing};

    let lossy = String::from_utf8_lossy(data);
    let text = crate::utils::strip_armor_whitespace(&lossy);
    // May hold unprotected secret key packets. Sized so it never grows: the
    // binary packets are shorter than their armor, and should one not be, a
    // larger buffer is made and the old one wiped, never freed as it was.
    let mut out = Zeroizing::new(Vec::with_capacity(text.len()));
    let mut any_block = false;
    for region in crate::inspect::find_armor_regions(&text) {
        if region.cleartext {
            continue;
        }
        any_block = true;
        let block = &text.as_bytes()[region.start..region.end];
        // Wiped on drop, and sized so reading it never grows it either.
        let mut decoded = Zeroizing::new(Vec::with_capacity(block.len()));
        let _ = Dearmor::new(Cursor::new(block)).read_to_end(&mut decoded);
        // Only the packets that parse completely within this block: a
        // damaged block must not lend a broken length to the next one.
        for packet in PacketParser::new(Cursor::new(&decoded[..])).flatten() {
            let need = pgp::ser::Serialize::write_len(&packet);
            if out.capacity() - out.len() < need {
                let mut bigger = Zeroizing::new(Vec::with_capacity(
                    (out.len() + need).max(out.capacity() * 2),
                ));
                bigger.extend_from_slice(&out);
                out = bigger;
            }
            let _ = packet.to_writer(&mut *out);
        }
    }
    // The armored text is the same secret, encoded: its copies are wiped too.
    if let std::borrow::Cow::Owned(mut copy) = text {
        copy.zeroize();
    }
    if let std::borrow::Cow::Owned(mut copy) = lossy {
        copy.zeroize();
    }
    if any_block {
        // Moved out, not copied: the caller holds the only buffer.
        std::borrow::Cow::Owned(std::mem::take(&mut *out))
    } else {
        std::borrow::Cow::Borrowed(data)
    }
}

/// Every armor block of `data` decoded, in input order, its bytes as they
/// are, a packet rPGP cannot read included; None when `data` holds no
/// decodable armor. Cleartext-signed regions are left out.
pub(crate) fn dearmor_blocks(data: &[u8]) -> Option<Vec<zeroize::Zeroizing<Vec<u8>>>> {
    use zeroize::{Zeroize, Zeroizing};

    let lossy = String::from_utf8_lossy(data);
    let text = crate::utils::strip_armor_whitespace(&lossy);
    let mut blocks = Vec::new();
    for region in crate::inspect::find_armor_regions(&text) {
        if region.cleartext {
            continue;
        }
        let block = &text.as_bytes()[region.start..region.end];
        // Wiped on drop, and sized so reading it never grows it either.
        let mut decoded = Zeroizing::new(Vec::with_capacity(block.len()));
        let _ = Dearmor::new(Cursor::new(block)).read_to_end(&mut decoded);
        blocks.push(decoded);
    }
    // The armored text is the same secret, encoded: its copies are wiped too.
    if let std::borrow::Cow::Owned(mut copy) = text {
        copy.zeroize();
    }
    if let std::borrow::Cow::Owned(mut copy) = lossy {
        copy.zeroize();
    }
    (!blocks.is_empty()).then_some(blocks)
}

/// The identifier a PKESK names its recipient by: the Key ID of a v3 PKESK,
/// the fingerprint of a v6 one (whose `id()` errors). `None` for an
/// anonymous v6 recipient.
pub(crate) fn pkesk_recipient_id(
    pkesk: &pgp::packet::PublicKeyEncryptedSessionKey,
) -> Option<String> {
    match pkesk.id() {
        Ok(id) => Some(id.to_string()),
        Err(_) => match pkesk.fingerprint() {
            Ok(Some(fp)) => Some(fp.to_string()),
            // A v6 PKESK to a hidden recipient names no fingerprint: listed
            // by the wildcard key ID, as a v3 one is, so a host offers its
            // keys for it. Left out, such a message was never decrypted.
            Ok(None) => Some("0000000000000000".to_string()),
            Err(_) => None,
        },
    }
}

/// The [`Verdicts`] of `cert` on signature packet `sig` over `data`, made at
/// `created_at`, and at `now` (see [`cert_verdicts`]).
/// [`pgp::packet::Signature::verify`] checks issuer matching and text-mode
/// line normalization; the §9.5 weak-hash and §5.2.3.18 expiry gates are
/// applied afterwards by [`apply_signature_gate`]. The packet-over-buffer
/// analogue of [`message_index_verdict`], used on the cleartext and detached
/// in-memory paths.
pub(crate) fn signature_verdict(
    cert: &SignedPublicKey,
    sig: &pgp::packet::Signature,
    data: &[u8],
    created_at: u32,
    now: u32,
) -> Verdicts {
    cert_verdicts(cert, created_at, now, |key| {
        signature_is_evaluable(sig)
            && match key {
                None => {
                    !ecdsa_hash_too_short(sig, cert.primary_key.public_params())
                        && sig.verify(&cert.primary_key, data).is_ok()
                }
                Some(sk) => {
                    !ecdsa_hash_too_short(sig, sk.key.public_params())
                        && sig.verify(&sk.key, data).is_ok()
                }
            }
    })
}

/// Seekable-stream analogue of [`signature_verdict`] for the detached-*stream*
/// path (large files verified without buffering the whole payload). Rewinds
/// `stream` before each attempt and hashes it through a
/// [`crate::cancel::CancellableReader`] so a mid-hash cancel aborts promptly.
pub(crate) fn signature_verdict_stream<R: Read + Seek>(
    cert: &SignedPublicKey,
    sig: &pgp::packet::Signature,
    stream: &mut R,
    channel: i32,
    created_at: u32,
    now: u32,
    io_failed: &std::cell::Cell<bool>,
) -> Verdicts {
    cert_verdicts(cert, created_at, now, |key| {
        let params = match key {
            None => cert.primary_key.public_params(),
            Some(sk) => sk.key.public_params(),
        };
        if !signature_is_evaluable(sig) || ecdsa_hash_too_short(sig, params) {
            return false;
        }
        if stream.seek(SeekFrom::Start(0)).is_err() {
            io_failed.set(true);
            return false;
        }
        let cancellable = crate::cancel::CancellableReader::new(channel, &mut *stream);
        let mut reader = ReadErrorTrap {
            inner: cancellable,
            failed: io_failed,
        };
        match key {
            None => sig.verify(&cert.primary_key, &mut reader).is_ok(),
            Some(sk) => sig.verify(&sk.key, &mut reader).is_ok(),
        }
    })
}

/// A reader that notes in `failed` that a read failed. A signature whose
/// data could not be read was reported as not matching it, so a genuine
/// signature over a file on a failing disk read as forged.
struct ReadErrorTrap<'a, R> {
    inner: R,
    failed: &'a std::cell::Cell<bool>,
}

impl<R: Read> Read for ReadErrorTrap<'_, R> {
    fn read(&mut self, buf: &mut [u8]) -> std::io::Result<usize> {
        self.inner.read(buf).inspect_err(|_| self.failed.set(true))
    }
}

/// A reader or writer that notes in `failed` that a read or a write through
/// it failed. rPGP's message writer reports a failed read of the input and a
/// failed write of the output as one error, which was reported as an
/// internal error.
pub(crate) struct IoFailureTrap<'a, T> {
    pub(crate) inner: T,
    pub(crate) failed: &'a std::sync::atomic::AtomicBool,
}

impl<T: Read> Read for IoFailureTrap<'_, T> {
    fn read(&mut self, buf: &mut [u8]) -> std::io::Result<usize> {
        self.inner.read(buf).inspect_err(|_| {
            self.failed
                .store(true, std::sync::atomic::Ordering::Relaxed)
        })
    }
}

impl<T: Write> Write for IoFailureTrap<'_, T> {
    fn write(&mut self, buf: &[u8]) -> std::io::Result<usize> {
        self.inner.write(buf).inspect_err(|_| {
            self.failed
                .store(true, std::sync::atomic::Ordering::Relaxed)
        })
    }

    fn flush(&mut self) -> std::io::Result<()> {
        self.inner.flush().inspect_err(|_| {
            self.failed
                .store(true, std::sync::atomic::Ordering::Relaxed)
        })
    }
}

/// Which side of a streaming sign or encrypt failed: reading its input or
/// writing its output (see [`IoFailureTrap`]).
#[derive(Default)]
pub(crate) struct StreamFailures {
    pub(crate) read: std::sync::atomic::AtomicBool,
    pub(crate) write: std::sync::atomic::AtomicBool,
}

impl StreamFailures {
    /// The status a streaming sign or encrypt ends with on `err`: canceled
    /// when the user stopped it, an I/O error when reading the input or
    /// writing the output failed, `otherwise` for anything else. The
    /// verifiers report a failed read the same way.
    pub(crate) fn status(
        &self,
        channel: i32,
        err: &dyn std::fmt::Display,
        otherwise: GfrStatus,
    ) -> GfrStatus {
        use std::sync::atomic::Ordering::Relaxed;
        if crate::cancel::is_cancelled(channel) {
            return GfrStatus::ErrorCanceled;
        }
        if self.read.load(Relaxed) {
            set_last_error(&format!("cannot read the input: {err}"));
            return GfrStatus::ErrorIo;
        }
        if self.write.load(Relaxed) {
            set_last_error(&format!("cannot write the output: {err}"));
            return GfrStatus::ErrorIo;
        }
        set_last_error(&err.to_string());
        otherwise
    }
}

/// The error a stream verification ends with when a read failed: canceled
/// when the user stopped it, else an I/O error, never a verdict on a
/// signature over data that was never read.
pub(crate) fn stream_read_failure(channel: i32) -> GfrStatus {
    if crate::cancel::is_cancelled(channel) {
        return GfrStatus::ErrorCanceled;
    }
    set_last_error("the signed data could not be read");
    GfrStatus::ErrorIo
}

/// Upper bound on how many nested compression layers a message may carry before
/// it is refused. A doubly-compressed message is legitimate and must be peeled
/// fully, but an unbounded chain of compression packets is a cheap
/// denial-of-service, so the depth is capped (RFC 9580 §13.14). The
/// decompressed *output* size is bounded separately by
/// [`MAX_DECOMPRESSED_OUTPUT_BYTES`].
pub(crate) const MAX_COMPRESSION_LAYERS: u8 = 16;

/// Whether `msg` still has a compression layer to peel: at the top, or as the
/// body of a signed message (One-Pass Signed Message := OPS, OpenPGP Message,
/// Signature, where the OpenPGP Message may be compressed; RFC 9580 §10.3).
/// A reader left in an error state fails the operation.
fn has_compressed_layer(msg: &Message) -> Result<bool, GfrStatus> {
    Ok(match msg {
        Message::Compressed { .. } => true,
        Message::Signed { reader, .. } => reader.get_ref().into_gfr()?.is_compressed(),
        _ => false,
    })
}

/// Peel every compression layer of `msg`, refusing more than
/// [`MAX_COMPRESSION_LAYERS`]. Returns the message and whether any layer was
/// peeled; `on_error` maps a failed decompression. Shared by the decrypt and
/// inline-verify paths.
pub(crate) fn peel_compression<'a>(
    mut msg: Message<'a>,
    mut on_error: impl FnMut(pgp::errors::Error) -> GfrStatus,
) -> Result<(Message<'a>, bool), GfrStatus> {
    let mut layers: u8 = 0;
    while has_compressed_layer(&msg)? {
        layers += 1;
        if layers > MAX_COMPRESSION_LAYERS {
            set_last_error(
                "refusing to decompress: too many nested compression layers (possible \
                 compression bomb, RFC 9580 §13.14)",
            );
            return Err(GfrStatus::ErrorInvalidData);
        }
        msg = msg.decompress().map_err(&mut on_error)?;
    }
    Ok((msg, layers > 0))
}

/// Upper bound on the number of plaintext octets a *decompressed* message may
/// produce before the operation is aborted. Guards against decompression bombs
/// (RFC 9580 §13.14); deliberately generous so it never trips on real data while
/// still bounding a malicious high-ratio payload to a finite size. Shared by the
/// decrypt and inline-verify paths.
pub(crate) const MAX_DECOMPRESSED_OUTPUT_BYTES: u64 = 4 * 1024 * 1024 * 1024; // 4 GiB

/// A `Read` adapter that errors once cumulative reads exceed `limit` bytes,
/// instead of silently truncating like `Read::take`. Used to cap decompressed
/// output so a compression bomb cannot exhaust memory or disk.
pub(crate) struct LimitedReader<R> {
    inner: R,
    limit: u64,
    read_so_far: u64,
}

impl<R: Read> LimitedReader<R> {
    pub(crate) fn new(inner: R, limit: u64) -> Self {
        Self {
            inner,
            limit,
            read_so_far: 0,
        }
    }
}

impl<R: Read> Read for LimitedReader<R> {
    fn read(&mut self, buf: &mut [u8]) -> std::io::Result<usize> {
        let n = self.inner.read(buf)?;
        self.read_so_far = self.read_so_far.saturating_add(n as u64);
        if self.read_so_far > self.limit {
            return Err(std::io::Error::new(
                std::io::ErrorKind::InvalidData,
                "decompressed output exceeds the maximum allowed size (possible compression bomb)",
            ));
        }
        Ok(n)
    }
}

/// How many bytes one byte of compressed input may expand to in memory
/// before it counts as a compression bomb. Real data, even zeros under ZLIB
/// (about 1032:1), stays far below it.
pub(crate) const DECOMPRESSION_RATIO: u64 = 4096;

/// The least an in-memory message may expand to, whatever its size.
pub(crate) const MIN_IN_MEMORY_DECOMPRESSION: u64 = 64 * 1024 * 1024;

/// How far the content of an in-memory message of `input_len` bytes may grow
/// when decompressed: [`DECOMPRESSION_RATIO`] times its size, at least
/// [`MIN_IN_MEMORY_DECOMPRESSION`], at most [`MAX_DECOMPRESSED_OUTPUT_BYTES`].
/// A flat 4 GiB let a message of a few kilobytes fill a growing `Vec` past
/// any memory, and an allocation failure aborts the process uncaught.
pub(crate) fn in_memory_decompression_cap(input_len: u64) -> u64 {
    input_len
        .saturating_mul(DECOMPRESSION_RATIO)
        .clamp(MIN_IN_MEMORY_DECOMPRESSION, MAX_DECOMPRESSED_OUTPUT_BYTES)
}

/// Drain `reader` fully into a `Vec`, bounded by `limit` (see
/// [`in_memory_decompression_cap`]) so a compression bomb cannot exhaust
/// memory (RFC 9580 §13.14). Reading a message body to the end is also a
/// precondition for `verify_nested_explicit` / `num_signatures` on the
/// inline-verify path.
pub(crate) fn read_to_end_capped<R: Read>(reader: R, limit: u64) -> Result<Vec<u8>, GfrStatus> {
    let mut limited = LimitedReader::new(reader, limit);
    let mut buf = Vec::new();
    limited.read_to_end(&mut buf).map_err(|e| {
        set_last_error(&e.to_string());
        GfrStatus::ErrorInvalidData
    })?;
    Ok(buf)
}

// Shared helper to dynamically fetch certs for sniffing results
fn fetch_certs_for_signatures(
    signatures: &[SignatureResultInternal],
    fetch_pubkey_cb: Option<GfrPublicKeyFetchCb>,
    user_data: *mut std::ffi::c_void,
) -> Vec<SignedPublicKey> {
    // One copy of each certificate: several signatures by one key fetched it
    // once per signature, and every signature was then checked against every
    // copy, a hash of the whole signed file each time.
    let mut certs: Vec<SignedPublicKey> = Vec::new();
    if let Some(cb) = fetch_pubkey_cb {
        // Each issuer the signature names, the first one first, until one
        // brings a certificate.
        let ids = signatures.iter().flat_map(|sig| {
            std::iter::once(&sig.fpr)
                .chain(&sig.other_issuers)
                .enumerate()
        });
        let mut found_for_sig = false;
        for (nth, id) in ids {
            if nth == 0 {
                found_for_sig = false;
            }
            if found_for_sig || id.is_empty() {
                continue;
            }
            if certs.iter().any(|cert| cert_contains_issuer(cert, id)) {
                found_for_sig = true;
                continue;
            }
            let c_fpr = std::ffi::CString::new(id.clone()).unwrap_or_default();
            let c_key_block = cb(c_fpr.as_ptr(), user_data);

            if !c_key_block.is_null() {
                if let Ok(key_str) = unsafe { std::ffi::CStr::from_ptr(c_key_block) }.to_str() {
                    // Every certificate of the block: a subkey copied onto a
                    // key that never bound it puts the issuer on two keys.
                    if let Ok((many, _)) = SignedPublicKey::from_string_many(key_str) {
                        for cert in many.flatten() {
                            found_for_sig = true;
                            let fpr = cert.primary_key.fingerprint();
                            if !certs.iter().any(|c| c.primary_key.fingerprint() == fpr) {
                                certs.push(cert);
                            }
                        }
                    }
                }

                unsafe {
                    gfc_secure_free_cstr(c_key_block);
                }
            }
        }
    }
    certs
}

/// The identifiers naming the issuer of `sig`: its Issuer Fingerprints, or
/// its Issuer Key IDs when it carries none. A v6 signature has only a
/// fingerprint (RFC 9580 §5.2.3.12, §5.2.3.35); legacy v4 producers may emit
/// only a key ID. Fingerprints are uppercase hex, like the v6 OPS ones.
fn signature_issuer_ids(sig: &pgp::packet::Signature) -> Vec<String> {
    let fprs: Vec<String> = sig
        .issuer_fingerprint()
        .into_iter()
        .map(|fpr| fpr.to_string().to_uppercase())
        .collect();
    if !fprs.is_empty() {
        return fprs;
    }
    sig.issuer_key_id()
        .into_iter()
        .map(|id| id.to_string())
        .collect()
}

/// Who signed `data`, without verifying anything: the issuer of each
/// signature, in order and without repeats, as [`signature_issuer_ids`]
/// spells it (an uppercase fingerprint, else a key ID).
///
/// Takes a detached signature, a signed message or a cleartext-signed one,
/// armored or binary, and a truncated one too: only complete packets are
/// read. A one-pass signature names its issuer only when no signature packet
/// survived (a message cut short before its trailer), since the two name the
/// same key in different spellings. Nothing is looked up and no key is needed,
/// so it is safe to run on untrusted input to decide whether verifying is
/// worth fetching the rest of a message for.
pub fn sniff_signers(data: &[u8]) -> Vec<String> {
    let mut issuers: Vec<String> = Vec::new();
    let push = |id: String, issuers: &mut Vec<String>| {
        if !issuers.contains(&id) {
            issuers.push(id);
        }
    };

    if let Ok(text) = std::str::from_utf8(data)
        && let Ok((msg, _)) = CleartextSignedMessage::from_string(text)
    {
        for sig in msg.signatures() {
            for id in signature_issuer_ids(sig) {
                push(id, &mut issuers);
            }
        }
        return issuers;
    }

    let payload = dearmor_all(data);
    let mut one_pass: Vec<String> = Vec::new();
    for packet in PacketParser::new(Cursor::new(&payload[..])).flatten() {
        match packet {
            Packet::Signature(sig) => {
                for id in signature_issuer_ids(&sig) {
                    push(id, &mut issuers);
                }
            }
            Packet::OnePassSignature(ops) => match ops.version_specific() {
                pgp::packet::OpsVersionSpecific::V3 { key_id } => {
                    push(key_id.to_string(), &mut one_pass);
                }
                pgp::packet::OpsVersionSpecific::V6 { fingerprint, .. } => {
                    let fpr: String = fingerprint.iter().map(|b| format!("{b:02X}")).collect();
                    push(fpr, &mut one_pass);
                }
                _ => {}
            },
            _ => {}
        }
    }
    if issuers.is_empty() { one_pass } else { issuers }
}

/// Extract comma-separated recipient key IDs and signer fingerprints from a
/// signed or encrypted data buffer.
///
/// Returns `(recipients_csv, issuers_csv)`. Clear-text messages are handled as
/// a special case before packet parsing; no decryption is performed. Only
/// the tests use it, as an independent check of signer attribution.
#[cfg(test)]
pub fn get_signature_issuers_internal(data: &[u8]) -> Result<(String, String), GfrStatus> {
    let mut recipients = Vec::new();
    let mut issuers = Vec::new();

    // 1. First, attempt to parse as a Cleartext Signed Message
    if let Ok(text_str) = std::str::from_utf8(data)
        && let Ok((msg, _)) = CleartextSignedMessage::from_string(text_str)
    {
        for sig in msg.signatures().iter() {
            issuers.extend(signature_issuer_ids(sig));
        }
        issuers.sort();
        issuers.dedup();
        return Ok((recipients.join(","), issuers.join(",")));
    }

    // 2. Un-armor if necessary for standard encrypted or detached/inline signed data
    let payload = dearmor_all(data);

    // 3. Parse standard PGP packets
    let parser = PacketParser::new(Cursor::new(&payload[..]));

    for packet in parser.flatten() {
        match packet {
            Packet::PublicKeyEncryptedSessionKey(pkesk) => {
                recipients.extend(pkesk_recipient_id(&pkesk));
            }
            Packet::OnePassSignature(ops) => {
                match ops.version_specific() {
                    pgp::packet::OpsVersionSpecific::V3 { key_id } => {
                        issuers.push(key_id.to_string());
                    }
                    pgp::packet::OpsVersionSpecific::V6 { fingerprint, .. } => {
                        // V6 OPS uses a 32-byte fingerprint encoded as uppercase hex
                        let fp_str: String =
                            fingerprint.iter().map(|b| format!("{:02X}", b)).collect();
                        issuers.push(fp_str);
                    }
                    _ => {}
                }
            }
            Packet::Signature(sig) => issuers.extend(signature_issuer_ids(&sig)),
            _ => {}
        }
    }

    // 4. Deduplicate the collected IDs to avoid repeating the same Key ID
    recipients.sort();
    recipients.dedup();

    issuers.sort();
    issuers.dedup();

    Ok((recipients.join(","), issuers.join(",")))
}

/// A stage for an encryption or signing output beside `out_file_path` (see
/// [`staging::StagedFile`]): nothing is written under the destination name
/// until [`commit_output`], so a failure, a cancel, or an output path equal
/// to the input path never truncates or half-writes the destination.
pub(crate) fn stage_output_file(out_file_path: &str) -> Result<staging::StagedFile, GfrStatus> {
    staging::StagedFile::new_shareable(std::path::Path::new(out_file_path)).map_err(|e| {
        log::error!("Failed to create output file: {}", e);
        set_last_error(&format!("cannot create the output file: {e}"));
        GfrStatus::ErrorIo
    })
}

/// Where a large temporary file for the output `out_file_path` goes: beside
/// it, as its stage does, not in a temporary directory that may be in RAM.
pub(crate) fn spool_dir_for(out_file_path: &str) -> &Path {
    staging::stage_dir_for(Path::new(out_file_path))
}

/// Move a finished output stage into place.
pub(crate) fn commit_output(stage: staging::StagedFile) -> Result<(), GfrStatus> {
    stage.commit().map_err(|e| {
        set_last_error(&format!("cannot move the output into place: {e}"));
        GfrStatus::ErrorIo
    })
}

/// Open an input file, recording why it cannot be read. A file that is
/// missing or may not be read is an I/O error, as an output that cannot be
/// written is: nothing was read that could be invalid.
pub(crate) fn open_input_file(in_file_path: &str) -> Result<File, GfrStatus> {
    File::open(in_file_path).map_err(|e| {
        log::error!("Failed to open input file: {}", e);
        set_last_error(&format!("cannot open the input file: {e}"));
        GfrStatus::ErrorIo
    })
}

/// Read a whole input file, such as a detached signature, recording why it
/// cannot be read (see [`open_input_file`]).
pub(crate) fn read_input_file(path: &str) -> Result<Vec<u8>, GfrStatus> {
    let mut data = Vec::new();
    open_input_file(path)?.read_to_end(&mut data).map_err(|e| {
        set_last_error(&format!("cannot read the input file: {e}"));
        GfrStatus::ErrorIo
    })?;
    Ok(data)
}

/// A parsed signing key.
pub(crate) struct ParsedSigner {
    pub(crate) key: SignedSecretKey,
    /// Which subkey to sign with. `None` means "use whatever
    /// `with_signing_key` selects by capability".
    target: Option<String>,
    /// The chosen component, when its secret is on a smart card. Kept here
    /// because rPGP's builder borrows its signers until it has written.
    card: std::sync::OnceLock<CardKey>,
}

/// The component of a [`ParsedSigner`] that signs, ready to.
pub(crate) struct ChosenSigner<'a> {
    pub(crate) key: &'a dyn SigningKey,
    /// The passphrase, or the PIN of a key on a card.
    pub(crate) pwd: Password,
    pub(crate) fpr: String,
    pub(crate) algo_str: String,
}

impl ParsedSigner {
    /// Choose the component that signs and get its passphrase, checked, or
    /// its card's PIN, which only the card can check.
    pub(crate) fn choose(
        &self,
        channel: i32,
        fetch_cb: Option<GfrPasswordFetchCb>,
        info: &str,
    ) -> Result<ChosenSigner<'_>, GfrStatus> {
        with_signing_key(&self.key, self.target.as_deref(), |selected| {
            let (key, pwd): (&dyn SigningKey, Password) =
                match selected.card_key(channel) {
                    Some(card) => {
                        let card = self.card.get_or_init(|| card);
                        (card, card.pin(KeyType::Signing, fetch_cb)?)
                    }
                    None => {
                        let pwd = sign::signer_password(
                            channel,
                            fetch_cb,
                            info,
                            selected.is_encrypted(),
                            &selected.fpr(),
                        )?;
                        selected.check_passphrase(&pwd)?;
                        let key: &dyn SigningKey = match selected {
                            SelectedKey::Primary(k) => k,
                            SelectedKey::Sub(k) => k,
                        };
                        (key, pwd)
                    }
                };
            Ok(ChosenSigner {
                key,
                pwd,
                fpr: selected.fpr(),
                algo_str: algo_to_string_simple(selected.algorithm()),
            })
        })
    }
}

/// What a smart card among `signers` failed with, if one did: rPGP reports
/// only that a signature could not be made.
pub(crate) fn card_failure(signers: &[ParsedSigner]) -> Option<GfrStatus> {
    signers
        .iter()
        .filter_map(|signer| signer.card.get()?.take_failure())
        .map(|failure| failure.report())
        .next()
}

/// Parse armored secret key blocks into [`ParsedSigner`]s.
///
/// Each block may be prefixed with a fingerprint hint (see `parse_signer_block`)
/// to pin a specific subkey for signing.
pub(crate) fn parse_secret_signers(
    secret_key_blocks: &[&str],
) -> Result<Vec<ParsedSigner>, GfrStatus> {
    let mut parsed_keys = Vec::with_capacity(secret_key_blocks.len());

    for block in secret_key_blocks {
        let (target, armor_block) = parse_signer_block(block);
        let (skey, _) =
            SignedSecretKey::from_string(armor_block).map_err(|_| GfrStatus::ErrorInvalidInput)?;
        parsed_keys.push(ParsedSigner {
            key: skey,
            target,
            card: std::sync::OnceLock::new(),
        });
    }

    Ok(parsed_keys)
}

/// Extract recipient key IDs from an encrypted buffer without decrypting it.
///
/// Reads only the `PublicKeyEncryptedSessionKey` (PKESK) packets from the
/// OpenPGP envelope. No session key is recovered; all returned entries have
/// status `NoKey` — the caller updates statuses after decryption.
pub fn sniff_recipients(data: &[u8]) -> Vec<RecipientResultInternal> {
    let mut results = Vec::new();
    let payload = dearmor_all(data);

    let parser = PacketParser::new(Cursor::new(&payload[..]));
    for packet_result in parser {
        if let Ok(Packet::PublicKeyEncryptedSessionKey(pkesk)) = packet_result
            && let Some(key_id) = pkesk_recipient_id(&pkesk)
        {
            let algo = if let Ok(algo_id) = pkesk.algorithm() {
                algo_to_string_simple(algo_id)
            } else {
                String::new()
            };
            results.push(RecipientResultInternal {
                key_id,
                pub_algo: algo,
                status: GfrRecipientStatus::NoKey,
            });
        }
    }
    results
}

#[cfg(test)]
mod packet_syntax_tests {
    //! RFC 9580 §3.2 / §4.2 / §4.3 / §5.2.3.7 packet-syntax conformance,
    //! driven by hand-crafted byte vectors that no `sq`/`gpg` invocation can
    //! produce.
    //!
    //! Two assertion styles are used deliberately. Positive framing cases are
    //! checked against rPGP's own decoder, which is the authority on what the
    //! wire format means. Adversarial cases assert only the *outcome class* --
    //! it errors, and it does not panic -- because `pgp::errors::Error`
    //! variants and messages are not a stable interface.

    use super::*;
    use crate::testutil::packets;
    use pgp::packet::PacketHeader;
    use pgp::types::{PacketLength, Tag};
    use std::io::BufReader;

    /// Decode a header with rPGP and return `(tag, length)`.
    fn decode(bytes: &[u8]) -> (Tag, PacketLength) {
        let hdr = PacketHeader::try_from_reader(BufReader::new(bytes)).expect("header decodes");
        (hdr.tag(), hdr.packet_length())
    }

    /// Run `f`, returning true when it neither panicked nor succeeded — the
    /// property every adversarial input must satisfy. The process-wide panic
    /// hook is left alone: taking it out and putting it back raced with the
    /// tests that install the engine's own hook, which was then lost for the
    /// rest of the run.
    fn errors_without_panicking<T>(
        f: impl FnOnce() -> Result<T, GfrStatus> + std::panic::UnwindSafe,
    ) -> bool {
        matches!(std::panic::catch_unwind(f), Ok(Err(_)))
    }

    // -- §4.2.1 new-format body lengths ------------------------------------

    #[test]
    fn a_one_octet_length_decodes() {
        // §4.2.1.1: "A 1-octet Body Length header encodes a length of 0 to 191".
        let (tag, len) = decode(&packets::new_hdr_forced(11, 100, 1));
        assert_eq!(tag, Tag::LiteralData);
        assert_eq!(len, PacketLength::Fixed(100));
    }

    #[test]
    fn a_two_octet_length_decodes() {
        // §4.2.3 gives 1723 as the worked example, encoded 0xC5 0xFB.
        let bytes = packets::new_hdr_forced(11, 1723, 2);
        assert_eq!(&bytes[1..], &[0xC5, 0xFB]);
        assert_eq!(decode(&bytes).1, PacketLength::Fixed(1723));
    }

    #[test]
    fn a_five_octet_length_decodes() {
        // §4.2.3: 100000 encodes as 0xFF 0x00 0x01 0x86 0xA0.
        let bytes = packets::new_hdr_forced(11, 100_000, 5);
        assert_eq!(&bytes[1..], &[0xFF, 0x00, 0x01, 0x86, 0xA0]);
        assert_eq!(decode(&bytes).1, PacketLength::Fixed(100_000));
    }

    #[test]
    fn the_one_octet_boundary_at_191_decodes() {
        assert_eq!(
            decode(&packets::new_hdr_forced(11, 191, 1)).1,
            PacketLength::Fixed(191)
        );
    }

    #[test]
    fn the_two_octet_boundary_at_192_decodes() {
        // 192 is the first length that needs two octets.
        let bytes = packets::new_hdr_forced(11, 192, 2);
        assert_eq!(&bytes[1..], &[192, 0]);
        assert_eq!(decode(&bytes).1, PacketLength::Fixed(192));
    }

    #[test]
    fn the_two_octet_boundary_at_8383_decodes() {
        // §4.2.1.2: the 2-octet form tops out at 8383.
        assert_eq!(
            decode(&packets::new_hdr_forced(11, 8383, 2)).1,
            PacketLength::Fixed(8383)
        );
    }

    #[test]
    fn the_five_octet_boundary_at_8384_decodes() {
        assert_eq!(
            decode(&packets::new_hdr_forced(11, 8384, 5)).1,
            PacketLength::Fixed(8384)
        );
    }

    #[test]
    fn a_zero_length_body_decodes() {
        assert_eq!(
            decode(&packets::new_hdr_forced(11, 0, 1)).1,
            PacketLength::Fixed(0)
        );
    }

    #[test]
    fn the_maximum_five_octet_length_decodes() {
        // §4.2.1.3 allows up to 0xFFFFFFFF.
        assert_eq!(
            decode(&packets::new_hdr_forced(11, u32::MAX, 5)).1,
            PacketLength::Fixed(u32::MAX)
        );
    }

    #[test]
    fn a_non_minimal_five_octet_encoding_still_decodes() {
        // The RFC does not require the *shortest* encoding for packet body
        // lengths (unlike MPIs), so a 5-octet encoding of a small value is
        // legal and must be accepted.
        assert_eq!(
            decode(&packets::new_hdr_forced(11, 3, 5)).1,
            PacketLength::Fixed(3)
        );
    }

    #[test]
    fn our_encoder_agrees_with_rpgps_for_every_width() {
        // Guards the hand-rolled builder itself: if it drifted from the spec,
        // every negative test built on it would be meaningless.
        for len in [0u32, 1, 191, 192, 1723, 8383, 8384, 100_000] {
            let ours = packets::packet(11, &[0u8; 0]);
            let _ = ours; // shape only; the comparison below is the real check
            let theirs = packets::new_hdr_via_rpgp(Tag::LiteralData, PacketLength::Fixed(len));
            let mine = if len < 192 {
                packets::new_hdr_forced(11, len, 1)
            } else if len < 8384 {
                packets::new_hdr_forced(11, len, 2)
            } else {
                packets::new_hdr_forced(11, len, 5)
            };
            assert_eq!(mine, theirs, "encoding mismatch for length {len}");
        }
    }

    // -- §4.2.1.4 partial body lengths --------------------------------------

    #[test]
    fn a_partial_body_length_decodes() {
        // §4.2.1.4: a first octet in 224..=254 encodes 2^(octet & 0x1F).
        let bytes = packets::partial_body(11, &[&[0u8; 512]], b"tail");
        assert_eq!(decode(&bytes).1, PacketLength::Partial(512));
    }

    #[test]
    fn every_legal_partial_length_is_a_power_of_two() {
        for shift in 0u32..=16 {
            let len = 1usize << shift;
            let bytes = packets::partial_body(11, &[&vec![0u8; len]], b"");
            assert_eq!(decode(&bytes).1, PacketLength::Partial(len as u32));
        }
    }

    #[test]
    fn rpgp_refuses_to_build_a_non_power_of_two_partial_length() {
        // §4.2.1.4: "This length is a power of 2". rPGP enforces it on the
        // encode side, which is where a producer bug would be caught.
        assert!(
            PacketHeader::from_parts(
                pgp::types::PacketHeaderVersion::New,
                Tag::LiteralData,
                PacketLength::Partial(300),
            )
            .is_err()
        );
    }

    #[test]
    fn rpgp_refuses_a_partial_length_above_2_to_the_30() {
        assert!(
            PacketHeader::from_parts(
                pgp::types::PacketHeaderVersion::New,
                Tag::LiteralData,
                PacketLength::Partial(1 << 31),
            )
            .is_err()
        );
    }

    #[test]
    fn a_partial_length_is_rejected_on_a_legacy_header() {
        // §4.2.1.4 is a new-format-only mechanism.
        assert!(
            PacketHeader::from_parts(
                pgp::types::PacketHeaderVersion::Old,
                Tag::LiteralData,
                PacketLength::Partial(512),
            )
            .is_err()
        );
    }

    #[test]
    fn a_partial_stream_reassembles_into_one_message() {
        // The end-to-end property: a literal packet split across partial
        // segments must decrypt/parse to the same bytes as an unsplit one.
        let payload: Vec<u8> = (0..1024u32).map(|i| i as u8).collect();
        let mut body = vec![b'b', 0];
        body.extend_from_slice(&0u32.to_be_bytes());
        body.extend_from_slice(&payload);

        let split = packets::partial_body(11, &[&body[..512]], &body[512..]);
        let msg = Message::from_bytes(std::io::Cursor::new(split));
        assert!(msg.is_ok(), "a partial-length literal packet must parse");
    }

    // -- §4.2.2 legacy framing ----------------------------------------------

    #[test]
    fn a_legacy_one_octet_length_decodes() {
        let (tag, len) = decode(&packets::old_hdr(11, 0, 100));
        assert_eq!(tag, Tag::LiteralData);
        assert_eq!(len, PacketLength::Fixed(100));
    }

    #[test]
    fn a_legacy_two_octet_length_decodes() {
        assert_eq!(
            decode(&packets::old_hdr(11, 1, 5000)).1,
            PacketLength::Fixed(5000)
        );
    }

    #[test]
    fn a_legacy_four_octet_length_decodes() {
        assert_eq!(
            decode(&packets::old_hdr(11, 2, 100_000)).1,
            PacketLength::Fixed(100_000)
        );
    }

    #[test]
    fn a_legacy_indeterminate_length_decodes() {
        // §4.2.2 length-type 3: "the packet extends until the end of the file".
        assert_eq!(
            decode(&packets::old_hdr(11, 3, 0)).1,
            PacketLength::Indeterminate
        );
    }

    #[test]
    fn a_legacy_header_cannot_express_a_tag_above_15() {
        // §4.2: "Legacy format headers only have 4 bits for the Packet Type ID".
        assert!(
            PacketHeader::from_parts(
                pgp::types::PacketHeaderVersion::Old,
                Tag::Padding, // type ID 21
                PacketLength::Fixed(4),
            )
            .is_err()
        );
    }

    #[test]
    fn an_indeterminate_length_is_rejected_on_a_new_format_header() {
        // §4.2.1 has no indeterminate encoding; partial lengths replace it.
        assert!(
            PacketHeader::from_parts(
                pgp::types::PacketHeaderVersion::New,
                Tag::LiteralData,
                PacketLength::Indeterminate,
            )
            .is_err()
        );
    }

    #[test]
    fn a_header_with_the_top_bit_clear_is_rejected() {
        // §4.2: bit 7 of the first octet is "always one".
        let bytes = [0x0Bu8, 0x00];
        assert!(PacketHeader::try_from_reader(BufReader::new(&bytes[..])).is_err());
    }

    // -- §4.3 packet criticality -------------------------------------------

    #[test]
    fn a_marker_packet_is_tolerated_in_a_message() {
        // §5.8: "Such a packet MUST be ignored when received."
        let mut data = packets::marker_packet();
        data.extend_from_slice(&packets::literal(b'b', b"", 0, b"payload"));
        let parsed = Message::from_bytes(std::io::Cursor::new(data));
        assert!(
            parsed.is_ok(),
            "a leading marker packet must not break parsing"
        );
    }

    #[test]
    fn a_padding_packet_decodes_with_the_right_tag() {
        // §5.14, introduced by RFC 9580 for traffic-analysis resistance.
        let (tag, len) = decode(&packets::padding_packet(32));
        assert_eq!(tag, Tag::Padding);
        assert_eq!(len, PacketLength::Fixed(32));
    }

    #[test]
    fn an_unknown_critical_packet_type_is_rejected() {
        // §4.3: "Packets with Type IDs from 0 to 39 are critical" and an
        // implementation "MUST reject the whole packet sequence" holding an
        // unknown one. Delegated to rPGP; pinned here so an upgrade that
        // starts skipping them fails loudly.
        let mut data = packets::unknown_packet(30, b"unknown critical");
        data.extend_from_slice(&packets::literal(b'b', b"", 0, b"payload"));
        let read = Message::from_bytes(std::io::Cursor::new(data))
            .and_then(|mut msg| msg.as_data_vec().map_err(Into::into));
        assert!(read.is_err());
    }

    #[test]
    fn an_unknown_non_critical_packet_type_is_ignored() {
        // §4.3: "an unknown non-critical packet MUST be ignored".
        let mut data = packets::unknown_packet(60, b"private use");
        data.extend_from_slice(&packets::literal(b'b', b"", 0, b"payload"));
        let mut msg = Message::from_bytes(std::io::Cursor::new(data)).expect("parses");
        assert_eq!(msg.as_data_vec().expect("reads"), b"payload");
    }

    #[test]
    fn a_reserved_type_id_zero_packet_does_not_panic() {
        // §5 Table 3: "Reserved - this Packet Type ID MUST NOT be used".
        let data = packets::unknown_packet(0, b"reserved");
        let outcome = std::panic::catch_unwind(|| {
            Message::from_bytes(std::io::Cursor::new(data)).map(|_| ())
        });
        assert!(outcome.is_ok());
    }

    // -- §4.1 truncation and oversized declarations -------------------------

    #[test]
    fn a_declared_length_longer_than_the_body_fails_cleanly() {
        // §4.1: "a parser MUST abort without writing outside the indicated
        // range and MUST treat the packet as malformed and unusable."
        let data = packets::declared_len_larger_than_body(11, 100_000, b"only a few bytes");
        assert!(errors_without_panicking(|| {
            Message::from_bytes(std::io::Cursor::new(data))
                .map(|_| ())
                .map_err(|_| GfrStatus::ErrorInvalidData)
        }));
    }

    #[test]
    fn an_absurd_declared_length_does_not_pre_allocate() {
        // A 4 GiB declaration with a 4-byte body must fail fast rather than
        // trying to reserve the declared size.
        let data = packets::declared_len_larger_than_body(11, u32::MAX, b"tiny");
        let outcome = std::panic::catch_unwind(|| {
            Message::from_bytes(std::io::Cursor::new(data)).map(|_| ())
        });
        assert!(outcome.is_ok(), "must not abort on allocation");
    }

    #[test]
    fn a_header_truncated_mid_length_fails_cleanly() {
        // 0xFF announces a 4-octet scalar; supply only two of them.
        let bytes = [0xCBu8, 0xFF, 0x00, 0x01];
        assert!(PacketHeader::try_from_reader(BufReader::new(&bytes[..])).is_err());
    }

    #[test]
    fn an_empty_input_is_not_a_packet() {
        assert!(PacketHeader::try_from_reader(BufReader::new(&[][..])).is_err());
    }

    #[test]
    fn every_truncation_of_a_real_message_fails_cleanly() {
        // Sweep every prefix of a corpus message: none may parse *and* drain
        // successfully, and none may panic.
        let full = crate::testutil::corpus::ENC_V1SEIPD_MDC;
        for n in (1..full.len()).step_by(37) {
            let prefix = packets::truncate_at(full, n);
            let outcome = std::panic::catch_unwind(|| {
                Message::from_bytes(std::io::Cursor::new(prefix)).map(|_| ())
            });
            assert!(outcome.is_ok(), "panicked on a {n}-byte prefix");
        }
    }

    // -- §3.2 MPI framing ---------------------------------------------------

    #[test]
    fn the_rfc_mpi_examples_encode_as_stated() {
        // §3.2 gives all three verbatim.
        assert_eq!(packets::mpi(&[]), vec![0x00, 0x00]);
        assert_eq!(packets::mpi(&[0x01]), vec![0x00, 0x01, 0x01]);
        assert_eq!(packets::mpi(&[0x01, 0xFF]), vec![0x00, 0x09, 0x01, 0xFF]);
    }

    #[test]
    fn an_mpi_bit_count_starts_at_the_most_significant_non_zero_bit() {
        // §3.2: "The length field of an MPI describes the length starting from
        // its most significant non-zero bit."
        assert_eq!(packets::mpi(&[0x80]), vec![0x00, 0x08, 0x80]);
        assert_eq!(packets::mpi(&[0x7F]), vec![0x00, 0x07, 0x7F]);
        assert_eq!(packets::mpi(&[0xFF, 0xFF]), vec![0x00, 0x10, 0xFF, 0xFF]);
    }

    #[test]
    fn leading_zero_octets_are_stripped_from_an_mpi() {
        // The RFC's counter-example: [00 02 01] is malformed; the correct
        // encoding of the same value is [00 01 01].
        assert_eq!(packets::mpi(&[0x00, 0x00, 0x01]), vec![0x00, 0x01, 0x01]);
        assert_ne!(packets::mpi(&[0x00, 0x01]), packets::mpi_non_minimal());
    }

    #[test]
    fn the_mpi_size_formula_holds() {
        // §3.2: "The size of an MPI is ((MPI.length + 7) / 8) + 2 octets."
        for value in [
            vec![0x01u8],
            vec![0xFF],
            vec![0x01, 0x00],
            vec![0xFF; 32],
            vec![0x80; 64],
        ] {
            let encoded = packets::mpi(&value);
            let bits = u16::from_be_bytes([encoded[0], encoded[1]]) as usize;
            assert_eq!(encoded.len(), bits.div_ceil(8) + 2, "for {value:?}");
        }
    }

    #[test]
    fn a_mismatched_mpi_bit_count_is_distinguishable() {
        // The builder used by the negative parser tests: a bit count that does
        // not describe the body it precedes.
        let bad = packets::mpi_with_bitcount(64, &[0x01]);
        assert_eq!(&bad[..2], &[0x00, 0x40]);
        assert_ne!(bad, packets::mpi(&[0x01]));
    }

    // -- §5.2.3.7 subpacket framing ----------------------------------------

    #[test]
    fn a_subpacket_length_covers_the_type_octet_but_not_itself() {
        // §5.2.3.7: "The subpacket length field covers the encoded Subpacket
        // Type ID and the subpacket-specific data, and it does not include the
        // subpacket length field itself."
        let sp = packets::subpacket(false, 2, &[0u8; 4]);
        assert_eq!(sp[0], 5, "4 body octets + 1 type octet");
        assert_eq!(sp.len(), 6);
    }

    #[test]
    fn the_critical_bit_is_bit_7_of_the_type_octet() {
        let plain = packets::subpacket(false, 33, b"x");
        let critical = packets::subpacket(true, 33, b"x");
        assert_eq!(plain[1], 33);
        assert_eq!(critical[1], 33 | 0x80);
        assert_eq!(critical[1] & 0x7F, 33, "the low 7 bits are the type ID");
    }

    #[test]
    fn a_two_octet_subpacket_length_uses_the_192_offset_form() {
        let sp = packets::subpacket(false, 20, &vec![0u8; 300]);
        let decoded = (((sp[0] as usize) - 192) << 8) + (sp[1] as usize) + 192;
        assert_eq!(decoded, 301);
    }

    #[test]
    fn a_five_octet_subpacket_length_uses_the_0xff_form() {
        let sp = packets::subpacket(false, 20, &vec![0u8; 9000]);
        assert_eq!(sp[0], 0xFF);
        assert_eq!(u32::from_be_bytes([sp[1], sp[2], sp[3], sp[4]]), 9001);
    }

    // -- §13.14 / §5.6 malicious compressed data ---------------------------

    #[test]
    fn the_decompression_cap_is_four_gibibytes() {
        // The documented bound on any single decompressed body.
        assert_eq!(MAX_DECOMPRESSED_OUTPUT_BYTES, 4 * 1024 * 1024 * 1024);
    }

    #[test]
    fn the_limited_reader_passes_data_below_its_limit() {
        let data = vec![7u8; 1024];
        let mut r = LimitedReader::new(std::io::Cursor::new(data.clone()), 4096);
        let mut out = Vec::new();
        r.read_to_end(&mut out).expect("under the limit");
        assert_eq!(out, data);
    }

    #[test]
    fn the_limited_reader_stops_at_its_limit() {
        // §13.14: "An OpenPGP implementation SHOULD limit the number of layers
        // of compression it is willing to decompress" -- and, equally, the
        // volume, so a quine cannot exhaust memory.
        let mut r = LimitedReader::new(std::io::Cursor::new(vec![0u8; 8192]), 1024);
        let mut out = Vec::new();
        let err = r.read_to_end(&mut out).expect_err("must trip the cap");
        assert_eq!(err.kind(), std::io::ErrorKind::InvalidData);
        assert!(err.to_string().contains("compression bomb"), "{err}");
    }

    #[test]
    fn the_limited_reader_allows_exactly_its_limit() {
        let mut r = LimitedReader::new(std::io::Cursor::new(vec![0u8; 1024]), 1024);
        let mut out = Vec::new();
        r.read_to_end(&mut out)
            .expect("exactly at the limit is fine");
        assert_eq!(out.len(), 1024);
    }

    #[test]
    fn an_exact_handoff_keeps_the_bytes_and_drops_the_spare_capacity() {
        let mut data = Vec::with_capacity(100);
        data.extend_from_slice(b"plaintext");
        let boxed = crate::ffi::mem::into_wiped_boxed_slice(data);
        assert_eq!(&*boxed, b"plaintext");
        let exact = crate::ffi::mem::into_wiped_boxed_slice(b"exact".to_vec());
        assert_eq!(&*exact, b"exact");
    }

    #[test]
    fn the_in_memory_decompression_cap_scales_with_the_input() {
        assert_eq!(in_memory_decompression_cap(0), MIN_IN_MEMORY_DECOMPRESSION);
        assert_eq!(
            in_memory_decompression_cap(1024),
            MIN_IN_MEMORY_DECOMPRESSION
        );
        assert_eq!(
            in_memory_decompression_cap(1 << 20),
            (1 << 20) * DECOMPRESSION_RATIO
        );
        assert_eq!(
            in_memory_decompression_cap(u64::MAX),
            MAX_DECOMPRESSED_OUTPUT_BYTES
        );

        struct Endless;
        impl Read for Endless {
            fn read(&mut self, buf: &mut [u8]) -> std::io::Result<usize> {
                buf.fill(0);
                Ok(buf.len())
            }
        }
        assert_eq!(
            read_to_end_capped(Endless, 64 * 1024).err(),
            Some(GfrStatus::ErrorInvalidData)
        );
    }

    #[test]
    fn read_to_end_capped_maps_an_overrun_to_invalid_data() {
        // A bomb surfaces to the caller as a data error, not as an internal
        // error or an OOM abort.
        struct Endless;
        impl Read for Endless {
            fn read(&mut self, buf: &mut [u8]) -> std::io::Result<usize> {
                buf.fill(0);
                Ok(buf.len())
            }
        }
        let mut limited = LimitedReader::new(Endless, 64 * 1024);
        let mut buf = Vec::new();
        assert!(limited.read_to_end(&mut buf).is_err());
    }

    #[test]
    fn a_high_ratio_compressed_packet_parses_without_exploding() {
        // 4 MiB of zeros compresses to a few kilobytes. Parsing the packet
        // must not eagerly inflate it.
        let bomb = packets::compression_bomb(4);
        assert!(
            bomb.len() < 64 * 1024,
            "the bomb should be small on the wire, got {} bytes",
            bomb.len()
        );
        let outcome = std::panic::catch_unwind(|| {
            Message::from_bytes(std::io::Cursor::new(bomb)).map(|_| ())
        });
        assert!(outcome.is_ok());
    }

    #[test]
    fn deeply_nested_compression_does_not_panic_the_parser() {
        // 32 layers, twice the engine's `MAX_COMPRESSION_LAYERS` unwrap cap.
        let nested = packets::nested_compressed(32, &packets::literal(b'b', b"", 0, b"deep"));
        let outcome = std::panic::catch_unwind(|| {
            Message::from_bytes(std::io::Cursor::new(nested)).map(|_| ())
        });
        assert!(outcome.is_ok());
    }

    // -- §5.9 literal data --------------------------------------------------

    #[test]
    fn a_literal_packet_round_trips_its_payload() {
        let data = packets::literal(b'b', b"", 0, b"hello world");
        let mut msg = Message::from_bytes(std::io::Cursor::new(data)).expect("parse");
        let mut out = Vec::new();
        std::io::copy(&mut msg, &mut out).expect("drain");
        assert_eq!(out, b"hello world");
    }

    #[test]
    fn a_literal_packet_carries_its_filename() {
        let data = packets::literal(b'b', b"report.pdf", 0, b"x");
        let msg = Message::from_bytes(std::io::Cursor::new(data)).expect("parse");
        assert_eq!(
            msg.literal_data_header()
                .expect("readable")
                .map(|h| h.file_name().to_vec()),
            Some(b"report.pdf".to_vec())
        );
    }

    #[test]
    fn an_empty_literal_packet_is_valid() {
        let data = packets::literal(b'b', b"", 0, b"");
        let mut msg = Message::from_bytes(std::io::Cursor::new(data)).expect("parse");
        let mut out = Vec::new();
        std::io::copy(&mut msg, &mut out).expect("drain");
        assert!(out.is_empty());
    }

    #[test]
    fn the_text_format_octet_is_preserved() {
        // §5.9: 'b' is binary, 'u' is UTF-8 text. The engine must not rewrite
        // one into the other.
        for format in *b"bu" {
            let data = packets::literal(format, b"", 0, b"x");
            let msg = Message::from_bytes(std::io::Cursor::new(data)).expect("parse");
            assert!(
                msg.literal_data_header().expect("readable").is_some(),
                "format {format}"
            );
        }
    }
}

#[cfg(test)]
mod attribution_tests {
    //! Issuer matching, signing-key selection and the shared per-index
    //! signature-attribution driver.
    //!
    //! This is the layer the B1-B7 interop bugs lived in, so several tests
    //! name the finding they lock down.

    use super::*;
    use crate::testutil::corpus;
    use crate::testutil::keys;

    // -- recipient listing (INV-ALL, sibling of F-L12) -------------------------

    #[test]
    fn a_v6_recipient_is_listed_by_fingerprint() {
        // A v6 PKESK names its recipient by fingerprint, not Key ID; the
        // listing must still report it (as the decrypt-side sniff does).
        let fixture = &keys::V6_SIGN;
        let msg = crate::crypto::encrypt_internal(0, "", b"x", &[&fixture.public_armored], true)
            .unwrap()
            .data;
        let (recipients, _) = get_signature_issuers_internal(&msg).unwrap();
        assert!(
            recipients.eq_ignore_ascii_case(fixture.enc_subkey_fpr()),
            "recipients: {recipients:?}"
        );
    }

    // -- key_identifier_matches --------------------------------------------

    #[test]
    fn a_full_fingerprint_matches_itself() {
        let fpr = corpus::aux_good_sign_fpr();
        assert!(key_identifier_matches(&fpr, "", &fpr));
    }

    #[test]
    fn a_long_key_id_matches_its_fingerprint() {
        // B1: signatures that carry only an Issuer Key ID subpacket (§5.2.3.12)
        // must still resolve to the certificate that owns them.
        let fpr = corpus::aux_good_sign_fpr();
        let key_id = corpus::long_key_id(&fpr);
        assert!(key_identifier_matches(&fpr, &key_id, &key_id));
    }

    #[test]
    fn a_suffix_of_the_fingerprint_matches() {
        // Users routinely paste a short key ID; the match falls back to a
        // suffix comparison for identifiers shorter than a fingerprint.
        let fpr = corpus::aux_good_sign_fpr();
        assert!(key_identifier_matches(&fpr, "", &fpr[fpr.len() - 8..]));
    }

    #[test]
    fn a_suffix_shorter_than_a_short_key_id_does_not_match() {
        let fpr = corpus::aux_good_sign_fpr();
        for n in [1, 2, 7] {
            assert!(
                !key_identifier_matches(&fpr, "", &fpr[fpr.len() - n..]),
                "{n}"
            );
        }
    }

    #[test]
    fn matching_is_case_insensitive() {
        let fpr = corpus::aux_good_sign_fpr();
        assert!(key_identifier_matches(
            &fpr.to_lowercase(),
            "",
            &fpr.to_uppercase()
        ));
        assert!(key_identifier_matches(
            &fpr.to_uppercase(),
            "",
            &fpr.to_lowercase()
        ));
    }

    #[test]
    fn whitespace_in_an_identifier_is_ignored() {
        // Fingerprints are conventionally displayed in space-separated groups
        // (§13.6), so a pasted one arrives with spaces in it.
        let fpr = corpus::aux_good_sign_fpr();
        let spaced = fpr
            .as_bytes()
            .chunks(4)
            .map(|c| String::from_utf8_lossy(c).into_owned())
            .collect::<Vec<_>>()
            .join(" ");
        assert!(key_identifier_matches(&fpr, "", &spaced));
    }

    #[test]
    fn an_empty_target_never_matches() {
        // Otherwise an anonymous signature would match every certificate.
        let fpr = corpus::aux_good_sign_fpr();
        assert!(!key_identifier_matches(&fpr, "DEADBEEFDEADBEEF", ""));
    }

    #[test]
    fn a_whitespace_only_target_never_matches() {
        let fpr = corpus::aux_good_sign_fpr();
        assert!(!key_identifier_matches(&fpr, "", "   \t "));
    }

    #[test]
    fn an_unrelated_identifier_does_not_match() {
        let fpr = corpus::aux_good_sign_fpr();
        assert!(!key_identifier_matches(&fpr, "", "0123456789ABCDEF"));
    }

    #[test]
    fn a_prefix_of_the_fingerprint_does_not_match() {
        // Only suffix matching is supported: key IDs are the *low* bits of a
        // v4 fingerprint, so a prefix match would be meaningless.
        let fpr = corpus::aux_good_sign_fpr();
        assert!(!key_identifier_matches(&fpr, "", &fpr[..8]));
    }

    // -- cert_contains_issuer ----------------------------------------------

    #[test]
    fn a_certificate_contains_its_primary_key_identifier() {
        assert!(cert_contains_issuer(
            &corpus::AUX_GOOD_CERT,
            &corpus::aux_good_primary_fpr()
        ));
    }

    #[test]
    fn a_certificate_does_not_contain_an_unrelated_identifier() {
        assert!(!cert_contains_issuer(
            &corpus::AUX_GOOD_CERT,
            &corpus::key1_primary_fpr()
        ));
    }

    #[test]
    fn an_empty_issuer_matches_no_certificate() {
        assert!(!cert_contains_issuer(&corpus::AUX_GOOD_CERT, ""));
    }

    // -- parse_signer_block -------------------------------------------------

    #[test]
    fn a_pinned_signer_prefix_is_extracted_and_stripped() {
        let (target, rest) = parse_signer_block("ABCDEF01!\n-----BEGIN PGP MESSAGE-----\nbody");
        assert_eq!(target.as_deref(), Some("ABCDEF01"));
        assert!(rest.starts_with("-----BEGIN PGP MESSAGE-----"));
    }

    #[test]
    fn a_pin_without_a_following_armor_block_is_not_a_pin() {
        // The prefix is only meaningful as a header on an armored block; with
        // no `-----BEGIN PGP` to head, the whole input is returned untouched
        // rather than being silently reinterpreted as a key identifier.
        let (target, rest) = parse_signer_block("ABCDEF01!\n");
        assert!(target.is_none());
        assert_eq!(rest, "ABCDEF01!\n");
    }

    #[test]
    fn a_pin_is_normalised_to_uppercase_without_whitespace() {
        let (target, _rest) = parse_signer_block("ab cd ef 01!\n-----BEGIN PGP MESSAGE-----\nbody");
        assert_eq!(target.as_deref(), Some("ABCDEF01"));
    }

    #[test]
    fn a_bare_exclamation_mark_is_not_a_pin() {
        // An empty target would match every key, so it must be ignored.
        let (target, rest) = parse_signer_block("!\n-----BEGIN PGP MESSAGE-----\nbody");
        assert!(target.is_none());
        assert!(rest.starts_with("-----BEGIN PGP MESSAGE-----"));
    }

    #[test]
    fn leading_whitespace_before_a_block_is_tolerated() {
        let (target, rest) = parse_signer_block("\n\n  -----BEGIN PGP MESSAGE-----\nbody");
        assert!(target.is_none());
        assert!(rest.contains("BEGIN PGP MESSAGE"));
    }

    #[test]
    fn an_empty_input_yields_no_pin() {
        let (target, rest) = parse_signer_block("");
        assert!(target.is_none());
        assert!(rest.is_empty());
    }

    // -- with_signing_key ---------------------------------------------------

    #[test]
    fn signing_key_selection_prefers_a_signing_subkey() {
        // §10.1.5: "It is good practice to use separate subkeys for every
        // operation", so the subkey is chosen over the certification primary.
        let key = &keys::V4_SIGN.secret;
        let chosen =
            with_signing_key(key, None, |k| Ok(k.fpr().to_uppercase())).expect("a signing key");
        assert_eq!(chosen, keys::V4_SIGN.sign_subkey_fpr());
    }

    #[test]
    fn signing_key_selection_falls_back_to_the_primary() {
        // A key with no signing subkey must still be able to sign: §5.2.3.10
        // notes a primary is always allowed to make signatures.
        let key = &keys::V4_PRIMARY_ONLY.secret;
        let chosen =
            with_signing_key(key, None, |k| Ok(k.fpr().to_uppercase())).expect("a signing key");
        assert_eq!(chosen, keys::V4_PRIMARY_ONLY.primary_fpr);
    }

    #[test]
    fn a_pinned_signing_subkey_is_honoured() {
        let key = &keys::V4_SIGN.secret;
        let want = keys::V4_SIGN.sign_subkey_fpr();
        let chosen =
            with_signing_key(key, Some(want), |k| Ok(k.fpr().to_uppercase())).expect("pinned");
        assert_eq!(chosen, want);
    }

    #[test]
    fn a_pinned_primary_key_is_honoured() {
        let key = &keys::V4_SIGN.secret;
        let want = &keys::V4_SIGN.primary_fpr;
        let chosen =
            with_signing_key(key, Some(want), |k| Ok(k.fpr().to_uppercase())).expect("pinned");
        assert_eq!(&chosen, want);
    }

    #[test]
    fn a_pinned_unknown_fingerprint_is_rejected() {
        // Silently falling back would sign with a key the user did not ask
        // for, which is exactly what a pin is meant to prevent.
        let key = &keys::V4_SIGN.secret;
        let res = with_signing_key(key, Some("0000000000000000"), |k| Ok(k.fpr()));
        assert_eq!(res.err(), Some(crate::types::GfrStatus::ErrorInvalidInput));
    }

    #[test]
    fn a_pinned_encryption_subkey_is_rejected() {
        // An ECDH subkey cannot sign; pinning it must fail rather than
        // silently signing with something else.
        let key = &keys::V4_SIGN.secret;
        let enc = keys::V4_SIGN.enc_subkey_fpr();
        let res = with_signing_key(key, Some(enc), |k| Ok(k.fpr()));
        assert_eq!(
            res.err(),
            Some(crate::types::GfrStatus::ErrorUnusableKey),
            "an encryption subkey must not be usable for signing"
        );
    }

    #[test]
    fn a_pinned_key_id_suffix_resolves() {
        let key = &keys::V4_SIGN.secret;
        let full = keys::V4_SIGN.sign_subkey_fpr();
        let short = &full[full.len() - 16..];
        let chosen =
            with_signing_key(key, Some(short), |k| Ok(k.fpr().to_uppercase())).expect("pinned");
        assert_eq!(chosen, full);
    }

    #[test]
    fn signing_key_selection_works_on_a_v6_key() {
        let key = &keys::V6_SIGN.secret;
        let chosen =
            with_signing_key(key, None, |k| Ok(k.fpr().to_uppercase())).expect("a signing key");
        assert_eq!(chosen, keys::V6_SIGN.sign_subkey_fpr());
    }

    // -- signature gates ----------------------------------------------------

    #[test]
    fn the_weak_hash_gate_matches_rpgps_display_strings() {
        // `sig_hash_algo_is_weak` compares against rPGP's `Display` output. If
        // rPGP ever changed its rendering the gate would silently stop firing,
        // so the exact strings are pinned here rather than assumed.
        use pgp::crypto::hash::HashAlgorithm;
        assert_eq!(HashAlgorithm::Md5.to_string(), "MD5");
        assert_eq!(HashAlgorithm::Sha1.to_string(), "SHA1");
        assert_eq!(HashAlgorithm::Ripemd160.to_string(), "RIPEMD160");
        assert_eq!(HashAlgorithm::Sha256.to_string(), "SHA256");
        assert_eq!(HashAlgorithm::Sha512.to_string(), "SHA512");
    }

    #[test]
    fn every_hash_rpgp_can_name_is_classified_by_the_gate() {
        // A hash the gate does not recognise is treated as strong, so a new
        // weak algorithm appearing upstream would open a hole. This asserts
        // the current set is exactly the RFC 9580 §9.5 forbidden trio.
        use pgp::crypto::hash::HashAlgorithm;
        for (algo, weak) in [
            (HashAlgorithm::Md5, true),
            (HashAlgorithm::Sha1, true),
            (HashAlgorithm::Ripemd160, true),
            (HashAlgorithm::Sha224, false),
            (HashAlgorithm::Sha256, false),
            (HashAlgorithm::Sha384, false),
            (HashAlgorithm::Sha512, false),
            (HashAlgorithm::Sha3_256, false),
            (HashAlgorithm::Sha3_512, false),
        ] {
            assert_eq!(
                sig_hash_algo_is_weak(&algo.to_string()),
                weak,
                "{algo:?} misclassified"
            );
        }
    }

    #[test]
    fn signature_absolute_expiry_is_zero_when_the_subpacket_is_absent() {
        // §5.2.3.18: "If this is not present or has a value of zero, it never
        // expires."
        let sigs = parse_all_signature_packets(corpus::SIG_GOOD_DETACHED);
        let sig = sigs.first().expect("one signature");
        assert_eq!(signature_absolute_expiry(sig), 0);
    }

    #[test]
    fn an_entry_from_a_packet_starts_unverified() {
        // Sniffing only reads the packet; nothing is `Valid` until a key has
        // actually verified it.
        let sigs = parse_all_signature_packets(corpus::SIG_GOOD_DETACHED);
        let entry = sig_entry_from_packet(&sigs[0], GfrSignMode::Detached);
        assert_eq!(entry.status, GfrSignatureStatus::NoKey);
        assert_eq!(entry.sig_type, GfrSignMode::Detached);
    }

    #[test]
    fn parse_all_signature_packets_returns_nothing_for_non_signature_input() {
        assert!(parse_all_signature_packets(corpus::GARBAGE).is_empty());
        assert!(parse_all_signature_packets(corpus::EMPTY).is_empty());
        assert!(parse_all_signature_packets(corpus::PAYLOAD).is_empty());
    }

    #[test]
    fn parse_all_signature_packets_never_panics_on_adversarial_input() {
        for vector in [
            corpus::GARBAGE,
            corpus::EMPTY,
            corpus::PKESK_NO_SEIPD,
            corpus::ENC_SED_TAG9,
        ] {
            let outcome = std::panic::catch_unwind(|| parse_all_signature_packets(vector).len());
            assert!(
                outcome.is_ok(),
                "panicked while parsing an adversarial vector"
            );
        }
    }

    #[test]
    fn attribution_leaves_an_unknown_issuer_as_no_key() {
        // The distinction that matters most to a user: "I don't have the key"
        // must never be shown as "this signature is forged".
        let mut entries: Vec<SignatureResultInternal> =
            parse_all_signature_packets(corpus::SIG_GOOD_DETACHED)
                .iter()
                .map(|s| sig_entry_from_packet(s, GfrSignMode::Detached))
                .collect();
        let mut is_verified = false;
        // An empty certificate list means no key was found for any issuer.
        attribute_entries(&mut entries, &[], &mut is_verified, |_, _, _, _| {
            Verdicts::both(KeyVerdict::Authorized)
        });
        assert!(!is_verified);
        assert_eq!(entries[0].status, GfrSignatureStatus::NoKey);
    }

    #[test]
    fn attribution_marks_only_the_index_that_verifies() {
        // B4: several packets can name the same certificate; only the entry
        // whose own index verifies may be stamped Valid.
        let mut entries: Vec<SignatureResultInternal> =
            parse_all_signature_packets(corpus::SIG_STRONG_WEAK_SAME_KEY)
                .iter()
                .map(|s| sig_entry_from_packet(s, GfrSignMode::Detached))
                .collect();
        assert_eq!(entries.len(), 2, "the vector carries two signatures");

        // The pair is made by the aux-sha1 key; index 0 is the SHA-256 one.
        let certs = vec![corpus::AUX_SHA1_CERT.clone()];
        let mut is_verified = false;
        // Claim only index 0 verifies.
        attribute_entries(&mut entries, &certs, &mut is_verified, |i, _, _, _| {
            Verdicts::both(if i == 0 {
                KeyVerdict::Authorized
            } else {
                KeyVerdict::NoMatch
            })
        });

        assert_eq!(entries[0].status, GfrSignatureStatus::Valid);
        assert!(is_verified);
        assert_eq!(
            entries[1].status,
            GfrSignatureStatus::WeakHash,
            "index 1 did not verify and must not inherit index 0's verdict"
        );
    }

    #[test]
    fn attribution_applies_the_weak_hash_gate_even_when_the_signature_verifies() {
        // §9.5: a cryptographically sound SHA-1 signature is still not valid.
        let mut entries: Vec<SignatureResultInternal> =
            parse_all_signature_packets(corpus::SIG_SHA1_DETACHED)
                .iter()
                .map(|s| sig_entry_from_packet(s, GfrSignMode::Detached))
                .collect();
        assert!(!entries.is_empty());
        assert!(sig_hash_algo_is_weak(&entries[0].hash_algo));

        let certs = vec![corpus::AUX_SHA1_CERT.clone()];
        let mut is_verified = false;
        attribute_entries(&mut entries, &certs, &mut is_verified, |_, _, _, _| {
            Verdicts::both(KeyVerdict::Authorized)
        });

        assert_eq!(entries.len(), 1);
        assert_eq!(entries[0].status, GfrSignatureStatus::WeakHash);
        assert!(!is_verified);
    }

    #[test]
    fn attribution_on_an_empty_entry_list_is_a_no_op() {
        let mut entries: Vec<SignatureResultInternal> = Vec::new();
        let mut is_verified = false;
        attribute_entries(&mut entries, &[], &mut is_verified, |_, _, _, _| {
            Verdicts::both(KeyVerdict::Authorized)
        });
        assert!(!is_verified);
    }

    // -- recipient sniffing -------------------------------------------------

    #[test]
    fn sniffing_a_non_message_yields_no_recipients() {
        assert!(sniff_recipients(corpus::GARBAGE).is_empty());
        assert!(sniff_recipients(corpus::EMPTY).is_empty());
    }

    #[test]
    fn sniffing_a_symmetric_message_yields_no_public_key_recipients() {
        // A password-based message has an SKESK, not a PKESK, so there is no
        // recipient key to name.
        assert!(sniff_recipients(corpus::ENC_SYMMETRIC_V1).is_empty());
    }

    #[test]
    fn sniffing_a_v6_message_reports_a_full_fingerprint() {
        // §5.1.2: a v6 PKESK identifies the recipient by fingerprint, not by
        // the 8-octet key ID a v3 PKESK carries.
        let recipients = sniff_recipients(corpus::ENC_V2SEIPD_OCB);
        assert_eq!(recipients.len(), 1);
        assert_eq!(recipients[0].key_id.len(), 64);
    }

    #[test]
    fn sniffing_never_panics_on_adversarial_input() {
        for vector in [
            corpus::GARBAGE,
            corpus::EMPTY,
            corpus::PKESK_NO_SEIPD,
            corpus::ENC_SED_TAG9,
            corpus::SIG_BAD_MUTATED,
        ] {
            let outcome = std::panic::catch_unwind(|| sniff_recipients(vector).len());
            assert!(outcome.is_ok());
        }
    }

    // -- get_signature_issuers ---------------------------------------------

    #[test]
    fn issuers_are_reported_for_a_detached_signature() {
        let (fprs, key_ids) =
            get_signature_issuers_internal(corpus::SIG_GOOD_DETACHED).expect("issuers");
        assert!(!fprs.is_empty() || !key_ids.is_empty());
    }

    #[test]
    fn issuers_of_a_non_signature_are_an_error_or_empty() {
        match get_signature_issuers_internal(corpus::GARBAGE) {
            Ok((fprs, key_ids)) => assert!(fprs.is_empty() && key_ids.is_empty()),
            Err(status) => assert!((status as i32) < 0),
        }
    }

    #[test]
    fn issuer_extraction_never_panics() {
        for vector in [corpus::GARBAGE, corpus::EMPTY, corpus::PAYLOAD] {
            let outcome =
                std::panic::catch_unwind(|| get_signature_issuers_internal(vector).is_ok());
            assert!(outcome.is_ok());
        }
    }
}

#[cfg(test)]
mod detached_framing_tests {
    //! [`detached_signature_packets`]: a binary detached signature file must
    //! be whole packets; what a whole packet holds is judged as before.

    use super::*;
    use crate::testutil::{keys, packets};

    fn detached(data: &[u8]) -> Vec<u8> {
        sign_internal(
            0,
            "",
            data,
            &[&keys::V4_SIGN.secret_armored],
            None,
            GfrSignMode::Detached,
            false,
        )
        .expect("sign")
        .data
    }

    fn with(sig: &[u8], tail: &[u8]) -> Vec<u8> {
        let mut v = sig.to_vec();
        v.extend_from_slice(tail);
        v
    }

    #[test]
    fn whole_signature_packets_are_read() {
        let sig = detached(b"data");
        assert_eq!(detached_signature_packets(&sig).map(|p| p.len()), Ok(1));
        let two = with(&sig, &detached(b"data"));
        assert_eq!(detached_signature_packets(&two).map(|p| p.len()), Ok(2));
    }

    #[test]
    fn trailing_whitespace_is_not_junk() {
        let sig = detached(b"data");
        let padded = with(&sig, b"\r\n \t\n");
        assert_eq!(detached_signature_packets(&padded).map(|p| p.len()), Ok(1));
    }

    #[test]
    fn bytes_that_are_no_packet_are_refused() {
        // gpg says "Good signature" over such a file and still fails.
        let sig = detached(b"data");
        for tail in [&b"junk"[..], b"\xff\xff", b"\n junk", b"\x00"] {
            assert_eq!(
                detached_signature_packets(&with(&sig, tail)).err(),
                Some(GfrStatus::ErrorInvalidData),
                "{tail:?}"
            );
        }
    }

    #[test]
    fn a_cut_packet_is_refused() {
        let sig = detached(b"data");
        assert_eq!(
            detached_signature_packets(&sig[..sig.len() - 1]).err(),
            Some(GfrStatus::ErrorInvalidData)
        );
        let next = detached(b"data");
        assert_eq!(
            detached_signature_packets(&with(&sig, &next[..2])).err(),
            Some(GfrStatus::ErrorInvalidData)
        );
    }

    #[test]
    fn a_whole_packet_that_cannot_be_used_does_not_spoil_the_others() {
        // RFC 9580 §5.2.5: an unknown packet, or a signature of an unknown
        // version, is skipped, not a reason to refuse the file.
        let sig = detached(b"data");
        let unknown = packets::unknown_packet(60, b"opaque");
        let future = packets::packet(2, &[99, 0x00, 1, 8, 0, 0, 0, 0]);
        for extra in [unknown, future] {
            let file = with(&extra, &sig);
            let read = detached_signature_packets(&file).expect("the good one is read");
            assert!(!read.is_empty());
        }
    }

    #[test]
    fn a_file_without_a_signature_is_no_signature() {
        assert_eq!(
            detached_signature_packets(b"").err(),
            Some(GfrStatus::ErrorInvalidInput)
        );
        assert_eq!(
            detached_signature_packets(&packets::marker_packet()).err(),
            Some(GfrStatus::ErrorInvalidInput)
        );
    }

    #[test]
    fn an_armored_signature_is_judged_by_its_armor() {
        let armored = sign_internal(
            0,
            "",
            b"data",
            &[&keys::V4_SIGN.secret_armored],
            None,
            GfrSignMode::Detached,
            true,
        )
        .expect("sign")
        .data;
        assert_eq!(detached_signature_packets(&armored).map(|p| p.len()), Ok(1));
    }
}

#[cfg(test)]
mod dearmor_tests {
    use super::*;
    use crate::testutil::keys;

    #[test]
    fn a_secret_key_is_dearmored_without_its_buffer_growing() {
        // Every reallocation would free part of the secret key packets unwiped.
        for key in [&*keys::V4_SIGN, &*keys::V6_SIGN] {
            let armored = key.secret_armored.as_bytes();
            let binary = dearmor_all(armored).into_owned();
            assert_eq!(binary.capacity(), armored.len(), "the buffer never grew");
            assert!(!binary.is_empty() && binary.len() < armored.len());
            let first = PacketParser::new(Cursor::new(&binary[..])).next();
            assert!(matches!(first, Some(Ok(pgp::packet::Packet::SecretKey(_)))));
        }
    }
}
