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

//! A software card for the tests: it answers the commands an OpenPGP card
//! answers, with secrets it was given, and misbehaves on request.
//!
//! It stands behind the same [`GfrCardHost`] table as a real reader, so
//! everything above the bytes is what runs in the application.

use std::cell::{Cell, RefCell};
use std::collections::{BTreeMap, VecDeque};
use std::ffi::{CStr, c_char, c_void};
use std::panic::AssertUnwindSafe;
use std::sync::atomic::{AtomicU32, Ordering};
use std::sync::{LockResult, RwLockReadGuard};

use p256::elliptic_curve;
use p256::elliptic_curve::sec1::{FromSec1Point, ModulusSize, ToSec1Point};
use parking_lot::{Mutex, MutexGuard};
use pgp::composed::SignedSecretKey;
use pgp::crypto::ecdh;
use pgp::crypto::hash::HashAlgorithm;
use pgp::types::{
    EcdsaPublicParams, KeyDetails, Password, PlainSecretParams, PublicParams, SecretParams,
    SignatureBytes, SigningKey, StringToKey,
};
use rsa::BoxedUint;
use rsa::traits::PublicKeyParts;

use super::CardSerial;
use crate::testutil::{CACHE_CLEARING, leak_as_c_buffer};
use crate::types::{
    GfrCardCode, GfrCardConnection, GfrCardHost, GfrCardPrompt, GfrPassphraseState,
    GfrPasswordFetchStatus, GfrStatus,
};

/// The PIN every software card starts with.
pub(crate) const PIN: &str = "123456";
/// The Admin PIN every software card starts with.
pub(crate) const ADMIN_PIN: &str = "12345678";

const OK: [u8; 2] = [0x90, 0x00];
/// What a DigestInfo has before the digest, for SHA-2.
const DIGEST_INFO_LEN: usize = 19;

// ------------------------------------------------------------------ the card

/// A key in one of the card's slots.
#[derive(Clone)]
struct SoftKey {
    fingerprint: Vec<u8>,
    created: u32,
    public: PublicParams,
    secret: PlainSecretParams,
    /// The whole key again, for rPGP to sign with.
    signer: pgp::packet::SecretKey,
}

/// What `VERIFY` turns a PIN into first (OpenPGP card 3.4.1, section 4.3.2).
struct SoftKdf;

impl SoftKdf {
    /// 65536 octets, which an S2K writes as 0x60.
    const COUNT: u32 = 65536;

    /// Each code has a salt of its own.
    fn salt(code: GfrCardCode) -> [u8; 8] {
        [b'0' + code as u8; 8]
    }

    fn derive(code: GfrCardCode, typed: &str) -> Vec<u8> {
        StringToKey::IteratedAndSalted {
            hash_alg: HashAlgorithm::Sha256,
            salt: Self::salt(code),
            count: 0x60,
        }
        .derive_key(typed.as_bytes(), 32)
        .expect("S2K")
        .as_ref()
        .to_vec()
    }
}

/// An OpenPGP card.
pub(crate) struct SoftCard {
    pub(crate) serial: CardSerial,
    /// Not an OpenPGP card at all: SELECT finds no such application.
    pub(crate) foreign: bool,
    /// The PIN, the Reset Code and the Admin PIN, as they are sent.
    codes: [Vec<u8>; 3],
    /// Wrong ones it still takes.
    pub(crate) tries: [u8; 3],
    /// The PIN counts for one signature only.
    pub(crate) pin_each_signature: bool,
    /// The card wants to be touched, and is not.
    pub(crate) touch: Option<bool>,
    kdf: bool,
    /// The card can derive its PIN, whether it does or not.
    pub(crate) offers_kdf: bool,
    /// Extended commands, as over USB; without them only chained short ones.
    pub(crate) extended: bool,
    slots: [Option<SoftKey>; 3],
    /// What the holder wrote, by its tag.
    pub(crate) written: BTreeMap<[u8; 2], Vec<u8>>,
    /// Every signature has one bit wrong.
    pub(crate) wrong_signatures: bool,
    /// Long answers come in pieces, even to extended commands.
    pub(crate) answers_in_pieces: bool,
    /// Answers given instead of the real one, by instruction.
    pub(crate) forced: Option<(u8, Vec<u8>)>,
    /// The answer to `GET DATA` for one data object, instead of the real one.
    pub(crate) forced_object: Option<([u8; 2], Vec<u8>)>,
    /// The answer to one command, after so many others.
    pub(crate) garbled: Option<(usize, Vec<u8>)>,
    /// The card is gone after this many more commands.
    pub(crate) removed_after: Option<usize>,
    /// The reader then answers nothing, instead of saying so.
    pub(crate) removed_silently: bool,

