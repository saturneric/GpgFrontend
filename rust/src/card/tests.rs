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

//! Using, linking and reading cards, against the software card.

use std::ffi::OsStr;
use std::sync::LazyLock;

use openpgp_card::ocard::KeyType;
use pgp::composed::{Deserializable, SignedPublicKey, SignedSecretKey};
use pgp::crypto::hash::HashAlgorithm;
use pgp::types::{KeyDetails, KeyVersion, Password, SecretParams, SigningKey};

use super::link::LinkedKey;
use super::soft::{ADMIN_PIN, Asked, PIN, SoftCard, SoftReader, ask_pin, asked, set_pins};
use super::stub::{card_secret_params, card_serial};
use super::*;
use crate::crypto::{
    decrypt_and_verify_internal, encrypt_and_sign_internal,
    encrypt_and_sign_stream_hiding_internal, encrypt_internal, sign_internal, verify_internal,
};
use crate::key::{
    canonicalize_key_block_internal, extract_metadata_many_internal, gnu_dummy_secret_params,
    is_gnu_stub, merge_key_block_internal,
};
use crate::testutil::{assert as ta, cb, interop, keys};
use crate::types::{GfrCardCode, GfrKeyAlgo, GfrOpenPGPKeyVersion, GfrRevocationCode, GfrSignMode};

/// GnuPG's usual key: a certifying Ed25519 primary, an Ed25519 signing and a
/// Cv25519 encryption subkey, in the legacy formats, made by gpg 2.4.7. This
/// is what most cards hold, and the engine makes no such keys itself.
const GNUPG_25519: &str = r"-----BEGIN PGP PRIVATE KEY BLOCK-----

lFgEay+3XhYJKwYBBAHaRw8BAQdA2VEn8zVEcRHfqnHWDdO1/8ojkGtWqaXxUjE+
C2Cs+ycAAP91+PUkVyUGPS39M+he9PmDW6+ACAh2oCwPkQY39Y2nCQ9CtCBDYXJk
IEZpeHR1cmUgPGNhcmRAZXhhbXBsZS50ZXN0PoiQBBMWCgA4FiEEKWpKvENLhuDT
Up4RFRouKsxcPfkFAmsvt14CGwEFCwkIBwIGFQoJCAsCBBYCAwECHgECF4AACgkQ
FRouKsxcPfkxyQEA+Otw/4MRJMfiEXGpkJ2/Y3bLywClQA93fcN/mPssVRUBAPcf
BITPhUYJkYygFKwXgJPkk6q70FnBoE1fYhw9OBEOnFgEay+3XhYJKwYBBAHaRw8B
AQdAKVJymvBo2/Dxcvn0pLcvGnvkHUjxza6AwGtuGT4eSWMAAQCb0TBR/fc3rUaH
f30SNzGKNySsXE+29Pu2dmh6EOSjSg/ZiO8EGBYKACAWIQQpakq8Q0uG4NNSnhEV
Gi4qzFw9+QUCay+3XgIbAgCBCRAVGi4qzFw9+XYgBBkWCgAdFiEE59mF0vmQM77j
35ijAm+czrBPiB0FAmsvt14ACgkQAm+czrBPiB30EwD+Jv3cgPzMK0C3PEXjgreI
gz9H508lhNwlBL4hh6cnVYMBANdCC+OnmN0PIS2PqzyGZxvMfdvYum30tp2rrt8s
w/8P4wQA/2k6g5xJWRBEFsHVWP3bKFJA5jkHtic3RPsskRC6F9N9AP9Lvm4t5Q7W
xaMTx6BVz9ykAmOM1QsnyDuv0J8coeG7ApxdBGsvt14SCisGAQQBl1UBBQEBB0CJ
gvDD1qmIt7Lr+ROi8ADjS/SMjbAG5jrCoHucP3w3ZAMBCAcAAP9EDNZVEYxh6Zmy
hJKC94LOJI20+PurZXjHmw7g9a3iuBP3iHgEGBYKACAWIQQpakq8Q0uG4NNSnhEV
Gi4qzFw9+QUCay+3XgIbDAAKCRAVGi4qzFw9+UvPAQD0DsaFvcDPEc7S6vUiZvwx
IKXeCuYBxkngV7QS1k9GmgD8DwkhYaXtjETdT8U/kyLkeMrrunFe/dUjOrPtxjtW
Ag8=
=UJA4
-----END PGP PRIVATE KEY BLOCK-----
";

/// The same with RSA-2048 subkeys, which older cards hold. Made once: the
/// engine takes seconds for an RSA key.
const GNUPG_RSA: &str = r"-----BEGIN PGP PRIVATE KEY BLOCK-----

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
=P1JZ
-----END PGP PRIVATE KEY BLOCK-----
";

/// A key to put on cards.
struct TestKey {
    secret: SignedSecretKey,
    public: String,
    primary: String,
    sign: String,
    encrypt: String,
}

impl TestKey {
    /// `secret`, whose subkeys are one to sign and one to encrypt.
    fn new(secret: SignedSecretKey) -> Self {
        let fpr = |key: &dyn KeyDetails| key.fingerprint().to_string().to_uppercase();
        let opts = crate::utils::key_armor_opts(secret.primary_key.version());
        let [sign, encrypt] = &secret.secret_subkeys[..] else {
            panic!("a signing and an encryption subkey");
        };
        Self {
            primary: fpr(&secret.primary_key),
            sign: fpr(&sign.key),
            encrypt: fpr(&encrypt.key),
            public: SignedPublicKey::from(secret.clone())
                .to_armored_string(opts)
                .expect("armor"),
            secret,
        }
    }

    /// A card with both subkeys, and the key linked to it.
    fn on_card(&self) -> (SoftCard, String) {
        let card =
            SoftCard::new()
                .hold(0, &self.secret, &self.sign)
                .hold(1, &self.secret, &self.encrypt);
        let block = self.linked_to(&card);
        (card, block)
    }

    fn linked_to(&self, card: &SoftCard) -> String {
        link(&self.public, card).expect("link").block.to_string()
    }
}

fn link(block: &str, card: &SoftCard) -> Result<LinkedKey, GfrStatus> {
    let held = card.held();
    let held: Vec<&str> = held.iter().map(String::as_str).collect();
    link_key(block, &card.serial, &held)
}

static ED25519: LazyLock<TestKey> =
    LazyLock::new(|| TestKey::new(SignedSecretKey::from_string(GNUPG_25519).expect("key").0));
static P256: LazyLock<TestKey> =
    LazyLock::new(|| TestKey::new(keys::V4_SIGN_GNUPG24.secret.clone()));
static RSA: LazyLock<TestKey> =
    LazyLock::new(|| TestKey::new(SignedSecretKey::from_string(GNUPG_RSA).expect("key").0));

const TEXT: &[u8] = b"signed on a card\nand read again\n";

fn sign(block: &str, mode: GfrSignMode) -> Result<Vec<u8>, GfrStatus> {
    sign_internal(0, "", TEXT, &[block], Some(ask_pin), mode, true).map(|signed| signed.data)
}

fn assert_signed_by(key: &TestKey, signature: &[u8], mode: GfrSignMode) {
    cb::set_pubkey_answer(&key.public);
    let (data, signature) = match mode {
        GfrSignMode::Detached => (TEXT, signature),
        _ => (signature, &[][..]),
    };
    let verified = verify_internal(
        data,
        signature,
        mode,
        Some(cb::pubkey_fetch),
        std::ptr::null_mut(),
    )
    .expect("verify");
    assert_eq!(verified.signatures.len(), 1);
    ta::is_valid(&verified.signatures[0]);
}

fn encrypt_to(key: &TestKey) -> Vec<u8> {
    encrypt_internal(0, "", TEXT, &[&key.public], false)
        .expect("encrypt")
        .data
}

fn decrypt(block: &str, message: &[u8]) -> Result<Vec<u8>, GfrStatus> {
    cb::set_seckey_answer(block);
    decrypt_and_verify_internal(
        0,
        message,
        Some(cb::seckey_fetch),
        Some(ask_pin),
        None,
        std::ptr::null_mut(),
    )
    .map(|decrypted| decrypted.data)
}

/// Keys on the longer curves, made by this engine.
static LONGER_CURVES: LazyLock<Vec<TestKey>> = LazyLock::new(|| {
    [
        GfrKeyAlgo::NISTP384,
        GfrKeyAlgo::NISTP521,
        GfrKeyAlgo::BRAINPOOLP256,
        GfrKeyAlgo::BRAINPOOLP384,
    ]
    .into_iter()
    .map(|algo| {
        let cfg = |sign| keys::cfg(algo, sign, !sign, GfrOpenPGPKeyVersion::V4);
        TestKey::new(keys::generate(
            "Curve <curve@example.test>",
            &cfg(true),
            &[cfg(true), cfg(false)],
        ))
    })
    .collect()
});

fn all_keys() -> Vec<&'static TestKey> {
    let mut all = vec![&*ED25519, &*P256, &*RSA];
    all.extend(LONGER_CURVES.iter());
    all
}

// --------------------------------------------------------------------- using

