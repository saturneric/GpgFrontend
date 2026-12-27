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

//! [`CardKey`]: a key on a card, for rPGP to sign and decrypt with.

use std::collections::HashMap;
use std::sync::LazyLock;
use std::sync::atomic::{AtomicU64, Ordering};

use openpgp_card::Card;
use openpgp_card::ocard::crypto::{Cryptogram, HashAlgo, SigningAlgo};
use openpgp_card::ocard::{KeyType, StatusBytes};
use openpgp_card::state::Transaction;
use parking_lot::{Mutex, MutexGuard};
use pgp::composed::PlainSessionKey;
use pgp::crypto::checksum;
use pgp::crypto::ecc_curve::ECCCurve;
use pgp::crypto::hash::HashAlgorithm;
use pgp::crypto::public_key::PublicKeyAlgorithm;
use pgp::crypto::sym::SymmetricKeyAlgorithm;
use pgp::packet::PublicKey;
use pgp::types::{
    DecryptionKey, EcdhPublicParams, EddsaLegacyPublicParams, EskType, Fingerprint, KeyDetails,
    KeyId, KeyVersion, Mpi, Password, PkeskBytes, PublicParams, SignatureBytes, SigningKey,
    Timestamp, VerifyingKey,
};
use rsa::traits::PublicKeyParts;
use secrecy::SecretString;
use sha2::{Digest, Sha256};
use zeroize::Zeroizing;

use super::stub::CardSerial;
use super::{
    CardFailure, CardSession, PinFacts, known_pin_facts, read_pin_facts, refused, touch_required,
};
use crate::cache::{PASSWORD_CACHE, PasswordCacheKey, channel_scope};
use crate::cancel::is_cancelled;
use crate::types::{GfrCardCode, GfrCardPrompt, GfrPasswordFetchCb, GfrStatus};
use crate::utils::{
    CardPinRequest, PassphraseStateInternal, fetch_secret, password_from_zeroizing_bytes,
};

/// The shortest user PIN an OpenPGP card takes. A shorter one is refused here,
/// where it does not cost one of the card's few tries.
const MIN_PIN_LEN: usize = 6;
/// The same for the Admin PIN and the Reset Code.
const MIN_ADMIN_PIN_LEN: usize = 8;

/// The PINs that a card refused.
#[derive(Default)]
struct RefusedPins {
    /// How many the card refused since the start.
    count: u64,
    /// Each of them, salted and hashed, with the count when it was refused
    /// last. All, as an operation may still hold one from before the latest.
    pins: HashMap<[u8; 32], u64>,
}

/// What each card refused, by its serial number.
///
/// Operations run at once, and they get one PIN: from one prompt, or from the
/// cache. A wrong one must reach the card once and not once for each of them,
/// or a single mistyped PIN blocks the card.
static REFUSED_PINS: LazyLock<Mutex<HashMap<String, RefusedPins>>> =
    LazyLock::new(|| Mutex::new(HashMap::new()));

static PIN_SALT: LazyLock<[u8; 32]> = LazyLock::new(rand::random);

fn pin_digest(pin: &[u8]) -> [u8; 32] {
    Sha256::new()
        .chain_update(*PIN_SALT)
        .chain_update(pin)
        .finalize()
        .into()
}

fn refused_pins() -> MutexGuard<'static, HashMap<String, RefusedPins>> {
    REFUSED_PINS.lock()
}

fn cache_name(serial: &CardSerial) -> String {
    format!("CARD {}", serial.ident())
}

/// Forget what is known of a card's PIN, which was changed.
pub(super) fn forget_pin(serial: &CardSerial) {
    PASSWORD_CACHE.remove_by_fpr(&cache_name(serial));
    // The count stays: operations that run now compare with it.
    if let Some(refused) = refused_pins().get_mut(&serial.ident()) {
        refused.pins.clear();
    }
}

fn name_of(code: GfrCardCode) -> &'static str {
    match code {
        GfrCardCode::Pin => "PIN",
        GfrCardCode::ResetCode => "Reset Code",
        GfrCardCode::AdminPin => "Admin PIN",
    }
}

/// `typed` as the card library takes it, if it is long enough to be `code`.
pub(super) fn as_code(code: GfrCardCode, typed: &[u8]) -> Result<SecretString, String> {
    let name = name_of(code);
    let shortest = match code {
        GfrCardCode::Pin => MIN_PIN_LEN,
        _ => MIN_ADMIN_PIN_LEN,
    };
    if typed.len() < shortest {
        return Err(format!(
            "a smart card's {name} has at least {shortest} characters"
        ));
    }
    std::str::from_utf8(typed)
        .map(SecretString::from)
        .map_err(|_| format!("the {name} is not text"))
}