    pub(crate) verify_count: usize,
    pub(crate) longest_command: usize,
    signatures: u32,
    may_sign: bool,
    may_decrypt: bool,
    may_write: bool,
    chained: Vec<u8>,
    pending: Vec<u8>,
}

/// The TLV `tag` with `value`, in BER.
fn tlv(tag: &[u8], value: &[u8]) -> Vec<u8> {
    let mut out = tag.to_vec();
    match value.len() {
        len @ 0..=0x7F => out.push(len as u8),
        len @ 0x80..=0xFF => out.extend([0x81, len as u8]),
        len => out.extend([0x82, (len >> 8) as u8, len as u8]),
    }
    out.extend_from_slice(value);
    out
}

/// `value` without the TLV header `tag` around it.
fn untlv<'a>(tag: &[u8], data: &'a [u8]) -> Option<&'a [u8]> {
    let rest = data.strip_prefix(tag)?;
    let (len, rest) = match rest {
        [0x81, len, rest @ ..] => (usize::from(*len), rest),
        [0x82, hi, lo, rest @ ..] => (usize::from(*hi) << 8 | usize::from(*lo), rest),
        [len, rest @ ..] => (usize::from(*len), rest),
        [] => return None,
    };
    (rest.len() == len).then_some(rest)
}

/// The x coordinate that `secret` and the uncompressed `point` share.
fn shared_x<C>(secret: &elliptic_curve::SecretKey<C>, point: &[u8]) -> Result<Vec<u8>, [u8; 2]>
where
    C: elliptic_curve::CurveArithmetic,
    elliptic_curve::FieldBytesSize<C>: ModulusSize,
    elliptic_curve::AffinePoint<C>: FromSec1Point<C> + ToSec1Point<C>,
{
    let point = elliptic_curve::PublicKey::<C>::from_sec1_bytes(point).map_err(|_| [0x6A, 0x80])?;
    let shared =
        elliptic_curve::ecdh::diffie_hellman(secret.to_nonzero_scalar(), point.as_affine());
    Ok(shared.raw_secret_bytes().to_vec())
}

/// The octets of `mpi`, which has no leading zeros, in `size`.
fn padded(octets: &[u8], size: usize) -> Vec<u8> {
    let mut out = vec![0u8; size - octets.len()];
    out.extend_from_slice(octets);
    out
}

impl SoftCard {
    /// An empty card, with a serial number of its own: the engine remembers
    /// what it learned about a card for the whole process.
    pub(crate) fn new() -> Self {
        static NEXT: AtomicU32 = AtomicU32::new(1);
        let number = NEXT.fetch_add(1, Ordering::Relaxed);
        let mut aid = hex::decode("D2760001240103040006").expect("hex");
        aid.extend(number.to_be_bytes());
        aid.extend([0, 0]);
        Self {
            serial: CardSerial::from_bytes(&aid).expect("AID"),
            foreign: false,
            codes: [PIN.into(), Vec::new(), ADMIN_PIN.into()],
            tries: [3, 0, 3],
            pin_each_signature: false,
            touch: None,
            kdf: false,
            offers_kdf: false,
            extended: true,
            slots: [None, None, None],
            written: BTreeMap::from([
                ([0x00, 0x5B], b"Fixture<<Card".to_vec()),
                ([0x5F, 0x2D], b"deen".to_vec()),
                ([0x5F, 0x35], b"9".to_vec()),
                ([0x5F, 0x50], b"https://example.test/key.asc".to_vec()),
            ]),
            wrong_signatures: false,
            answers_in_pieces: false,
            forced: None,
            forced_object: None,
            garbled: None,
            removed_after: None,
            removed_silently: false,
            verify_count: 0,
            longest_command: 0,
            signatures: 0,
            may_sign: false,
            may_decrypt: false,
            may_write: false,
            chained: Vec::new(),
            pending: Vec::new(),
        }
    }