#[test]
fn a_card_key_signs_in_every_mode_after_one_pin() {
    for key in all_keys() {
        let (card, block) = key.on_card();
        let ident = card.serial.ident();
        let reader = SoftReader::with([card]);
        set_pins(&[Some(PIN)]);
        for mode in [
            GfrSignMode::Detached,
            GfrSignMode::ClearText,
            GfrSignMode::Inline,
        ] {
            let signature = sign(&block, mode).expect("sign");
            assert_signed_by(key, &signature, mode);
        }
        assert_eq!(
            asked(),
            [Asked {
                card: Some(ident),
                tries_left: 3,
                each_signature: false,
                fpr: key.sign.clone(),
                code: GfrCardCode::Pin,
                is_new: false,
            }]
        );
        assert_eq!(reader.lock().cards[0].verify_count, 3);
    }
}

#[test]
fn gnupg_accepts_a_card_signature() {
    let Some(gpg) = interop::Gnupg::new() else {
        return;
    };
    for key in all_keys() {
        gpg.import(&key.public);
        let (card, block) = key.on_card();
        let _reader = SoftReader::with([card]);
        set_pins(&[Some(PIN)]);
        let signature = sign(&block, GfrSignMode::Detached).expect("sign");
        let verified = gpg.verify(&signature, Some(TEXT));
        assert!(
            verified.status.success(),
            "{}",
            String::from_utf8_lossy(&verified.stderr)
        );
    }
}

#[test]
fn a_card_key_decrypts() {
    for key in all_keys() {
        let message = encrypt_to(key);
        let (card, block) = key.on_card();
        let _reader = SoftReader::with([card]);
        set_pins(&[Some(PIN)]);
        assert_eq!(decrypt(&block, &message).expect("decrypt"), TEXT);
        assert_eq!(decrypt(&block, &message).expect("decrypt again"), TEXT);
        assert_eq!(asked().len(), 1);
    }
}

#[test]
fn a_card_key_decrypts_what_gnupg_encrypted() {
    let Some(gpg) = interop::Gnupg::new() else {
        return;
    };
    for key in all_keys() {
        gpg.import(&key.public);
        let message = gpg.encrypt(&key.primary, TEXT, "none", false);
        let (card, block) = key.on_card();
        let _reader = SoftReader::with([card]);
        set_pins(&[Some(PIN)]);
        assert_eq!(decrypt(&block, &message).expect("decrypt"), TEXT);
    }
}

#[test]
fn a_card_key_encrypts_and_signs() {
    for key in all_keys() {
        let (card, block) = key.on_card();
        let _reader = SoftReader::with([card]);
        set_pins(&[Some(PIN)]);
        let message =
            encrypt_and_sign_internal(0, "", TEXT, &[&key.public], &[&block], Some(ask_pin), true)
                .expect("encrypt and sign");
        assert_eq!(message.signatures.len(), 1);

        cb::set_seckey_answer(&block);
        cb::set_pubkey_answer(&key.public);
        let opened = decrypt_and_verify_internal(
            0,
            &message.data,
            Some(cb::seckey_fetch),
            Some(ask_pin),
            Some(cb::pubkey_fetch),
            std::ptr::null_mut(),
        )
        .expect("decrypt");
        assert_eq!(opened.data, TEXT);
        ta::is_valid(&opened.signatures[0]);
        // The PIN is the card's: one prompt does for both of its keys.
        assert_eq!(asked().len(), 1);
    }
}

#[test]
fn a_hidden_recipient_is_found_on_a_card() {
    let mut message = Vec::new();
    encrypt_and_sign_stream_hiding_internal(
        0,
        "",
        TEXT,
        &mut message,
        &[&P256.public],
        &[true],
        &[],
        None,
        false,
    )
    .expect("encrypt");
    let (card, block) = P256.on_card();
    let _reader = SoftReader::with([card]);
    set_pins(&[Some(PIN)]);
    assert_eq!(decrypt(&block, &message).expect("decrypt"), TEXT);
}

#[test]
fn a_message_for_someone_else_needs_no_pin() {
    let message = encrypt_to(&P256);
    let (card, block) = ED25519.on_card();
    let _reader = SoftReader::with([card]);
    set_pins(&[]);
    assert!(decrypt(&block, &message).is_err());
    assert!(asked().is_empty());
}

#[test]
fn a_secret_held_here_goes_before_the_card() {
    // The encryption subkey is on a card, the signing one is not.
    let card = SoftCard::new().hold(1, &P256.secret, &P256.encrypt);
    let mut key = P256.secret.clone();
    let stub = card_secret_params(&card.serial);
    let public = key.secret_subkeys[1].key.public_key().clone();
    key.secret_subkeys[1].key = pgp::packet::SecretSubkey::new(public, stub).expect("stub");
    let block = key.to_armored_string(None.into()).expect("armor");

    let _reader = SoftReader::with([card]);
    set_pins(&[]);
    let signature = sign(&block, GfrSignMode::Detached).expect("sign");
    assert_signed_by(&P256, &signature, GfrSignMode::Detached);
}

#[test]
fn a_signing_subkey_on_a_card_goes_before_the_primary_key_here() {
    let (card, block) = primary_here();
    let _reader = SoftReader::with([card]);
    set_pins(&[Some(PIN)]);
    let signature = sign(&block, GfrSignMode::Detached).expect("sign");
    assert_eq!(asked().len(), 1);
    assert_eq!(
        crate::crypto::sniff_signers(&signature),
        std::slice::from_ref(&P256.sign)
    );
}

#[test]
fn a_primary_key_on_a_card_signs() {
    let key = &keys::V4_RSA2048;
    let card = SoftCard::new().hold(0, &key.secret, &key.primary_fpr);
    let block = link(&key.public_armored, &card).expect("link").block;
    let _reader = SoftReader::with([card]);
    set_pins(&[Some(PIN)]);
    let signature = sign(&block, GfrSignMode::Detached).expect("sign");
    cb::set_pubkey_answer(&key.public_armored);
    let verified = verify_internal(
        TEXT,
        &signature,
        GfrSignMode::Detached,
        Some(cb::pubkey_fetch),
        std::ptr::null_mut(),
    )
    .expect("verify");
    ta::is_valid(&verified.signatures[0]);
}

// ----------------------------------------------------------------------- PIN

#[test]
fn a_wrong_pin_is_sent_once_and_the_next_prompt_counts_down() {
    let (card, block) = ED25519.on_card();
    let reader = SoftReader::with([card]);
    set_pins(&[Some("999999"), Some(PIN)]);
    assert_eq!(
        sign(&block, GfrSignMode::Detached),
        Err(GfrStatus::ErrorCardWrongPin)
    );
    assert_eq!(asked().len(), 1);
    assert_eq!(reader.lock().cards[0].verify_count, 1);
    assert_eq!(reader.lock().cards[0].tries[0], 2);

    sign(&block, GfrSignMode::Detached).expect("sign");
    let tries: Vec<i32> = asked().iter().map(|asked| asked.tries_left).collect();
    assert_eq!(tries, [3, 2]);
}

#[test]
fn a_wrong_pin_is_sent_once_for_a_decryption() {
    let message = encrypt_to(&ED25519);
    let (card, block) = ED25519.on_card();
    let reader = SoftReader::with([card]);
    set_pins(&[Some("999999")]);
    assert_eq!(decrypt(&block, &message), Err(GfrStatus::ErrorCardWrongPin));
    assert_eq!(reader.lock().cards[0].verify_count, 1);
}

/// Operations that run at once share one prompt, so they all have the same
/// PIN. A wrong one must cost one try, not one for each of them.
#[test]
fn a_wrong_pin_shared_by_two_operations_is_sent_once() {
    let (card, block) = ED25519.on_card();
    let reader = SoftReader::with([card]);
    let secret = parse(&block);
    let part = &secret.secret_subkeys[0].key;
    let serial = card_serial(part.secret_params()).expect("a linked subkey");
    let cards_key = || CardKey::new(0, serial, part.public_key()).expect("a card key");
    let sign = |key: &CardKey, pin: &Password| {
        key.sign(pin, HashAlgorithm::Sha256, &[7; 32])
            .map_err(|_| key.take_failure().expect("a card failure").status)
    };

    set_pins(&[Some("999999"), Some("999999")]);
    let (one, two) = (cards_key(), cards_key());
    let pin = one.pin(KeyType::Signing, Some(ask_pin)).expect("a PIN");
    let same = two.pin(KeyType::Signing, Some(ask_pin)).expect("a PIN");
    assert_eq!(sign(&one, &pin), Err(GfrStatus::ErrorCardWrongPin));
    assert_eq!(sign(&two, &same), Err(GfrStatus::ErrorCardWrongPin));
    assert_eq!(reader.lock().cards[0].verify_count, 1);

    // The right one still works for an operation that waited all along, and
    // someone who types the wrong one again means it.
    let right = Password::from(PIN);
    sign(&two, &right).expect("sign");
    crate::cache::PASSWORD_CACHE.remove_by_fpr(&format!("CARD {}", serial.ident()));
    set_pins(&[Some("999999")]);
    let three = cards_key();
    let again = three.pin(KeyType::Signing, Some(ask_pin)).expect("a PIN");
    assert_eq!(sign(&three, &again), Err(GfrStatus::ErrorCardWrongPin));
    assert_eq!(reader.lock().cards[0].verify_count, 3);
}

