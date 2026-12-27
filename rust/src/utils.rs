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

//! Shared utility functions and types used across the crypto and key modules.
//!
//! Covers: passphrase fetching (with and without cache), algorithm resolution,
//! key-version selection, signature helpers, and revocation subpacket building.

use pgp::{
    bytes::Bytes,
    composed::{ArmorOptions, KeyType},
    crypto::ecc_curve::ECCCurve,
    crypto::hash::HashAlgorithm,
    packet::{
        RevocationCode, Signature, SignatureConfig, SignatureType, SignatureVersionSpecific,
        Subpacket, SubpacketData,
    },
    types::{KeyVersion, Password, PublicParams},
};
use rsa::traits::PublicKeyParts;
use zeroize::Zeroizing;

use crate::{
    cache::{PasswordCache, PasswordCacheKey, PasswordCachePolicy},
    err::set_last_error,
    host::gfc_secure_free_buffer,
    types::{
        GfrCardCode, GfrKeyAlgo, GfrKeyConfig, GfrPassphraseState, GfrPasswordFetchCb,
        GfrPasswordFetchStatus, GfrRevocationCode, GfrStatus,
    },
};
use std::{
    ffi::{CString, c_char},
    ptr::null_mut,
};

/// The KDF hash and key-wrap (KEK) symmetric algorithm of an ECDH key, which
/// every ECDH key carries whatever its curve (RFC 9580 §11.5); `None` for any
/// other key.
pub(crate) fn ecdh_kdf_params(
    params: &PublicParams,
) -> Option<(HashAlgorithm, pgp::crypto::sym::SymmetricKeyAlgorithm)> {
    let PublicParams::ECDH(ecdh) = params else {
        return None;
    };
    Some((ecdh.hash, ecdh.alg_sym))
}

/// The tag of the first OpenPGP packet in `data` (RFC 9580 §4.2).
pub(crate) fn first_packet_tag(data: &[u8]) -> Option<u8> {
    let b = *data.first()?;
    if b & 0x80 == 0 {
        None
    } else if b & 0x40 != 0 {
        Some(b & 0x3f)
    } else {
        Some((b >> 2) & 0x0f)
    }
}

/// The length of the packet `packets` starts with, header included, when
/// its header gives one: not for a partial or an indeterminate length.
pub(crate) fn packet_len(packets: &[u8]) -> Option<usize> {
    let ctb = *packets.first()?;
    if ctb & 0x80 == 0 {
        return None;
    }
    let (header, body): (usize, usize) = if ctb & 0x40 != 0 {
        // New format (RFC 9580 §4.2.1).
        match *packets.get(1)? {
            n @ 0..=191 => (2, n as usize),
            n @ 192..=223 => (
                3,
                ((n as usize - 192) << 8) + *packets.get(2)? as usize + 192,
            ),
            255 => {
                let b = packets.get(2..6)?;
                (6, u32::from_be_bytes([b[0], b[1], b[2], b[3]]) as usize)
            }
            _ => return None,
        }
    } else {
        // Legacy format (RFC 9580 §4.2.2).
        match ctb & 0x03 {
            0 => (2, *packets.get(1)? as usize),
            1 => (
                3,
                u16::from_be_bytes([*packets.get(1)?, *packets.get(2)?]) as usize,
            ),
            2 => {
                let b = packets.get(1..5)?;
                (5, u32::from_be_bytes([b[0], b[1], b[2], b[3]]) as usize)
            }
            _ => return None,
        }
    };
    header.checked_add(body)
}

/// `packets` past any Marker and Padding packets in front: RFC 9580 says
/// both MUST be ignored (§5.8, §5.14), so they must not decide what a
/// message is when its kind is told by its first packet.
pub(crate) fn past_filler_packets(packets: &[u8]) -> &[u8] {
    let mut rest = packets;
    while matches!(first_packet_tag(rest), Some(10 | 21)) {
        match packet_len(rest).and_then(|n| rest.get(n..)) {
            Some(next) => rest = next,
            None => break,
        }
    }
    rest
}

/// Armor options for engine output that may hold v6 material: no headers and
/// **no CRC24 footer**.
///
/// RFC 9580 §6.1 forbids the CRC24 footer for v6 keys, v6 signatures, and
/// messages ending in a v2 SEIPD packet ("MUST NOT contain a CRC24 footer").
/// rPGP's own `armor_opts()` enables the checksum with no version awareness,
/// so every armored output goes through this module instead. Output known to
/// hold only v4-era material uses [`armor_opts_for`].
pub fn armor_opts() -> ArmorOptions<'static> {
    armor_opts_for(false)
}

/// Armor options for an object that holds only v4-era material (`v4_only`:
/// no v6 key, v6 signature, v6 session-key packet or v2 SEIPD) or not.
///
/// RFC 9580 §6.1: the CRC24 footer "SHOULD NOT be generated, unless
/// interoperability with implementations that require the CRC24 footer to be
/// present is a concern". GnuPG 2.4 reports a failure on armor with neither a
/// CRC24 footer nor base64 padding, so v4-only armor, which GnuPG can
/// consume, carries the footer; anything holding v6 material never does.
pub fn armor_opts_for(v4_only: bool) -> ArmorOptions<'static> {
    ArmorOptions {
        headers: None,
        include_checksum: v4_only,
    }
}

/// Whether a key or signature of `version` is v4-era material.
pub fn is_v4_era(version: KeyVersion) -> bool {
    matches!(version, KeyVersion::V2 | KeyVersion::V3 | KeyVersion::V4)
}

/// [`armor_opts_for`] a key block (or keyring) whose keys are of `version`.
pub fn key_armor_opts(version: KeyVersion) -> ArmorOptions<'static> {
    armor_opts_for(is_v4_era(version))
}

/// Room for `packet_len` octets armored: base64 is 4/3 of its input, plus a
/// line break every 64 characters, the armor lines and the checksum.
pub fn armored_capacity(packet_len: usize) -> usize {
    packet_len / 3 * 4 + packet_len / 32 + 1024
}

/// `sk` armored as [`key_armor_opts`] gives, in a buffer sized up front and
/// wiped when it goes. rPGP's own `to_armored_string` writes into a Vec that
/// grows, and each time it grows the old allocation, holding part of the
/// secret key block, is freed without being wiped.
pub fn armored_secret_key(
    sk: &pgp::composed::SignedSecretKey,
) -> pgp::errors::Result<Zeroizing<String>> {
    use pgp::ser::Serialize;
    use pgp::types::KeyDetails as _;
    let mut out = Zeroizing::new(Vec::with_capacity(armored_capacity(sk.write_len())));
    sk.to_armored_writer(&mut *out, key_armor_opts(sk.primary_key.version()))?;
    zeroizing_utf8(out)
}

/// Append `bytes` to the secret in `buf`. Never by growing it in place: a
/// grown Vec frees its old allocation, holding the secret so far, unwiped.
/// When it is full a larger buffer is made and the old one wiped as it goes.
pub fn extend_zeroizing(buf: &mut Zeroizing<Vec<u8>>, bytes: &[u8]) {
    if buf.capacity() - buf.len() < bytes.len() {
        let wanted = (buf.len() + bytes.len())
            .max(buf.capacity().saturating_mul(2))
            .max(64);
        let mut bigger = Zeroizing::new(Vec::with_capacity(wanted));
        bigger.extend_from_slice(buf);
        *buf = bigger;
    }
    buf.extend_from_slice(bytes);
}

/// `bytes` as a string, moved rather than copied; on invalid UTF-8 the bytes
/// are wiped as they go.
pub fn zeroizing_utf8(mut bytes: Zeroizing<Vec<u8>>) -> pgp::errors::Result<Zeroizing<String>> {
    match String::from_utf8(std::mem::take(&mut *bytes)) {
        Ok(text) => Ok(Zeroizing::new(text)),
        Err(e) => {
            let err = e.utf8_error();
            drop(Zeroizing::new(e.into_bytes()));
            Err(err.into())
        }
    }
}

/// Describes the passphrase request context passed to the UI callback.
pub struct PassphraseStateInternal {
    /// Fingerprint of the key being unlocked; empty for symmetric operations.
    pub fpr: String,
    /// Human-readable purpose shown in the dialog (e.g. "Decryption", "Signing").
    pub info: String,
    /// True when retrying after a wrong passphrase.
    pub retry: bool,
    /// True when the user should create a new passphrase rather than unlock an existing key.
    pub ask_for_new: bool,
    /// True when the user must type the passphrase twice to confirm (e.g. when setting).
    pub should_confirm: bool,
}

/// The smart card whose PIN is asked for.
pub struct CardPinRequest {
    /// The card's serial number, as shown to the user.
    pub serial: String,
    /// How many wrong PINs the card still takes, if known.
    pub tries_left: Option<u8>,
    /// The card wants the PIN for this one signature only.
    pub each_signature: bool,
    /// Which of the card's codes it is.
    pub code: GfrCardCode,
}

/// Invoke the C++ passphrase callback and return the passphrase as owned bytes.
pub fn fetch_password_internal(
    channel: i32,
    state: PassphraseStateInternal,
    fetch_cb: Option<GfrPasswordFetchCb>,
) -> Result<Zeroizing<Vec<u8>>, GfrStatus> {
    fetch_secret(channel, state, None, fetch_cb)
}