    /// Put the unprotected part `fpr` of `key` into slot `index`: 0 to sign,
    /// 1 to decrypt, 2 to authenticate.
    pub(crate) fn hold(mut self, index: usize, key: &SignedSecretKey, fpr: &str) -> Self {
        let primary = std::iter::once((
            key.primary_key.public_key().clone(),
            key.primary_key.fingerprint(),
            key.primary_key.secret_params().clone(),
        ));
        let subs = key.secret_subkeys.iter().map(|sub| {
            // The signer needs a primary key packet; the numbers are the same.
            let public = sub.key.public_key();
            let as_primary = pgp::packet::PublicKey::new(
                public.version(),
                public.algorithm(),
                public.created_at(),
                None,
                public.public_params().clone(),
            )
            .expect("public key");
            (
                as_primary,
                sub.key.fingerprint(),
                sub.key.secret_params().clone(),
            )
        });
        let (public, fingerprint, params) = primary
            .chain(subs)
            .find(|(_, held, _)| held.to_string().eq_ignore_ascii_case(fpr))
            .expect("the key has this part");
        let SecretParams::Plain(ref secret) = params else {
            panic!("a software card takes an unprotected key");
        };
        let secret = secret.clone();
        self.slots[index] = Some(SoftKey {
            fingerprint: fingerprint.as_bytes().to_vec(),
            created: public.created_at().as_secs(),
            public: public.public_params().clone(),
            secret,
            signer: pgp::packet::SecretKey::new(public, params).expect("secret key"),
        });
        self
    }

    /// A card that derives its PIN before comparing it.
    pub(crate) fn with_kdf(mut self) -> Self {
        self.kdf = true;
        self.set_code(GfrCardCode::Pin, PIN);
        self.set_code(GfrCardCode::AdminPin, ADMIN_PIN);
        self
    }

    /// `typed` as this card is sent it.
    fn sent(&self, code: GfrCardCode, typed: &str) -> Vec<u8> {
        if self.kdf {
            SoftKdf::derive(code, typed)
        } else {
            typed.into()
        }
    }

    pub(crate) fn set_code(&mut self, code: GfrCardCode, typed: &str) {
        self.codes[code as usize - 1] = self.sent(code, typed);
    }

    pub(crate) fn has_code(&self, code: GfrCardCode, typed: &str) -> bool {
        self.codes[code as usize - 1] == self.sent(code, typed)
    }

    /// The fingerprints the card holds.
    pub(crate) fn held(&self) -> Vec<String> {
        self.slots
            .iter()
            .flatten()
            .map(|key| hex::encode_upper(&key.fingerprint))
            .collect()
    }

    fn reset(&mut self) {
        self.may_sign = false;
        self.may_decrypt = false;
        self.may_write = false;
        self.chained.clear();
        self.pending.clear();
    }

    /// Algorithm attributes of slot `index` (section 4.4.3.9).
    fn attributes(&self, index: usize) -> Vec<u8> {
        let (id, curve) = match self.slots[index].as_ref().map(|key| &key.public) {
            Some(PublicParams::EdDSALegacy(key)) => (0x16, key.curve()),
            Some(PublicParams::ECDSA(key)) => (0x13, key.curve()),
            Some(PublicParams::ECDH(key)) => (0x12, key.curve_params.curve()),
            _ => return vec![0x01, 0x08, 0x00, 0x00, 0x20, 0x00],
        };
        let mut out = vec![id];
        out.extend_from_slice(&curve.oid());
        out
    }

    fn pin_status(&self) -> [u8; 7] {
        let once = u8::from(!self.pin_each_signature);
        let [pin, reset_code, admin_pin] = self.tries;
        [once, 127, 127, 127, pin, reset_code, admin_pin]
    }