#[test]
fn a_wrong_pin_from_before_another_is_not_sent_again() {
    let (card, block) = ED25519.on_card();
    let reader = SoftReader::with([card]);
    let secret = parse(&block);
    let part = &secret.secret_subkeys[0].key;
    let serial = card_serial(part.secret_params()).expect("a linked subkey");
    let cards_key = || CardKey::new(0, serial, part.public_key()).expect("a card key");
    let sign = |key: &CardKey, pin: &Password| {
        key.sign(pin, HashAlgorithm::Sha256, &[7; 32])
            .map_err(|_| key.take_failure().expect("a card failure").status)
    };

    // One operation takes long, and still has the first of two wrong PINs.
    set_pins(&[Some("999999"), Some("999999"), Some("888888")]);
    let (slow, quick, retry) = (cards_key(), cards_key(), cards_key());
    let early = slow.pin(KeyType::Signing, Some(ask_pin)).expect("a PIN");
    let first = quick.pin(KeyType::Signing, Some(ask_pin)).expect("a PIN");
    assert_eq!(sign(&quick, &first), Err(GfrStatus::ErrorCardWrongPin));
    let second = retry.pin(KeyType::Signing, Some(ask_pin)).expect("a PIN");
    assert_eq!(sign(&retry, &second), Err(GfrStatus::ErrorCardWrongPin));
    assert_eq!(sign(&slow, &early), Err(GfrStatus::ErrorCardWrongPin));
    let card = &reader.lock().cards[0];
    assert_eq!((card.verify_count, card.tries[0]), (2, 1));
}

#[test]
fn a_changed_pin_is_asked_for_again() {
    let (card, block) = ED25519.on_card();
    let reader = SoftReader::with([card]);
    set_pins(&[Some(PIN), Some("654321")]);
    sign(&block, GfrSignMode::Detached).expect("sign");
    reader.lock().cards[0].set_code(GfrCardCode::Pin, "654321");
    // The cached PIN costs one try, and is then forgotten.
    assert_eq!(
        sign(&block, GfrSignMode::Detached),
        Err(GfrStatus::ErrorCardWrongPin)
    );
    sign(&block, GfrSignMode::Detached).expect("sign with the new PIN");
    assert_eq!(asked().len(), 2);
}

#[test]
fn a_blocked_pin_is_not_asked_for() {
    let (mut card, block) = ED25519.on_card();
    card.tries[0] = 0;
    let reader = SoftReader::with([card]);
    set_pins(&[]);
    assert_eq!(
        sign(&block, GfrSignMode::Detached),
        Err(GfrStatus::ErrorCardPinBlocked)
    );
    assert_eq!(reader.lock().cards[0].verify_count, 0);
}

/// What a card said last may be out of date: its PIN is unblocked with other
/// programs. Only the card itself, once it is there, says it is blocked.
#[test]
fn a_pin_unblocked_elsewhere_is_asked_for_again() {
    let (mut card, block) = ED25519.on_card();
    card.tries[0] = 0;
    let reader = SoftReader::with([card]);
    set_pins(&[Some(PIN)]);
    assert_eq!(
        sign(&block, GfrSignMode::Detached),
        Err(GfrStatus::ErrorCardPinBlocked)
    );
    let mut card = reader.lock().cards.remove(0);
    card.tries[0] = 3;
    reader.then(move |cards| {
        cards.push(card);
        GfrStatus::Success
    });
    sign(&block, GfrSignMode::Detached).expect("sign");
    assert_eq!(asked().len(), 1);
    assert_eq!(asked()[0].tries_left, -1, "not known any more");
}

/// A card that wants a derived PIN, and fails to say so once, must not be
/// shown the plain one: that is a wrong PIN.
#[test]
fn a_plain_pin_is_not_shown_to_a_card_that_wants_a_derived_one() {
    let answers: [&[u8]; 3] = [&[0x6F, 0x00], &[0x65, 0x01], &[0x69, 0x82]];
    for answer in answers {
        let (card, block) = ED25519.on_card();
        let mut card = card.with_kdf();
        card.forced_object = Some(([0x00, 0xF9], answer.to_vec()));
        let reader = SoftReader::with([card]);
        set_pins(&[Some(PIN)]);
        assert_eq!(
            sign(&block, GfrSignMode::Detached),
            Err(GfrStatus::ErrorCardFailed),
            "{answer:02X?}"
        );
        assert_eq!(reader.lock().cards[0].verify_count, 0, "{answer:02X?}");
        assert_eq!(reader.lock().cards[0].tries[0], 3);
    }
}

/// A card may offer to derive its PIN without anyone having set it up.
#[test]
fn a_card_that_only_could_derive_its_pin_takes_the_plain_one() {
    let answers: [&[u8]; 4] = [
        &[0x81, 0x01, 0x00, 0x90, 0x00],
        &[0x90, 0x00],
        &[0x6A, 0x88],
        &[0x6A, 0x82],
    ];
    for answer in answers {
        let (mut card, block) = ED25519.on_card();
        card.offers_kdf = true;
        card.forced_object = Some(([0x00, 0xF9], answer.to_vec()));
        let _reader = SoftReader::with([card]);
        set_pins(&[Some(PIN)]);
        sign(&block, GfrSignMode::Detached).unwrap_or_else(|e| panic!("{answer:02X?}: {e}"));
    }
}

#[test]
fn a_pin_with_other_letters_than_ascii_is_shown_as_it_is() {
    let (mut card, block) = ED25519.on_card();
    card.set_code(GfrCardCode::Pin, "pin\u{e4}\u{f6}\u{fc}\u{4e2d}");
    let _reader = SoftReader::with([card]);
    set_pins(&[Some("pin\u{e4}\u{f6}\u{fc}\u{4e2d}")]);
    sign(&block, GfrSignMode::Detached).expect("sign");
}

#[test]
fn the_last_wrong_pin_blocks_the_card() {
    let (mut card, block) = ED25519.on_card();
    card.tries[0] = 1;
    let _reader = SoftReader::with([card]);
    set_pins(&[Some("999999")]);
    assert_eq!(
        sign(&block, GfrSignMode::Detached),
        Err(GfrStatus::ErrorCardPinBlocked)
    );
}

#[test]
fn a_pin_that_is_too_short_costs_no_try() {
    let (card, block) = ED25519.on_card();
    let reader = SoftReader::with([card]);
    set_pins(&[Some("12345")]);
    assert_eq!(
        sign(&block, GfrSignMode::Detached),
        Err(GfrStatus::ErrorCardWrongPin)
    );
    assert_eq!(reader.lock().cards[0].verify_count, 0);
}

#[test]
fn a_pin_is_derived_for_a_card_that_wants_it() {
    let (card, block) = ED25519.on_card();
    let _reader = SoftReader::with([card.with_kdf()]);
    set_pins(&[Some(PIN)]);
    let signature = sign(&block, GfrSignMode::Detached).expect("sign");
    assert_signed_by(&ED25519, &signature, GfrSignMode::Detached);
}

#[test]
fn a_card_can_want_the_pin_for_each_signature() {
    let message = encrypt_to(&ED25519);
    let (mut card, block) = ED25519.on_card();
    card.pin_each_signature = true;
    let _reader = SoftReader::with([card]);
    set_pins(&[Some(PIN); 3]);
    sign(&block, GfrSignMode::Detached).expect("sign");
    sign(&block, GfrSignMode::Detached).expect("sign again");
    let for_one: Vec<bool> = asked().iter().map(|asked| asked.each_signature).collect();
    assert_eq!(for_one, [true, true]);
    // Decrypting does not follow that rule.
    decrypt(&block, &message).expect("decrypt");
    decrypt(&block, &message).expect("decrypt again");
    assert_eq!(asked().len(), 3);
}

#[test]
fn canceling_the_pin_prompt_cancels() {
    let message = encrypt_to(&ED25519);
    let (card, block) = ED25519.on_card();
    let reader = SoftReader::with([card]);
    set_pins(&[None, None]);
    assert_eq!(
        sign(&block, GfrSignMode::Detached),
        Err(GfrStatus::ErrorCanceled)
    );
    assert_eq!(decrypt(&block, &message), Err(GfrStatus::ErrorCanceled));
    assert_eq!(reader.lock().cards[0].verify_count, 0);
}

// ------------------------------------------------------- the card in the way

#[test]
fn the_card_is_asked_for_and_waited_for() {
    let (card, block) = ED25519.on_card();
    let reader = SoftReader::with([]);
    set_pins(&[Some(PIN)]);
    let ident = card.serial.ident();
    // Nothing for one wait, then the card.
    reader.then(|_| GfrStatus::ErrorNoCard);
    reader.then(move |cards| {
        cards.push(card);
        GfrStatus::Success
    });
    sign(&block, GfrSignMode::Detached).expect("sign");
    assert_eq!(
        reader.lock().prompts,
        [
            (GfrCardPrompt::Insert, Some(ident.clone())),
            (GfrCardPrompt::Working, Some(ident)),
            (GfrCardPrompt::Hide, None),
        ]
    );
    // Nobody had seen the card when the PIN was asked for.
    assert_eq!(asked()[0].tries_left, -1);
}