/// [`fetch_password_internal`], for the PIN of `card` if there is one.
///
/// On success the callback returns `ret > 0` (number of bytes) and sets
/// `out_status` to `Provided`. Otherwise it sets `out_status` to `Cancelled`
/// (deliberate user cancellation) or `Failed` (timeout, missing provider,
/// internal error), which this function maps to `ErrorCanceled` and
/// `ErrorFetchPasswordFailed` respectively. The C++ buffer is copied into Rust
/// memory before the free callback is called, so the order is: copy → free.
pub fn fetch_secret(
    channel: i32,
    state: PassphraseStateInternal,
    card: Option<CardPinRequest>,
    fetch_cb: Option<GfrPasswordFetchCb>,
) -> Result<Zeroizing<Vec<u8>>, GfrStatus> {
    let Some(fetch_fn) = fetch_cb else {
        return Err(GfrStatus::ErrorInvalidInput); // Free callback is required if fetch callback is provided
    };

    let asks_for_new = state.ask_for_new;
    let info_c = CString::new(state.info).unwrap_or_default();
    let fpr_c = CString::new(state.fpr.to_uppercase()).unwrap_or_default();
    let tries_left = card.as_ref().and_then(|card| card.tries_left);
    let each_signature = card.as_ref().is_some_and(|card| card.each_signature);
    let card_code = card.as_ref().map_or(GfrCardCode::Pin, |card| card.code);
    let serial_c = card.map(|card| CString::new(card.serial).unwrap_or_default());

    let passphrase_state = GfrPassphraseState {
        fpr: fpr_c.as_ptr() as *mut c_char,
        info: info_c.as_ptr() as *mut c_char,
        retry: state.retry,
        ask_for_new: state.ask_for_new,
        should_confirm: state.should_confirm,
        card_serial: serial_c
            .as_ref()
            .map_or(null_mut(), |serial| serial.as_ptr() as *mut c_char),
        card_tries_left: tries_left.map_or(-1, i32::from),
        card_pin_each_signature: each_signature,
        card_code,
    };

    let mut pwd_ptr: *mut u8 = null_mut();
    // Default to `Failed` so a callback that returns non-success without writing
    // a status is treated as a fetch failure rather than mistaken for success.
    let mut out_status = GfrPasswordFetchStatus::Failed;

    // If a password fetch callback is provided, use it to get the password.
    // On success it returns the byte count (`ret > 0`) and sets `out_status` to
    // `Provided`; otherwise it reports the reason via `out_status`.
    let ret = fetch_fn(
        channel,
        passphrase_state,
        &mut pwd_ptr,
        &mut out_status,
        null_mut(),
    );

    // Anything but a `Provided` status with a non-empty buffer is a non-success
    // outcome. Defensively free any buffer the callback may still have allocated
    // (e.g. a buggy callback that reports failure but writes a pointer), so
    // secret bytes are never leaked unwiped on the error path, then map the
    // reported reason to a specific status: the engine surfaces `ErrorCanceled`
    // as GPG_ERR_CANCELED for a deliberate user cancellation, rather than a
    // generic "General error".
    // An empty new passphrase, chosen as such: only a request for a new one
    // takes it, and its callers decide what it means.
    if out_status == GfrPasswordFetchStatus::Empty && asks_for_new {
        if !pwd_ptr.is_null() {
            unsafe { gfc_secure_free_buffer(pwd_ptr, 0) };
        }
        return Ok(Zeroizing::new(Vec::new()));
    }

    if out_status != GfrPasswordFetchStatus::Provided || ret <= 0 || pwd_ptr.is_null() {
        if !pwd_ptr.is_null() {
            // The buffer length is the callback's returned byte count; on this
            // failure path it may be <= 0, in which case there is nothing to
            // wipe — pass 0 and just reclaim the allocation.
            let len = if ret > 0 { ret as usize } else { 0 };
            unsafe { gfc_secure_free_buffer(pwd_ptr, len) };
        }
        return Err(match out_status {
            GfrPasswordFetchStatus::Cancelled => GfrStatus::ErrorCanceled,
            _ => GfrStatus::ErrorFetchPasswordFailed,
        });
    }

    // safely create a slice from the returned pointer and length
    let pwd_slice = unsafe { std::slice::from_raw_parts(pwd_ptr, ret as usize) };

    if pwd_slice.is_empty() {
        unsafe { gfc_secure_free_buffer(pwd_ptr, ret as usize) };
        return Err(GfrStatus::ErrorInvalidInput); // Empty password provided
    }

    // 1. COPY THE DATA FIRST to Rust's owned Vec
    let mut password = Vec::with_capacity(ret as usize);
    password.extend_from_slice(pwd_slice);

    // 2. NOW FREE THE MEMORY in C++ by its exact length (never via strlen).
    unsafe { gfc_secure_free_buffer(pwd_ptr, ret as usize) };

    log::debug!("Fetched password via callback");
    Ok(Zeroizing::new(password))
}

/// Fetch a passphrase, consulting the in-memory cache according to `policy`.
///
/// If `fpr` is empty the cache is automatically bypassed regardless of policy,
/// because there is no key to look up by.
pub fn fetch_password_with_cache(
    cache: Option<&PasswordCache>,
    policy: PasswordCachePolicy,
    channel: i32,
    state: PassphraseStateInternal,
    fetch_cb: Option<GfrPasswordFetchCb>,
) -> Result<Zeroizing<Vec<u8>>, GfrStatus> {
    let fpr = state.fpr.to_uppercase();
    let key = PasswordCacheKey {
        scope: crate::cache::channel_scope(channel),
        fpr: fpr.to_string(),
        info: state.info.to_string().to_uppercase(),
    };

    let mut policy = policy;
    if fpr.is_empty() {
        policy = PasswordCachePolicy::Bypass; // If no FPR, we cannot cache, so bypass cache
    }

    match policy {
        PasswordCachePolicy::Default => {
            if let Some(cache) = cache
                && let Some(pwd) = cache.get(&key)
            {
                log::debug!("Password cache hit");
                return Ok(pwd);
            }

            let pwd = fetch_password_internal(channel, state, fetch_cb)?;

            if let Some(cache) = cache {
                cache.put(key, pwd.to_vec());
            }

            Ok(pwd)
        }

        PasswordCachePolicy::Bypass => fetch_password_internal(channel, state, fetch_cb),
    }
}

/// Map a `GfrKeyAlgo` and encryption intent to the rPGP `KeyType`.
///
/// For Curve25519-family algorithms, `can_encrypt` selects the curve variant:
/// `false` → Ed25519 (signing), `true` → ECDH Curve25519 (encryption).
/// Both `ED25519` and `CV25519` map to the same underlying curves — the
/// distinction is only in the intended usage expressed by `can_encrypt`.
pub fn resolve_key_type(algo: &GfrKeyAlgo, can_encrypt: bool) -> Result<KeyType, GfrStatus> {
    match algo {
        GfrKeyAlgo::ED25519 | GfrKeyAlgo::CV25519 => {
            if can_encrypt {
                Ok(KeyType::ECDH(ECCCurve::Curve25519Legacy))
            } else {
                Ok(KeyType::Ed25519)
            }
        }

        GfrKeyAlgo::NISTP256 => {
            if can_encrypt {
                Ok(KeyType::ECDH(ECCCurve::P256))
            } else {
                Ok(KeyType::ECDSA(ECCCurve::P256))
            }
        }
        GfrKeyAlgo::NISTP384 => {
            if can_encrypt {
                Ok(KeyType::ECDH(ECCCurve::P384))
            } else {
                Ok(KeyType::ECDSA(ECCCurve::P384))
            }
        }
        GfrKeyAlgo::NISTP521 => {
            if can_encrypt {
                Ok(KeyType::ECDH(ECCCurve::P521))
            } else {
                Ok(KeyType::ECDSA(ECCCurve::P521))
            }
        }
        GfrKeyAlgo::BRAINPOOLP256 => {
            if can_encrypt {
                Ok(KeyType::ECDH(ECCCurve::BrainpoolP256r1))
            } else {
                Ok(KeyType::ECDSA(ECCCurve::BrainpoolP256r1))
            }
        }
        GfrKeyAlgo::BRAINPOOLP384 => {
            if can_encrypt {
                Ok(KeyType::ECDH(ECCCurve::BrainpoolP384r1))
            } else {
                Ok(KeyType::ECDSA(ECCCurve::BrainpoolP384r1))
            }
        }
        // rPGP neither generates nor encrypts to a key on Brainpool P-512:
        // offered, generation failed inside rPGP, and an encryption subkey
        // would have been one nobody could encrypt to. Existing P-512 keys
        // are still imported and listed.
        GfrKeyAlgo::BRAINPOOLP512 => {
            crate::err::set_last_error("this engine cannot generate keys on Brainpool P-512");
            Err(GfrStatus::ErrorUnsupportedFeature)
        }
        GfrKeyAlgo::ED448 | GfrKeyAlgo::X448 => {
            if can_encrypt {
                Ok(KeyType::X448)
            } else {
                Ok(KeyType::Ed448)
            }
        }
        GfrKeyAlgo::SECP256K1 => {
            if can_encrypt {
                Err(GfrStatus::ErrorUnsupportedAlgorithm)
            } else {
                Ok(KeyType::ECDSA(ECCCurve::Secp256k1))
            }
        }

        // RFC 9580 §12.4: "An implementation MUST NOT generate RSA keys of a size
        // less than 3072 bits." Existing smaller keys can still be imported and
        // displayed via `determine_algo`, which is unaffected.
        GfrKeyAlgo::RSA1024 | GfrKeyAlgo::RSA2048 => {
            set_last_error(
                "RSA keys under 3072 bits are too weak to generate; RFC 9580 §12.4 requires >= 3072 bits",
            );
            Err(GfrStatus::ErrorUnsupportedAlgorithm)
        }
        GfrKeyAlgo::RSA3072 => Ok(KeyType::Rsa(3072)),
        GfrKeyAlgo::RSA4096 => Ok(KeyType::Rsa(4096)),

        // RFC 9580 §12.5: implementations MUST NOT generate DSA keys. Reading and
        // verifying existing DSA keys remains supported (see `determine_algo`).
        GfrKeyAlgo::DSA1024 | GfrKeyAlgo::DSA2048 | GfrKeyAlgo::DSA3072 => {
            set_last_error("DSA key generation is forbidden by RFC 9580 §12.5");
            Err(GfrStatus::ErrorUnsupportedAlgorithm)
        }

        // RFC 9580 §9.1: EdDSALegacy (algorithm 22, Ed25519Legacy OID) is
        // deprecated and SHOULD NOT be generated (for v6 keys it is forbidden).
        // Reject it at the generation boundary regardless of key version; existing
        // Ed25519Legacy keys are still read/verified via `determine_algo`.
        GfrKeyAlgo::ED25519LEGACY => {
            set_last_error(
                "Ed25519Legacy key generation is deprecated by RFC 9580 §9.1; use Ed25519 instead",
            );
            Err(GfrStatus::ErrorUnsupportedAlgorithm)
        }

        GfrKeyAlgo::KYBER768X25519 => Ok(KeyType::MlKem768X25519),
        GfrKeyAlgo::KYBER1024X448 => Ok(KeyType::MlKem1024X448),
        GfrKeyAlgo::MLDSA65ED25519 => Ok(KeyType::MlDsa65Ed25519),
        GfrKeyAlgo::MLDSA87ED448 => Ok(KeyType::MlDsa87Ed448),
        GfrKeyAlgo::SLHDSASHAKE128S => Ok(KeyType::SlhDsaShake128s),
        GfrKeyAlgo::SLHDSASHAKE128F => Ok(KeyType::SlhDsaShake128f),
        GfrKeyAlgo::SLHDSASHAKE256S => Ok(KeyType::SlhDsaShake256s),

        GfrKeyAlgo::Unknown => Err(GfrStatus::ErrorUnsupportedAlgorithm),
    }
}

/// Reverse-map rPGP public-key parameters to a `GfrKeyAlgo` variant.
///
/// RSA and DSA bit-lengths are bucketed to the nearest standard size.
pub fn determine_algo(public_params: &PublicParams) -> GfrKeyAlgo {
    match public_params {
        PublicParams::RSA(p) => {
            let bits = p.key.n().bit_width();
            if bits >= 4096 {
                GfrKeyAlgo::RSA4096
            } else if bits >= 3072 {
                GfrKeyAlgo::RSA3072
            } else if bits >= 2048 {
                GfrKeyAlgo::RSA2048
            } else {
                GfrKeyAlgo::RSA1024
            }
        }
        PublicParams::DSA(p) => {
            let bits = p.key.components().p().bit_width();
            if bits >= 3072 {
                GfrKeyAlgo::DSA3072
            } else if bits >= 2048 {
                GfrKeyAlgo::DSA2048
            } else {
                GfrKeyAlgo::DSA1024
            }
        }
        PublicParams::Ed25519(_) => GfrKeyAlgo::ED25519,
        PublicParams::X25519(_) => GfrKeyAlgo::CV25519,
        PublicParams::Ed448(_) => GfrKeyAlgo::ED448,
        PublicParams::X448(_) => GfrKeyAlgo::X448,
        PublicParams::ECDH(p) => match p.curve_params.curve() {
            ECCCurve::Curve25519Legacy => GfrKeyAlgo::CV25519,
            ECCCurve::P256 => GfrKeyAlgo::NISTP256,
            ECCCurve::P384 => GfrKeyAlgo::NISTP384,
            ECCCurve::P521 => GfrKeyAlgo::NISTP521,
            ECCCurve::Secp256k1 => GfrKeyAlgo::SECP256K1,
            curve => brainpool_algo(&curve),
        },
        PublicParams::ECDSA(p) => match p.curve() {
            ECCCurve::P256 => GfrKeyAlgo::NISTP256,
            ECCCurve::P384 => GfrKeyAlgo::NISTP384,
            ECCCurve::P521 => GfrKeyAlgo::NISTP521,
            ECCCurve::Secp256k1 => GfrKeyAlgo::SECP256K1,
            curve => brainpool_algo(&curve),
        },
        PublicParams::EdDSALegacy(_) => GfrKeyAlgo::ED25519LEGACY,
        PublicParams::MlKem768X25519(_) => GfrKeyAlgo::KYBER768X25519,
        PublicParams::MlKem1024X448(_) => GfrKeyAlgo::KYBER1024X448,
        PublicParams::MlDsa65Ed25519(_) => GfrKeyAlgo::MLDSA65ED25519,
        PublicParams::MlDsa87Ed448(_) => GfrKeyAlgo::MLDSA87ED448,
        PublicParams::SlhDsaShake128s(_) => GfrKeyAlgo::SLHDSASHAKE128S,
        PublicParams::SlhDsaShake128f(_) => GfrKeyAlgo::SLHDSASHAKE128F,
        PublicParams::SlhDsaShake256s(_) => GfrKeyAlgo::SLHDSASHAKE256S,
        _ => GfrKeyAlgo::Unknown, // Fallback
    }
}

