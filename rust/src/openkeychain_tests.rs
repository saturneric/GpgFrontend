/*
 * Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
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

//! A key made by OpenKeychain (BouncyCastle): an EdDSA primary and a
//! Curve25519 ECDH subkey whose secrets use S2K usage 255, a 2-octet
//! checksum instead of SHA-1 (RFC 9580 §5.5.3). pgp 0.21.1 read usage 255 as
//! 254, so such a key never unlocked, with any passphrase, and every import
//! wrote it back as 254.

use pgp::composed::{Deserializable, SignedSecretKey};
use pgp::packet::{SecretKey, SecretSubkey};
use pgp::types::{EncryptedSecretParams, S2kParams, SecretParams};

use crate::crypto::{decrypt_internal, encrypt_internal, sign_internal};
use crate::key::{
    canonicalize_key_block_report, merge_key_block_report, modify_key_password_internal,
};
use crate::testutil::cb;
use crate::testutil::corpus::{OKC_ECC_EXPORT, okc_ecc_secret};
use crate::types::{GfrSignMode, GfrStatus};

fn parse(block: &str) -> SignedSecretKey {
    SignedSecretKey::from_string(block).expect("secret key").0
}

/// The S2K usage octet `params` is written with.
fn usage(params: &SecretParams) -> u8 {
    match params {
        SecretParams::Plain(_) => 0,
        SecretParams::Encrypted(enc) => enc.string_to_key_id(),
    }
}

fn usages(key: &SignedSecretKey) -> Vec<u8> {
    std::iter::once(usage(key.primary_key.secret_params()))
        .chain(
            key.secret_subkeys
                .iter()
                .map(|s| usage(s.key.secret_params())),
        )
        .collect()
}

// Each test runs on a channel of its own: the engine caches a passphrase per
// channel and key, and the tests run in parallel on the same key.
const CH_SIGN: i32 = 9101;
const CH_WRONG: i32 = 9102;
const CH_DECRYPT: i32 = 9103;
const CH_NEW_PASSPHRASE: i32 = 9104;
const CH_IMPORT: i32 = 9105;
const CH_MISLABELLED: i32 = 9106;
const CH_REPAIR: i32 = 9107;
const CH_OTHER_BYTES: i32 = 9108;

/// `params` as pgp 0.21.1 parsed and wrote a usage-255 secret: the same
/// cipher, S2K, IV and bytes under usage 254.
fn as_254(params: &SecretParams) -> SecretParams {
    let SecretParams::Encrypted(enc) = params else {
        panic!("an encrypted secret");
    };
    let S2kParams::MalleableCfb { sym_alg, s2k, iv } = enc.string_to_key_params() else {
        panic!("usage 255");
    };
    SecretParams::Encrypted(EncryptedSecretParams::new(
        enc.data().to_vec().into(),
        S2kParams::Cfb {
            sym_alg: *sym_alg,
            s2k: s2k.clone(),
            iv: iv.clone(),
        },
    ))
}

/// The key as an import with pgp 0.21.1 stored it.
fn mislabelled() -> String {
    let mut key = parse(okc_ecc_secret());
    key.primary_key = SecretKey::new(
        key.primary_key.public_key().clone(),
        as_254(key.primary_key.secret_params()),
    )
    .unwrap();
    for sub in &mut key.secret_subkeys {
        sub.key = SecretSubkey::new(
            sub.key.public_key().clone(),
            as_254(sub.key.secret_params()),
        )
        .unwrap();
    }
    key.to_armored_string(Default::default()).unwrap()
}

fn sign_with(
    channel: i32,
    block: &str,
    pwd: crate::types::GfrPasswordFetchCb,
) -> Result<Vec<u8>, GfrStatus> {
    sign_internal(
        channel,
        "",
        b"signed by an OpenKeychain key",
        &[block],
        Some(pwd),
        GfrSignMode::Detached,
        true,
    )
    .map(|r| r.data)
}

#[test]
fn openkeychain_writes_s2k_usage_255() {
    // The root cause, kept visible: should the parser lose the usage octet
    // again, this fails before any unlock does.
    assert_eq!(usages(&parse(okc_ecc_secret())), vec![255, 255]);
}

#[test]
fn an_openkeychain_key_signs_with_its_password() {
    let sig = sign_with(CH_SIGN, okc_ecc_secret(), cb::pwd_okc).expect("signs");
    assert!(!sig.is_empty());
}

#[test]
fn a_wrong_password_for_an_openkeychain_key_is_a_bad_passphrase() {
    assert_eq!(
        sign_with(CH_WRONG, okc_ecc_secret(), cb::pwd_wrong).err(),
        Some(GfrStatus::ErrorBadPassphrase)
    );
}

#[test]
fn an_openkeychain_key_decrypts_what_is_encrypted_to_it() {
    let plaintext = b"for the Curve25519 subkey";
    let encrypted = encrypt_internal(CH_DECRYPT, "", plaintext, &[OKC_ECC_EXPORT], true)
        .expect("encrypts")
        .data;
    cb::set_seckey_answer(okc_ecc_secret());
    let decrypted = decrypt_internal(
        CH_DECRYPT,
        &encrypted,
        Some(cb::seckey_fetch),
        Some(cb::pwd_okc),
        std::ptr::null_mut(),
    );
    cb::clear_seckey_answer();
    assert_eq!(decrypted.expect("decrypts").data, plaintext);
}

#[test]
fn an_openkeychain_key_takes_a_new_passphrase() {
    let changed =
        modify_key_password_internal(CH_NEW_PASSPHRASE, okc_ecc_secret(), None, Some(cb::pwd_okc))
            .expect("the old password unlocks it");
    assert!(
        sign_with(CH_NEW_PASSPHRASE, &changed.secret, cb::pwd_correct).is_ok(),
        "the new passphrase unlocks it"
    );
}

#[test]
fn an_imported_openkeychain_key_keeps_usage_255() {
    let stored = canonicalize_key_block_report(okc_ecc_secret()).expect("imports");
    assert_eq!(usages(&parse(&stored.keys.secret)), vec![255, 255]);
    assert!(sign_with(CH_IMPORT, &stored.keys.secret, cb::pwd_okc).is_ok());
}

#[test]
fn a_mislabelled_copy_never_unlocks() {
    // What the tester's earlier import left behind.
    let stored = mislabelled();
    assert_eq!(usages(&parse(&stored)), vec![254, 254]);
    assert_eq!(
        sign_with(CH_MISLABELLED, &stored, cb::pwd_okc).err(),
        Some(GfrStatus::ErrorBadPassphrase)
    );
}

#[test]
fn importing_the_key_again_repairs_a_mislabelled_copy() {
    let merged = merge_key_block_report(&mislabelled(), okc_ecc_secret()).expect("merges");
    assert_eq!(usages(&parse(&merged.keys.secret)), vec![255, 255]);
    assert!(sign_with(CH_REPAIR, &merged.keys.secret, cb::pwd_okc).is_ok());
}

#[test]
fn a_stored_secret_with_other_bytes_is_never_replaced() {
    // The stored key carries a passphrase of its own (usage 254, other
    // bytes): an import of the original keeps it.
    let stored =
        modify_key_password_internal(CH_OTHER_BYTES, okc_ecc_secret(), None, Some(cb::pwd_okc))
            .expect("re-protects")
            .secret;
    assert_eq!(usages(&parse(&stored)), vec![254, 254]);
    let merged = merge_key_block_report(&stored, okc_ecc_secret()).expect("merges");
    assert_eq!(usages(&parse(&merged.keys.secret)), vec![254, 254]);
    assert!(sign_with(CH_OTHER_BYTES, &merged.keys.secret, cb::pwd_correct).is_ok());
}