    fn data_object(&self, tag: [u8; 2]) -> Option<Vec<u8>> {
        let kdf = u8::from(self.kdf || self.offers_kdf);
        Some(match tag {
            [0x00, 0x6E] => {
                let of_slots = |size: usize, get: &dyn Fn(&SoftKey) -> Vec<u8>| -> Vec<u8> {
                    self.slots
                        .iter()
                        .flat_map(|slot| slot.as_ref().map_or(vec![0u8; size], get))
                        .collect()
                };
                let mut inner = tlv(
                    &[0xC0],
                    &[
                        0x7C | kdf,
                        0x00,
                        0x0B,
                        0xFE,
                        0x08,
                        0x00,
                        0x00,
                        0xFF,
                        0x00,
                        0x00,
                    ],
                );
                for (index, tag) in [0xC1, 0xC2, 0xC3].into_iter().enumerate() {
                    inner.extend(tlv(&[tag], &self.attributes(index)));
                }
                inner.extend(tlv(&[0xC4], &self.pin_status()));
                inner.extend(tlv(&[0xC5], &of_slots(20, &|key| key.fingerprint.clone())));
                inner.extend(tlv(&[0xC6], &[0u8; 60]));
                inner.extend(tlv(
                    &[0xCD],
                    &of_slots(4, &|key| key.created.to_be_bytes().to_vec()),
                ));
                if self.touch.is_some() {
                    inner.extend(tlv(&[0xD6], &[0x01, 0x20]));
                    inner.extend(tlv(&[0xD7], &[0x01, 0x20]));
                    inner.extend(tlv(&[0xD8], &[0x00, 0x20]));
                }
                let chaining_and_length = if self.extended { 0xE0 } else { 0x80 };
                let mut out = tlv(&[0x4F], &hex::decode(self.serial.hex()).expect("hex"));
                out.extend(tlv(
                    &[0x5F, 0x52],
                    &[
                        0x00,
                        0x73,
                        0xC0,
                        0x01,
                        chaining_and_length,
                        0x05,
                        0x90,
                        0x00,
                    ],
                ));
                if self.extended {
                    out.extend(tlv(
                        &[0x7F, 0x66],
                        &[0x02, 0x02, 0x08, 0x00, 0x02, 0x02, 0x08, 0x00],
                    ));
                }
                out.extend(tlv(&[0x73], &inner));
                out
            }
            [0x00, 0x65] => {
                let of = |tag: [u8; 2]| self.written.get(&tag).map_or(&[][..], Vec::as_slice);
                let mut out = tlv(&[0x5B], of([0x00, 0x5B]));
                out.extend(tlv(&[0x5F, 0x2D], of([0x5F, 0x2D])));
                out.extend(tlv(&[0x5F, 0x35], of([0x5F, 0x35])));
                out
            }
            [0x00, 0x7A] => tlv(&[0x93], &self.signatures.to_be_bytes()[1..]),
            [0x00, 0xC4] => self.pin_status().to_vec(),
            [0x5F, 0x50] | [0x00, 0x5E] => self.written.get(&tag)?.clone(),
            [0x00, 0xF9] if self.kdf => {
                let mut out = tlv(&[0x81], &[0x03]);
                out.extend(tlv(&[0x82], &[0x08]));
                out.extend(tlv(&[0x83], &SoftKdf::COUNT.to_be_bytes()));
                for (tag, code) in [
                    (0x84, GfrCardCode::Pin),
                    (0x85, GfrCardCode::ResetCode),
                    (0x86, GfrCardCode::AdminPin),
                ] {
                    out.extend(tlv(&[tag], &SoftKdf::salt(code)));
                }
                out.extend(tlv(&[0x87], &SoftKdf::derive(GfrCardCode::Pin, PIN)));
                out.extend(tlv(
                    &[0x88],
                    &SoftKdf::derive(GfrCardCode::AdminPin, ADMIN_PIN),
                ));
                out
            }
            _ => return None,
        })
    }