#[test]
fn another_card_is_named_as_the_wrong_one() {
    let (card, block) = ED25519.on_card();
    let reader = SoftReader::with([SoftCard::new()]);
    set_pins(&[Some(PIN)]);
    reader.then(move |cards| {
        cards[0] = card;
        GfrStatus::Success
    });
    sign(&block, GfrSignMode::Detached).expect("sign");
    assert_eq!(
        reader.prompts(),
        [
            GfrCardPrompt::WrongCard,
            GfrCardPrompt::Working,
            GfrCardPrompt::Hide
        ]
    );
}

#[test]
fn a_card_that_does_not_answer_yet_is_looked_at_again() {
    let (mut card, block) = ED25519.on_card();
    let reader = SoftReader::with([]);
    set_pins(&[Some(PIN)]);
    card.foreign = true;
    reader.then(move |cards| {
        cards.push(card);
        GfrStatus::Success
    });
    // Nothing changes in the reader when it is ready.
    reader.then(|cards| {
        cards[0].foreign = false;
        GfrStatus::ErrorNoCard
    });
    sign(&block, GfrSignMode::Detached).expect("sign");
}

#[test]
fn the_right_card_is_found_among_several() {
    let (card, block) = ED25519.on_card();
    let mut foreign = SoftCard::new();
    foreign.foreign = true;
    let _reader = SoftReader::with([foreign, SoftCard::new(), card]);
    set_pins(&[Some(PIN)]);
    sign(&block, GfrSignMode::Detached).expect("sign");
}

fn encrypt_to_both() -> Vec<u8> {
    encrypt_internal(0, "", TEXT, &[&ED25519.public, &P256.public], false)
        .expect("encrypt")
        .data
}

/// [`decrypt`] for a person who has both keys, each linked in its block.
fn decrypt_with(blocks: [&str; 2], message: &[u8]) -> Result<Vec<u8>, GfrStatus> {
    cb::set_seckey_keyring(&blocks);
    decrypt_and_verify_internal(
        0,
        message,
        Some(cb::seckey_by_id),
        Some(ask_pin),
        None,
        std::ptr::null_mut(),
    )
    .map(|decrypted| decrypted.data)
}

#[test]
fn the_card_that_is_there_is_used_before_one_that_is_not() {
    let message = encrypt_to_both();
    let (first, first_block) = ED25519.on_card();
    let (second, second_block) = P256.on_card();
    for present in [first, second] {
        let ident = present.serial.ident();
        let reader = SoftReader::with([present]);
        set_pins(&[Some(PIN)]);
        let opened = decrypt_with([&first_block, &second_block], &message);
        assert_eq!(opened.expect("decrypt"), TEXT);
        assert_eq!(asked().len(), 1);
        assert_eq!(asked()[0].card, Some(ident));
        assert_eq!(
            reader.prompts(),
            [GfrCardPrompt::Working, GfrCardPrompt::Hide]
        );
    }
}

#[test]
fn a_blocked_card_leaves_the_message_to_the_other() {
    let message = encrypt_to_both();
    let (mut first, first_block) = ED25519.on_card();
    let (second, second_block) = P256.on_card();
    first.tries[0] = 0;
    let _reader = SoftReader::with([first, second]);
    set_pins(&[Some(PIN)]);
    let opened = decrypt_with([&first_block, &second_block], &message);
    assert_eq!(opened.expect("decrypt"), TEXT);
}

/// One mistyped PIN: no other PIN is asked for, and no other card.
#[test]
fn a_wrong_pin_ends_a_message_for_two_cards() {
    let message = encrypt_to_both();
    let (first, first_block) = ED25519.on_card();
    let (second, second_block) = P256.on_card();
    for cards in [vec![first], vec![second]] {
        let reader = SoftReader::with(cards);
        set_pins(&[Some("999999")]);
        assert_eq!(
            decrypt_with([&first_block, &second_block], &message),
            Err(GfrStatus::ErrorCardWrongPin)
        );
        assert_eq!(asked().len(), 1);
        assert_eq!(reader.lock().cards[0].verify_count, 1);
    }
}

/// Two keys on one card: its PIN is wrong for both.
#[test]
fn a_card_that_failed_is_not_tried_for_its_other_key() {
    let message = encrypt_to_both();
    let (mut card, first_block) = ED25519.on_card();
    card.tries[0] = 0;
    let second_block = {
        let mut other = SoftCard::new().hold(1, &P256.secret, &P256.encrypt);
        other.serial = card.serial;
        P256.linked_to(&other)
    };
    let _reader = SoftReader::with([card]);
    set_pins(&[]);
    assert_eq!(
        decrypt_with([&first_block, &second_block], &message),
        Err(GfrStatus::ErrorCardPinBlocked)
    );
}

/// The card was given a new key: the stub of the old one still names it.
#[test]
fn a_key_no_longer_on_its_card_leaves_the_message_to_the_next() {
    let message = encrypt_to_both();
    let (card, second_block) = P256.on_card();
    let first_block = {
        let mut other = SoftCard::new().hold(1, &ED25519.secret, &ED25519.encrypt);
        other.serial = card.serial;
        ED25519.linked_to(&other)
    };
    let _reader = SoftReader::with([card]);
    set_pins(&[Some(PIN)]);
    let opened = decrypt_with([&first_block, &second_block], &message);
    assert_eq!(opened.expect("decrypt"), TEXT);
}

/// The PIN is not worth asking for when the readers cannot be used.
#[test]
fn a_canceled_or_failed_look_for_the_card_asks_for_no_pin() {
    let message = encrypt_to(&ED25519);
    for status in [GfrStatus::ErrorCanceled, GfrStatus::ErrorCardFailed] {
        let (card, block) = ED25519.on_card();
        let reader = SoftReader::with([card]);
        reader.lock().connect_fails = Some(status);
        set_pins(&[]);
        assert_eq!(sign(&block, GfrSignMode::Detached), Err(status));
        assert_eq!(decrypt(&block, &message), Err(status));
    }
}

#[test]
fn waiting_for_a_card_can_be_canceled() {
    let message = encrypt_to(&ED25519);
    let (_, block) = ED25519.on_card();
    let reader = SoftReader::with([]);
    set_pins(&[Some(PIN), Some(PIN)]);
    reader.then(|_| GfrStatus::ErrorCanceled);
    assert_eq!(
        sign(&block, GfrSignMode::Detached),
        Err(GfrStatus::ErrorCanceled)
    );
    reader.then(|_| GfrStatus::ErrorCanceled);
    assert_eq!(decrypt(&block, &message), Err(GfrStatus::ErrorCanceled));
    assert_eq!(reader.prompts().last(), Some(&GfrCardPrompt::Hide));
}

#[test]
fn a_card_is_not_waited_for_when_nobody_can_be_asked() {
    let (_, block) = ED25519.on_card();
    let reader = SoftReader::with([]);
    reader.lock().no_prompts = true;
    set_pins(&[Some(PIN)]);
    assert_eq!(
        sign(&block, GfrSignMode::Detached),
        Err(GfrStatus::ErrorNoCard)
    );
}

#[test]
fn a_card_removed_at_any_moment_is_reported() {
    let message = encrypt_to(&ED25519);
    let mut finished = 0;
    for commands in 0..60 {
        for (decrypting, silently) in [(false, false), (true, false), (false, true), (true, true)] {
            let (mut card, block) = ED25519.on_card();
            card.removed_after = Some(commands);
            card.removed_silently = silently;
            let reader = SoftReader::with([card]);
            // What is gone when it is looked for is asked for once more.
            reader.then(|_| GfrStatus::ErrorCanceled);
            set_pins(&[Some(PIN)]);
            let result = match decrypting {
                true => decrypt(&block, &message).map(|_| ()),
                false => sign(&block, GfrSignMode::Detached).map(|_| ()),
            };
            match result {
                Ok(()) => finished += 1,
                Err(status) => assert!(
                    matches!(
                        status,
                        GfrStatus::ErrorCardRemoved | GfrStatus::ErrorCanceled
                    ),
                    "{status:?} after {commands} commands"
                ),
            }
        }
    }
    assert!(finished > 0, "no operation ever finished");
}

/// The files of one job are worked on at once. One waits for the other's turn
/// with the card instead of finding it in use.
#[test]
fn operations_take_turns_with_the_card() {
    use std::sync::atomic::{AtomicUsize, Ordering};
    static INSIDE: AtomicUsize = AtomicUsize::new(0);
    let workers: Vec<_> = (0..4)
        .map(|_| {
            std::thread::spawn(|| {
                for _ in 0..5 {
                    let turn = take_turn(0).expect("a turn");
                    assert_eq!(INSIDE.fetch_add(1, Ordering::SeqCst), 0);
                    std::thread::sleep(std::time::Duration::from_millis(1));
                    INSIDE.fetch_sub(1, Ordering::SeqCst);
                    drop(turn);
                }
            })
        })
        .collect();
    for worker in workers {
        worker.join().expect("one at a time");
    }
}

#[test]
fn waiting_for_a_turn_can_be_canceled() {
    // A channel of this test's own.
    const CHANNEL: i32 = 7_301;
    let turn = take_turn(0).expect("a turn");
    crate::cancel::set_cancelled(CHANNEL, true);
    let refused = std::thread::spawn(|| take_turn(CHANNEL).map(|_| ()))
        .join()
        .expect("no panic");
    crate::cancel::set_cancelled(CHANNEL, false);
    drop(turn);
    assert_eq!(refused.map_err(|e| e.status), Err(GfrStatus::ErrorCanceled));
}