/// The algorithm a key on a Brainpool `curve` is listed as (GnuPG makes
/// them); `Unknown` for any other curve. It was listed as unknown.
fn brainpool_algo(curve: &ECCCurve) -> GfrKeyAlgo {
    match curve {
        ECCCurve::BrainpoolP256r1 => GfrKeyAlgo::BRAINPOOLP256,
        ECCCurve::BrainpoolP384r1 => GfrKeyAlgo::BRAINPOOLP384,
        ECCCurve::BrainpoolP512r1 => GfrKeyAlgo::BRAINPOOLP512,
        _ => GfrKeyAlgo::Unknown,
    }
}

pub fn extract_key_length(public_params: &PublicParams) -> Option<u32> {
    match public_params {
        PublicParams::RSA(p) => Some(p.key.n().bit_width()),
        PublicParams::DSA(p) => Some(p.key.components().p().bit_width()),

        PublicParams::Ed25519(_) => Some(255),
        PublicParams::Ed448(_) => Some(448),
        PublicParams::X448(_) => Some(448),

        PublicParams::ECDH(p) => Some(p.curve_params.curve().nbits() as u32),
        PublicParams::ECDSA(p) => Some(p.curve().nbits() as u32),

        PublicParams::EdDSALegacy(_) => Some(255),
        PublicParams::X25519(_) => Some(255),

        PublicParams::MlKem768X25519(_) => Some(768),
        PublicParams::MlKem1024X448(_) => Some(1024),

        PublicParams::MlDsa65Ed25519(_) => Some(65),
        PublicParams::MlDsa87Ed448(_) => Some(87),

        PublicParams::SlhDsaShake128s(_) => Some(128),
        PublicParams::SlhDsaShake128f(_) => Some(128),
        PublicParams::SlhDsaShake256s(_) => Some(256),

        _ => None,
    }
}

/// Return true if `algo` is a post-quantum hybrid algorithm.
///
/// PQC algorithms require OpenPGP v6 keys; this is checked during key generation
/// to enforce the correct version byte in the generated packet.
pub fn check_if_quantum_hybrid_algo(algo: &GfrKeyAlgo) -> bool {
    matches!(
        algo,
        GfrKeyAlgo::KYBER768X25519
            | GfrKeyAlgo::KYBER1024X448
            | GfrKeyAlgo::MLDSA65ED25519
            | GfrKeyAlgo::MLDSA87ED448
            | GfrKeyAlgo::SLHDSASHAKE128S
            | GfrKeyAlgo::SLHDSASHAKE128F
            | GfrKeyAlgo::SLHDSASHAKE256S
    )
}

/// Return true when any key in the request uses a post-quantum hybrid
/// algorithm, for which generation always makes an OpenPGP v6 key. RFC 9980
/// §3.5 would allow ML-KEM-768+X25519 in a v4 encryption subkey; generation
/// makes v6 for it too, as the host does.
pub fn check_if_should_use_key_ver_v6(
    primary_algo: &GfrKeyConfig,
    sub_algos: &[GfrKeyConfig],
) -> bool {
    if check_if_quantum_hybrid_algo(&primary_algo.algo) {
        return true;
    }

    for sub in sub_algos {
        if check_if_quantum_hybrid_algo(&sub.algo) {
            return true;
        }
    }

    false
}

fn sig_creation_time_value(sig: &Signature) -> u64 {
    sig.created().map(|ts| ts.as_secs() as u64).unwrap_or(0)
}

/// Name `key` as the issuer of a signature GF makes: a hashed Issuer
/// Fingerprint, plus an unhashed Issuer Key ID on v4 signatures for verifiers
/// that look keys up by ID (RFC 9580 §5.2.3.12, §5.2.3.35), as rPGP's own
/// builders do.
pub fn push_issuer(
    cfg: &mut SignatureConfig,
    key: &(impl pgp::types::KeyDetails + ?Sized),
) -> Result<(), GfrStatus> {
    cfg.hashed_subpackets.push(
        Subpacket::regular(SubpacketData::IssuerFingerprint(key.fingerprint()))
            .map_err(|_| GfrStatus::ErrorInternal)?,
    );
    if cfg.version() == pgp::packet::SignatureVersion::V4 {
        cfg.unhashed_subpackets.push(
            Subpacket::regular(SubpacketData::IssuerKeyId(key.legacy_key_id()))
                .map_err(|_| GfrStatus::ErrorInternal)?,
        );
    }
    Ok(())
}

/// True for the self-signature types that carry a key's properties (User ID
/// certifications 0x10-0x13, Subkey Binding 0x18, Direct Key 0x1F): the ones a
/// re-issued self-signature replaces. Revocations (0x20, 0x28, 0x30) are not:
/// re-issuing a self-signature must never drop one.
pub fn is_property_self_sig(sig: &Signature) -> bool {
    matches!(
        sig.typ(),
        Some(
            SignatureType::CertGeneric
                | SignatureType::CertPersona
                | SignatureType::CertCasual
                | SignatureType::CertPositive
                | SignatureType::SubkeyBinding
                | SignatureType::Key
        )
    )
}

/// Prepare a config cloned from an existing self-signature for re-issuing.
///
/// A template made with MD5, SHA-1 or RIPEMD-160 must not yield a new
/// signature with that hash (RFC 9580 §9.5: "MUST NOT generate signatures
/// with MD5, SHA-1, or RIPEMD-160"), so the key's `default_hash` replaces it.
/// A v6 template's salt is never reused: the new signature gets a fresh one
/// sized for its hash (§5.2.3 "a random value"; §13.2). A deprecated
/// Revocation Key subpacket is dropped.
pub fn refresh_reissued_config(
    cfg: &mut SignatureConfig,
    default_hash: HashAlgorithm,
) -> Result<(), GfrStatus> {
    if matches!(
        cfg.hash_alg,
        HashAlgorithm::Md5 | HashAlgorithm::Sha1 | HashAlgorithm::Ripemd160
    ) {
        cfg.hash_alg = default_hash;
    }
    // §5.2.3.23: the Revocation Key subpacket is deprecated and "Applications
    // MUST NOT generate such a subpacket"; a re-issue generates a signature.
    for area in [&mut cfg.hashed_subpackets, &mut cfg.unhashed_subpackets] {
        area.retain(|sp| !matches!(sp.data, SubpacketData::RevocationKey(_)));
    }
    let salt_len = cfg.hash_alg.salt_len();
    if let SignatureVersionSpecific::V6 { salt } = &mut cfg.version_specific {
        let mut fresh = vec![0u8; salt_len.ok_or(GfrStatus::ErrorInternal)?];
        rand::Rng::fill_bytes(&mut rand::rng(), &mut fresh);
        *salt = fresh;
    }
    Ok(())
}

/// Pick the self-signature to use as a template when re-signing.
///
/// `self_sigs` must already be verified self-signatures: the template's
/// subpackets are signed anew by the keyholder. The newest property
/// self-signature is the one in force (RFC 9580 §5.2.3.10: "the most recent
/// valid self-signature"), so it is the template even when an older one
/// carries Key Flags: preferring the older one would resurrect its expiry and
/// preferences.
pub fn choose_template_self_sig<'a>(self_sigs: &[&'a Signature]) -> Option<&'a Signature> {
    // A revocation is never a template: cloning one would mint a new revocation.
    let candidates = || {
        self_sigs
            .iter()
            .copied()
            .filter(|sig| is_property_self_sig(sig))
    };
    candidates().max_by(|a, b| sig_creation_time_value(a).cmp(&sig_creation_time_value(b)))
}

/// `text` with the spaces and tabs inside armored base64 bodies removed, and
/// armor header lines trimmed. RFC 9580 §6: "When decoding base64, an
/// OpenPGP implementation MUST ignore all whitespace"; rPGP skips only line
/// breaks, so a key or signature pasted with indentation or trailing spaces
/// would not decode. A cleartext-signed body is left verbatim: its whitespace
/// is signed content. Unchanged input is returned as is.
pub fn strip_armor_whitespace(text: &str) -> std::borrow::Cow<'_, str> {
    let mut lines = ArmorWhitespace::default();
    let mut out = String::with_capacity(text.len());
    for line in text.split_inclusive('\n') {
        lines.push_line(line, &mut out);
    }
    if out == text {
        // A copy of what may be an armored secret key: wiped, not just freed.
        zeroize::Zeroize::zeroize(&mut out);
        std::borrow::Cow::Borrowed(text)
    } else {
        std::borrow::Cow::Owned(out)
    }
}

/// Where a line falls in armored text, for [`strip_armor_whitespace`].
#[derive(PartialEq, Default)]
enum ArmorState {
    #[default]
    Outside,
    Headers,
    Body,
    Cleartext,
}

/// [`strip_armor_whitespace`] a line at a time, for text read as a stream.
#[derive(Default)]
struct ArmorWhitespace {
    state: ArmorState,
}

impl ArmorWhitespace {
    /// Append `line`, with its line ending, to `out` as normalized.
    fn push_line(&mut self, line: &str, out: &mut String) {
        let content = line.trim_end_matches(['\r', '\n']);
        let ending = &line[content.len()..];
        let trimmed = content.trim();
        match self.state {
            // At the start of the line only: an indented one is signed text,
            // which dash-escaping (RFC 9580 §7.1) leaves alone since it does
            // not begin with a dash. Taken for the signature, it cut the
            // text short and a valid signature read as bad.
            ArmorState::Cleartext if content.starts_with("-----BEGIN PGP SIGNATURE-----") => {
                self.state = ArmorState::Headers;
                out.push_str(trimmed);
            }
            ArmorState::Cleartext => out.push_str(content),
            ArmorState::Outside if trimmed.starts_with("-----BEGIN PGP SIGNED MESSAGE-----") => {
                self.state = ArmorState::Cleartext;
                out.push_str(trimmed);
            }
            ArmorState::Outside if trimmed.starts_with("-----BEGIN PGP ") => {
                self.state = ArmorState::Headers;
                out.push_str(trimmed);
            }
            ArmorState::Outside => out.push_str(content),
            ArmorState::Headers if trimmed.is_empty() => self.state = ArmorState::Body,
            ArmorState::Headers => out.push_str(trimmed),
            ArmorState::Body if trimmed.starts_with("-----END PGP ") => {
                self.state = ArmorState::Outside;
                out.push_str(trimmed);
            }
            ArmorState::Body => out.extend(content.chars().filter(|c| *c != ' ' && *c != '\t')),
        }
        out.push_str(ending);
    }
}