    /// Compare what `shown` begins with to `code`, and count a wrong one.
    /// Gives what comes after it.
    fn check<'a>(&mut self, code: GfrCardCode, shown: &'a [u8]) -> Result<&'a [u8], [u8; 2]> {
        self.verify_count += 1;
        let index = code as usize - 1;
        let tries = &mut self.tries[index];
        if *tries == 0 {
            return Err([0x69, 0x83]);
        }
        let Some(rest) = shown.strip_prefix(self.codes[index].as_slice()) else {
            *tries -= 1;
            return Err([0x63, 0xC0 | *tries]);
        };
        *tries = 3;
        Ok(rest)
    }

    /// VERIFY.
    fn verify(&mut self, reference: u8, shown: &[u8]) -> Result<Vec<u8>, [u8; 2]> {
        let code = match reference {
            0x83 => GfrCardCode::AdminPin,
            _ => GfrCardCode::Pin,
        };
        if !self.check(code, shown)?.is_empty() {
            let left = &mut self.tries[code as usize - 1];
            *left -= 1;
            return Err([0x63, 0xC0 | *left]);
        }
        match reference {
            0x81 => self.may_sign = true,
            0x82 => self.may_decrypt = true,
            _ => self.may_write = true,
        }
        Ok(Vec::new())
    }

    /// CHANGE REFERENCE DATA: the old code, then the new one.
    fn change(&mut self, reference: u8, both: &[u8]) -> Result<Vec<u8>, [u8; 2]> {
        let (code, shortest) = match reference {
            0x83 => (GfrCardCode::AdminPin, 8),
            _ => (GfrCardCode::Pin, 6),
        };
        let new = self.check(code, both)?;
        if !(shortest..=127).contains(&new.len()) {
            return Err([0x6A, 0x80]);
        }
        self.codes[code as usize - 1] = new.to_vec();
        Ok(Vec::new())
    }

    /// PUT DATA.
    fn write(&mut self, tag: [u8; 2], value: Vec<u8>) -> Result<Vec<u8>, [u8; 2]> {
        if !self.may_write {
            return Err([0x69, 0x82]);
        }
        match tag {
            [0x00, 0xD3] => {
                self.codes[1] = value;
                self.tries[1] = 3;
            }
            [0x00, 0x5B | 0x5E] | [0x5F, 0x2D | 0x35 | 0x50] => {
                self.written.insert(tag, value);
            }
            _ => return Err([0x6A, 0x88]),
        }
        Ok(Vec::new())
    }

    fn sign(&mut self, data: &[u8]) -> Result<Vec<u8>, [u8; 2]> {
        if !self.may_sign {
            return Err([0x69, 0x82]);
        }
        if self.touch == Some(false) {
            return Err([0x69, 0x85]);
        }
        let key = self.slots[0].as_ref().ok_or([0x6A, 0x88])?;
        // An RSA key is given a DigestInfo, any other one the digest.
        let digest = match &key.public {
            PublicParams::RSA(_) => data.get(DIGEST_INFO_LEN..).ok_or([0x6A, 0x80])?,
            _ => data,
        };
        let hash = match digest.len() {
            32 => HashAlgorithm::Sha256,
            48 => HashAlgorithm::Sha384,
            64 => HashAlgorithm::Sha512,
            _ => return Err([0x67, 0x00]),
        };
        if let PublicParams::RSA(_) = &key.public {
            // What the card pads must be the whole DigestInfo of this hash.
            let oid = match hash {
                HashAlgorithm::Sha256 => 1,
                HashAlgorithm::Sha384 => 2,
                _ => 3,
            };
            let len = digest.len() as u8;
            let mut expected = vec![0x30, 17 + len, 0x30, 0x0D, 0x06, 0x09];
            expected.extend([0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02, oid]);
            expected.extend([0x05, 0x00, 0x04, len]);
            expected.extend_from_slice(digest);
            assert_eq!(data, expected, "the DigestInfo sent to the card");
        }
        let SignatureBytes::Mpis(mpis) = key
            .signer
            .sign(&Password::empty(), hash, digest)
            .expect("the software card signs")
        else {
            panic!("a v4 signature is made of MPIs");
        };
        let size = match &key.public {
            PublicParams::RSA(key) => key.key.size(),
            PublicParams::EdDSALegacy(_) => 32,
            PublicParams::ECDSA(key) => match key {
                EcdsaPublicParams::P384 { .. } | EcdsaPublicParams::BrainpoolP384 { .. } => 48,
                EcdsaPublicParams::P521 { .. } => 66,
                _ => 32,
            },
            other => panic!("the software card does not sign with {other:?}"),
        };
        self.signatures += 1;
        if self.pin_each_signature {
            self.may_sign = false;
        }
        let mut signature: Vec<u8> = mpis
            .iter()
            .flat_map(|mpi| padded(mpi.as_ref(), size))
            .collect();
        if self.wrong_signatures {
            signature[size / 2] ^= 1;
        }
        Ok(signature)
    }

    fn decipher(&mut self, data: &[u8]) -> Result<Vec<u8>, [u8; 2]> {
        if !self.may_decrypt {
            return Err([0x69, 0x82]);
        }
        if self.touch == Some(false) {
            return Err([0x69, 0x85]);
        }
        let key = self.slots[1].as_ref().ok_or([0x6A, 0x88])?;
        let point = || {
            untlv(&[0xA6], data)
                .and_then(|data| untlv(&[0x7F, 0x49], data))
                .and_then(|data| untlv(&[0x86], data))
                .ok_or([0x6A, 0x80])
        };
        match (&key.secret, &key.public) {
            (PlainSecretParams::RSA(secret), PublicParams::RSA(public)) => {
                let [0x00, ciphertext @ ..] = data else {
                    return Err([0x6A, 0x80]);
                };
                if ciphertext.len() != public.key.size() {
                    return Err([0x67, 0x00]);
                }
                let (d, p, q, _) = secret.to_bytes().expect("RSA key");
                let number = |bytes: &[u8]| BoxedUint::from_be_slice_vartime(bytes);
                rsa::PrivateKey::from_components(
                    public.key.n().as_ref().clone(),
                    public.key.e().clone(),
                    number(&d),
                    vec![number(&p), number(&q)],
                )
                .expect("RSA key")
                .decrypt(rsa::Pkcs1v15Encrypt, ciphertext)
                .map_err(|_| [0x6A, 0x80])
            }
            (PlainSecretParams::ECDH(ecdh::SecretKey::Curve25519Legacy(secret)), _) => {
                let point: [u8; 32] = point()?.try_into().map_err(|_| [0x6A, 0x80])?;
                let secret = x25519_dalek::StaticSecret::from(*secret.as_bytes());
                Ok(secret
                    .diffie_hellman(&x25519_dalek::PublicKey::from(point))
                    .as_bytes()
                    .to_vec())
            }
            (PlainSecretParams::ECDH(secret), _) => match secret {
                ecdh::SecretKey::P256 { secret } => shared_x(secret, point()?),
                ecdh::SecretKey::P384 { secret } => shared_x(secret, point()?),
                ecdh::SecretKey::P521 { secret } => shared_x(secret, point()?),
                ecdh::SecretKey::BrainpoolP256 { secret } => shared_x(secret, point()?),
                ecdh::SecretKey::BrainpoolP384 { secret } => shared_x(secret, point()?),
                _ => Err([0x69, 0x85]),
            },
            _ => Err([0x69, 0x85]),
        }
    }

    /// Answer one command, its status bytes included.
    fn answer(&mut self, command: &[u8]) -> Vec<u8> {
        self.longest_command = self.longest_command.max(command.len());
        if let Some((left, answer)) = self.garbled.take() {
            match left.checked_sub(1) {
                Some(fewer) => self.garbled = Some((fewer, answer)),
                None => return answer,
            }
        }
        let [cla, ins, p1, p2, body @ ..] = command else {
            return vec![0x67, 0x00];
        };
        // Lc and the data; what is left is Le.
        let data = match body {
            [] | [_] | [0x00, _, _] => &[][..],
            [0x00, hi, lo, rest @ ..] => {
                assert!(self.extended, "this card takes no extended command");
                &rest[..usize::from(*hi) << 8 | usize::from(*lo)]
            }
            [len, rest @ ..] => &rest[..usize::from(*len)],
        };
        if *ins != 0xC0 {
            self.pending.clear();
        }
        if cla & 0x10 != 0 {
            self.chained.extend_from_slice(data);
            return OK.to_vec();
        }
        let mut data_in = std::mem::take(&mut self.chained);
        data_in.extend_from_slice(data);

        if let Some((forced_ins, answer)) = &self.forced
            && forced_ins == ins
        {
            return answer.clone();
        }
        if let Some((tag, answer)) = &self.forced_object
            && (*ins, [*p1, *p2]) == (0xCA, *tag)
        {
            return answer.clone();
        }
        let result = match (*ins, *p1, *p2) {
            (0xA4, 0x04, _) if self.foreign => Err([0x6A, 0x82]),
            (0xA4, 0x04, _) => Ok(Vec::new()),
            (0xCA, hi, lo) => self.data_object([hi, lo]).ok_or([0x6A, 0x88]),
            (0x20, 0x00, reference @ 0x81..=0x83) => self.verify(reference, &data_in),
            (0x24, 0x00, reference @ (0x81 | 0x83)) => self.change(reference, &data_in),
            (0xDA, hi, lo) => self.write([hi, lo], data_in),
            (0x2A, 0x9E, 0x9A) => self.sign(&data_in),
            (0x2A, 0x80, 0x86) => self.decipher(&data_in),
            (0xC0, 0x00, 0x00) => Ok(std::mem::take(&mut self.pending)),
            _ => Err([0x6D, 0x00]),
        };
        match result {
            Err(status) => status.to_vec(),
            // A card with short answers gives a long one in pieces.
            Ok(mut answer) if (!self.extended || self.answers_in_pieces) && answer.len() > 128 => {
                self.pending = answer.split_off(answer.len().min(256) - 1);
                answer.extend([0x61, self.pending.len().min(256) as u8]);
                answer
            }
            Ok(mut answer) => {
                answer.extend(OK);
                answer
            }
        }
    }
}