pub(super) fn blocked(serial: &CardSerial, code: GfrCardCode) -> CardFailure {
    CardFailure::new(
        GfrStatus::ErrorCardPinBlocked,
        format!(
            "the {} of smart card {} is blocked",
            name_of(code),
            serial.ident()
        ),
    )
}

/// Let `send` show the card what the user typed for `code`, once: a wrong one
/// costs one of a few tries. Nothing is sent that cannot be right, or that is
/// `known_wrong` by its digest.
pub(super) fn show_code(
    tx: &mut Card<Transaction<'_>>,
    serial: &CardSerial,
    code: GfrCardCode,
    typed: &[u8],
    known_wrong: impl FnOnce(&[u8; 32]) -> bool,
    send: impl FnOnce(&mut Card<Transaction<'_>>, SecretString) -> Result<(), openpgp_card::Error>,
) -> Result<PinFacts, CardFailure> {
    let name = name_of(code);
    let wrong = |detail: String| CardFailure::new(GfrStatus::ErrorCardWrongPin, detail);
    let forget = || {
        if code == GfrCardCode::Pin {
            PASSWORD_CACHE.remove_by_fpr(&cache_name(serial));
        }
    };
    let facts = read_pin_facts(tx, serial).map_err(|e| refused(&e))?;
    if facts.left(code) == 0 {
        forget();
        return Err(blocked(serial, code));
    }
    let secret = as_code(code, typed).map_err(wrong)?;
    let digest = pin_digest(typed);
    if known_wrong(&digest) {
        return Err(wrong(format!(
            "wrong {name}; {} tries left",
            facts.left(code)
        )));
    }
    check_derivation(tx).map_err(|e| refused(&e))?;
    let Err(err) = send(tx, secret) else {
        return Ok(facts);
    };
    forget();
    let openpgp_card::Error::CardStatus(status) = err else {
        return Err(refused(&err));
    };
    // The counter is read rather than taken from the answer: not every
    // card gives it there.
    let left = match read_pin_facts(tx, serial) {
        Ok(facts) => Some(facts.left(code)),
        Err(_) => match status {
            StatusBytes::PasswordNotChecked(left) => Some(left),
            StatusBytes::AuthenticationMethodBlocked => Some(0),
            _ => None,
        },
    };
    let cost_a_try = left.is_none_or(|left| left < facts.left(code));
    if !cost_a_try
        && !matches!(
            status,
            StatusBytes::PasswordNotChecked(_) | StatusBytes::SecurityStatusNotSatisfied
        )
    {
        // Such as a new PIN that the card does not take.
        return Err(refused(&openpgp_card::Error::CardStatus(status)));
    }
    if code == GfrCardCode::Pin {
        let mut refused = refused_pins();
        let refused = refused.entry(serial.ident()).or_default();
        refused.count += 1;
        refused.pins.insert(digest, refused.count);
    }
    Err(match left {
        Some(0) => blocked(serial, code),
        Some(1) => wrong(format!(
            "wrong {name}; one more wrong {name} blocks the smart card"
        )),
        Some(left) => wrong(format!("wrong {name}; {left} tries left")),
        None => wrong(format!("the smart card did not accept the {name}")),
    })
}

/// A key whose secret is on a smart card.
pub(crate) struct CardKey {
    channel: i32,
    serial: CardSerial,
    /// The key itself, as a primary one even if it is a subkey: both have the
    /// same numbers and fingerprint.
    public: PublicKey,
    /// Why the last operation failed. rPGP passes on only a text, and wraps it
    /// on the way, so the status is taken from here.
    failure: Mutex<Option<CardFailure>>,
    /// How many PINs the card had refused when this key got its own.
    refused_before: AtomicU64,
}

impl std::fmt::Debug for CardKey {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        write!(
            f,
            "CardKey {} on {}",
            self.fingerprint(),
            self.serial.ident()
        )
    }
}

impl CardKey {
    /// The key `key`, whose secret is on the card `serial`.
    pub(crate) fn new(
        channel: i32,
        serial: CardSerial,
        key: &impl KeyDetails,
    ) -> pgp::errors::Result<Self> {
        Ok(Self {
            channel,
            serial,
            public: PublicKey::new(
                key.version(),
                key.algorithm(),
                key.created_at(),
                key.legacy_v3_expiration_days(),
                key.public_params().clone(),
            )?,
            failure: Mutex::new(None),
            refused_before: AtomicU64::new(0),
        })
    }