/// [`strip_armor_whitespace`] applied to armored text as it is read, so a
/// message of any size is normalized in bounded memory. A line that is not
/// UTF-8, or longer than any armor line, is passed on as it is: neither can
/// be part of an armor block that whitespace keeps from decoding.
pub struct ArmorWhitespaceReader<R> {
    source: R,
    lines: ArmorWhitespace,
    line: Vec<u8>,
    /// Inside a line too long to normalize, passed on until its end.
    passing: bool,
    out: Vec<u8>,
    at: usize,
}

/// Longer than any armor line, which RFC 9580 §6.2 limits to 76 characters.
const ARMOR_LINE_LIMIT: usize = 64 * 1024;

impl<R: std::io::BufRead> ArmorWhitespaceReader<R> {
    pub fn new(source: R) -> Self {
        Self {
            source,
            lines: ArmorWhitespace::default(),
            line: Vec::new(),
            passing: false,
            out: Vec::new(),
            at: 0,
        }
    }

    /// Fill `out` with the next normalized line, or a piece of a long one.
    /// Leaves `out` empty at the end of the input.
    fn refill(&mut self) -> std::io::Result<()> {
        self.out.clear();
        self.at = 0;
        loop {
            let available = self.source.fill_buf()?;
            if available.is_empty() {
                // The last line, without a line ending.
                let line = std::mem::take(&mut self.line);
                self.emit(line);
                return Ok(());
            }
            let newline = available.iter().position(|&b| b == b'\n');
            let take = newline.map_or(available.len(), |at| at + 1);
            if self.passing {
                self.out.extend_from_slice(&available[..take]);
                self.passing = newline.is_none();
                self.source.consume(take);
                return Ok(());
            }
            self.line.extend_from_slice(&available[..take]);
            self.source.consume(take);
            if newline.is_some() {
                let line = std::mem::take(&mut self.line);
                self.emit(line);
                return Ok(());
            }
            if self.line.len() > ARMOR_LINE_LIMIT {
                self.out = std::mem::take(&mut self.line);
                self.passing = true;
                return Ok(());
            }
        }
    }

    fn emit(&mut self, line: Vec<u8>) {
        match String::from_utf8(line) {
            Ok(text) => {
                let mut normalized = String::with_capacity(text.len());
                self.lines.push_line(&text, &mut normalized);
                self.out = normalized.into_bytes();
            }
            Err(raw) => self.out = raw.into_bytes(),
        }
    }
}

impl<R> std::fmt::Debug for ArmorWhitespaceReader<R> {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        f.write_str("ArmorWhitespaceReader")
    }
}

impl<R: std::io::BufRead> std::io::Read for ArmorWhitespaceReader<R> {
    fn read(&mut self, buf: &mut [u8]) -> std::io::Result<usize> {
        if self.at == self.out.len() {
            // Every line keeps its line ending, so only the end of the input
            // leaves nothing.
            self.refill()?;
            if self.out.is_empty() {
                return Ok(0);
            }
        }
        let n = buf.len().min(self.out.len() - self.at);
        buf[..n].copy_from_slice(&self.out[self.at..self.at + n]);
        self.at += n;
        Ok(n)
    }
}

/// [`strip_armor_whitespace`] for an in-memory input of any kind: binary data
/// (not UTF-8) is returned as is.
pub fn normalized_armor(data: &[u8]) -> std::borrow::Cow<'_, [u8]> {
    use std::borrow::Cow;
    match std::str::from_utf8(data) {
        Ok(text) => match strip_armor_whitespace(text) {
            Cow::Borrowed(_) => Cow::Borrowed(data),
            Cow::Owned(normalized) => Cow::Owned(normalized.into_bytes()),
        },
        Err(_) => Cow::Borrowed(data),
    }
}

/// RFC 9580 §5.2.3.31: codes 1-3 (superseded, compromised, retired) are for
/// Key Revocation signatures, code 32 ("User ID information is no longer
/// valid") for Certification Revocation signatures; 0 fits both.
pub fn revocation_reason_fits(code: GfrRevocationCode, for_user_id: bool) -> bool {
    match code {
        GfrRevocationCode::NoReason => true,
        GfrRevocationCode::UserIdInvalid => for_user_id,
        GfrRevocationCode::Superseded
        | GfrRevocationCode::Compromised
        | GfrRevocationCode::Retired => !for_user_id,
    }
}

pub fn build_revocation_reason_subpacket(
    code: GfrRevocationCode,
    text: Option<&str>,
) -> Result<Subpacket, GfrStatus> {
    let reason_text = text.unwrap_or("").to_string();

    let sp = match code {
        GfrRevocationCode::NoReason => Subpacket::regular(SubpacketData::RevocationReason(
            RevocationCode::NoReason,
            Bytes::from(reason_text),
        )),
        GfrRevocationCode::Superseded => Subpacket::regular(SubpacketData::RevocationReason(
            RevocationCode::KeySuperseded,
            Bytes::from(reason_text),
        )),
        GfrRevocationCode::Compromised => Subpacket::regular(SubpacketData::RevocationReason(
            RevocationCode::KeyCompromised,
            Bytes::from(reason_text),
        )),
        GfrRevocationCode::Retired => Subpacket::regular(SubpacketData::RevocationReason(
            RevocationCode::KeyRetired,
            Bytes::from(reason_text),
        )),
        GfrRevocationCode::UserIdInvalid => Subpacket::regular(SubpacketData::RevocationReason(
            RevocationCode::CertUserIdInvalid,
            Bytes::from(reason_text),
        )),
    };

    sp.map_err(|_| GfrStatus::ErrorInternal)
}

pub fn password_from_zeroizing_bytes(bytes: Zeroizing<Vec<u8>>) -> Password {
    Password::from(move || Zeroizing::new(bytes.as_slice().to_vec()))
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::types::{GfrPassphraseState, GfrPasswordFetchStatus};
    use std::ffi::c_void;

    // The host's secure-free routines are stubbed once for the whole test
    // binary in `crate::testutil` -- they are `#[unsafe(no_mangle)]` global
    // symbols, so a second definition here would be a link error.

    fn state() -> PassphraseStateInternal {
        PassphraseStateInternal {
            fpr: "DEADBEEF".to_string(),
            info: "Decryption".to_string(),
            retry: false,
            ask_for_new: false,
            should_confirm: false,
        }
    }

    extern "C" fn cb_provided(
        _channel: i32,
        _state: GfrPassphraseState,
        out_pwd: *mut *mut u8,
        out_status: *mut GfrPasswordFetchStatus,
        _user_data: *mut c_void,
    ) -> i32 {
        // Hand over a heap buffer the way the C++ host does; the engine copies
        // it out and then calls `gfc_secure_free_buffer`, which the test stub
        // in `crate::testutil` genuinely reclaims. That stub rebuilds the
        // allocation from (ptr, len), so capacity must equal length -- hence a
        // boxed slice rather than a bare `Vec`.
        let (ptr, len) = crate::testutil::leak_as_c_buffer(b"secret");
        unsafe {
            *out_pwd = ptr;
            *out_status = GfrPasswordFetchStatus::Provided;
        }
        len as i32
    }

    extern "C" fn cb_cancelled(
        _channel: i32,
        _state: GfrPassphraseState,
        _out_pwd: *mut *mut u8,
        out_status: *mut GfrPasswordFetchStatus,
        _user_data: *mut c_void,
    ) -> i32 {
        unsafe { *out_status = GfrPasswordFetchStatus::Cancelled };
        0
    }

    extern "C" fn cb_failed(
        _channel: i32,
        _state: GfrPassphraseState,
        _out_pwd: *mut *mut u8,
        out_status: *mut GfrPasswordFetchStatus,
        _user_data: *mut c_void,
    ) -> i32 {
        unsafe { *out_status = GfrPasswordFetchStatus::Failed };
        0
    }

    // A callback that reports no status at all must be treated as a failure,
    // never mistaken for a provided passphrase or a cancellation.
    extern "C" fn cb_silent(
        _channel: i32,
        _state: GfrPassphraseState,
        _out_pwd: *mut *mut u8,
        _out_status: *mut GfrPasswordFetchStatus,
        _user_data: *mut c_void,
    ) -> i32 {
        0
    }

    #[test]
    fn provided_status_yields_passphrase() {
        let pwd = fetch_password_internal(0, state(), Some(cb_provided)).expect("provided");
        assert_eq!(pwd.as_slice(), b"secret");
    }

    #[test]
    fn cancelled_status_maps_to_canceled_error() {
        let err = fetch_password_internal(0, state(), Some(cb_cancelled)).unwrap_err();
        assert_eq!(err, GfrStatus::ErrorCanceled);
    }

    #[test]
    fn failed_status_maps_to_fetch_password_failed() {
        let err = fetch_password_internal(0, state(), Some(cb_failed)).unwrap_err();
        assert_eq!(err, GfrStatus::ErrorFetchPasswordFailed);
    }

    #[test]
    fn missing_status_defaults_to_fetch_password_failed() {
        let err = fetch_password_internal(0, state(), Some(cb_silent)).unwrap_err();
        assert_eq!(err, GfrStatus::ErrorFetchPasswordFailed);
    }

    #[test]
    fn absent_callback_is_invalid_input() {
        let err = fetch_password_internal(0, state(), None).unwrap_err();
        assert_eq!(err, GfrStatus::ErrorInvalidInput);
    }
}

#[cfg(test)]
mod utils_tests {
    //! Algorithm policy, key-version selection, self-signature helpers,
    //! revocation subpackets and the cached passphrase path.
    //!
    //! The `resolve_key_type` matrix is the RFC 9580 generation policy gate:
    //! §12.4 (RSA >= 2048), §12.5 (no DSA) and §9.1/§9.2 (no deprecated
    //! Ed25519Legacy OID) are all enforced there, so it is walked exhaustively.

    use super::*;
    use crate::cache::{PasswordCache, PasswordCachePolicy};
    use crate::testutil::keys;
    use crate::types::{GfrOpenPGPKeyVersion, GfrPassphraseState, GfrPasswordFetchStatus};
    use pgp::types::KeyDetails as _;
    use std::ffi::c_void;
    use std::time::Duration;

    fn state_for(fpr: &str) -> PassphraseStateInternal {
        PassphraseStateInternal {
            fpr: fpr.to_string(),
            info: "Decryption".to_string(),
            retry: false,
            ask_for_new: false,
            should_confirm: false,
        }
    }

    /// A callback that reports how many times it was invoked, so cache hits
    /// can be distinguished from cache misses.
    static PROMPTS: std::sync::atomic::AtomicUsize = std::sync::atomic::AtomicUsize::new(0);

    extern "C" fn cb_counting(
        _channel: i32,
        _state: GfrPassphraseState,
        out_pwd: *mut *mut u8,
        out_status: *mut GfrPasswordFetchStatus,
        _user_data: *mut c_void,
    ) -> i32 {
        PROMPTS.fetch_add(1, std::sync::atomic::Ordering::SeqCst);
        let (ptr, len) = crate::testutil::leak_as_c_buffer(b"hunter2");
        unsafe {
            *out_pwd = ptr;
            *out_status = GfrPasswordFetchStatus::Provided;
        }
        len as i32
    }

    extern "C" fn cb_refusing(
        _channel: i32,
        _state: GfrPassphraseState,
        _out_pwd: *mut *mut u8,
        out_status: *mut GfrPasswordFetchStatus,
        _user_data: *mut c_void,
    ) -> i32 {
        unsafe { *out_status = GfrPasswordFetchStatus::Failed };
        0
    }