// ---------------------------------------------------------------- the reader

/// What happens in one wait for a card.
type Event = Box<dyn FnOnce(&mut Vec<SoftCard>) -> GfrStatus + Send>;

/// The reader, and what the engine did with it.
#[derive(Default)]
pub(crate) struct Reader {
    pub(crate) cards: Vec<SoftCard>,
    /// Another program holds the cards.
    pub(crate) busy: bool,
    /// What `begin` answers, if not `Success`.
    pub(crate) refusal: Option<GfrStatus>,
    /// What connecting to any card answers, if not `Success`.
    pub(crate) connect_fails: Option<GfrStatus>,
    pub(crate) max_command_bytes: u32,
    /// Nobody is there to see a prompt.
    pub(crate) no_prompts: bool,
    pub(crate) events: VecDeque<Event>,

    /// Every prompt shown, with the card it named.
    pub(crate) prompts: Vec<(GfrCardPrompt, Option<String>)>,
    /// Connections open now: none may be left behind.
    pub(crate) open: usize,
}

/// A reader of this thread's own, which the engine uses until it is dropped.
pub(crate) struct SoftReader {
    reader: Box<Mutex<Reader>>,
    /// The engine keeps a PIN for as long as the reader is there.
    _pins_kept: LockResult<RwLockReadGuard<'static, ()>>,
}