#[test]
fn a_card_that_another_program_uses_is_reported_before_the_pin() {
    let message = encrypt_to(&ED25519);
    let (card, block) = ED25519.on_card();
    let reader = SoftReader::with([card]);
    reader.lock().busy = true;
    set_pins(&[]);
    assert_eq!(
        sign(&block, GfrSignMode::Detached),
        Err(GfrStatus::ErrorCardBusy)
    );
    assert_eq!(decrypt(&block, &message), Err(GfrStatus::ErrorCardBusy));
}

#[test]
fn cards_that_cannot_be_used_are_refused_before_the_pin() {
    let message = encrypt_to(&ED25519);
    let (card, block) = ED25519.on_card();
    let reader = SoftReader::with([card]);
    reader.lock().refusal = Some(GfrStatus::ErrorCardDisabled);
    set_pins(&[]);
    assert_eq!(
        sign(&block, GfrSignMode::Detached),
        Err(GfrStatus::ErrorCardDisabled)
    );
    assert_eq!(decrypt(&block, &message), Err(GfrStatus::ErrorCardDisabled));
}

#[test]
fn without_card_access_a_card_key_is_no_secret_key() {
    let message = encrypt_to(&ED25519);
    let (_, block) = ED25519.on_card();
    assert_eq!(
        sign(&block, GfrSignMode::Detached),
        Err(GfrStatus::ErrorUnusableKey)
    );
    assert!(decrypt(&block, &message).is_err());
}

#[test]
fn a_card_that_holds_another_key_now_is_not_shown_the_pin() {
    let (card, block) = ED25519.on_card();
    let replaced = card.hold(0, &P256.secret, &P256.sign);
    let reader = SoftReader::with([replaced]);
    set_pins(&[]);
    assert_eq!(
        sign(&block, GfrSignMode::Detached),
        Err(GfrStatus::ErrorWrongCard)
    );
    assert_eq!(reader.lock().cards[0].verify_count, 0);
}

#[test]
fn a_card_asks_to_be_touched() {
    let (mut card, block) = ED25519.on_card();
    card.touch = Some(true);
    let reader = SoftReader::with([card]);
    set_pins(&[Some(PIN)]);
    sign(&block, GfrSignMode::Detached).expect("sign");
    assert_eq!(
        reader.prompts(),
        [
            GfrCardPrompt::Working,
            GfrCardPrompt::Touch,
            GfrCardPrompt::Hide
        ]
    );

    reader.lock().cards[0].touch = Some(false);
    assert_eq!(
        sign(&block, GfrSignMode::Detached),
        Err(GfrStatus::ErrorCardFailed)
    );
}

#[test]
fn a_malformed_answer_fails_the_operation_only() {
    let message = encrypt_to(&ED25519);
    let answers: [&[u8]; 9] = [
        &[],
        &[0x90],
        &[0x90, 0x00],
        &[0x00, 0x90, 0x00],
        &[0x40, 0x01, 0x90, 0x00],
        &[0u8; 34],
        &[0xFF; 34],
        &[0xFF; 300],
        &[0x6F, 0x00],
    ];
    for ins in [0xCA, 0x20, 0x2A] {
        for mut answer in answers.map(<[u8]>::to_vec) {
            if answer.len() >= 34 {
                answer.extend([0x90, 0x00]);
            }
            let (mut card, block) = ED25519.on_card();
            card.forced = Some((ins, answer.clone()));
            let reader = SoftReader::with([card]);
            // Without its data objects it is not taken for the wanted card.
            reader.then(|_| GfrStatus::ErrorCanceled);
            reader.then(|_| GfrStatus::ErrorCanceled);
            set_pins(&[Some(PIN), Some(PIN)]);
            // A `VERIFY` answered with success alone is a right PIN.
            let accepted = ins == 0x20 && answer == [0x90, 0x00];
            let signed = sign(&block, GfrSignMode::Detached);
            let opened = decrypt(&block, &message);
            // An unverified PIN is refused by the card when the key is used.
            assert!(signed.is_err(), "{ins:02X} {answer:02X?} signed");
            assert!(opened.is_err(), "{ins:02X} {answer:02X?} decrypted");
            if accepted {
                assert_eq!(signed, Err(GfrStatus::ErrorCardFailed));
            }
        }
    }
}

/// What a failed test says about the round it was in.
struct SaidOnPanic(String);

impl Drop for SaidOnPanic {
    fn drop(&mut self) {
        if std::thread::panicking() {
            println!("{}", self.0);
        }
    }
}

/// A card may answer anything to any command. That is an error, never a panic,
/// a signature that does not verify, or another text.
#[test]
fn a_random_answer_never_gives_a_wrong_result() {
    use rand::{Rng, RngExt, SeedableRng};
    let seed = rand::random::<u64>();
    let mut rng = rand::rngs::StdRng::seed_from_u64(seed);
    let keys = [&ED25519, &P256];
    let messages = keys.map(|key| encrypt_to(key));
    let (mut signed, mut opened) = (0, 0);
    for round in 0..200 {
        let which = rng.random_range(0..keys.len());
        let (mut card, block) = keys[which].on_card();
        card.extended = rng.random();
        // Short ones and those the size of a signature are the likely traps.
        let len = [rng.random_range(0..8), 32, 64, rng.random_range(0..600)];
        let mut answer = vec![0u8; len[rng.random_range(0..len.len())]];
        rng.fill_bytes(&mut answer);
        if rng.random_range(0..4) != 0 {
            answer.extend([0x90, 0x00]);
        }
        let at = rng.random_range(0..16);
        let _round = SaidOnPanic(format!(
            "seed {seed}, round {round}: command {at} is answered {answer:02X?}"
        ));
        card.garbled = Some((at, answer));
        let reader = SoftReader::with([card]);
        reader.lock().no_prompts = true;
        set_pins(&[Some(PIN)]);
        if round % 2 == 0 {
            if let Ok(signature) = sign(&block, GfrSignMode::Detached) {
                assert_signed_by(keys[which], &signature, GfrSignMode::Detached);
                signed += 1;
            }
        } else if let Ok(text) = decrypt(&block, &messages[which]) {
            assert_eq!(text, TEXT);
            opened += 1;
        }
    }
    // Not every round may have failed, or nothing was tested.
    assert!(signed > 5 && opened > 5, "{signed} {opened}");
}

/// ISO 7816-4 lets a card give any answer in pieces, or ask for another length.
#[test]
fn a_card_may_give_a_long_answer_in_pieces_to_a_long_command() {
    let message = encrypt_to(&RSA);
    let (mut card, block) = RSA.on_card();
    card.answers_in_pieces = true;
    let _reader = SoftReader::with([card]);
    set_pins(&[Some(PIN)]);
    let signature = sign(&block, GfrSignMode::Detached).expect("sign");
    assert_signed_by(&RSA, &signature, GfrSignMode::Detached);
    assert_eq!(decrypt(&block, &message).expect("decrypt"), TEXT);
}

/// A signature of the right size that is not one, from a faulty card.
#[test]
fn a_wrong_signature_is_not_given_out() {
    for key in all_keys() {
        let (mut card, block) = key.on_card();
        card.wrong_signatures = true;
        let _reader = SoftReader::with([card]);
        set_pins(&[Some(PIN)]);
        assert_eq!(
            sign(&block, GfrSignMode::Detached),
            Err(GfrStatus::ErrorCardFailed)
        );
    }
}

/// The card library panics on this one.
#[test]
fn a_card_that_wants_another_length_fails_the_operation_only() {
    let (mut card, block) = ED25519.on_card();
    card.forced = Some((0x2A, vec![0x6C, 0x40]));
    let _reader = SoftReader::with([card]);
    set_pins(&[Some(PIN)]);
    assert_eq!(
        sign(&block, GfrSignMode::Detached),
        Err(GfrStatus::ErrorCardFailed)
    );
}

/// "More to come" for ever.
#[test]
fn an_answer_without_an_end_is_given_up() {
    let (mut card, block) = ED25519.on_card();
    card.forced = Some((0xC0, vec![0x61, 0x10]));
    card.answers_in_pieces = true;
    let reader = SoftReader::with([card]);
    reader.lock().no_prompts = true;
    set_pins(&[Some(PIN)]);
    assert!(sign(&block, GfrSignMode::Detached).is_err());
}

#[test]
fn long_commands_and_answers_are_split_for_a_short_connection() {
    let message = encrypt_to(&RSA);
    for (extended, max_command_bytes) in [(false, 0), (true, 261), (true, 100), (true, 1024)] {
        let (mut card, block) = RSA.on_card();
        card.extended = extended;
        let reader = SoftReader::with([card]);
        // No connection carries less than a short command.
        reader.lock().max_command_bytes = max_command_bytes;
        let limit = match (extended, max_command_bytes) {
            (true, 0) => usize::MAX,
            (false, _) => 261,
            (true, limit) => (limit as usize).max(261),
        };
        reader.lock().max_command_bytes = if max_command_bytes == 0 {
            0
        } else {
            limit as u32
        };
        set_pins(&[Some(PIN)]);
        let signature = sign(&block, GfrSignMode::Detached).expect("sign");
        assert_signed_by(&RSA, &signature, GfrSignMode::Detached);
        assert_eq!(decrypt(&block, &message).expect("decrypt"), TEXT);
        assert!(reader.lock().cards[0].longest_command <= limit);
    }
}