    extern "C" fn cb_empty_passphrase(
        _channel: i32,
        _state: GfrPassphraseState,
        out_pwd: *mut *mut u8,
        out_status: *mut GfrPasswordFetchStatus,
        _user_data: *mut c_void,
    ) -> i32 {
        let (ptr, _len) = crate::testutil::leak_as_c_buffer(b"");
        unsafe {
            *out_pwd = ptr;
            *out_status = GfrPasswordFetchStatus::Provided;
        }
        0
    }

    fn fresh_cache() -> PasswordCache {
        PasswordCache::new(Duration::from_secs(600), Duration::from_secs(3600))
    }

    // -- armor_opts --------------------------------------------------------

    #[test]
    fn a_secret_key_is_armored_without_its_buffer_growing() {
        // Every reallocation would free part of the secret key block unwiped.
        for key in [&*keys::V4_SIGN, &*keys::V6_SIGN] {
            let sk = &key.secret;
            let capacity = armored_capacity(pgp::ser::Serialize::write_len(sk));
            let armored = armored_secret_key(sk).unwrap();
            assert!(
                armored.len() <= capacity,
                "{} > {}",
                armored.len(),
                capacity
            );
            assert_eq!(armored.capacity(), capacity, "the buffer never grew");
            // Byte for byte what rPGP writes.
            assert_eq!(
                *armored,
                sk.to_armored_string(key_armor_opts(sk.primary_key.version()))
                    .unwrap()
            );
        }
    }

    #[test]
    fn invalid_utf8_is_refused_not_kept() {
        assert!(zeroizing_utf8(Zeroizing::new(vec![0xff, 0xfe])).is_err());
        assert_eq!(
            *zeroizing_utf8(Zeroizing::new(b"text".to_vec())).unwrap(),
            "text"
        );
    }

    #[test]
    fn armor_opts_emits_no_headers() {
        // RFC 9580 §6.2.2.1: implementations SHOULD NOT emit a Version header,
        // because it is gratuitous metadata about the sender's software.
        assert!(armor_opts().headers.is_none());
    }

    #[test]
    fn armor_opts_disables_the_crc24_footer() {
        // §6.1: the default for anything that may hold v6 material, where
        // the footer is forbidden. rPGP's own default enables it with no
        // version awareness, which is exactly why this helper exists.
        assert!(!armor_opts().include_checksum);
    }

    #[test]
    fn armored_v6_output_has_no_equals_footer() {
        // The case the RFC states as a MUST NOT.
        crate::testutil::assert::armor_has_no_crc24(&keys::V6_SIGN.public_armored);
    }

    // -- resolve_key_type: the signing half of the matrix -------------------

    #[test]
    fn resolve_ed25519_for_signing_is_native_ed25519() {
        assert!(matches!(
            resolve_key_type(&GfrKeyAlgo::ED25519, false).unwrap(),
            KeyType::Ed25519
        ));
    }

    #[test]
    fn resolve_cv25519_for_signing_also_yields_ed25519() {
        // ED25519 and CV25519 name the same curve family; `can_encrypt` is
        // what picks the variant, not the enum value.
        assert!(matches!(
            resolve_key_type(&GfrKeyAlgo::CV25519, false).unwrap(),
            KeyType::Ed25519
        ));
    }

    #[test]
    fn resolve_nist_curves_for_signing_are_ecdsa() {
        for (algo, curve) in [
            (GfrKeyAlgo::NISTP256, ECCCurve::P256),
            (GfrKeyAlgo::NISTP384, ECCCurve::P384),
            (GfrKeyAlgo::NISTP521, ECCCurve::P521),
        ] {
            match resolve_key_type(&algo, false).unwrap() {
                KeyType::ECDSA(c) => assert_eq!(c, curve, "{algo:?}"),
                other => panic!("{algo:?} resolved to {other:?}"),
            }
        }
    }

    #[test]
    fn resolve_brainpool_p256_and_p384_by_intent() {
        for (algo, curve) in [
            (GfrKeyAlgo::BRAINPOOLP256, ECCCurve::BrainpoolP256r1),
            (GfrKeyAlgo::BRAINPOOLP384, ECCCurve::BrainpoolP384r1),
        ] {
            match resolve_key_type(&algo, false).unwrap() {
                KeyType::ECDSA(c) => assert_eq!(c, curve, "{algo:?}"),
                other => panic!("{algo:?} resolved to {other:?}"),
            }
            match resolve_key_type(&algo, true).unwrap() {
                KeyType::ECDH(c) => assert_eq!(c, curve, "{algo:?}"),
                other => panic!("{algo:?} resolved to {other:?}"),
            }
        }
    }

    #[test]
    fn brainpool_p512_is_refused_for_generation() {
        // rPGP generates no Brainpool P-512 key and cannot encrypt to one;
        // offered, generation failed inside rPGP (signing) or made a subkey
        // nobody could encrypt to (encryption).
        for can_encrypt in [false, true] {
            assert_eq!(
                resolve_key_type(&GfrKeyAlgo::BRAINPOOLP512, can_encrypt).err(),
                Some(GfrStatus::ErrorUnsupportedFeature),
                "encrypt={can_encrypt}"
            );
        }
    }

    #[test]
    fn brainpool_keys_are_listed_by_their_curve() {
        for (curve, algo) in [
            (ECCCurve::BrainpoolP256r1, GfrKeyAlgo::BRAINPOOLP256),
            (ECCCurve::BrainpoolP384r1, GfrKeyAlgo::BRAINPOOLP384),
            (ECCCurve::BrainpoolP512r1, GfrKeyAlgo::BRAINPOOLP512),
        ] {
            assert_eq!(brainpool_algo(&curve), algo);
        }
        assert_eq!(brainpool_algo(&ECCCurve::P256), GfrKeyAlgo::Unknown);
    }

    #[test]
    fn resolve_448_family_for_signing_is_ed448() {
        for algo in [GfrKeyAlgo::ED448, GfrKeyAlgo::X448] {
            assert!(
                matches!(resolve_key_type(&algo, false).unwrap(), KeyType::Ed448),
                "{algo:?}"
            );
        }
    }

    #[test]
    fn resolve_secp256k1_for_signing_is_ecdsa() {
        match resolve_key_type(&GfrKeyAlgo::SECP256K1, false).unwrap() {
            KeyType::ECDSA(c) => assert_eq!(c, ECCCurve::Secp256k1),
            other => panic!("resolved to {other:?}"),
        }
    }

    // -- resolve_key_type: the encryption half ------------------------------

    #[test]
    fn resolve_ed25519_for_encryption_is_legacy_ecdh() {
        // On a v4 key the encryption counterpart is ECDH over
        // Curve25519Legacy. Note RFC 9580 §9.2 forbids that OID in v6 keys --
        // `keygen_dynamic` remaps it, which is tested in `keygen.rs`.
        match resolve_key_type(&GfrKeyAlgo::ED25519, true).unwrap() {
            KeyType::ECDH(c) => assert_eq!(c, ECCCurve::Curve25519Legacy),
            other => panic!("resolved to {other:?}"),
        }
    }

    #[test]
    fn resolve_nist_curves_for_encryption_are_ecdh() {
        for (algo, curve) in [
            (GfrKeyAlgo::NISTP256, ECCCurve::P256),
            (GfrKeyAlgo::NISTP384, ECCCurve::P384),
            (GfrKeyAlgo::NISTP521, ECCCurve::P521),
        ] {
            match resolve_key_type(&algo, true).unwrap() {
                KeyType::ECDH(c) => assert_eq!(c, curve, "{algo:?}"),
                other => panic!("{algo:?} resolved to {other:?}"),
            }
        }
    }

    #[test]
    fn resolve_448_family_for_encryption_is_x448() {
        for algo in [GfrKeyAlgo::ED448, GfrKeyAlgo::X448] {
            assert!(
                matches!(resolve_key_type(&algo, true).unwrap(), KeyType::X448),
                "{algo:?}"
            );
        }
    }

    #[test]
    fn resolve_secp256k1_for_encryption_is_unsupported() {
        // secp256k1 has no ECDH registration for OpenPGP.
        assert_eq!(
            resolve_key_type(&GfrKeyAlgo::SECP256K1, true),
            Err(GfrStatus::ErrorUnsupportedAlgorithm)
        );
    }

    // -- resolve_key_type: the RFC 9580 policy rejections -------------------

    #[test]
    fn resolve_rejects_rsa_below_3072_per_rfc9580_12_4() {
        // "MUST NOT generate RSA keys of a size less than 3072 bits."
        for algo in [GfrKeyAlgo::RSA1024, GfrKeyAlgo::RSA2048] {
            assert_eq!(
                resolve_key_type(&algo, false),
                Err(GfrStatus::ErrorUnsupportedAlgorithm),
                "{algo:?}"
            );
        }
    }

    #[test]
    fn resolve_rsa_1024_records_why() {
        // The C++ side surfaces this text to the user, so a bare status code
        // is not enough.
        let _ = resolve_key_type(&GfrKeyAlgo::RSA1024, false);
        let msg = crate::err::gfr_get_last_error_msg();
        assert!(!msg.is_null(), "the policy rejection must explain itself");
        let text = unsafe { std::ffi::CStr::from_ptr(msg) }
            .to_string_lossy()
            .into_owned();
        crate::ffi::mem::gfr_crypto_free_string(msg);
        assert!(text.contains("12.4"), "{text}");
    }

    #[test]
    fn resolve_accepts_rsa_3072_and_above() {
        for (algo, bits) in [(GfrKeyAlgo::RSA3072, 3072u32), (GfrKeyAlgo::RSA4096, 4096)] {
            match resolve_key_type(&algo, false).unwrap() {
                KeyType::Rsa(n) => assert_eq!(n, bits, "{algo:?}"),
                other => panic!("{algo:?} resolved to {other:?}"),
            }
        }
    }

    #[test]
    fn resolve_rejects_every_dsa_size_per_rfc9580_12_5() {
        // "An implementation MUST NOT generate DSA keys" -- no size is exempt.
        for algo in [
            GfrKeyAlgo::DSA1024,
            GfrKeyAlgo::DSA2048,
            GfrKeyAlgo::DSA3072,
        ] {
            assert_eq!(
                resolve_key_type(&algo, false),
                Err(GfrStatus::ErrorUnsupportedAlgorithm),
                "{algo:?}"
            );
        }
    }

    #[test]
    fn resolve_dsa_records_why() {
        let _ = resolve_key_type(&GfrKeyAlgo::DSA2048, false);
        let msg = crate::err::gfr_get_last_error_msg();
        assert!(!msg.is_null());
        let text = unsafe { std::ffi::CStr::from_ptr(msg) }
            .to_string_lossy()
            .into_owned();
        crate::ffi::mem::gfr_crypto_free_string(msg);
        assert!(text.contains("12.5"), "{text}");
    }

    #[test]
    fn resolve_rejects_ed25519legacy_per_rfc9580_9_1() {
        // Deprecated in favour of native Ed25519; forbidden outright in v6.
        // Rejected at the generation boundary for every key version.
        for can_encrypt in [false, true] {
            assert_eq!(
                resolve_key_type(&GfrKeyAlgo::ED25519LEGACY, can_encrypt),
                Err(GfrStatus::ErrorUnsupportedAlgorithm)
            );
        }
    }

    #[test]
    fn resolve_rejects_unknown() {
        for can_encrypt in [false, true] {
            assert_eq!(
                resolve_key_type(&GfrKeyAlgo::Unknown, can_encrypt),
                Err(GfrStatus::ErrorUnsupportedAlgorithm)
            );
        }
    }