thread_local! {
    static HOST: Cell<Option<GfrCardHost>> = const { Cell::new(None) };
    static PINS: RefCell<VecDeque<Option<String>>> = const { RefCell::new(VecDeque::new()) };
    static ASKED: RefCell<Vec<Asked>> = const { RefCell::new(Vec::new()) };
    /// What the engine did wrong. A panic cannot leave a function that C
    /// calls, so it is kept until the reader goes.
    static PROBLEMS: RefCell<Vec<String>> = const { RefCell::new(Vec::new()) };
}

/// Note `problem`, for [`SoftReader`] to fail the test with.
fn blame(problem: impl Into<String>) {
    PROBLEMS.with_borrow_mut(|problems| problems.push(problem.into()));
}

pub(super) fn thread_host() -> Option<GfrCardHost> {
    HOST.get()
}

impl SoftReader {
    pub(crate) fn with(cards: impl IntoIterator<Item = SoftCard>) -> Self {
        let reader = Box::new(Mutex::new(Reader {
            cards: cards.into_iter().collect(),
            ..Reader::default()
        }));
        HOST.set(Some(GfrCardHost {
            begin,
            connect,
            transmit,
            disconnect,
            prompt,
            wait,
            user_data: std::ptr::from_ref(&*reader).cast_mut().cast(),
        }));
        PINS.with_borrow_mut(VecDeque::clear);
        ASKED.with_borrow_mut(Vec::clear);
        PROBLEMS.with_borrow_mut(Vec::clear);
        Self {
            reader,
            _pins_kept: CACHE_CLEARING.read(),
        }
    }

    pub(crate) fn lock(&self) -> MutexGuard<'_, Reader> {
        self.reader.lock()
    }

    /// Let `event` happen in the next wait for a card that has none yet.
    pub(crate) fn then(
        &self,
        event: impl FnOnce(&mut Vec<SoftCard>) -> GfrStatus + Send + 'static,
    ) {
        self.lock().events.push_back(Box::new(event));
    }

    /// The prompts shown, without what they named.
    pub(crate) fn prompts(&self) -> Vec<GfrCardPrompt> {
        self.lock().prompts.iter().map(|(what, _)| *what).collect()
    }
}

impl Drop for SoftReader {
    fn drop(&mut self) {
        HOST.set(None);
        if !std::thread::panicking() {
            let problems = PROBLEMS.take();
            assert!(problems.is_empty(), "{problems:#?}");
            assert_eq!(self.lock().open, 0, "a connection to a card was left open");
        }
    }
}

fn reader<'a>(user_data: *mut c_void) -> MutexGuard<'a, Reader> {
    // SAFETY: `SoftReader` owns the reader, and takes the table away from the
    // thread before it frees it.
    let reader = unsafe { &*user_data.cast::<Mutex<Reader>>() };
    reader.lock()
}

extern "C" fn begin(_channel: i32, user_data: *mut c_void) -> GfrStatus {
    reader(user_data).refusal.unwrap_or(GfrStatus::Success)
}

extern "C" fn connect(
    index: u32,
    out_connection: *mut GfrCardConnection,
    user_data: *mut c_void,
) -> GfrStatus {
    let mut reader = reader(user_data);
    let busy = reader.busy;
    let fails = reader.connect_fails;
    let max_command_bytes = reader.max_command_bytes;
    let Some(card) = reader.cards.get_mut(index as usize) else {
        return GfrStatus::ErrorNoCard;
    };
    if busy {
        return GfrStatus::ErrorCardBusy;
    }
    if let Some(status) = fails {
        return status;
    }
    card.reset();
    // SAFETY: the engine passes a place for the connection.
    unsafe {
        *out_connection = GfrCardConnection {
            session: u64::from(index) + 1,
            max_command_bytes,
        };
    }
    reader.open += 1;
    GfrStatus::Success
}