    /// Why the last operation with this key failed, once.
    pub(crate) fn take_failure(&self) -> Option<CardFailure> {
        self.failure.lock().take()
    }

    pub(crate) fn serial(&self) -> &CardSerial {
        &self.serial
    }

    /// The PIN for `slot`, from the cache or the user, before the card is
    /// needed. Nothing is asked when cards may not be used, or when the card is
    /// there and its PIN is blocked or it does not hold this key.
    pub(crate) fn pin(
        &self,
        slot: KeyType,
        fetch_cb: Option<GfrPasswordFetchCb>,
    ) -> Result<Password, GfrStatus> {
        let mut session = CardSession::begin(self.channel).map_err(|e| e.report())?;
        // Such as by the user, who gave up on the card for the file before.
        if is_cancelled(self.channel) {
            return Err(GfrStatus::ErrorCanceled);
        }
        let refused_before = refused_pins()
            .get(&self.serial.ident())
            .map_or(0, |pin| pin.count);
        self.refused_before.store(refused_before, Ordering::Relaxed);
        let for_each = |facts: Option<PinFacts>| {
            slot == KeyType::Signing && facts.is_some_and(|facts| facts.each_signature)
        };
        if !for_each(known_pin_facts(&self.serial))
            && let Some(pin) = PASSWORD_CACHE.get(&self.cache_key())
        {
            return Ok(password_from_zeroizing_bytes(pin));
        }

        // A card that is there already can tell how many tries are left, and
        // whether it is worth asking at all.
        let (facts, tries_left) = match session.find(&self.serial) {
            Ok(mut open) => {
                let facts = open
                    .with(|tx| {
                        self.check_slot(tx, slot)?;
                        read_pin_facts(tx, &self.serial).map_err(|e| refused(&e))
                    })
                    .map_err(|e| e.report())?;
                if facts.left(GfrCardCode::Pin) == 0 {
                    return Err(blocked(&self.serial, GfrCardCode::Pin).report());
                }
                (Some(facts), Some(facts.left(GfrCardCode::Pin)))
            }
            Err(e) if matches!(e.status, GfrStatus::ErrorNoCard | GfrStatus::ErrorWrongCard) => {
                let facts = known_pin_facts(&self.serial);
                let tries_left = facts.map(|facts| facts.left(GfrCardCode::Pin));
                (facts, tries_left.filter(|left| *left > 0))
            }
            Err(e) => return Err(e.report()),
        };
        drop(session);

        let pin = fetch_secret(
            self.channel,
            PassphraseStateInternal {
                fpr: self.fingerprint().to_string(),
                info: String::new(),
                retry: false,
                ask_for_new: false,
                should_confirm: false,
            },
            Some(CardPinRequest {
                serial: self.serial.ident(),
                tries_left,
                each_signature: for_each(facts),
                code: GfrCardCode::Pin,
            }),
            fetch_cb,
        )?;
        Ok(password_from_zeroizing_bytes(pin))
    }

    /// The PIN is the card's, not the key's: one entry serves every key on it.
    fn cache_key(&self) -> PasswordCacheKey {
        PasswordCacheKey {
            scope: channel_scope(self.channel),
            fpr: cache_name(&self.serial),
            info: String::new(),
        }
    }

    /// Refuse a card whose `slot` holds another key: after a reset or a new
    /// key on the card, the stub still names it.
    fn check_slot(&self, tx: &mut Card<Transaction<'_>>, slot: KeyType) -> Result<(), CardFailure> {
        let held = tx.fingerprint(slot).map_err(|e| refused(&e))?;
        if held.is_some_and(|fpr| fpr.as_bytes() == self.fingerprint().as_bytes()) {
            return Ok(());
        }
        Err(CardFailure::new(
            GfrStatus::ErrorWrongCard,
            format!(
                "smart card {} does not hold key {}",
                self.serial.ident(),
                self.fingerprint()
            ),
        ))
    }

    /// Whether the card refused `pin` since this key got it.
    fn refused_meanwhile(&self, digest: &[u8; 32]) -> bool {
        refused_pins()
            .get(&self.serial.ident())
            .and_then(|refused| refused.pins.get(digest).copied())
            .is_some_and(|at| at > self.refused_before.load(Ordering::Relaxed))
    }