    #[test]
    fn resolve_accepts_the_post_quantum_families() {
        assert!(resolve_key_type(&GfrKeyAlgo::KYBER768X25519, true).is_ok());
        assert!(resolve_key_type(&GfrKeyAlgo::KYBER1024X448, true).is_ok());
        assert!(resolve_key_type(&GfrKeyAlgo::MLDSA65ED25519, false).is_ok());
        assert!(resolve_key_type(&GfrKeyAlgo::MLDSA87ED448, false).is_ok());
        assert!(resolve_key_type(&GfrKeyAlgo::SLHDSASHAKE128S, false).is_ok());
        assert!(resolve_key_type(&GfrKeyAlgo::SLHDSASHAKE128F, false).is_ok());
        assert!(resolve_key_type(&GfrKeyAlgo::SLHDSASHAKE256S, false).is_ok());
    }

    #[test]
    fn resolve_never_panics_for_any_algorithm_and_intent() {
        // The exhaustive sweep: every enum value against both intents must
        // return a Result, never unwind.
        for algo in ALL_ALGOS {
            for can_encrypt in [false, true] {
                let _ = resolve_key_type(&algo, can_encrypt);
            }
        }
    }

    const ALL_ALGOS: [GfrKeyAlgo; 26] = [
        GfrKeyAlgo::Unknown,
        GfrKeyAlgo::ED25519,
        GfrKeyAlgo::CV25519,
        GfrKeyAlgo::NISTP256,
        GfrKeyAlgo::NISTP384,
        GfrKeyAlgo::NISTP521,
        GfrKeyAlgo::BRAINPOOLP256,
        GfrKeyAlgo::BRAINPOOLP384,
        GfrKeyAlgo::BRAINPOOLP512,
        GfrKeyAlgo::ED448,
        GfrKeyAlgo::X448,
        GfrKeyAlgo::RSA1024,
        GfrKeyAlgo::RSA2048,
        GfrKeyAlgo::RSA3072,
        GfrKeyAlgo::RSA4096,
        GfrKeyAlgo::SECP256K1,
        GfrKeyAlgo::DSA1024,
        GfrKeyAlgo::DSA2048,
        GfrKeyAlgo::DSA3072,
        GfrKeyAlgo::ED25519LEGACY,
        GfrKeyAlgo::KYBER768X25519,
        GfrKeyAlgo::KYBER1024X448,
        GfrKeyAlgo::MLDSA65ED25519,
        GfrKeyAlgo::MLDSA87ED448,
        GfrKeyAlgo::SLHDSASHAKE128S,
        GfrKeyAlgo::SLHDSASHAKE128F,
    ];

    // -- determine_algo / extract_key_length --------------------------------

    #[test]
    fn determine_algo_round_trips_an_ed25519_primary() {
        let key = &keys::V4_SIGN.secret;
        assert_eq!(
            determine_algo(key.primary_key.public_params()),
            GfrKeyAlgo::ED25519
        );
    }

    #[test]
    fn determine_algo_round_trips_a_legacy_ecdh_subkey() {
        // The v4 encryption subkey is ECDH over Curve25519Legacy, which maps
        // back to CV25519.
        let key = &keys::V4_SIGN.secret;
        let enc = key
            .secret_subkeys
            .iter()
            .find(|s| !s.key.algorithm().can_sign())
            .expect("an encryption subkey");
        assert_eq!(determine_algo(enc.key.public_params()), GfrKeyAlgo::CV25519);
    }

    #[test]
    fn determine_algo_round_trips_native_x25519_on_a_v6_key() {
        let key = &keys::V6_SIGN.secret;
        let enc = key
            .secret_subkeys
            .iter()
            .find(|s| !s.key.algorithm().can_sign())
            .expect("an encryption subkey");
        assert_eq!(determine_algo(enc.key.public_params()), GfrKeyAlgo::CV25519);
    }

    #[test]
    fn determine_algo_round_trips_nist_p256() {
        let key = &keys::V4_NISTP256.secret;
        assert_eq!(
            determine_algo(key.primary_key.public_params()),
            GfrKeyAlgo::NISTP256
        );
    }

    #[test]
    fn determine_algo_round_trips_the_p256_ecdh_subkey() {
        let key = &keys::V4_NISTP256.secret;
        let enc = key.secret_subkeys.first().expect("a subkey");
        assert_eq!(
            determine_algo(enc.key.public_params()),
            GfrKeyAlgo::NISTP256
        );
    }

    #[test]
    fn extract_key_length_reports_255_for_ed25519() {
        // 255, not 256: the scalar field is 2^255 - 19.
        let key = &keys::V4_SIGN.secret;
        assert_eq!(
            extract_key_length(key.primary_key.public_params()),
            Some(255)
        );
    }

    #[test]
    fn extract_key_length_reports_256_for_nist_p256() {
        let key = &keys::V4_NISTP256.secret;
        assert_eq!(
            extract_key_length(key.primary_key.public_params()),
            Some(256)
        );
    }

    #[test]
    fn extract_key_length_reports_a_length_for_every_generated_component() {
        for fixture in [&*keys::V4_SIGN, &*keys::V6_SIGN, &*keys::V4_NISTP256] {
            assert!(
                extract_key_length(fixture.secret.primary_key.public_params()).is_some(),
                "primary of {}",
                fixture.primary_fpr
            );
            for sub in &fixture.secret.secret_subkeys {
                assert!(
                    extract_key_length(sub.key.public_params()).is_some(),
                    "subkey of {}",
                    fixture.primary_fpr
                );
            }
        }
    }

    #[test]
    fn extract_key_length_matches_the_corpus_keys() {
        let key = &*crate::testutil::corpus::KEY1;
        assert!(extract_key_length(key.primary_key.public_params()).is_some());
    }

    // -- post-quantum / key version selection -------------------------------

    #[test]
    fn quantum_hybrid_detection_covers_every_pq_algorithm() {
        for algo in [
            GfrKeyAlgo::KYBER768X25519,
            GfrKeyAlgo::KYBER1024X448,
            GfrKeyAlgo::MLDSA65ED25519,
            GfrKeyAlgo::MLDSA87ED448,
            GfrKeyAlgo::SLHDSASHAKE128S,
            GfrKeyAlgo::SLHDSASHAKE128F,
            GfrKeyAlgo::SLHDSASHAKE256S,
        ] {
            assert!(check_if_quantum_hybrid_algo(&algo), "{algo:?}");
        }
    }

    #[test]
    fn quantum_hybrid_detection_rejects_classical_algorithms() {
        for algo in [
            GfrKeyAlgo::ED25519,
            GfrKeyAlgo::CV25519,
            GfrKeyAlgo::RSA4096,
            GfrKeyAlgo::NISTP521,
            GfrKeyAlgo::ED448,
            GfrKeyAlgo::Unknown,
        ] {
            assert!(!check_if_quantum_hybrid_algo(&algo), "{algo:?}");
        }
    }

    #[test]
    fn a_post_quantum_primary_forces_v6() {
        // PQ algorithms have no v4 wire format, so the version is not the
        // caller's choice.
        let primary = keys::cfg(
            GfrKeyAlgo::MLDSA65ED25519,
            true,
            false,
            GfrOpenPGPKeyVersion::V4,
        );
        assert!(check_if_should_use_key_ver_v6(&primary, &[]));
    }

    #[test]
    fn a_post_quantum_subkey_forces_v6() {
        // Policy: RFC 9980 §3.5 would allow this subkey on a v4 key.
        let primary = keys::cfg(GfrKeyAlgo::ED25519, true, false, GfrOpenPGPKeyVersion::V4);
        let sub = keys::cfg(
            GfrKeyAlgo::KYBER768X25519,
            false,
            true,
            GfrOpenPGPKeyVersion::V4,
        );
        assert!(check_if_should_use_key_ver_v6(&primary, &[sub]));
    }

    #[test]
    fn an_all_classical_request_does_not_force_v6() {
        let primary = keys::cfg(GfrKeyAlgo::ED25519, true, false, GfrOpenPGPKeyVersion::V4);
        let sub = keys::cfg(GfrKeyAlgo::ED25519, false, true, GfrOpenPGPKeyVersion::V4);
        assert!(!check_if_should_use_key_ver_v6(&primary, &[sub]));
    }

    #[test]
    fn an_empty_subkey_list_is_handled() {
        let primary = keys::cfg(GfrKeyAlgo::ED25519, true, false, GfrOpenPGPKeyVersion::V4);
        assert!(!check_if_should_use_key_ver_v6(&primary, &[]));
    }

    #[test]
    fn one_post_quantum_subkey_among_many_still_forces_v6() {
        let primary = keys::cfg(GfrKeyAlgo::ED25519, true, false, GfrOpenPGPKeyVersion::V4);
        let subs = [
            keys::cfg(GfrKeyAlgo::ED25519, false, true, GfrOpenPGPKeyVersion::V4),
            keys::cfg(GfrKeyAlgo::NISTP256, false, true, GfrOpenPGPKeyVersion::V4),
            keys::cfg(
                GfrKeyAlgo::SLHDSASHAKE128F,
                true,
                false,
                GfrOpenPGPKeyVersion::V4,
            ),
        ];
        assert!(check_if_should_use_key_ver_v6(&primary, &subs));
    }

    // -- self-signature helpers ---------------------------------------------

    #[test]
    fn a_self_signature_is_recognised_by_its_issuer_fingerprint() {
        let key = &keys::V4_SIGN.secret;
        let sig = key.details.users[0]
            .signatures
            .first()
            .expect("a user id self-signature");
        assert!(crate::key::names_primary_as_issuer(
            sig,
            key.primary_key.public_key()
        ));
    }

    #[test]
    fn a_signature_from_another_key_is_not_a_self_signature() {
        let key = &keys::V4_SIGN.secret;
        let other = &keys::V6_SIGN.secret;
        let sig = key.details.users[0]
            .signatures
            .first()
            .expect("a user id self-signature");
        assert!(!crate::key::names_primary_as_issuer(
            sig,
            other.primary_key.public_key()
        ));
    }

    #[test]
    fn the_generated_user_id_self_signature_is_marked_primary() {
        // RFC 9580 §5.2.3.27: the Primary User ID flag nominates the main user
        // ID for a key. The generator sets it even on a single-UID key, which
        // is harmless and makes the flag unambiguous once a second UID is
        // added later.
        let key = &keys::V4_SIGN.secret;
        let sig = key.details.users[0].signatures.first().expect("a sig");
        assert!(sig.is_primary());
    }

    #[test]
    fn a_subkey_binding_signature_is_not_marked_primary() {
        // §5.2.3.27 scopes the flag to user IDs and user attributes; it has no
        // meaning on a subkey binding.
        let key = &keys::V4_SIGN.secret;
        let sub = key.secret_subkeys.first().expect("a subkey");
        let sig = sub.signatures.first().expect("a binding signature");
        assert!(!sig.is_primary());
    }

    #[test]
    fn choose_template_takes_the_newest_property_self_signature() {
        // RFC 9580 §5.2.3.10: the most recent valid self-signature is in
        // force; see `key_tests::a_re_issue_starts_from_the_self_signature_in_force`.
        let key = &keys::V4_SIGN.secret;
        let sigs: Vec<&Signature> = key.details.users[0].signatures.iter().collect();
        let chosen = choose_template_self_sig(&sigs).expect("a template");
        let newest = sigs
            .iter()
            .filter(|s| is_property_self_sig(s))
            .map(|s| s.created().map(|t| t.as_secs()))
            .max()
            .unwrap();
        assert_eq!(chosen.created().map(|t| t.as_secs()), newest);
    }

    #[test]
    fn choose_template_returns_none_for_an_empty_slice() {
        assert!(choose_template_self_sig(&[]).is_none());
    }