extern "C" fn transmit(
    session: u64,
    command: *const u8,
    command_len: usize,
    answer: *mut u8,
    answer_len: *mut usize,
    user_data: *mut c_void,
) -> GfrStatus {
    let mut reader = reader(user_data);
    let limit = reader.max_command_bytes as usize;
    let index = session as usize - 1;
    let Some(card) = reader.cards.get_mut(index) else {
        return GfrStatus::ErrorCardRemoved;
    };
    if let Some(left) = &mut card.removed_after {
        if *left == 0 {
            if reader.cards.remove(index).removed_silently {
                // SAFETY: the engine passes a place for the length.
                unsafe { *answer_len = 0 };
                return GfrStatus::Success;
            }
            return GfrStatus::ErrorCardRemoved;
        }
        *left -= 1;
    }
    // SAFETY: the engine passes `command_len` readable bytes, and an answer
    // buffer of `*answer_len` writable ones.
    unsafe {
        let command = std::slice::from_raw_parts(command, command_len);
        if limit != 0 && command.len() > limit {
            blame(format!(
                "a command of {} bytes over a connection that takes {limit}",
                command.len()
            ));
        }
        let answered = std::panic::catch_unwind(AssertUnwindSafe(|| card.answer(command)));
        let given = answered.unwrap_or_else(|panic| {
            let text = panic
                .downcast_ref::<String>()
                .cloned()
                .unwrap_or_else(|| "the software card panicked".to_string());
            blame(text);
            vec![0x6F, 0x00]
        });
        if given.len() > *answer_len {
            blame("no room for the answer");
            return GfrStatus::ErrorCardFailed;
        }
        std::ptr::copy_nonoverlapping(given.as_ptr(), answer, given.len());
        *answer_len = given.len();
    }
    GfrStatus::Success
}

extern "C" fn disconnect(_session: u64, user_data: *mut c_void) {
    reader(user_data).open -= 1;
}

extern "C" fn prompt(
    _channel: i32,
    prompt: GfrCardPrompt,
    serial: *const c_char,
    user_data: *mut c_void,
) -> GfrStatus {
    let mut reader = reader(user_data);
    if reader.no_prompts {
        return GfrStatus::ErrorNoCard;
    }
    reader.prompts.push((prompt, owned(serial)));
    GfrStatus::Success
}

extern "C" fn wait(_timeout_ms: u32, user_data: *mut c_void) -> GfrStatus {
    let mut reader = reader(user_data);
    if reader.open != 0 {
        blame("a card is held while another is waited for");
    }
    match reader.events.pop_front() {
        Some(event) => event(&mut reader.cards),
        None => {
            blame("the engine waits for a card that will not come");
            GfrStatus::ErrorCanceled
        }
    }
}

fn owned(text: *const c_char) -> Option<String> {
    // SAFETY: the engine passes null or a C string that lives for the call.
    (!text.is_null()).then(|| {
        unsafe { CStr::from_ptr(text) }
            .to_string_lossy()
            .into_owned()
    })
}

// --------------------------------------------------------------- PIN prompts

/// One time the user was asked for a secret.
#[derive(Debug, Clone, PartialEq, Eq)]
pub(crate) struct Asked {
    /// The card whose PIN it is; `None` for a passphrase.
    pub(crate) card: Option<String>,
    pub(crate) tries_left: i32,
    pub(crate) each_signature: bool,
    pub(crate) fpr: String,
    pub(crate) code: GfrCardCode,
    /// A new code is asked for, not the one the card has.
    pub(crate) is_new: bool,
}

/// What the user will type, one entry per prompt; `None` cancels. A prompt
/// after the last one fails the test: a PIN must not be asked for in vain.
pub(crate) fn set_pins(pins: &[Option<&str>]) {
    PINS.with_borrow_mut(|queue| {
        *queue = pins.iter().map(|pin| pin.map(str::to_string)).collect();
    });
}

/// The prompts so far.
pub(crate) fn asked() -> Vec<Asked> {
    ASKED.with_borrow(Clone::clone)
}

pub(crate) extern "C" fn ask_pin(
    _channel: i32,
    state: GfrPassphraseState,
    out_pwd: *mut *mut u8,
    out_status: *mut GfrPasswordFetchStatus,
    _user_data: *mut c_void,
) -> i32 {
    ASKED.with_borrow_mut(|asked| {
        asked.push(Asked {
            card: owned(state.card_serial),
            tries_left: state.card_tries_left,
            each_signature: state.card_pin_each_signature,
            fpr: owned(state.fpr).unwrap_or_default(),
            code: state.card_code,
            is_new: state.ask_for_new && state.should_confirm,
        });
    });
    let pin = PINS
        .with_borrow_mut(VecDeque::pop_front)
        .unwrap_or_else(|| {
            blame("a prompt for a PIN that nobody expects");
            None
        });
    // SAFETY: the engine passes places for the answer.
    unsafe {
        let Some(pin) = pin else {
            *out_status = GfrPasswordFetchStatus::Cancelled;
            return 0;
        };
        let (ptr, len) = leak_as_c_buffer(pin.as_bytes());
        *out_pwd = ptr;
        *out_status = GfrPasswordFetchStatus::Provided;
        len as i32
    }
}