// ------------------------------------------------------------------- linking

fn parse(block: &str) -> SignedSecretKey {
    SignedSecretKey::from_string(block).expect("secret key").0
}

#[test]
fn linking_a_public_key_names_the_card_in_the_parts_it_holds() {
    let card = SoftCard::new().hold(0, &P256.secret, &P256.sign);
    let linked = link(&P256.public, &card).expect("link");
    assert!(linked.is_secret);
    assert_eq!(linked.changed, std::slice::from_ref(&P256.sign));
    assert!(linked.kept.is_empty());

    let key = parse(&linked.block);
    // The primary is not on the card: a stub that names nothing.
    assert!(is_gnu_stub(key.primary_key.secret_params()));
    assert_eq!(card_serial(key.primary_key.secret_params()), None);
    assert_eq!(key.secret_subkeys.len(), 1);
    assert_eq!(
        card_serial(key.secret_subkeys[0].key.secret_params()),
        Some(card.serial)
    );
    assert_eq!(key.public_subkeys.len(), 1);
}

#[test]
fn linking_never_replaces_a_secret_held_here() {
    let block = &keys::V4_SIGN_GNUPG24.secret_armored;
    let (card, _) = P256.on_card();
    let linked = link(block, &card).expect("link");
    assert!(linked.changed.is_empty());
    assert_eq!(linked.kept, [P256.sign.clone(), P256.encrypt.clone()]);
    let key = parse(&linked.block);
    assert!(
        key.secret_subkeys
            .iter()
            .all(|sub| !is_gnu_stub(sub.key.secret_params()))
    );
}

#[test]
fn linking_moves_to_a_second_card_with_the_same_keys() {
    let (first, block) = P256.on_card();
    let (second, _) = P256.on_card();
    let linked = link(&block, &second).expect("link");
    assert_eq!(linked.changed.len(), 2);
    let key = parse(&linked.block);
    for sub in &key.secret_subkeys {
        let serial = card_serial(sub.key.secret_params()).expect("linked");
        assert!(serial.same_card(&second.serial) && !serial.same_card(&first.serial));
    }
}

#[test]
fn a_card_without_the_key_is_not_linked() {
    let (card, _) = ED25519.on_card();
    assert_eq!(
        link(&P256.public, &card).map(|_| ()),
        Err(GfrStatus::ErrorNoKey)
    );
    assert_eq!(
        link(&P256.public, &SoftCard::new()).map(|_| ()),
        Err(GfrStatus::ErrorNoKey)
    );
    assert_eq!(
        link("not a key", &card).map(|_| ()),
        Err(GfrStatus::ErrorInvalidData)
    );
}

#[test]
fn keys_that_no_card_can_use_are_not_linked() {
    // Native Ed25519 (algorithm 27), and a version 6 key.
    for key in [&keys::V4_SIGN, &keys::V6_SIGN] {
        let serial = SoftCard::new().serial;
        assert_eq!(
            link_key(&key.public_armored, &serial, &[key.sign_subkey_fpr()]).map(|_| ()),
            Err(GfrStatus::ErrorUnsupportedAlgorithm)
        );
    }
}

/// The serial numbers that the stored key `block` names, one for each subkey.
fn linked_subkeys(block: &str) -> Vec<Option<String>> {
    extract_metadata_many_internal(block).expect("metadata")[0]
        .subkeys
        .iter()
        .map(|sub| sub.card_serial.clone())
        .collect()
}

#[test]
fn a_link_outlives_an_update_of_the_public_key() {
    let (card, block) = P256.on_card();
    let linked = vec![Some(card.serial.hex()); 2];
    for update in [&P256.public, &block] {
        let merged = merge_key_block_internal(&block, update).expect("merge");
        assert_eq!(linked_subkeys(&merged.secret), linked);
    }
}

/// `P256` as most people set it up: the primary key here, both subkeys on a
/// card.
fn primary_here() -> (SoftCard, String) {
    let mut key = P256.secret.clone();
    for sub in std::mem::take(&mut key.secret_subkeys) {
        key.public_subkeys
            .push(pgp::composed::SignedPublicSubKey::new(
                sub.key.public_key().clone(),
                sub.signatures,
            ));
    }
    let (card, _) = P256.on_card();
    let block = key.to_armored_string(None.into()).expect("armor");
    let block = link(&block, &card).expect("link").block.to_string();
    (card, block)
}

#[test]
fn a_link_outlives_every_change_of_the_key() {
    use crate::{key::*, user_id::*};
    let (card, block) = primary_here();
    let both = vec![Some(card.serial.hex()); 2];
    assert_eq!(linked_subkeys(&block), both);
    let uid = extract_metadata_many_internal(&block).expect("metadata")[0].user_ids[0]
        .user_id
        .clone();
    let now = std::time::SystemTime::now().duration_since(std::time::UNIX_EPOCH);
    let soon = now.expect("clock").as_secs() + 86_400;
    let other = "Other <other@example.test>";
    let reason = GfrRevocationCode::UserIdInvalid;

    let expiry = |fpr| update_key_expiration_internal(0, &block, fpr, soon, None);
    let with_uid = add_user_id_internal(0, &block, other, None).expect("add");
    let changes = [
        ("expiry", expiry(None).map(|key| key.secret)),
        (
            "expiry of a subkey",
            expiry(Some(&P256.sign)).map(|key| key.secret),
        ),
        (
            "primary User ID",
            set_primary_user_id_internal(0, &with_uid, other, None),
        ),
        (
            "revoked User ID",
            revoke_user_id_internal(0, &with_uid, other, reason, None, None),
        ),
        ("deleted User ID", delete_user_id_internal(&with_uid, other)),
        (
            "changed User ID",
            update_user_id_internal(0, &block, &uid, other, None),
        ),
        (
            "new passphrase",
            modify_key_password_internal(0, &block, None, Some(cb::pwd_correct))
                .map(|key| key.secret),
        ),
        (
            "revoked subkey",
            revoke_subkey_internal(
                0,
                &block,
                &P256.encrypt,
                GfrRevocationCode::Retired,
                None,
                None,
            )
            .map(|key| key.secret),
        ),
    ];
    for (change, changed) in changes {
        let changed = changed.unwrap_or_else(|e| panic!("{change}: {e:?}"));
        assert_eq!(linked_subkeys(&changed), both, "{change}");
        let (mut same, _) = P256.on_card();
        same.serial = card.serial;
        let _reader = SoftReader::with([same]);
        set_pins(&[Some(PIN)]);
        let signature =
            sign(&changed, GfrSignMode::Detached).unwrap_or_else(|e| panic!("{change}: {e:?}"));
        assert_signed_by(&P256, &signature, GfrSignMode::Detached);
    }

    let config = keys::cfg(GfrKeyAlgo::NISTP256, true, false, GfrOpenPGPKeyVersion::V4);
    let added = crate::keygen::add_subkey_internal(0, &block, &config, None).expect("subkey");
    let mut links = linked_subkeys(&added.secret);
    links.sort();
    assert_eq!(links, [None, both[0].clone(), both[1].clone()]);

    let deleted = delete_subkey_internal(&block, &P256.encrypt).expect("delete");
    assert_eq!(linked_subkeys(&deleted.secret), both[..1]);
}

#[test]
fn a_secret_that_is_imported_takes_the_place_of_a_link() {
    let (_, block) = P256.on_card();
    let whole = &keys::V4_SIGN_GNUPG24.secret_armored;
    let merged = merge_key_block_internal(&block, whole).expect("merge");
    assert_eq!(linked_subkeys(&merged.secret), [None, None]);
    assert!(
        parse(&merged.secret)
            .secret_subkeys
            .iter()
            .all(|sub| !is_gnu_stub(sub.key.secret_params()))
    );
}

/// A file cannot link a card: that takes the card itself.
#[test]
fn an_imported_stub_links_nothing() {
    let (_, block) = P256.on_card();
    let stored = canonicalize_key_block_internal(&block).expect("import");
    assert!(stored.secret.is_empty());
    let merged = merge_key_block_internal(&P256.public, &block).expect("merge");
    assert!(merged.secret.is_empty());
}

#[test]
fn the_metadata_names_the_card() {
    let (card, block) = P256.on_card();
    let meta = &extract_metadata_many_internal(&block).expect("metadata")[0];
    assert!(meta.has_secret);
    assert!(!meta.primary_has_secret);
    assert_eq!(meta.card_serial, None);
    for sub in &meta.subkeys {
        assert!(sub.has_secret);
        assert_eq!(sub.card_serial, Some(card.serial.hex()));
    }

    // A primary key on a card signs, but this engine cannot certify with it.
    let key = &keys::V4_RSA2048;
    let card = SoftCard::new().hold(0, &key.secret, &key.primary_fpr);
    let block = link(&key.public_armored, &card).expect("link").block;
    let meta = &extract_metadata_many_internal(&block).expect("metadata")[0];
    assert!(meta.has_secret && !meta.primary_has_secret);
    assert_eq!(meta.card_serial, Some(card.serial.hex()));

    let public = &extract_metadata_many_internal(&P256.public).expect("metadata")[0];
    assert!(public.subkeys.iter().all(|sub| sub.card_serial.is_none()));
}