    #[test]
    fn choose_template_returns_the_only_candidate() {
        let key = &keys::V4_SIGN.secret;
        let only = key.details.users[0].signatures.first().expect("a sig");
        let chosen = choose_template_self_sig(&[only]).expect("a template");
        assert_eq!(
            chosen.issuer_fingerprint().first().map(|f| f.to_string()),
            only.issuer_fingerprint().first().map(|f| f.to_string())
        );
    }

    #[test]
    fn choose_template_is_deterministic() {
        let key = &keys::V4_SIGN.secret;
        let sigs: Vec<&Signature> = key.details.users[0].signatures.iter().collect();
        let a = choose_template_self_sig(&sigs).expect("a");
        let b = choose_template_self_sig(&sigs).expect("b");
        assert!(std::ptr::eq(a, b), "same input must pick the same sig");
    }

    // -- revocation reason subpackets (RFC 9580 §5.2.3.31) ------------------

    #[test]
    fn every_revocation_code_builds_a_subpacket() {
        for code in [
            GfrRevocationCode::NoReason,
            GfrRevocationCode::Superseded,
            GfrRevocationCode::Compromised,
            GfrRevocationCode::Retired,
            GfrRevocationCode::UserIdInvalid,
        ] {
            assert!(
                build_revocation_reason_subpacket(code, Some("because")).is_ok(),
                "{code:?}"
            );
        }
    }

    #[test]
    fn a_revocation_subpacket_carries_the_mapped_reason_code() {
        let sp = build_revocation_reason_subpacket(GfrRevocationCode::Compromised, Some("leaked"))
            .expect("subpacket");
        match sp.data {
            SubpacketData::RevocationReason(code, ref text) => {
                assert_eq!(code, RevocationCode::KeyCompromised);
                assert_eq!(text.as_ref(), b"leaked");
            }
            ref other => panic!("unexpected subpacket data {other:?}"),
        }
    }

    #[test]
    fn a_missing_reason_text_becomes_an_empty_string() {
        // §5.2.3.31: "The string may be null (of zero length)."
        let sp =
            build_revocation_reason_subpacket(GfrRevocationCode::Retired, None).expect("subpacket");
        match sp.data {
            SubpacketData::RevocationReason(_, ref text) => assert!(text.is_empty()),
            ref other => panic!("unexpected subpacket data {other:?}"),
        }
    }

    #[test]
    fn reason_text_is_preserved_as_utf8() {
        // §5.2.3.31 requires the reason string to be UTF-8.
        let sp = build_revocation_reason_subpacket(
            GfrRevocationCode::Superseded,
            Some("remplacé par une nouvelle clé"),
        )
        .expect("subpacket");
        match sp.data {
            SubpacketData::RevocationReason(_, ref text) => {
                assert_eq!(
                    std::str::from_utf8(text).unwrap(),
                    "remplacé par une nouvelle clé"
                );
            }
            ref other => panic!("unexpected subpacket data {other:?}"),
        }
    }

    #[test]
    fn user_id_invalid_maps_to_code_32() {
        // The certification-revocation reason, distinct from the key ones.
        let sp = build_revocation_reason_subpacket(GfrRevocationCode::UserIdInvalid, None)
            .expect("subpacket");
        match sp.data {
            SubpacketData::RevocationReason(code, _) => {
                assert_eq!(code, RevocationCode::CertUserIdInvalid)
            }
            ref other => panic!("unexpected subpacket data {other:?}"),
        }
    }

    // -- password_from_zeroizing_bytes --------------------------------------

    #[test]
    fn a_password_can_be_read_back_from_zeroizing_bytes() {
        let pw = password_from_zeroizing_bytes(Zeroizing::new(b"s3cret".to_vec()));
        assert_eq!(pw.read().as_slice(), b"s3cret");
    }

    #[test]
    fn a_password_closure_can_be_read_more_than_once() {
        // rPGP may ask for the passphrase once per component, so the closure
        // must not be single-shot.
        let pw = password_from_zeroizing_bytes(Zeroizing::new(b"twice".to_vec()));
        assert_eq!(pw.read().as_slice(), b"twice");
        assert_eq!(pw.read().as_slice(), b"twice");
    }

    #[test]
    fn an_empty_password_round_trips() {
        let pw = password_from_zeroizing_bytes(Zeroizing::new(Vec::new()));
        assert!(pw.read().is_empty());
    }

    #[test]
    fn a_non_utf8_password_round_trips() {
        // Passphrases are bytes, not text; a byte sequence that is not valid
        // UTF-8 must survive intact.
        let raw = vec![0xFFu8, 0x00, 0xFE, 0x80];
        let pw = password_from_zeroizing_bytes(Zeroizing::new(raw.clone()));
        assert_eq!(pw.read().as_slice(), raw.as_slice());
    }

    // -- fetch_password_with_cache ------------------------------------------

    #[test]
    fn the_default_policy_stores_on_a_miss_and_hits_afterwards() {
        let cache = fresh_cache();
        PROMPTS.store(0, std::sync::atomic::Ordering::SeqCst);

        let first = fetch_password_with_cache(
            Some(&cache),
            PasswordCachePolicy::Default,
            0,
            state_for("AABBCCDD"),
            Some(cb_counting),
        )
        .expect("first fetch");
        assert_eq!(first.as_slice(), b"hunter2");
        let after_first = PROMPTS.load(std::sync::atomic::Ordering::SeqCst);

        let second = fetch_password_with_cache(
            Some(&cache),
            PasswordCachePolicy::Default,
            0,
            state_for("AABBCCDD"),
            Some(cb_counting),
        )
        .expect("second fetch");
        assert_eq!(second.as_slice(), b"hunter2");
        assert_eq!(
            PROMPTS.load(std::sync::atomic::Ordering::SeqCst),
            after_first,
            "the second fetch must come from the cache, not the user"
        );
    }

    #[test]
    fn the_bypass_policy_never_consults_or_fills_the_cache() {
        let cache = fresh_cache();
        let key = crate::cache::PasswordCacheKey {
            scope: crate::cache::channel_scope(0),
            fpr: "BYPASSME".to_string(),
            info: "DECRYPTION".to_string(),
        };
        cache.put(key.clone(), b"cached".to_vec());

        let got = fetch_password_with_cache(
            Some(&cache),
            PasswordCachePolicy::Bypass,
            0,
            state_for("BYPASSME"),
            Some(cb_counting),
        )
        .expect("fetch");

        assert_eq!(got.as_slice(), b"hunter2", "must ignore the cached value");
        assert_eq!(
            cache.get(&key).as_deref().map(Vec::as_slice),
            Some(&b"cached"[..]),
            "and must not overwrite it either"
        );
    }

    #[test]
    fn an_empty_fingerprint_forces_a_bypass() {
        // Symmetric operations have no key to cache against, so caching would
        // key every passphrase under the same empty fingerprint.
        let cache = fresh_cache();
        let got = fetch_password_with_cache(
            Some(&cache),
            PasswordCachePolicy::Default,
            0,
            state_for(""),
            Some(cb_counting),
        )
        .expect("fetch");
        assert_eq!(got.as_slice(), b"hunter2");

        let key = crate::cache::PasswordCacheKey {
            scope: crate::cache::channel_scope(0),
            fpr: String::new(),
            info: "DECRYPTION".to_string(),
        };
        assert!(cache.get(&key).is_none(), "nothing may be cached");
    }

    #[test]
    fn the_cache_key_is_case_insensitive_in_the_fingerprint() {
        let cache = fresh_cache();
        fetch_password_with_cache(
            Some(&cache),
            PasswordCachePolicy::Default,
            0,
            state_for("abcdef12"),
            Some(cb_counting),
        )
        .expect("store");

        // Fingerprints arrive from the C++ side in either case; the same key
        // must resolve to the same cache entry.
        let key = crate::cache::PasswordCacheKey {
            scope: crate::cache::channel_scope(0),
            fpr: "ABCDEF12".to_string(),
            info: "DECRYPTION".to_string(),
        };
        assert_eq!(
            cache.get(&key).as_deref().map(Vec::as_slice),
            Some(&b"hunter2"[..])
        );
    }

    #[test]
    fn a_missing_cache_falls_back_to_prompting() {
        let got = fetch_password_with_cache(
            None,
            PasswordCachePolicy::Default,
            0,
            state_for("NOCACHE1"),
            Some(cb_counting),
        )
        .expect("fetch");
        assert_eq!(got.as_slice(), b"hunter2");
    }

    #[test]
    fn a_callback_failure_propagates_and_caches_nothing() {
        let cache = fresh_cache();
        let err = fetch_password_with_cache(
            Some(&cache),
            PasswordCachePolicy::Default,
            0,
            state_for("FAILME01"),
            Some(cb_refusing),
        )
        .unwrap_err();
        assert_eq!(err, GfrStatus::ErrorFetchPasswordFailed);

        let key = crate::cache::PasswordCacheKey {
            scope: crate::cache::channel_scope(0),
            fpr: "FAILME01".to_string(),
            info: "DECRYPTION".to_string(),
        };
        assert!(cache.get(&key).is_none(), "a failure must not be cached");
    }

    #[test]
    fn a_zero_length_passphrase_is_treated_as_a_fetch_failure() {
        // A callback that reports `Provided` but returns a length of zero is
        // misbehaving. It is caught by the `ret <= 0` guard and reported as a
        // fetch failure -- never mistaken for a successful empty passphrase.
        //
        // Note this means the later `pwd_slice.is_empty()` branch (which maps
        // to ErrorInvalidInput) is unreachable: a zero length cannot get past
        // the earlier guard. Harmless belt-and-braces, recorded here so the
        // dead arm is not mistaken for live behaviour.
        let err = fetch_password_internal(0, state_for("EMPTY001"), Some(cb_empty_passphrase))
            .unwrap_err();
        assert_eq!(err, GfrStatus::ErrorFetchPasswordFailed);
    }

    #[test]
    fn a_negative_return_is_treated_as_a_fetch_failure() {
        extern "C" fn cb_negative(
            _channel: i32,
            _state: GfrPassphraseState,
            out_pwd: *mut *mut u8,
            out_status: *mut GfrPasswordFetchStatus,
            _user_data: *mut c_void,
        ) -> i32 {
            // Reports success *and* writes a pointer, but returns a negative
            // length: the engine must not trust the status alone. The buffer it
            // wrote is reclaimed defensively by the error path.
            let (ptr, _len) = crate::testutil::leak_as_c_buffer(b"ignored");
            unsafe {
                *out_pwd = ptr;
                *out_status = GfrPasswordFetchStatus::Provided;
            }
            -1
        }
        let err = fetch_password_internal(0, state_for("NEG00001"), Some(cb_negative)).unwrap_err();
        assert_eq!(err, GfrStatus::ErrorFetchPasswordFailed);
    }

    #[test]
    fn a_null_buffer_with_a_provided_status_is_a_fetch_failure() {
        extern "C" fn cb_null_buffer(
            _channel: i32,
            _state: GfrPassphraseState,
            _out_pwd: *mut *mut u8,
            out_status: *mut GfrPasswordFetchStatus,
            _user_data: *mut c_void,
        ) -> i32 {
            // Claims a 6-byte passphrase but never writes the pointer.
            unsafe { *out_status = GfrPasswordFetchStatus::Provided };
            6
        }
        let err =
            fetch_password_internal(0, state_for("NULLBUF1"), Some(cb_null_buffer)).unwrap_err();
        assert_eq!(err, GfrStatus::ErrorFetchPasswordFailed);
    }