    /// Show the card `pin`, and keep it if it is right. One that the card
    /// refused before is not sent again.
    fn verify(
        &self,
        tx: &mut Card<Transaction<'_>>,
        slot: KeyType,
        pin: &Password,
    ) -> Result<(), CardFailure> {
        let known_wrong = |digest: &[u8; 32]| self.refused_meanwhile(digest);
        let facts = show_code(
            tx,
            &self.serial,
            GfrCardCode::Pin,
            &pin.read(),
            known_wrong,
            |tx, pin| match slot {
                KeyType::Signing => tx.verify_user_signing_pin(pin),
                _ => tx.verify_user_pin(pin),
            },
        )?;
        if !(slot == KeyType::Signing && facts.each_signature) {
            PASSWORD_CACHE.put(self.cache_key(), pin.read().to_vec());
        }
        Ok(())
    }

    /// Get the card, show it `pin` and run `operate` on it. A failure of the
    /// card itself is kept for [`CardKey::take_failure`]. The inner error is
    /// the card's answer to this one input.
    fn run<R>(
        &self,
        slot: KeyType,
        pin: &Password,
        operate: impl FnOnce(&mut Card<Transaction<'_>>) -> Result<R, openpgp_card::Error>,
    ) -> Result<Result<R, CardFailure>, CardFailure> {
        let result = (|| {
            let mut session = CardSession::begin(self.channel)?;
            let mut open = session.wait_for(&self.serial)?;
            session.show(GfrCardPrompt::Working, Some(&self.serial));
            let link = open.link.clone();
            open.with(|tx| {
                self.check_slot(tx, slot)?;
                // Asked before the PIN is shown: openpgp-card 0.8 forgets what
                // it read about the card with every PIN, and panics if the
                // card is gone when it reads that again.
                let touch = touch_required(tx, slot);
                self.verify(tx, slot, pin)?;
                if touch {
                    session.show(GfrCardPrompt::Touch, Some(&self.serial));
                }
                match operate(tx) {
                    Ok(done) => Ok(Ok(done)),
                    Err(openpgp_card::Error::CardStatus(
                        StatusBytes::SecurityStatusNotSatisfied
                        | StatusBytes::ConditionOfUseNotSatisfied,
                    )) if touch => Err(CardFailure::new(
                        GfrStatus::ErrorCardFailed,
                        "the smart card was not touched in time",
                    )),
                    // The card itself is fine only if the connection is.
                    Err(e) if link.failure().is_none() => Ok(Err(refused(&e))),
                    Err(e) => Err(refused(&e)),
                }
            })
        })();
        *self.failure.lock() = result.as_ref().err().cloned();
        result
    }

    /// Keep `failure` and give rPGP its text.
    fn fail(&self, failure: CardFailure) -> pgp::errors::Error {
        let text = failure.detail.clone();
        *self.failure.lock() = Some(failure);
        text.into()
    }

    /// Whether `signature` is this key's over `digest`.
    fn verifies(&self, hash: HashAlgorithm, digest: &[u8], signature: &SignatureBytes) -> bool {
        self.public.verify(hash, digest, signature).is_ok()
    }

    /// The size in bytes of the ECDSA key's field: a longer digest is cut to
    /// it (FIPS 186-5, section 6.4.1), which some cards leave to the caller.
    fn ecdsa_size(&self) -> Option<usize> {
        match self.public_params() {
            PublicParams::ECDSA(params) => params.field_size(),
            _ => None,
        }
    }
}

/// Fail if it cannot be told whether the card wants its PIN derived.
///
/// openpgp-card 0.8 takes any trouble with that question for a no, and shows
/// the plain PIN: a wrong one, which costs a try.
fn check_derivation(tx: &mut Card<Transaction<'_>>) -> Result<(), openpgp_card::Error> {
    use openpgp_card::Error;
    if !tx.extended_capabilities()?.kdf_do() {
        return Ok(());
    }
    match tx.card().kdf_do() {
        // The library's own look, which it keeps for the PIN.
        Ok(_) => tx.kdf_do().map(|_| ()),
        // Never set up. Some cards say so with an empty answer.
        Err(
            Error::ParseError(_)
            | Error::CardStatus(
                StatusBytes::ReferencedDataNotFound | StatusBytes::FileOrApplicationNotFound,
            ),
        ) => Ok(()),
        Err(e) => Err(e),
    }
}

/// Why a key with `params` cannot be used on a card, if it cannot.
pub(crate) fn unsupported_reason(version: KeyVersion, params: &PublicParams) -> Option<String> {
    if version != KeyVersion::V4 {
        return Some("smart cards hold only version 4 keys".to_string());
    }
    let usable = match params {
        PublicParams::RSA(_) => true,
        PublicParams::EdDSALegacy(key) => matches!(key, EddsaLegacyPublicParams::Ed25519 { .. }),
        PublicParams::ECDSA(key) => key.is_supported(),
        PublicParams::ECDH(key) => ecdh_curve(key).is_some(),
        _ => false,
    };
    (!usable).then(|| "this engine cannot use this key type on a smart card".to_string())
}

/// The curve of `key`, if a card and this engine share it. rPGP reads
/// Brainpool P-512, but does not compute on it.
fn ecdh_curve(key: &EcdhPublicParams) -> Option<ECCCurve> {
    let curve = key.curve_params.curve();
    (key.is_supported() && curve != ECCCurve::BrainpoolP512r1).then_some(curve)
}

/// The shared secret, the x coordinate, in a card's answer: alone, or in the
/// whole point, which some cards give.
fn shared_x(answer: &[u8], size: usize) -> Option<&[u8]> {
    let x = match answer {
        [0x04, point @ ..] if point.len() == 2 * size => &point[..size],
        [0x40, x @ ..] if x.len() == size => x,
        x if x.len() == size => x,
        _ => return None,
    };
    // A point of small order gives zero, whatever the secret is.
    x.iter().any(|byte| *byte != 0).then_some(x)
}

/// The session key in what a PKESK decrypted to: for a v3 packet its cipher,
/// key and checksum, for a v6 one its key and checksum.
fn plain_session_key(decrypted: &[u8], typ: EskType) -> Option<PlainSessionKey> {
    let (sym_alg, rest) = match typ {
        EskType::V3_4 => {
            let (alg, rest) = decrypted.split_first()?;
            (Some(SymmetricKeyAlgorithm::from(*alg)), rest)
        }
        EskType::V6 => (None, decrypted),
    };
    let (key, sum) = rest.split_last_chunk::<2>()?;
    let fits = match sym_alg {
        Some(SymmetricKeyAlgorithm::Plaintext) => false,
        Some(alg) => alg.key_size() > 0 && alg.key_size() == key.len(),
        None => matches!(key.len(), 16 | 24 | 32),
    };
    if !fits || checksum::simple(*sum, key).is_err() {
        return None;
    }
    Some(match sym_alg {
        Some(sym_alg) => PlainSessionKey::V3_4 {
            key: key.into(),
            sym_alg,
        },
        None => PlainSessionKey::V6 { key: key.into() },
    })
}

/// The error for a packet that this key does not open.
fn unopened(why: &str) -> pgp::errors::Error {
    why.to_string().into()
}

impl KeyDetails for CardKey {
    fn version(&self) -> KeyVersion {
        self.public.version()
    }