#[test]
fn unlinking_leaves_the_key_as_it_was() {
    let (card, block) = P256.on_card();
    let unlinked = unlink_key(&block, &card.serial).expect("unlink");
    assert!(!unlinked.is_secret);
    assert_eq!(unlinked.changed.len(), 2);
    let before = SignedPublicKey::from_string(&P256.public).expect("key").0;
    let after = SignedPublicKey::from_string(&unlinked.block)
        .expect("key")
        .0;
    assert_eq!(before, after);

    assert_eq!(
        unlink_key(&unlinked.block, &card.serial).map(|_| ()),
        Err(GfrStatus::ErrorNoKey)
    );
}

#[test]
fn unlinking_a_card_keeps_the_links_to_another() {
    let signs = SoftCard::new().hold(0, &P256.secret, &P256.sign);
    let decrypts = SoftCard::new().hold(1, &P256.secret, &P256.encrypt);
    let block = link(&P256.linked_to(&signs), &decrypts)
        .expect("link")
        .block;
    let unlinked = unlink_key(&block, &signs.serial).expect("unlink");
    assert_eq!(unlinked.changed, std::slice::from_ref(&P256.sign));
    assert!(unlinked.is_secret);
    let left: Vec<_> = linked_subkeys(&unlinked.block)
        .into_iter()
        .flatten()
        .collect();
    assert_eq!(left, [decrypts.serial.hex()]);

    assert_eq!(
        unlink_key(&unlinked.block, &signs.serial).map(|_| ()),
        Err(GfrStatus::ErrorNoKey)
    );
}

/// An update of the card's software changes the version in its number.
#[test]
fn a_card_is_used_and_unlinked_after_its_software_was_updated() {
    let (mut card, block) = P256.on_card();
    let mut aid = hex::decode(card.serial.hex()).expect("hex");
    aid[7] ^= 1;
    card.serial = CardSerial::from_bytes(&aid).expect("AID");
    let serial = card.serial;
    let _reader = SoftReader::with([card]);
    set_pins(&[Some(PIN)]);
    sign(&block, GfrSignMode::Detached).expect("sign");
    assert_eq!(
        unlink_key(&block, &serial).expect("unlink").changed.len(),
        2
    );
}

#[test]
fn unlinking_keeps_the_secrets_held_here() {
    // One subkey is held here, one is on a card.
    let mut key = P256.secret.clone();
    let encrypt = key.secret_subkeys.pop().expect("subkey");
    key.public_subkeys
        .push(pgp::composed::SignedPublicSubKey::new(
            encrypt.key.public_key().clone(),
            encrypt.signatures,
        ));
    let block = key.to_armored_string(None.into()).expect("armor");
    let card = SoftCard::new().hold(1, &P256.secret, &P256.encrypt);
    let linked = link(&block, &card).expect("link");
    assert_eq!(linked.changed, std::slice::from_ref(&P256.encrypt));

    let unlinked = unlink_key(&linked.block, &card.serial).expect("unlink");
    assert!(unlinked.is_secret);
    assert_eq!(parse(&unlinked.block), key);
}

#[test]
fn gnupg_reads_the_link_as_its_own() {
    let Some(gpg) = interop::Gnupg::new() else {
        return;
    };
    let (card, block) = P256.on_card();
    // An import makes GnuPG's own stubs only once the card is there, so the
    // packets are looked at.
    gpg.import(&block);
    let file = tempfile::NamedTempFile::new().expect("file");
    std::fs::write(file.path(), &block).expect("write");
    let listed = gpg.gpg([OsStr::new("--list-packets"), file.path().as_os_str()]);
    let listed = String::from_utf8_lossy(&listed.stdout).into_owned();
    assert_eq!(listed.matches("gnu-dummy").count(), 1, "{listed}");
    assert_eq!(listed.matches("gnu-divert-to-card").count(), 2, "{listed}");
    let serials: Vec<String> = listed
        .lines()
        .filter_map(|line| line.trim().strip_prefix("serial-number:"))
        .map(|serial| serial.replace(' ', "").to_uppercase())
        .collect();
    assert_eq!(serials, [card.serial.hex(), card.serial.hex()], "{listed}");
}

// ------------------------------------------------------------------- reading

#[test]
fn cards_report_what_is_on_them() {
    let (mut card, _) = ED25519.on_card();
    card.tries[0] = 2;
    card.pin_each_signature = true;
    card.touch = Some(true);
    let serial = card.serial;
    let mut foreign = SoftCard::new();
    foreign.foreign = true;
    let _reader = SoftReader::with([foreign, card, SoftCard::new()]);
    let reports = read_cards(0).expect("read");
    assert_eq!(reports.len(), 2);

    let created = |fpr: &str| {
        let key = &ED25519.secret.secret_subkeys;
        let part = key.iter().find(|sub| fpr == fingerprint_of(&sub.key));
        part.expect("subkey").key.created_at().as_secs()
    };
    let (sign, encrypt) = (&ED25519.sign, &ED25519.encrypt);
    let (sign_time, encrypt_time) = (created(sign), created(encrypt));
    let expected = format!(
        "SERIALNO {}\n\
         APPTYPE openpgp\n\
         APPVERSION 304\n\
         MANUFACTURER 6 Yubico+AB\n\
         CHV-STATUS +0+127+127+127+2+0+3\n\
         UIF-1 %01+\n\
         KEY-FPR 1 {sign}\n\
         KEY-TIME 1 {sign_time}\n\
         KEYPAIRINFO X OPENPGP.1 sc - ed25519\n\
         UIF-2 %01+\n\
         KEY-FPR 2 {encrypt}\n\
         KEY-TIME 2 {encrypt_time}\n\
         KEYPAIRINFO X OPENPGP.2 e - cv25519\n\
         UIF-3 %00+\n\
         EXTCAP ki=1+aac=1+bt=1+kdf=0\n\
         DISP-NAME Fixture<<Card\n\
         DISP-LANG deen\n\
         DISP-SEX 9\n\
         PUBKEY-URL https://example.test/key.asc\n\
         SIG-COUNTER 0\n",
        serial.hex()
    );
    assert_eq!(reports[0], expected);
    assert!(!reports[1].contains("KEY-FPR"), "{}", reports[1]);
}

fn fingerprint_of(key: &dyn KeyDetails) -> String {
    key.fingerprint().to_string().to_uppercase()
}

#[test]
fn what_a_card_says_cannot_forge_a_line() {
    let mut card = SoftCard::new();
    let name = "M\u{fc}ller\nSERIALNO 00%+<<\u{c4}nne".chars();
    let name = name.map(|c| u32::from(c) as u8).collect();
    card.written.insert([0x00, 0x5B], name);
    card.written
        .insert([0x00, 0x5E], "m\u{fc}ller \u{4e2d}".into());
    let _reader = SoftReader::with([card.with_kdf()]);
    let report = read_cards(0).expect("read").concat();
    let line = |name: &str| report.lines().find_map(|line| line.strip_prefix(name));
    assert_eq!(
        line("DISP-NAME "),
        Some("M\u{fc}ller%0ASERIALNO+00%25%2B<<\u{c4}nne")
    );
    assert_eq!(line("LOGIN-DATA "), Some("m\u{fc}ller+\u{4e2d}"));
    assert_eq!(report.matches("\nSERIALNO").count(), 0);
    let kdf = line("KDF ").expect("a KDF object").replace('%', "");
    let kdf = hex::decode(kdf).expect("hex");
    assert_eq!((kdf[2], kdf[22], kdf.len()), (3, 0x85, 42));
}

#[test]
fn every_kind_of_key_on_a_card_is_named_as_gnupg_does() {
    for (fixture, name) in [(&*P256, "nistp256"), (&*RSA, "rsa2048")] {
        let (card, _) = fixture.on_card();
        let _reader = SoftReader::with([card]);
        let report = read_cards(0).expect("read").concat();
        assert_eq!(
            report.matches(&format!(" - {name}\n")).count(),
            2,
            "{report}"
        );
    }
}

#[test]
fn reading_says_why_there_is_no_card() {
    let reader = SoftReader::with([]);
    assert_eq!(read_cards(0), Ok(Vec::new()));

    reader.lock().cards.push(SoftCard::new());
    reader.lock().busy = true;
    let status = |result: Result<Vec<String>, CardFailure>| result.map_err(|e| e.status);
    assert_eq!(status(read_cards(0)), Err(GfrStatus::ErrorCardBusy));

    reader.lock().refusal = Some(GfrStatus::ErrorCardDisabled);
    assert_eq!(status(read_cards(0)), Err(GfrStatus::ErrorCardDisabled));
}

// ------------------------------------------------------------------- editing

fn set(card: &CardSerial, name: &str, value: &str) -> Result<(), GfrStatus> {
    set_attribute(0, card, name, value, Some(ask_pin))
}

fn change(card: &CardSerial, code: GfrCardCode) -> Result<(), GfrStatus> {
    change_code(0, card, code, Some(ask_pin))
}

/// Which codes were asked for, with the tries left; none for a new one.
fn asked_codes() -> Vec<(GfrCardCode, Option<i32>)> {
    asked()
        .iter()
        .map(|asked| (asked.code, (!asked.is_new).then_some(asked.tries_left)))
        .collect()
}