    #[test]
    fn different_channels_do_not_share_a_cache_entry() {
        let cache = fresh_cache();
        fetch_password_with_cache(
            Some(&cache),
            PasswordCachePolicy::Default,
            7,
            state_for("SHARED01"),
            Some(cb_counting),
        )
        .expect("store on channel 7");

        let other_channel = crate::cache::PasswordCacheKey {
            scope: crate::cache::channel_scope(8),
            fpr: "SHARED01".to_string(),
            info: "DECRYPTION".to_string(),
        };
        assert!(cache.get(&other_channel).is_none());
    }

    #[test]
    fn the_info_string_is_part_of_the_cache_key() {
        // Unlocking for signing and unlocking for decryption are different
        // prompts; sharing one entry would show the wrong context.
        let cache = fresh_cache();
        fetch_password_with_cache(
            Some(&cache),
            PasswordCachePolicy::Default,
            0,
            state_for("INFOKEY1"),
            Some(cb_counting),
        )
        .expect("store");

        let other_info = crate::cache::PasswordCacheKey {
            scope: crate::cache::channel_scope(0),
            fpr: "INFOKEY1".to_string(),
            info: "SIGNING".to_string(),
        };
        assert!(cache.get(&other_info).is_none());
    }
}

#[cfg(test)]
mod crc24_policy_tests {
    //! RFC 9580 §6.1: the CRC24 footer "SHOULD NOT be generated, unless
    //! interoperability with implementations that require the CRC24 footer
    //! to be present is a concern", and MUST NOT be generated for v6 keys, v6
    //! signatures or a message ending in a v2 SEIPD. GnuPG 2.4 reports a
    //! failure on armor with neither a CRC24 footer nor base64 padding, so
    //! v4-only armor carries the footer (product decision, 2026-10-21) and
    //! anything holding v6 material never does.

    use crate::testutil::assert::{armor_has_crc24, armor_has_no_crc24};
    use crate::testutil::{cb, keys};
    use crate::types::{GfrRevocationCode, GfrSignMode};

    fn text(bytes: &[u8]) -> String {
        String::from_utf8_lossy(bytes).into_owned()
    }

    fn encrypt(recipients: &[&str]) -> String {
        text(
            &crate::crypto::encrypt_internal(0, "", b"crc", recipients, true)
                .unwrap()
                .data,
        )
    }

    fn sign(signers: &[&str], mode: GfrSignMode) -> String {
        text(
            &crate::crypto::sign_internal(0, "", b"crc\n", signers, None, mode, true)
                .unwrap()
                .data,
        )
    }

    #[test]
    fn an_encrypted_message_carrying_a_v6_signature_has_no_crc() {
        // §6.1: no CRC24 footer where a v6 signature is involved, even inside
        // a v1 SEIPD chosen for a v4 recipient (round four, path parity with
        // inline signing).
        let signed = crate::crypto::encrypt_and_sign_internal(
            0,
            "",
            b"v6 signer, v4 recipient",
            &[&keys::V4_SIGN.public_armored],
            &[&keys::V6_SIGN.secret_armored],
            None,
            true,
        )
        .unwrap();
        armor_has_no_crc24(std::str::from_utf8(&signed.data).unwrap());
        let v4 = crate::crypto::encrypt_and_sign_internal(
            0,
            "",
            b"v4 signer, v4 recipient",
            &[&keys::V4_SIGN.public_armored],
            &[&keys::V4_SIGN.secret_armored],
            None,
            true,
        )
        .unwrap();
        // Control: v4 material only keeps the CRC.
        armor_has_crc24(std::str::from_utf8(&v4.data).unwrap());
    }

    #[test]
    fn a_v1_seipd_message_carries_the_footer() {
        armor_has_crc24(&encrypt(&[&keys::V4_SIGN.public_armored]));
        // v4 + v6 recipients fall back to v1 SEIPD with v3 PKESKs.
        armor_has_crc24(&encrypt(&[
            &keys::V4_SIGN.public_armored,
            &keys::V6_SIGN.public_armored,
        ]));
    }

    #[test]
    fn a_v2_seipd_message_never_does() {
        armor_has_no_crc24(&encrypt(&[&keys::V6_SIGN.public_armored]));
        let mut out = Vec::new();
        crate::crypto::encrypt_stream_with_password_internal(
            0,
            "",
            &b"crc"[..],
            &mut out,
            Some(cb::pwd_correct),
            true,
        )
        .unwrap();
        armor_has_no_crc24(&text(&out));
    }

    #[test]
    fn v4_signatures_carry_the_footer_and_v6_ones_never_do() {
        for mode in [
            GfrSignMode::Detached,
            GfrSignMode::Inline,
            GfrSignMode::ClearText,
        ] {
            armor_has_crc24(&sign(&[&keys::V4_SIGN.secret_armored], mode));
            armor_has_no_crc24(&sign(&[&keys::V6_SIGN.secret_armored], mode));
            armor_has_no_crc24(&sign(
                &[&keys::V4_SIGN.secret_armored, &keys::V6_SIGN.secret_armored],
                mode,
            ));
        }
    }

    #[test]
    fn v4_key_blocks_carry_the_footer_and_v6_ones_never_do() {
        armor_has_crc24(
            &crate::key::extract_public_key_internal(&keys::V4_SIGN.secret_armored).unwrap(),
        );
        armor_has_no_crc24(
            &crate::key::extract_public_key_internal(&keys::V6_SIGN.secret_armored).unwrap(),
        );
        armor_has_crc24(
            &crate::key::export_merged_public_keys(&[
                &keys::V4_SIGN.public_armored,
                &keys::V4_NISTP256.public_armored,
            ])
            .unwrap(),
        );
        armor_has_no_crc24(
            &crate::key::export_merged_public_keys(&[
                &keys::V4_SIGN.public_armored,
                &keys::V6_SIGN.public_armored,
            ])
            .unwrap(),
        );
        armor_has_crc24(
            &crate::key::export_merged_secret_keys(&[&keys::V4_SIGN.secret_armored]).unwrap(),
        );
        armor_has_no_crc24(
            &crate::key::export_merged_secret_keys(&[&keys::V6_SIGN.secret_armored]).unwrap(),
        );
    }

    #[test]
    fn a_v4_revocation_certificate_carries_the_footer() {
        let v4 = crate::key::generate_key_rev_cert_internal(
            0,
            &keys::V4_SIGN.secret_armored,
            GfrRevocationCode::NoReason,
            None,
            None,
        )
        .unwrap();
        armor_has_crc24(&v4);
        let v6 = crate::key::generate_key_rev_cert_internal(
            0,
            &keys::V6_SIGN.secret_armored,
            GfrRevocationCode::NoReason,
            None,
            None,
        )
        .unwrap();
        armor_has_no_crc24(&v6);
    }
}

#[cfg(test)]
mod armor_whitespace_reader_tests {
    use super::*;
    use std::io::Read;

    /// Read through the stream normalizer a few bytes at a time.
    fn streamed(text: &[u8], buffer: usize) -> Vec<u8> {
        let source = std::io::BufReader::with_capacity(buffer, text);
        let mut reader = ArmorWhitespaceReader::new(source);
        let mut out = Vec::new();
        let mut chunk = [0u8; 5];
        loop {
            let n = reader.read(&mut chunk).unwrap();
            if n == 0 {
                break;
            }
            out.extend_from_slice(&chunk[..n]);
        }
        out
    }

    #[test]
    fn the_stream_normalizes_as_the_whole_text_does() {
        let samples = [
            "-----BEGIN PGP MESSAGE-----\n  Comment: x  \n\n  owGb \t\r\n wM \n=abcd\n -----END PGP MESSAGE----- \ntail",
            "text before\r\n-----BEGIN PGP SIGNED MESSAGE-----\nHash: SHA256\n\n  kept  \n\t- -dashed\n  -----BEGIN PGP SIGNATURE-----\n\n a b \n-----END PGP SIGNATURE-----\n",
            "no armor at all, no line ending",
            "",
            "\n\n",
        ];
        for sample in samples {
            for buffer in [1, 3, 64, 8192] {
                assert_eq!(
                    streamed(sample.as_bytes(), buffer),
                    strip_armor_whitespace(sample).as_bytes(),
                    "buffer {buffer}: {sample:?}"
                );
            }
        }
    }

    #[test]
    fn binary_lines_and_long_lines_pass_as_they_are() {
        let mut text = b"-----BEGIN PGP MESSAGE-----\n\n".to_vec();
        text.extend_from_slice(b"\xff\xfe not utf-8 \n");
        let long = vec![b'A'; ARMOR_LINE_LIMIT * 2 + 10];
        text.extend_from_slice(&long);
        text.extend_from_slice(b"\n a b \n");
        let out = streamed(&text, 4096);
        let mut want = b"-----BEGIN PGP MESSAGE-----\n\n".to_vec();
        want.extend_from_slice(b"\xff\xfe not utf-8 \n");
        want.extend_from_slice(&long);
        want.extend_from_slice(b"\nab\n");
        assert_eq!(out, want);
    }
}

#[cfg(test)]
mod packet_framing_tests {
    //! Packet framing read from the header alone, for both header formats
    //! (RFC 9580 §4.2).

    use super::*;
    use crate::testutil::packets;

    #[test]
    fn a_new_format_header_gives_its_whole_length() {
        for (len, octets) in [
            (0, 1),
            (191, 1),
            (192, 2),
            (8383, 2),
            (8384, 5),
            (70_000, 5),
        ] {
            let header = packets::new_hdr_forced(11, len, octets);
            assert_eq!(
                packet_len(&header),
                Some(header.len() + len as usize),
                "{len} in {octets} octets"
            );
        }
    }

    #[test]
    fn a_legacy_header_gives_its_whole_length() {
        for (len_type, len) in [(0, 200), (1, 1000), (2, 100_000)] {
            let header = packets::old_hdr(2, len_type, len);
            assert_eq!(packet_len(&header), Some(header.len() + len as usize));
        }
    }

    #[test]
    fn no_length_is_given_where_the_header_has_none() {
        // Not a packet, a cut header, a partial length, an indeterminate one.
        assert_eq!(packet_len(b""), None);
        assert_eq!(packet_len(b"junk"), None);
        assert_eq!(packet_len(&[0xC2]), None);
        assert_eq!(packet_len(&[0xC2, 0xFF, 0x00]), None);
        assert_eq!(packet_len(&[0xCB, 0xE0]), None);
        assert_eq!(packet_len(&[0x8B]), None);
        assert_eq!(packet_len(&[0x8B, 0x00]), None);
    }

    #[test]
    fn a_length_longer_than_what_is_left_is_still_the_headers() {
        // The caller judges the length against what it holds.
        let cut = packets::declared_len_larger_than_body(11, 100, b"short");
        assert_eq!(packet_len(&cut), Some(6 + 100));
    }

    #[test]
    fn marker_and_padding_packets_in_front_are_passed() {
        let literal = packets::literal(b'b', b"", 0, b"data");
        let mut message = packets::marker_packet();
        message.extend(packets::padding_packet(40));
        message.extend(packets::marker_packet());
        message.extend(&literal);
        assert_eq!(past_filler_packets(&message), &literal[..]);
        assert_eq!(past_filler_packets(&literal), &literal[..]);
    }

    #[test]
    fn filler_after_the_first_packet_stays() {
        let mut message = packets::literal(b'b', b"", 0, b"data");
        message.extend(packets::padding_packet(4));
        assert_eq!(past_filler_packets(&message), &message[..]);
    }

    #[test]
    fn a_cut_filler_packet_is_where_passing_stops() {
        let cut = packets::declared_len_larger_than_body(21, 50, b"pad");
        assert_eq!(past_filler_packets(&cut), &cut[..]);
        let only = packets::padding_packet(3);
        assert!(past_filler_packets(&only).is_empty());
    }
}