    fn fingerprint(&self) -> Fingerprint {
        self.public.fingerprint()
    }

    fn legacy_key_id(&self) -> KeyId {
        self.public.legacy_key_id()
    }

    fn algorithm(&self) -> PublicKeyAlgorithm {
        self.public.algorithm()
    }

    fn created_at(&self) -> Timestamp {
        self.public.created_at()
    }

    fn legacy_v3_expiration_days(&self) -> Option<u16> {
        self.public.legacy_v3_expiration_days()
    }

    fn public_params(&self) -> &PublicParams {
        self.public.public_params()
    }
}

impl SigningKey for CardKey {
    fn sign(
        &self,
        pin: &Password,
        hash: HashAlgorithm,
        digest: &[u8],
    ) -> pgp::errors::Result<SignatureBytes> {
        let failed = |detail: &str| {
            self.fail(CardFailure::new(
                GfrStatus::ErrorUnsupportedAlgorithm,
                detail,
            ))
        };
        let (algo, digest) = match self.public_params() {
            PublicParams::RSA(_) => {
                let hash = match hash {
                    HashAlgorithm::Sha256 => HashAlgo::SHA256,
                    HashAlgorithm::Sha384 => HashAlgo::SHA384,
                    HashAlgorithm::Sha512 => HashAlgo::SHA512,
                    _ => return Err(failed("the smart card cannot sign with this hash")),
                };
                (SigningAlgo::RSA(hash), digest)
            }
            PublicParams::EdDSALegacy(_) => (SigningAlgo::ECC, digest),
            _ => match self.ecdsa_size() {
                Some(size) => (SigningAlgo::ECC, &digest[..digest.len().min(size)]),
                None => return Err(failed("this engine cannot sign with this key on a card")),
            },
        };
        let signature = self
            .run(KeyType::Signing, pin, |tx| {
                tx.card().signature_for_hash(algo, digest)
            })
            .and_then(|signature| signature)
            .map_err(|e| self.fail(e))?;

        let halves = |size: usize| {
            (signature.len() == 2 * size).then(|| {
                let (r, s) = signature.split_at(size);
                vec![Mpi::from_slice(r), Mpi::from_slice(s)]
            })
        };
        let mpis = match self.public_params() {
            PublicParams::RSA(key) => (!signature.is_empty() && signature.len() <= key.key.size())
                .then(|| vec![Mpi::from_slice(&signature)]),
            PublicParams::EdDSALegacy(_) => halves(32),
            _ => self.ecdsa_size().and_then(halves),
        };
        // A card that is not well connected or faulty can give a wrong one,
        // which nobody would notice before the signature is verified.
        mpis.map(SignatureBytes::Mpis)
            .filter(|made| self.verifies(hash, digest, made))
            .ok_or_else(|| {
                self.fail(CardFailure::new(
                    GfrStatus::ErrorCardFailed,
                    "the smart card did not give a valid signature",
                ))
            })
    }