#[test]
fn the_holder_s_data_is_written_with_the_admin_pin() {
    for (name, value, tag, written) in [
        (
            "DISP-NAME",
            "M\u{fc}ller<<Ann",
            [0x00, 0x5B],
            &b"M\xFCller<<Ann"[..],
        ),
        ("DISP-NAME", "", [0x00, 0x5B], b""),
        ("DISP-LANG", "frde", [0x5F, 0x2D], b"frde"),
        ("DISP-SEX", "2", [0x5F, 0x35], b"2"),
        ("LOGIN-DATA", "ann", [0x00, 0x5E], b"ann"),
        (
            "PUBKEY-URL",
            "https://a.test/",
            [0x5F, 0x50],
            b"https://a.test/",
        ),
    ] {
        for card in [SoftCard::new(), SoftCard::new().with_kdf()] {
            let serial = card.serial;
            let reader = SoftReader::with([card]);
            set_pins(&[Some(ADMIN_PIN)]);
            set(&serial, name, value).expect("set");
            assert_eq!(asked_codes(), [(GfrCardCode::AdminPin, Some(3))]);
            assert_eq!(reader.lock().cards[0].written[&tag], written, "{name}");
        }
    }
}

#[test]
fn what_a_card_cannot_hold_is_refused_before_a_prompt() {
    let card = SoftCard::new();
    let serial = card.serial;
    let _reader = SoftReader::with([card]);
    set_pins(&[]);
    let long = "n".repeat(40);
    for (name, value) in [
        ("DISP-NAME", long.as_str()),
        ("DISP-NAME", "\u{4e2d}"),
        ("DISP-LANG", ""),
        ("DISP-LANG", "deu"),
        ("DISP-LANG", "DE"),
        ("DISP-LANG", "deenfritpl"),
        ("DISP-SEX", "3"),
        ("DISP-SEX", "12"),
        ("KDF", "x"),
    ] {
        assert_eq!(
            set(&serial, name, value),
            Err(GfrStatus::ErrorInvalidInput),
            "{name} {value}"
        );
    }
}

#[test]
fn every_code_of_a_card_can_be_changed() {
    use GfrCardCode::{AdminPin, Pin, ResetCode};
    for (code, current, shown, new) in [
        (Pin, PIN, Pin, "654321"),
        (AdminPin, ADMIN_PIN, AdminPin, "87654321"),
        (ResetCode, ADMIN_PIN, AdminPin, "87654321"),
    ] {
        for card in [SoftCard::new(), SoftCard::new().with_kdf()] {
            let serial = card.serial;
            let reader = SoftReader::with([card]);
            set_pins(&[Some(current), Some(new)]);
            change(&serial, code).expect("change");
            assert_eq!(asked_codes(), [(shown, Some(3)), (code, None)]);
            let card = &reader.lock().cards[0];
            assert!(card.has_code(code, new));
            assert_eq!(card.verify_count, 1);
            assert_eq!(card.tries, [3, if code == ResetCode { 3 } else { 0 }, 3]);
        }
    }
}

#[test]
fn a_wrong_code_costs_one_try_and_changes_nothing() {
    use GfrCardCode::{AdminPin, Pin, ResetCode};
    for (code, tries) in [
        (Pin, [2, 0, 3]),
        (AdminPin, [3, 0, 2]),
        (ResetCode, [3, 0, 2]),
    ] {
        let card = SoftCard::new();
        let serial = card.serial;
        let reader = SoftReader::with([card]);
        set_pins(&[Some("99999999"), Some("87654321")]);
        assert_eq!(change(&serial, code), Err(GfrStatus::ErrorCardWrongPin));
        let card = &reader.lock().cards[0];
        assert_eq!((card.verify_count, card.tries), (1, tries));
        assert!(!card.has_code(code, "87654321"));
    }
}

#[test]
fn a_blocked_code_is_not_asked_for_and_a_short_one_not_sent() {
    use GfrCardCode::{AdminPin, Pin, ResetCode};
    for code in [Pin, AdminPin, ResetCode] {
        let mut card = SoftCard::new();
        card.tries = [0, 0, 0];
        let serial = card.serial;
        let reader = SoftReader::with([card]);
        set_pins(&[]);
        assert_eq!(change(&serial, code), Err(GfrStatus::ErrorCardPinBlocked));
        assert_eq!(reader.lock().cards[0].verify_count, 0);

        reader.lock().cards[0].tries = [3, 0, 3];
        set_pins(&[Some("12345"), Some("87654321")]);
        assert_eq!(change(&serial, code), Err(GfrStatus::ErrorCardWrongPin));
        // A new one that is too short, after the right one.
        let right = if code == Pin { PIN } else { ADMIN_PIN };
        set_pins(&[Some(right), Some("12345")]);
        assert_eq!(change(&serial, code), Err(GfrStatus::ErrorInvalidInput));
        // Changed their mind.
        set_pins(&[Some(right), None]);
        assert_eq!(change(&serial, code), Err(GfrStatus::ErrorCanceled));
        assert_eq!(reader.lock().cards[0].verify_count, 0);
    }
}

#[test]
fn a_new_code_that_the_card_refuses_is_not_a_wrong_one() {
    let card = SoftCard::new();
    let serial = card.serial;
    let reader = SoftReader::with([card]);
    let long = "7".repeat(128);
    set_pins(&[Some(PIN), Some(&long)]);
    assert_eq!(
        change(&serial, GfrCardCode::Pin),
        Err(GfrStatus::ErrorCardFailed)
    );
    assert_eq!(reader.lock().cards[0].tries, [3, 0, 3]);
}

#[test]
fn a_changed_pin_leaves_the_cache() {
    let (card, block) = ED25519.on_card();
    let serial = card.serial;
    let reader = SoftReader::with([card]);
    set_pins(&[Some(PIN), Some(PIN), Some("654321"), Some("654321")]);
    sign(&block, GfrSignMode::Detached).expect("sign");
    change(&serial, GfrCardCode::Pin).expect("change");
    sign(&block, GfrSignMode::Detached).expect("sign with the new PIN");
    assert_eq!(asked().len(), 4);
    assert_eq!(reader.lock().cards[0].tries[0], 3);
}

#[test]
fn the_admin_pin_is_asked_for_each_time() {
    let card = SoftCard::new();
    let serial = card.serial;
    let _reader = SoftReader::with([card]);
    set_pins(&[Some(ADMIN_PIN), Some(ADMIN_PIN)]);
    set(&serial, "LOGIN-DATA", "ann").expect("set");
    set(&serial, "LOGIN-DATA", "bob").expect("set again");
    assert_eq!(asked().len(), 2);
}

/// Whenever the card goes, an error is reported, and a code is right or still
/// the old one.
#[test]
fn a_card_removed_while_it_is_changed_is_reported() {
    for silently in [false, true] {
        for after in 0..200 {
            let mut card = SoftCard::new();
            card.removed_after = Some(after);
            card.removed_silently = silently;
            let serial = card.serial;
            let reader = SoftReader::with([card]);
            // The card is asked for again, and does not come.
            reader.then(|_| GfrStatus::ErrorCanceled);
            set_pins(&[Some(ADMIN_PIN)]);
            let set = set(&serial, "LOGIN-DATA", "ann");
            if set.is_ok() {
                let written = &reader.lock().cards[0].written;
                assert_eq!(written[&[0x00, 0x5E]], b"ann");
                assert!(after > 4);
                break;
            }
            assert_ne!(set, Err(GfrStatus::ErrorCardWrongPin), "after {after}");
            assert!(after < 199, "the card was never kept long enough");
        }
    }
}

// --------------------------------------------------------------------- stubs

#[test]
fn a_serial_number_reads_as_gnupg_writes_it() {
    let hex = "D2760001240103040006123456780000";
    let serial = CardSerial::from_hex(hex).expect("serial");
    assert_eq!(serial.hex(), hex);
    assert_eq!(serial.ident(), "0006 12345678");
    assert_eq!(card_serial(&card_secret_params(&serial)), Some(serial));
    // The version of the card's software is not part of which card it is.
    let updated = CardSerial::from_hex("D2760001240103050006123456780000").expect("serial");
    assert!(serial.same_card(&updated));
    for wrong in [
        "",
        "D276",
        "D2760001240203040006123456780000",
        // The card library opens no card with something in the last octets.
        "D27600012401030400061234567800FF",
        "no hex",
    ] {
        assert_eq!(CardSerial::from_hex(wrong), None, "{wrong}");
    }
}

/// Byte for byte as documented at `gnu_dummy_secret_params`, and for a card as
/// GnuPG writes it: other programs read these.
#[test]
fn stubs_are_written_as_gnupg_writes_them() {
    let written = |params: SecretParams, version| {
        let mut out = Vec::new();
        params.to_writer(&mut out, version).expect("write");
        hex::encode_upper(out)
    };
    assert_eq!(
        written(gnu_dummy_secret_params(KeyVersion::V4), KeyVersion::V4),
        "FF006500474E5501"
    );
    assert_eq!(
        written(gnu_dummy_secret_params(KeyVersion::V6), KeyVersion::V6),
        "FE0800066500474E5501"
    );
    let aid = "D2760001240103040006123456780000";
    let serial = CardSerial::from_hex(aid).expect("serial");
    assert_eq!(
        written(card_secret_params(&serial), KeyVersion::V4),
        format!("FF006500474E550210{aid}")
    );
}