    fn hash_alg(&self) -> HashAlgorithm {
        self.public_params().hash_alg()
    }
}

impl DecryptionKey for CardKey {
    /// The outer error says the card cannot be used, the inner one that this
    /// packet does not open.
    fn decrypt(
        &self,
        pin: &Password,
        values: &PkeskBytes,
        typ: EskType,
    ) -> pgp::errors::Result<pgp::errors::Result<PlainSessionKey>> {
        let decrypted: Zeroizing<Vec<u8>> = match (self.public_params(), values) {
            (PublicParams::RSA(key), PkeskBytes::Rsa { mpi }) => {
                // An MPI drops leading zeros, which the card wants back.
                let size = key.key.size();
                let Some(missing) = size.checked_sub(mpi.len()) else {
                    return Ok(Err(unopened("the packet is longer than the RSA key")));
                };
                let mut ciphertext = vec![0u8; missing];
                ciphertext.extend_from_slice(mpi.as_ref());
                match self
                    .run(KeyType::Decryption, pin, |tx| {
                        tx.card().decipher(Cryptogram::RSA(&ciphertext))
                    })
                    .map_err(|e| self.fail(e))?
                {
                    Ok(decrypted) => decrypted.into(),
                    Err(e) => return Ok(Err(e.detail.into())),
                }
            }
            (
                PublicParams::ECDH(key),
                PkeskBytes::Ecdh {
                    public_point,
                    encrypted_session_key,
                },
            ) => {
                let Some(curve) = ecdh_curve(key) else {
                    return Ok(Err(unopened("this engine cannot decrypt on this curve")));
                };
                let size = curve.secret_key_length();
                let x25519 = curve == ECCCurve::Curve25519Legacy;
                let point = match public_point.as_ref() {
                    [0x40, x @ ..] if x25519 && x.len() == size => x,
                    point @ [0x04, xy @ ..] if !x25519 && xy.len() == 2 * size => point,
                    _ => return Ok(Err(unopened("the packet's public point is malformed"))),
                };
                let answer = match self
                    .run(KeyType::Decryption, pin, |tx| {
                        tx.card().decipher(Cryptogram::ECDH(point))
                    })
                    .map_err(|e| self.fail(e))?
                {
                    Ok(answer) => Zeroizing::new(answer),
                    Err(e) => return Ok(Err(e.detail.into())),
                };
                let Some(shared) = shared_x(&answer, size) else {
                    return Ok(Err(unopened("the smart card gave no shared secret")));
                };
                match pgp::crypto::ecdh::derive_session_key(
                    shared,
                    encrypted_session_key,
                    encrypted_session_key.len(),
                    curve,
                    key.hash,
                    key.alg_sym,
                    self.fingerprint().as_bytes(),
                ) {
                    Ok(decrypted) => decrypted,
                    Err(e) => return Ok(Err(e)),
                }
            }
            _ => return Ok(Err(unopened("the packet is not for this key type"))),
        };
        Ok(plain_session_key(&decrypted, typ)
            .ok_or_else(|| unopened("the packet does not hold a session key")))
    }
}
