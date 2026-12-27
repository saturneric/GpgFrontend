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

use std::ffi::c_char;

use pgp::{
    composed::{DecryptionOptions, PlainSessionKey, TheRing, decrypt_session_key_with_password},
    crypto::sym::SymmetricKeyAlgorithm,
    types::{DecryptionKey, EskType, PkeskVersion, Seipdv1ReadMode, SkeskVersion},
};
use zeroize::Zeroizing;

use crate::{
    card::CardSerial, host::gfc_secure_free_cstr, utils::password_from_zeroizing_bytes,
};

use super::*;

/// The largest SEIPD v1 payload an in-memory decryption accepts: rPGP's own
/// `CheckFirst` default, which buffers the whole payload to authenticate it
/// before releasing a byte. File and archive decryption never use this limit.
pub(crate) const IN_MEMORY_SEIPDV1_LIMIT: usize = 1024 * 1024 * 1024;

/// For staged (file/archive) output, how many bytes of decompressed plaintext
/// one byte of ciphertext may expand to before the stream is treated as a
/// compression bomb. Real data, even all-zero disk images under ZLIB (~1032:1),
/// stays far below it; a bomb is stopped long before it fills a disk.
const STAGED_DECOMPRESSION_RATIO: u64 = super::DECOMPRESSION_RATIO;

/// Where decrypted plaintext goes. Callers choose this, never a raw rPGP read
/// mode, so SEIPD v1 `Streaming` (plaintext released before the MDC check) can
/// only be selected together with a stage that is discarded on error.
enum Sink {
    /// Collected in memory and returned only on success. SEIPD v1 is read in
    /// `CheckFirst` mode, authenticated before any plaintext is released, up
    /// to `seipdv1_limit` bytes. Decompressed output is bounded by
    /// [`in_memory_decompression_cap`] of the ciphertext length.
    Memory {
        seipdv1_limit: usize,
        ciphertext_len: u64,
    },
    /// Written to a stage ([`StagedFile`] or an anonymous temp file) that the
    /// caller commits only on `Ok`. SEIPD v1 is streamed with no size limit;
    /// decompressed output is bounded by [`STAGED_DECOMPRESSION_RATIO`] times
    /// the ciphertext length, but never below [`MAX_DECOMPRESSED_OUTPUT_BYTES`].
    Staged { ciphertext_len: u64 },
}

impl Sink {
    fn seipdv1_mode(&self) -> Seipdv1ReadMode {
        match self {
            Sink::Memory { seipdv1_limit, .. } => Seipdv1ReadMode::CheckFirst {
                max_message_size: *seipdv1_limit,
            },
            Sink::Staged { .. } => Seipdv1ReadMode::Streaming,
        }
    }

    fn decompression_cap(&self) -> u64 {
        match self {
            Sink::Memory { ciphertext_len, .. } => in_memory_decompression_cap(*ciphertext_len),
            Sink::Staged { ciphertext_len } => staged_decompression_cap(*ciphertext_len),
        }
    }
}

/// How far the decompressed content of a staged message of `input_len` bytes
/// may grow (see [`Sink::Staged`]).
pub(super) fn staged_decompression_cap(input_len: u64) -> u64 {
    MAX_DECOMPRESSED_OUTPUT_BYTES.max(input_len.saturating_mul(STAGED_DECOMPRESSION_RATIO))
}

/// The in-memory sink every buffer API uses, for a ciphertext of
/// `ciphertext_len` bytes.
fn memory_sink(ciphertext_len: usize) -> Sink {
    Sink::Memory {
        seipdv1_limit: IN_MEMORY_SEIPDV1_LIMIT,
        ciphertext_len: ciphertext_len as u64,
    }
}

/// Records whether a write failed, so a full disk is reported as an output
/// error rather than as a corrupt message.
struct TrackedWriter<W> {
    inner: W,
    failed: bool,
}

impl<W: Write> Write for TrackedWriter<W> {
    fn write(&mut self, buf: &[u8]) -> std::io::Result<usize> {
        self.inner.write(buf).inspect_err(|_| self.failed = true)
    }

    fn flush(&mut self) -> std::io::Result<()> {
        self.inner.flush().inspect_err(|_| self.failed = true)
    }
}

use crate::err::{IntegrityFailure, io_payload_failure, payload_failure};

/// Inspect the ESK (Encrypted Session Key) packets of a parsed message.
///
/// Returns `(has_pkesk, has_skesk, recipients)` where `has_pkesk` indicates
/// public-key session keys are present and `has_skesk` indicates symmetric
/// (password-based) session keys. No decryption is performed.
fn analyze_encrypted_envelope(
    parsed_message: &Message,
) -> Result<(bool, bool, Vec<RecipientResultInternal>), GfrStatus> {
    let mut has_pkesk = false;
    let mut has_skesk = false;
    let mut recipients = Vec::new();

    if let Message::Encrypted { esk, edata, .. } = parsed_message {
        // RFC 9580 §5.7 / §13.7: the legacy Symmetrically Encrypted Data packet
        // (SED, Tag 9) has no integrity protection and is malleable. rPGP's
        // high-level `Message::decrypt` opts into legacy SED handling
        // (`DecryptionOptions::enable_legacy`), so we must reject it here —
        // before any decrypt call — to guarantee that unauthenticated plaintext
        // is never released to the caller. A refusal by policy: the packet is
        // well-formed, so it is neither invalid data nor a failed check.
        if edata.tag().into_gfr()? == Tag::SymEncryptedData {
            set_last_error(
                "refusing to decrypt a legacy Symmetrically Encrypted Data packet: it is not \
                 integrity-protected and is malleable (RFC 9580 §13.7)",
            );
            return Err(GfrStatus::ErrorUnsupportedFeature);
        }

        for e in esk {
            match e {
                Esk::PublicKeyEncryptedSessionKey(pkesk) => {
                    has_pkesk = true;

                    // v3 PKESK identifies the recipient by its 8-byte key ID;
                    // v6 PKESK identifies it by full fingerprint (`pkesk.id()`
                    // errors for v6, so fall back to `pkesk.fingerprint()`).
                    // Either form resolves a secret key on the C++ side, which
                    // looks up by key-id OR fingerprint. A hidden recipient is
                    // listed by the wildcard key ID, a v6 one too (it carries
                    // no fingerprint): then the host offers every key that may
                    // decrypt. Left out, a v6 message to a hidden recipient
                    // (gfpipe -R on a v6 key) was never tried with any key.
                    let recipient_id = crate::crypto::pkesk_recipient_id(pkesk);

                    if let Some(key_id) = recipient_id {
                        let algo = pkesk
                            .algorithm()
                            .map(algo_to_string_simple)
                            .unwrap_or_default();

                        recipients.push(RecipientResultInternal {
                            key_id,
                            pub_algo: algo,
                            status: GfrRecipientStatus::NoKey,
                        });
                    }
                }
                Esk::SymKeyEncryptedSessionKey(_) => {
                    has_skesk = true;
                }
            }
        }

        return Ok((has_pkesk, has_skesk, recipients));
    }

    set_last_error("message has no encrypted session-key packet (not an encrypted message)");
    Err(GfrStatus::ErrorInvalidData)
}

/// The most session keys a password is tried with on one message's payload.
/// A wrong password opens a v4 packet by chance only once or twice in a
/// hundred, so more keys than this mean a message built to multiply the
/// work of reading its payload, not one a sender made.
const MAX_PASSWORD_KEYS: usize = 8;

/// The session keys a password yields from a message's password packets
/// (SKESK), one at a time and most telling first (see [`skesk_session_key`]),
/// so that the payload's own integrity check can decide between them.
///
/// A packet's key is derived only once the keys before it have failed on the
/// payload, so a message the first key opens costs no more S2K work than
/// before. A key already handed out is skipped, and no more than
/// [`MAX_PASSWORD_KEYS`] are handed out.
struct PasswordKeys {
    password: pgp::types::Password,
    skesks: Vec<pgp::packet::SymKeyEncryptedSessionKey>,
    /// The packet to try next.
    next: usize,
    /// The keys handed out so far.
    tried: Vec<PlainSessionKey>,
    /// Why the packets tried so far yielded no key.
    last_err: Option<pgp::errors::Error>,
    weak_s2k: bool,
    beyond_reach: Option<u64>,
}

impl PasswordKeys {
    /// The next key the password yields, and whether its packet confirms the
    /// password. `None` when no further packet yields a new key, or the bound
    /// is reached.
    fn next_key(&mut self) -> Option<(PlainSessionKey, bool)> {
        if self.tried.len() >= MAX_PASSWORD_KEYS {
            return None;
        }
        while let Some(skesk) = self.skesks.get(self.next) {
            self.next += 1;
            // RFC 9580 §9.5: "MUST NOT decrypt a secret using MD5, SHA-1, or
            // RIPEMD-160 as a hash function in an S2K KDF in a version 6 (or
            // later) packet". rPGP refuses it too, but its error would read
            // as a wrong password.
            if skesk.version() == SkeskVersion::V6 && skesk.s2k().is_some_and(s2k_hash_is_weak) {
                self.weak_s2k = true;
                continue;
            }
            if let Some(mib) = skesk.s2k().and_then(argon2_beyond_reach) {
                self.beyond_reach = Some(mib);
                continue;
            }
            // v5 is GnuPG's pre-standard AEAD draft, which rPGP only reads on
            // request; a plaintext "session key" is forbidden outright.
            if skesk.version() == SkeskVersion::V5
                || !matches!(skesk.sym_algorithm(), Some(alg) if alg != SymmetricKeyAlgorithm::Plaintext)
            {
                continue;
            }
            match decrypt_session_key_with_password(skesk, &self.password) {
                Ok(key) if self.tried.contains(&key) => {}
                Ok(key) => {
                    self.tried.push(key.clone());
                    return Some((key, skesk.version() == SkeskVersion::V6));
                }
                Err(e) => self.last_err = Some(e),
            }
        }
        None
    }
}

/// Recover the session key from the password-protected session-key packets
/// (SKESK) with a passphrase from the user.
///
/// Always bypasses the password cache and always asks for a new password
/// (`ask_for_new: true`) because symmetric encryption has no fingerprint to
/// key the cache on, so a stale cache entry would silently fail.
///
/// The flag is true when the packet that yielded the key confirms the
/// password: a v6 SKESK is AEAD-protected, while a v4 one either has no
/// encrypted session key (any password derives "a" key) or no check at all.
/// Packets are tried most telling first (see the sort), so a v4 packet with
/// an encrypted session key still yields a wrong key for a wrong password
/// once or twice in a hundred tries (the octet and length check passes by
/// chance), but one without never shadows another packet. The password's
/// further keys come with it, for the caller to try when the payload fails
/// under an unconfirmed one.
fn skesk_session_key(
    channel: i32,
    esks: &[Esk],
    fetch_pwd_cb: Option<GfrPasswordFetchCb>,
) -> Result<(PlainSessionKey, bool, PasswordKeys), GfrStatus> {
    // No password is asked for when no password packet could be opened here.
    let reach: Vec<Option<u64>> = esks
        .iter()
        .filter_map(|esk| match esk {
            Esk::SymKeyEncryptedSessionKey(skesk) => {
                Some(skesk.s2k().and_then(argon2_beyond_reach))
            }
            _ => None,
        })
        .collect();
    if !reach.is_empty() && reach.iter().all(Option::is_some) {
        let mib = reach.into_iter().flatten().max().unwrap_or_default();
        set_last_error(&argon2_beyond_reach_message("the password packet", mib));
        return Err(GfrStatus::ErrorDecryptionFailed);
    }

    let password = fetch_password_with_cache(
        Some(&PASSWORD_CACHE),
        PasswordCachePolicy::Bypass,
        channel,
        PassphraseStateInternal {
            fpr: String::new(),
            info: "Symmetric Decryption".to_string(),
            retry: false,
            ask_for_new: true, // For symmetric decryption, we always want to ask for a new password and bypass cache to avoid false hits
            should_confirm: false,
        },
        fetch_pwd_cb,
    )?;

    if password.is_empty() {
        set_last_error("no password given");
        return Err(GfrStatus::ErrorBadPassphrase);
    }

    let msg_pw = password_from_zeroizing_bytes(password);

    // The payload is tried with the packets' keys in this order, so the
    // packets that can reject a wrong password go first: a v6 one checks it
    // with its AEAD tag, a v4 one with an encrypted session key at least by
    // the algorithm octet and key length it decrypts to. A v4 one without an
    // encrypted session key turns any password into "a" key, which must not
    // shadow a packet the password really opens. The sort is stable: ties
    // keep the message order.
    let mut skesks: Vec<pgp::packet::SymKeyEncryptedSessionKey> = esks
        .iter()
        .filter_map(|esk| match esk {
            Esk::SymKeyEncryptedSessionKey(skesk) => Some(skesk.clone()),
            _ => None,
        })
        .collect();
    skesks.sort_by_key(|skesk| match skesk.version() {
        SkeskVersion::V6 => 0,
        _ if skesk.encrypted_key().is_some_and(|key| !key.is_empty()) => 1,
        _ => 2,
    });
    let mut keys = PasswordKeys {
        password: msg_pw,
        skesks,
        next: 0,
        tried: Vec::new(),
        last_err: None,
        weak_s2k: false,
        beyond_reach: None,
    };
    if let Some((key, confirmed)) = keys.next_key() {
        return Ok((key, confirmed, keys));
    }
    match keys.last_err {
        // A v6 SKESK's AEAD tag, or the algorithm octet and key length a v4
        // one decrypts to, rejected the password. Said plainly: the detail
        // rPGP gives ("AEAD Decrypt", "Unsupported symmetric algorithm
        // Other(77)") describes what the wrong password decrypted to. A mixed
        // message still reports one uniform error (see the caller).
        Some(e) => {
            log::debug!("no password packet opened with this password: {e}");
            set_last_error("the password does not open this message");
            Err(GfrStatus::ErrorBadPassphrase)
        }
        None if keys.beyond_reach.is_some() => {
            let mib = keys.beyond_reach.unwrap_or_default();
            set_last_error(&argon2_beyond_reach_message("the password packet", mib));
            Err(GfrStatus::ErrorDecryptionFailed)
        }
        None if keys.weak_s2k => {
            set_last_error(
                "the password packet derives its key with MD5, SHA-1 or RIPEMD-160, which RFC 9580 §9.5 forbids in a version 6 packet",
            );
            Err(GfrStatus::ErrorDecryptionFailed)
        }
        None => {
            set_last_error("the message has no usable password-protected session-key packet");
            Err(GfrStatus::ErrorDecryptionFailed)
        }
    }
}

/// Recover the session key from the public-key session-key packets (PKESK)
/// with a secret key the host holds for one of `recipients`, prompting for a
/// key's passphrase when it is locked. Returns the session key and the
/// recipient identifier it matched.
///
/// Every distinct secret key the host holds for any recipient is tried, in
/// recipient order: a key that is locked with an unavailable passphrase, or
/// whose packet does not open, must not hide another key that works. A
/// cancelled prompt aborts at once. `payload` is the payload's cipher where
/// the message names it (see [`seipd_v2_cipher`]).
fn pkesk_session_key(
    channel: i32,
    esks: &[Esk],
    payload: Option<SymmetricKeyAlgorithm>,
    recipients: &[RecipientResultInternal],
    fetch_seckey_cb: Option<GfrSecretKeyFetchCb>,
    fetch_pwd_cb: Option<GfrPasswordFetchCb>,
    user_data: *mut c_void,
) -> Result<(PlainSessionKey, String, AcceptedCiphers), GfrStatus> {
    let mut tried: Vec<String> = Vec::new();
    // Keys with a part on a smart card, tried once no secret held here works.
    let mut on_card: Vec<(SignedSecretKey, &str)> = Vec::new();
    let mut failure = TellingFailure::default();

    if let Some(cb) = fetch_seckey_cb {
        for rec in recipients {
            let c_key_id = CString::new(rec.key_id.clone()).unwrap_or_default();
            let c_key_block = cb(c_key_id.as_ptr(), user_data);
            if c_key_block.is_null() {
                continue;
            }
            // Usually one key. For a hidden recipient (a key ID of zeros) the
            // host may hand over several in one block: each is tried, as gpg
            // tries every secret key it has.
            let skeys: Vec<SignedSecretKey> = unsafe { CStr::from_ptr(c_key_block) }
                .to_str()
                .ok()
                .and_then(|key_str| SignedSecretKey::from_string_many(key_str).ok())
                .map(|(keys, _)| keys.filter_map(Result::ok).collect())
                .unwrap_or_default();
            unsafe { gfc_secure_free_cstr(c_key_block as *mut c_char) };
            for skey in skeys {
                let fpr = skey.primary_key.fingerprint().to_string();
                if tried.contains(&fpr) {
                    continue;
                }
                tried.push(fpr);

                // A failure that sets no detail of its own must not take an
                // earlier key's.
                crate::err::clear_last_error();
                let has_card_part = !card_parts(&skey, esks).is_empty();
                match pkesk_session_key_with(
                    channel,
                    esks,
                    payload,
                    &skey,
                    &rec.key_id,
                    fetch_pwd_cb,
                ) {
                    Ok(session_key) => {
                        let accepted = crate::crypto::encrypt::accepted_ciphers(
                            &pgp::composed::SignedPublicKey::from(skey.clone()),
                        );
                        return Ok((session_key, rec.key_id.clone(), accepted));
                    }
                    Err(GfrStatus::ErrorCanceled) => return Err(GfrStatus::ErrorCanceled),
                    Err(status) => failure.note(status),
                }
                if has_card_part {
                    on_card.push((skey, &rec.key_id));
                }
            }
        }
    }

    if let Some((session_key, skey, key_id)) =
        card_session_key(channel, esks, payload, &on_card, fetch_pwd_cb, &mut failure)?
    {
        let accepted = crate::crypto::encrypt::accepted_ciphers(
            &pgp::composed::SignedPublicKey::from(skey.clone()),
        );
        return Ok((session_key, key_id.to_string(), accepted));
    }

    Err(match failure.0 {
        Some((status, detail)) => {
            set_last_error(&detail);
            status
        }
        None => {
            set_last_error("no available secret key matches any recipient of this message");
            GfrStatus::ErrorNoKey
        }
    })
}

/// The parts of `skey` that a packet among `esks` is for and whose secret is
/// on a smart card, each with its packet. A hidden recipient's packet is for
/// any key, so its algorithm must fit: a PIN is not asked for one that cannot
/// open.
fn card_parts<'a>(
    skey: &'a SignedSecretKey,
    esks: &'a [Esk],
) -> Vec<(
    SelectedKey<'a>,
    &'a pgp::packet::PublicKeyEncryptedSessionKey,
    EskType,
)> {
    let primary = std::iter::once(SelectedKey::Primary(&skey.primary_key))
        .filter(|_| crate::key::secret_component_may_decrypt(skey, None));
    let subkeys = skey
        .secret_subkeys
        .iter()
        .filter(|sub| crate::key::secret_component_may_decrypt(skey, Some(sub)))
        .map(|sub| SelectedKey::Sub(&sub.key));
    let parts: Vec<SelectedKey> = primary
        .chain(subkeys)
        .filter(|part| part.is_on_card())
        .collect();
    if parts.is_empty() {
        return Vec::new();
    }
    let mut found = Vec::new();
    for esk in esks {
        let Esk::PublicKeyEncryptedSessionKey(pkesk) = esk else {
            continue;
        };
        let typ = match pkesk.version() {
            PkeskVersion::V3 => EskType::V3_4,
            PkeskVersion::V6 => EskType::V6,
            _ => continue,
        };
        for part in &parts {
            if part.is_recipient(pkesk) {
                found.push((*part, pkesk, typ));
            }
        }
    }
    found
}

impl SelectedKey<'_> {
    fn is_on_card(&self) -> bool {
        let place = match self {
            SelectedKey::Primary(k) => secret_place(*k, k.secret_params()),
            SelectedKey::Sub(k) => secret_place(*k, k.secret_params()),
        };
        place == SecretPlace::Card
    }

    fn is_recipient(&self, pkesk: &pgp::packet::PublicKeyEncryptedSessionKey) -> bool {
        let named = match self {
            SelectedKey::Primary(k) => pkesk.match_identity(k.public_key()),
            SelectedKey::Sub(k) => pkesk.match_identity(k.public_key()),
        };
        named && pkesk.algorithm().is_ok_and(|alg| alg == self.algorithm())
    }
}

/// [`pkesk_session_key`] for the parts of the keys `on_card` that are on smart
/// cards: the session key, with the key that opened it. Failures go to
/// `failure`; those that end the search are the error.
fn card_session_key<'a>(
    channel: i32,
    esks: &[Esk],
    payload: Option<SymmetricKeyAlgorithm>,
    on_card: &'a [(SignedSecretKey, &'a str)],
    fetch_pwd_cb: Option<GfrPasswordFetchCb>,
    failure: &mut TellingFailure,
) -> Result<Option<(PlainSessionKey, &'a SignedSecretKey, &'a str)>, GfrStatus> {
    let mut chances = Vec::new();
    for (skey, key_id) in on_card {
        for (part, pkesk, typ) in card_parts(skey, esks) {
            if let Some(card) = part.card_key(channel) {
                chances.push((card, pkesk, typ, skey, *key_id));
            }
        }
    }
    let on = |serial: &CardSerial, cards: &[CardSerial]| cards.iter().any(|c| c.same_card(serial));
    // A card that is there goes before one that the user would have to fetch.
    if let Some((first, ..)) = chances.first()
        && !chances.iter().all(|(card, ..)| card.serial().same_card(first.serial()))
    {
        let present = crate::card::cards_present(channel);
        chances.sort_by_key(|(card, ..)| !on(card.serial(), &present));
    }

    let mut failed: Vec<CardSerial> = Vec::new();
    for (card, pkesk, typ, skey, key_id) in chances {
        if on(card.serial(), &failed) {
            continue;
        }
        crate::err::clear_last_error();
        match open_on_card(&card, pkesk, typ, payload, fetch_pwd_cb) {
            Ok(session_key) => return Ok(Some((session_key, skey, key_id))),
            // The user learns of a mistyped PIN before another is asked for.
            Err(status @ (GfrStatus::ErrorCanceled | GfrStatus::ErrorCardWrongPin)) => {
                return Err(status);
            }
            Err(status) => {
                failure.note(status);
                // Another packet would only fail again, unless the card just
                // does not hold this key.
                if crate::card::is_card_status(status) && status != GfrStatus::ErrorWrongCard {
                    failed.push(*card.serial());
                }
            }
        }
    }
    Ok(None)
}

/// Open `pkesk` with the key `card`.
fn open_on_card(
    card: &CardKey,
    pkesk: &pgp::packet::PublicKeyEncryptedSessionKey,
    typ: EskType,
    payload: Option<SymmetricKeyAlgorithm>,
    fetch_pwd_cb: Option<GfrPasswordFetchCb>,
) -> Result<PlainSessionKey, GfrStatus> {
    let failed = |status: GfrStatus, detail: &str| {
        set_last_error(detail);
        status
    };
    let values = pkesk
        .values()
        .map_err(|e| failed(GfrStatus::ErrorInvalidData, &e.to_string()))?;
    let pin = card.pin(KeyType::Decryption, fetch_pwd_cb)?;
    let session_key = card
        .decrypt(&pin, values, typ)
        .map_err(|e| {
            card.take_failure().map_or_else(
                || failed(GfrStatus::ErrorCardFailed, &e.to_string()),
                |failure| failure.report(),
            )
        })?
        .map_err(|e| failed(GfrStatus::ErrorDecryptionFailed, &e.to_string()))?;
    match session_key_problem(pkesk, &session_key, payload) {
        None => Ok(session_key),
        Some(problem) => Err(failed(GfrStatus::ErrorInvalidData, &problem)),
    }
}

/// The most telling failure so far, with the detail it set: a later key that
/// fails less tellingly sets its own detail, which must not show.
#[derive(Default)]
struct TellingFailure(Option<(GfrStatus, String)>);

impl TellingFailure {
    fn note(&mut self, status: GfrStatus) {
        if self
            .0
            .as_ref()
            .is_none_or(|(kept, _)| more_telling_failure(*kept, status))
        {
            self.0 = Some((status, crate::err::last_error()));
        }
    }
}

/// Whether the session-key failure `next` tells more than `kept`: a
/// passphrase problem (a wrong one, or none to be had) or one with the smart
/// card that holds the key over a packet that did
/// not open or a session key that was refused, over "no packet for this key".
/// Of two that tell as much, the first is kept, so the order the keys are
/// tried in cannot swap one for the other.
fn more_telling_failure(kept: GfrStatus, next: GfrStatus) -> bool {
    let rank = |status| match status {
        GfrStatus::ErrorBadPassphrase | GfrStatus::ErrorFetchPasswordFailed => 2,
        status if crate::card::is_card_status(status) => 2,
        GfrStatus::ErrorNoKey => 0,
        _ => 1,
    };
    rank(next) > rank(kept)
}

/// [`pkesk_session_key`] for one secret key `skey`, found for the recipient
/// identifier `matched_recipient_id`.
fn pkesk_session_key_with(
    channel: i32,
    esks: &[Esk],
    payload: Option<SymmetricKeyAlgorithm>,
    skey: &SignedSecretKey,
    matched_recipient_id: &str,
    fetch_pwd_cb: Option<GfrPasswordFetchCb>,
) -> Result<PlainSessionKey, GfrStatus> {
    // Check if unlocking is needed.
    let mut needs_password = false;
    let primary_id = skey.primary_key.legacy_key_id().to_string();
    let primary_fpr = skey.primary_key.fingerprint().to_string();
    // A recipient identifier matches a component by either its 8-byte key ID
    // (v3 PKESK) or its full fingerprint (v6 PKESK); the wildcard matches all.
    let id_matches = |rec: &str, key_id: &str, fpr: &str| {
        is_anonymous(rec) || rec.eq_ignore_ascii_case(key_id) || rec.eq_ignore_ascii_case(fpr)
    };
    let mut target_fpr_for_pwd = primary_fpr.clone();
    let mut target_params = skey.primary_key.secret_params();
    // A GnuPG stub (`gpg --export-secret-subkeys`) holds no secret: it is never
    // asked a passphrase nor tried, or an anonymous recipient would end on
    // the stub's failed unlock before the real subkey was tried.
    let held = |params: &SecretParams| !crate::key::is_gnu_stub(params);

    if id_matches(matched_recipient_id, &primary_id, &primary_fpr)
        && matches!(skey.primary_key.secret_params(), SecretParams::Encrypted(_))
        && held(skey.primary_key.secret_params())
    {
        needs_password = true;
    }

    if !needs_password {
        for subkey in &skey.secret_subkeys {
            let subkey_id = subkey.key.legacy_key_id().to_string();
            let subkey_fpr = subkey.key.fingerprint().to_string();
            if id_matches(matched_recipient_id, &subkey_id, &subkey_fpr)
                && matches!(subkey.key.secret_params(), SecretParams::Encrypted(_))
                && held(subkey.key.secret_params())
            {
                needs_password = true;
                target_fpr_for_pwd = subkey_fpr;
                target_params = subkey.key.secret_params();
                break;
            }
        }
    }

    if needs_password && let Some(mib) = secret_argon2_beyond_reach(target_params) {
        set_last_error(&argon2_beyond_reach_message(
            &format!("the secret key {target_fpr_for_pwd}"),
            mib,
        ));
        return Err(GfrStatus::ErrorDecryptionFailed);
    }

    let mut password = Zeroizing::new(Vec::<u8>::new());
    if needs_password {
        password = fetch_password_with_cache(
            Some(&PASSWORD_CACHE),
            PasswordCachePolicy::Default,
            channel,
            PassphraseStateInternal {
                fpr: target_fpr_for_pwd.clone(),
                info: "Decryption".to_string(),
                retry: false,
                ask_for_new: false,
                should_confirm: false,
            },
            fetch_pwd_cb,
        )?;
    } else {
        debug!("Target secret key is unlocked. Bypassing password callback.");
    }
    let pwd = password_from_zeroizing_bytes(password);

    // Try every PKESK addressed to a component of the key, as rPGP's own ring
    // would. The outer `Result` of `DecryptionKey::decrypt` is the unlock, the
    // inner one the session-key decryption.
    let mut last_err = None;
    let mut refused: Option<String> = None;
    let mut not_for_encryption: Option<String> = None;
    for esk in esks {
        let Esk::PublicKeyEncryptedSessionKey(pkesk) = esk else {
            continue;
        };
        let typ = match pkesk.version() {
            PkeskVersion::V3 => EskType::V3_4,
            PkeskVersion::V6 => EskType::V6,
            _ => continue,
        };
        let Ok(values) = pkesk.values() else {
            continue;
        };
        // RFC 9580 §5.2.3.29: a component whose self-signature does not
        // mark it for encryption is not used to decrypt, so a message
        // encrypted to a signing or authentication key is refused.
        let mut candidates: Vec<&dyn DecryptionKey> = Vec::new();
        if pkesk.match_identity(skey.primary_key.public_key())
            && held(skey.primary_key.secret_params())
        {
            if crate::key::secret_component_may_decrypt(skey, None) {
                candidates.push(&skey.primary_key);
            } else {
                not_for_encryption = Some(skey.primary_key.fingerprint().to_string());
            }
        }
        for subkey in &skey.secret_subkeys {
            if pkesk.match_identity(subkey.public_key()) && held(subkey.key.secret_params()) {
                if crate::key::secret_component_may_decrypt(skey, Some(subkey)) {
                    candidates.push(&subkey.key);
                } else {
                    not_for_encryption = Some(subkey.key.fingerprint().to_string());
                }
            }
        }
        for key in candidates {
            match key.decrypt(&pwd, values, typ) {
                Ok(Ok(session_key)) => match session_key_problem(pkesk, &session_key, payload) {
                    None => return Ok(session_key),
                    Some(problem) => refused = Some(problem),
                },
                Ok(Err(e)) => last_err = Some(e),
                Err(e) => {
                    if needs_password {
                        log::warn!(
                            "Unlocking failed. Evicting bad password for FPR: {}",
                            target_fpr_for_pwd
                        );
                        PASSWORD_CACHE.remove_by_fpr(&target_fpr_for_pwd);
                    }
                    set_last_error(&format!(
                        "the passphrase does not unlock the secret key: {e}"
                    ));
                    return Err(GfrStatus::ErrorBadPassphrase);
                }
            }
        }
    }

    if let Some(problem) = refused {
        set_last_error(&problem);
        return Err(GfrStatus::ErrorInvalidData);
    }
    match last_err {
        Some(e) => Err(e).record_err(GfrStatus::ErrorDecryptionFailed),
        None if not_for_encryption.is_some() => {
            set_last_error(&format!(
                "the message is encrypted to key {}, which is not marked for encryption",
                not_for_encryption.unwrap_or_default()
            ));
            Err(GfrStatus::ErrorNoKey)
        }
        None => {
            set_last_error("the secret key does not match any session-key packet of this message");
            Err(GfrStatus::ErrorNoKey)
        }
    }
}

/// Why the session key a PKESK yielded must not be used, if it must not.
///
/// A v6 PKESK names no cipher: its session key must fit `payload`, the cipher
/// the v2 SEIPD names. RSA decryption with a key the packet is not for yields
/// random data instead of an error, which a hidden recipient's packet can meet.
///
/// The cipher octet of a v3 PKESK is outside the key wrap for X25519, X448
/// and ML-KEM, so it is the sender's (or an attacker's) unauthenticated
/// choice: those packets "MUST" name AES-128, AES-192 or AES-256 (RFC 9580
/// §5.1.6, §5.1.7; RFC 9980 §4.3.1). And "a receiving implementation MUST
/// check if the length of the unwrapped symmetric key matches the symmetric
/// algorithm ID and abort if this is not the case" (RFC 9980 §4.3.1), which
/// holds for every v3 PKESK: ciphers such as Blowfish accept other lengths.
fn session_key_problem(
    pkesk: &pgp::packet::PublicKeyEncryptedSessionKey,
    session_key: &PlainSessionKey,
    payload: Option<SymmetricKeyAlgorithm>,
) -> Option<String> {
    use pgp::crypto::public_key::PublicKeyAlgorithm;
    let wrong_length = |key: &[u8], sym_alg: SymmetricKeyAlgorithm| {
        (key.len() != sym_alg.key_size()).then(|| {
            format!(
                "the session key is {} bytes, but {sym_alg:?} takes {}",
                key.len(),
                sym_alg.key_size()
            )
        })
    };
    let (sym_alg, key) = match session_key {
        PlainSessionKey::V3_4 { sym_alg, key } => (sym_alg, key),
        PlainSessionKey::V6 { key } => {
            return payload.and_then(|sym_alg| wrong_length(key.as_ref(), sym_alg));
        }
        _ => return None,
    };
    let aes_only = matches!(
        pkesk.algorithm(),
        Ok(PublicKeyAlgorithm::X25519
            | PublicKeyAlgorithm::X448
            | PublicKeyAlgorithm::MlKem768X25519
            | PublicKeyAlgorithm::MlKem1024X448)
    );
    let is_aes = matches!(
        sym_alg,
        SymmetricKeyAlgorithm::AES128
            | SymmetricKeyAlgorithm::AES192
            | SymmetricKeyAlgorithm::AES256
    );
    if aes_only && !is_aes {
        return Some(format!(
            "the session-key packet names {sym_alg:?}, but for this key type it must name AES"
        ));
    }
    wrong_length(key.as_ref(), *sym_alg)
}

/// The ciphers and ciphersuites a key accepts (see `accepted_ciphers`).
type AcceptedCiphers = (
    Vec<SymmetricKeyAlgorithm>,
    Vec<(SymmetricKeyAlgorithm, pgp::crypto::aead::AeadAlgorithm)>,
);

/// The cipher and AEAD mode a v2 SEIPD names for its payload. A v1 SEIPD
/// names its cipher only in the session key.
fn seipd_v2_cipher(
    parsed: &Message,
) -> Option<(SymmetricKeyAlgorithm, pgp::crypto::aead::AeadAlgorithm)> {
    use pgp::composed::Edata;
    use pgp::packet::{ProtectedDataConfig, SymEncryptedProtectedDataConfig};
    let Message::Encrypted {
        edata: Edata::SymEncryptedProtectedData { reader },
        ..
    } = parsed
    else {
        return None;
    };
    match reader.config() {
        ProtectedDataConfig::Seipd(SymEncryptedProtectedDataConfig::V2 {
            sym_alg, aead, ..
        }) => Some((*sym_alg, *aead)),
        _ => None,
    }
}

/// The cipher protecting `parsed`'s payload and, for a v2 SEIPD, its AEAD
/// mode. A v1 SEIPD names its cipher only in the session key.
fn payload_cipher(
    parsed: &Message,
    session_key: &PlainSessionKey,
) -> Option<(
    SymmetricKeyAlgorithm,
    Option<pgp::crypto::aead::AeadAlgorithm>,
)> {
    use pgp::composed::Edata;
    use pgp::packet::{ProtectedDataConfig, SymEncryptedProtectedDataConfig};
    if let Some((sym_alg, aead)) = seipd_v2_cipher(parsed) {
        return Some((sym_alg, Some(aead)));
    }
    let Message::Encrypted {
        edata: Edata::SymEncryptedProtectedData { reader },
        ..
    } = parsed
    else {
        return None;
    };
    match (reader.config(), session_key) {
        (
            ProtectedDataConfig::Seipd(SymEncryptedProtectedDataConfig::V1),
            PlainSessionKey::V3_4 { sym_alg, .. },
        ) => Some((*sym_alg, None)),
        _ => None,
    }
}

/// Why the payload's cipher deserves a warning, or empty. RFC 9580 §9.3: a
/// message in IDEA, TripleDES or CAST5 "SHOULD generate a deprecation
/// warning"; §12.2: one in a cipher the decrypting key does not prefer is
/// still decrypted, "but it MUST warn the keyholder". `accepted` is known
/// only for public-key decryption.
fn cipher_warnings(
    cipher: Option<(
        SymmetricKeyAlgorithm,
        Option<pgp::crypto::aead::AeadAlgorithm>,
    )>,
    accepted: Option<&AcceptedCiphers>,
) -> String {
    let Some((sym, aead)) = cipher else {
        return String::new();
    };
    let mut warnings = Vec::new();
    if matches!(
        sym,
        SymmetricKeyAlgorithm::IDEA
            | SymmetricKeyAlgorithm::TripleDES
            | SymmetricKeyAlgorithm::CAST5
    ) {
        warnings.push(format!(
            "the message is encrypted with {sym:?}, a deprecated cipher whose confidentiality is suspect (RFC 9580 §9.3)"
        ));
    }
    if let Some((symmetric, suites)) = accepted {
        let preferred = match aead {
            Some(mode) => suites.contains(&(sym, mode)),
            None => symmetric.contains(&sym),
        };
        if !preferred {
            warnings.push(format!(
                "the decrypting key does not list {sym:?}{} among its preferred ciphers (RFC 9580 §12.2)",
                aead.map(|m| format!("/{m:?}")).unwrap_or_default()
            ));
        }
    }
    warnings.join("; ")
}

/// The cipher and mode a passphrase packet says its message is protected
/// with, in the form of [`container_description`]: "AES256.EAX" for a v6
/// (or LibrePGP v5) SKESK, which names its AEAD mode, "AES128.CFB" for a v4
/// one, which protects a SEIPD v1. Known before the passphrase is tried.
pub(crate) fn skesk_container(skesk: &pgp::packet::SymKeyEncryptedSessionKey) -> String {
    use pgp::packet::SymKeyEncryptedSessionKey as Skesk;
    let cipher = skesk
        .sym_algorithm()
        .map(|alg| format!("{alg:?}").to_uppercase())
        .unwrap_or_default();
    let mode = match skesk {
        Skesk::V5 { aead, .. } | Skesk::V6 { aead, .. } => {
            format!("{:?}", pgp::crypto::aead::AeadAlgorithm::from(aead)).to_uppercase()
        }
        _ => "CFB".to_string(),
    };
    format!("{cipher}.{mode}")
}

/// The cipher and mode protecting `parsed`'s payload, in gpgme's
/// `symkey_algo` form: "AES256.OCB" for a SEIPD v2, "AES256.CFB" for a
/// SEIPD v1 (whose cipher only the session key names). Empty if unknown.
fn container_description(parsed: &Message, session_key: &PlainSessionKey) -> String {
    use pgp::composed::Edata;
    use pgp::packet::{ProtectedDataConfig, SymEncryptedProtectedDataConfig};
    let Message::Encrypted {
        edata: Edata::SymEncryptedProtectedData { reader },
        ..
    } = parsed
    else {
        return String::new();
    };
    let name = |alg: &SymmetricKeyAlgorithm| format!("{alg:?}").to_uppercase();
    match (reader.config(), session_key) {
        (
            ProtectedDataConfig::Seipd(SymEncryptedProtectedDataConfig::V2 {
                sym_alg, aead, ..
            }),
            _,
        ) => format!("{}.{}", name(sym_alg), format!("{aead:?}").to_uppercase()),
        (
            ProtectedDataConfig::Seipd(SymEncryptedProtectedDataConfig::V1),
            PlainSessionKey::V3_4 { sym_alg, .. },
        ) => format!("{}.CFB", name(sym_alg)),
        _ => String::new(),
    }
}

/// True if `s2k` hashes with MD5, SHA-1 or RIPEMD-160 (RFC 9580 §9.5).
fn s2k_hash_is_weak(s2k: &pgp::types::StringToKey) -> bool {
    use pgp::crypto::hash::HashAlgorithm;
    use pgp::types::StringToKey;
    match s2k {
        StringToKey::Simple { hash_alg }
        | StringToKey::Salted { hash_alg, .. }
        | StringToKey::IteratedAndSalted { hash_alg, .. } => matches!(
            hash_alg,
            HashAlgorithm::Md5 | HashAlgorithm::Sha1 | HashAlgorithm::Ripemd160
        ),
        _ => false,
    }
}

/// Whether `id` is the key ID a hidden recipient is listed by: the wildcard
/// key ID of a v3 PKESK (RFC 9580 §5.1.1), which a v6 one is listed by too
/// ([`crate::crypto::pkesk_recipient_id`]).
fn is_anonymous(id: &str) -> bool {
    id == "0000000000000000"
}

/// Decrypt and optionally verify a stream in a single pipeline.
///
/// Handles both symmetric (passphrase) and asymmetric (public-key) ciphertext
/// by inspecting the ESK packets first. Verification is performed only when
/// `fetch_pubkey_cb` is `Some` and the decrypted payload contains signatures;
/// passing `None` skips verification entirely without error.
///
/// Anonymous recipients (RFC 9580 §5.1.8): a v3 wildcard key ID and a v6
/// PKESK with no recipient are both listed as "0000000000000000" and handed
/// to the host's secret-key lookup like any other ID. The host may answer
/// with several keys in one block (the desktop gives every key that can
/// decrypt), and each is tried; with no key that opens it, the result is
/// `ErrorNoKey` unless the message also has a password packet.
///
/// `sink` decides how a SEIPD v1 payload is read and how far decompressed
/// output may grow (see [`Sink`]). Private on purpose: the public entry points
/// fix the sink, so streaming can only be paired with a stage.
///
/// When the session key came from a password packet that cannot confirm the
/// password and the payload fails, the payload is read again from the start
/// of `input` with each further key the password yields (see
/// [`PasswordKeys`]), and `output` is restaged before each try. When none
/// opens it, the first key's failure is reported: an integrity failure is as
/// likely a mistyped password as a modified message, so the status stays an
/// integrity failure (nothing is released), and the detail names both causes.
#[allow(clippy::too_many_arguments)]
fn decrypt_message_stream<R, W>(
    channel: i32,
    mut input: R,
    mut output: W,
    ascii_armor: bool,
    fetch_seckey_cb: Option<GfrSecretKeyFetchCb>,
    fetch_pwd_cb: Option<GfrPasswordFetchCb>,
    fetch_pubkey_cb: Option<GfrPublicKeyFetchCb>,
    user_data: *mut c_void,
    sink: Sink,
) -> Result<DecryptAndVerifyStreamResultInternal, GfrStatus>
where
    R: Read + Seek + Send + Sync + fmt::Debug,
    W: Restage + Send + Sync,
{
    let mut unconfirmed_password = false;
    let result = decrypt_message_stream_inner(
        channel,
        &mut input,
        &mut output,
        ascii_armor,
        fetch_seckey_cb,
        fetch_pwd_cb,
        fetch_pubkey_cb,
        user_data,
        &sink,
        &mut unconfirmed_password,
    );
    if unconfirmed_password && result.as_ref().err() == Some(&GfrStatus::ErrorDataCorrupted) {
        crate::err::append_last_error(UNCONFIRMED_PASSWORD_HINT);
    }
    result
}

/// Appended to the detail of data that failed its check when the password
/// that opened it could not be confirmed. gfpipe looks for it to report a
/// wrong password.
pub(crate) const UNCONFIRMED_PASSWORD_HINT: &str =
    " (or a wrong password: this message's password packet cannot confirm it)";

/// An output a decryption writes into that can be emptied again, so that a
/// payload tried with another session key starts from nothing. Everything
/// written so far is dropped (wiped where it is in memory); a file is
/// truncated, so it must be a stage the decryption started empty.
pub trait Restage: Write {
    fn restage(&mut self) -> std::io::Result<()>;
}

impl Restage for Vec<u8> {
    fn restage(&mut self) -> std::io::Result<()> {
        zeroize::Zeroize::zeroize(self);
        self.clear();
        Ok(())
    }
}

impl Restage for File {
    fn restage(&mut self) -> std::io::Result<()> {
        self.set_len(0)?;
        self.seek(SeekFrom::Start(0)).map(|_| ())
    }
}

impl<T: Restage + ?Sized> Restage for &mut T {
    fn restage(&mut self) -> std::io::Result<()> {
        (**self).restage()
    }
}

impl<T: Restage + ?Sized> Restage for Box<T> {
    fn restage(&mut self) -> std::io::Result<()> {
        (**self).restage()
    }
}

/// Whether a payload that failed under one password key may still open
/// under another. A cancel request and an output that refused a write (a
/// full disk, a size limit) say nothing about the key; any other failure
/// (a failed check, content that does not parse) is what a wrong key gives.
fn another_key_may_open(status: GfrStatus) -> bool {
    !matches!(status, GfrStatus::ErrorCanceled | GfrStatus::ErrorIo)
}

/// Parse the outer envelope of an encrypted message (it consumes headers
/// only). Input that ends inside a packet is a truncated message, whose
/// integrity is suspect (RFC 9580 §13.7), not merely invalid input.
fn parse_encrypted_message<'a, R>(
    channel: i32,
    input: R,
    ascii_armor: bool,
) -> Result<Message<'a>, GfrStatus>
where
    R: Read + Send + Sync + fmt::Debug + 'a,
{
    // Wrap the source so a user cancel request aborts the streaming read.
    let buf_input = BufReader::new(crate::cancel::CancellableReader::new(channel, input));
    let parsed = if ascii_armor {
        Message::from_armor(buf_input).map(|(msg, _)| msg)
    } else {
        Message::from_reader(buf_input).map(|(msg, _)| msg)
    };
    parsed.or_else(|e| {
        if let Some(kind) = payload_failure(&e).filter(|_| !crate::cancel::is_cancelled(channel)) {
            return Err(kind.report());
        }
        Err(e).record_err_with(|| {
            crate::cancel::status_or_canceled(channel, GfrStatus::ErrorInvalidInput)
        })
    })
}

#[allow(clippy::too_many_arguments)]
fn decrypt_message_stream_inner<R, W>(
    channel: i32,
    input: &mut R,
    output: &mut W,
    ascii_armor: bool,
    fetch_seckey_cb: Option<GfrSecretKeyFetchCb>,
    fetch_pwd_cb: Option<GfrPasswordFetchCb>,
    fetch_pubkey_cb: Option<GfrPublicKeyFetchCb>,
    user_data: *mut c_void,
    sink: &Sink,
    unconfirmed_password: &mut bool,
) -> Result<DecryptAndVerifyStreamResultInternal, GfrStatus>
where
    R: Read + Seek + Send + Sync + fmt::Debug,
    W: Restage + Send + Sync,
{
    // Where the message starts, to read it again with another password key.
    // Every caller passes a file or an in-memory cursor; an input that cannot
    // seek (a pipe opened by name) gets only the first key, as before.
    let start = input.stream_position().ok();

    // 1. Parse PGP outer envelope (consumes headers only).
    let parsed_message = parse_encrypted_message(channel, &mut *input, ascii_armor)?;

    let (has_pkesk, has_skesk, mut recipients) = analyze_encrypted_envelope(&parsed_message)?;
    // Gate on the presence of a session-key packet, not on the recipient list:
    // a v6 PKESK addressed to a hidden (wildcard) recipient carries no
    // identifier, so `recipients` can be empty even though the message is a
    // genuine public-key-encrypted message (`has_pkesk`).
    if !has_skesk && !has_pkesk {
        set_last_error("input is not an OpenPGP encrypted message");
        return Err(GfrStatus::ErrorInvalidData);
    }

    // 2. Recover the session key from the ESK packets before touching the
    //    payload. A mixed message "can be decrypted with either a passphrase
    //    or a public key pair" (RFC 9580 §3.7.2.2): the private key is tried
    //    first and the message password only if it does not yield the
    //    session key. A cancelled prompt aborts; when both fail, one uniform
    //    error is reported so the failure does not reveal which mechanism
    //    came closer.
    let esks: &[Esk] = match &parsed_message {
        Message::Encrypted { esk, .. } => esk,
        _ => &[],
    };

    let payload = seipd_v2_cipher(&parsed_message).map(|(sym_alg, _)| sym_alg);

    let mut session_key = None;
    let mut accepted_ciphers = None;
    let mut key_failure = None;
    let mut password_keys = None;
    if has_pkesk {
        match pkesk_session_key(
            channel,
            esks,
            payload,
            &recipients,
            fetch_seckey_cb,
            fetch_pwd_cb,
            user_data,
        ) {
            Ok((key, matched_recipient_id, accepted)) => {
                session_key = Some(key);
                accepted_ciphers = Some(accepted);
                for rec in &mut recipients {
                    if rec.key_id == matched_recipient_id || is_anonymous(&rec.key_id) {
                        rec.status = GfrRecipientStatus::Success;
                    }
                }
            }
            Err(GfrStatus::ErrorCanceled) => return Err(GfrStatus::ErrorCanceled),
            Err(status) => key_failure = Some(status),
        }
    }
    if session_key.is_none() && has_skesk {
        debug!("Attempting password-based decryption.");
        match skesk_session_key(channel, esks, fetch_pwd_cb) {
            Ok((key, confirmed, keys)) => {
                *unconfirmed_password = !confirmed;
                session_key = Some(key);
                // A key whose packet confirmed the password is the message's:
                // a failure is then the payload's own.
                password_keys = (!confirmed).then_some(keys);
            }
            Err(GfrStatus::ErrorCanceled) => return Err(GfrStatus::ErrorCanceled),
            Err(_) if has_pkesk => {
                set_last_error("no usable private key or password opens this message");
                return Err(GfrStatus::ErrorDecryptionFailed);
            }
            Err(status) => return Err(status),
        }
    }
    let Some(session_key) = session_key else {
        return Err(key_failure.unwrap_or(GfrStatus::ErrorNoKey));
    };

    // 5. and 6. (see `decrypt_payload`).
    let first = decrypt_payload(
        channel,
        parsed_message,
        session_key,
        accepted_ciphers.as_ref(),
        &mut *output,
        sink,
        fetch_pubkey_cb,
        user_data,
    );
    let first_status = match first {
        Ok(result) => {
            return Ok(DecryptAndVerifyStreamResultInternal {
                recipients,
                ..result
            });
        }
        Err(status) => status,
    };
    let (Some(mut keys), Some(start)) = (password_keys, start) else {
        return Err(first_status);
    };
    if !another_key_may_open(first_status) {
        return Err(first_status);
    }

    // 7. The password's other keys, until the payload's own check (the SEIPD
    //    v2 AEAD tags, the SEIPD v1 MDC) passes under one. rPGP takes one
    //    session key per read, so each is a new read of the whole message,
    //    into an emptied output. When none opens it, the first key's failure
    //    is the one reported, as before.
    let first_detail = crate::err::last_error();
    while let Some((key, _)) = keys.next_key() {
        debug!("Trying the payload with another key the password yields.");
        input
            .seek(SeekFrom::Start(start))
            .map_err(|e| stage_error("cannot read the encrypted input again", e))?;
        output
            .restage()
            .map_err(|e| stage_error("cannot empty the output for another key", e))?;
        let parsed_message = parse_encrypted_message(channel, &mut *input, ascii_armor)?;
        match decrypt_payload(
            channel,
            parsed_message,
            key,
            None,
            &mut *output,
            sink,
            fetch_pubkey_cb,
            user_data,
        ) {
            Ok(result) => {
                return Ok(DecryptAndVerifyStreamResultInternal {
                    recipients,
                    ..result
                });
            }
            Err(status) if !another_key_may_open(status) => return Err(status),
            Err(_) => {}
        }
    }
    set_last_error(&first_detail);
    Err(first_status)
}

/// Decrypt `parsed_message`'s payload with `session_key` into `output`, and
/// read its content to its end. The result lists no recipients; the caller
/// knows them.
#[allow(clippy::too_many_arguments)]
fn decrypt_payload<W>(
    channel: i32,
    parsed_message: Message<'_>,
    session_key: PlainSessionKey,
    accepted_ciphers: Option<&AcceptedCiphers>,
    output: W,
    sink: &Sink,
    fetch_pubkey_cb: Option<GfrPublicKeyFetchCb>,
    user_data: *mut c_void,
) -> Result<DecryptAndVerifyStreamResultInternal, GfrStatus>
where
    W: Write,
{
    let sym_algo = container_description(&parsed_message, &session_key);
    let cipher_warning = cipher_warnings(
        payload_cipher(&parsed_message, &session_key),
        accepted_ciphers,
    );

    // 5. Initialize streaming decryption with the recovered session key.
    let ring = TheRing {
        session_keys: vec![session_key],
        decrypt_options: DecryptionOptions::new().set_seipdv1_read_mode(sink.seipdv1_mode()),
        ..Default::default()
    };
    let decrypted = parsed_message
        .decrypt_the_ring(ring, true)
        .map(|(msg, _)| msg)
        .map_err(|e| {
            if crate::cancel::is_cancelled(channel) {
                return GfrStatus::ErrorCanceled;
            }
            match payload_failure(&e) {
                Some(kind) => kind.report(),
                // The session key is known, so anything else rPGP refuses
                // here is the decrypted content itself, e.g. an unknown
                // critical packet (RFC 9580 §4.3): an invalid message, not an
                // internal error.
                None => match status_of_err(e) {
                    GfrStatus::ErrorInternal => GfrStatus::ErrorInvalidData,
                    status => status,
                },
            }
        })?;

    // 6. Read the content to its end into the output, and check the
    //    signatures it carries. §13.7 lists a decompression failure inside an
    //    encrypted container among the malleability indicators, as it does a
    //    payload that ends early: either makes the integrity suspect.
    let content = read_message_content(
        channel,
        decrypted,
        output,
        sink.decompression_cap(),
        fetch_pubkey_cb,
        user_data,
        ContentText {
            output: "decrypted",
            not_literal: "the decrypted content is not literal data (a nested encrypted message \
                          is not supported)",
        },
        |e| {
            payload_failure(&e)
                .unwrap_or_else(|| {
                    IntegrityFailure::Malformed(format!("decompression failed: {e}"))
                })
                .report()
        },
        |err| match io_payload_failure(&err) {
            Some(kind) => kind.report(),
            None => status_of_err(err),
        },
    )?;

    Ok(DecryptAndVerifyStreamResultInternal {
        filename: content.filename,
        literal_format: content.literal_format,
        literal_date: content.literal_date,
        sym_algo,
        cipher_warning,
        recipients: Vec::new(),
        is_verified: content.is_verified,
        signatures: content.signatures,
    })
}

/// What a message's content says once it has been read to its end.
pub(super) struct MessageContent {
    /// From the Literal Data packet (may be empty).
    pub(super) filename: String,
    /// The Literal Data packet's format octet and date.
    pub(super) literal_format: u8,
    pub(super) literal_date: u32,
    pub(super) is_verified: bool,
    pub(super) signatures: Vec<SignatureResultInternal>,
}

/// The words a failed read of a message's content is reported in.
pub(super) struct ContentText {
    /// What the output is, in "cannot write the {output} output".
    pub(super) output: &'static str,
    /// Why content that is not literal data is refused.
    pub(super) not_literal: &'static str,
}

/// Read a parsed, decrypted or plain, message's content to its end into
/// `output`, then check the signatures it carries. Shared by decryption and
/// by inline-signature verification, so both read and attribute alike.
///
/// Every compression layer is peeled, not just one: a doubly-compressed
/// message is legitimate and would otherwise leave an inner compressed blob in
/// the output. The layer count is capped so an unbounded chain cannot drive a
/// denial-of-service, and a decompressed body is read through a limiter of
/// `decompression_cap` bytes so a single high-ratio "compression bomb" cannot
/// exhaust memory or disk (RFC 9580 §13.14). A body that was not compressed is
/// as long as the input, which bounds it already.
///
/// `output` sees content before its signatures are checked (they trail it), so
/// the caller discards it unless this returns `Ok`. A cancel request becomes
/// `ErrorCanceled` and a failed write `ErrorIo`; any other failure to peel a
/// layer or read the body is the caller's to classify, through `on_peel_error`
/// and `on_read_error`. Signatures are checked only when `fetch_pubkey_cb` is
/// `Some`.
#[allow(clippy::too_many_arguments)]
pub(super) fn read_message_content<W>(
    channel: i32,
    message: Message<'_>,
    output: W,
    decompression_cap: u64,
    fetch_pubkey_cb: Option<GfrPublicKeyFetchCb>,
    user_data: *mut c_void,
    text: ContentText,
    on_peel_error: impl Fn(pgp::errors::Error) -> GfrStatus,
    on_read_error: impl Fn(std::io::Error) -> GfrStatus,
) -> Result<MessageContent, GfrStatus>
where
    W: Write,
{
    let (mut message, was_compressed) = peel_compression(message, |e| {
        if crate::cancel::is_cancelled(channel) {
            return GfrStatus::ErrorCanceled;
        }
        on_peel_error(e)
    })?;

    // RFC 9580 §10.3 allows an Encrypted Message to contain another one,
    // directly or under a signature. GF does not decrypt nested layers, and
    // rPGP would read the inner packet's body as if it were data: once
    // compression is peeled the content must reach a Literal Data packet, or
    // the "plaintext" would be ciphertext.
    let Some(header) = message.literal_data_header().into_gfr()? else {
        set_last_error(text.not_literal);
        return Err(GfrStatus::ErrorUnsupportedFeature);
    };
    // The file name, from the Literal Data packet wherever it sits (it is
    // under the signature layer of a signed message).
    let filename = String::from_utf8_lossy(header.file_name()).to_string();
    let literal_format = u8::from(header.mode());
    let literal_date = header.created().as_secs();

    // The bulk transfer and the main cancellation checkpoint: the
    // `CancellableReader` deep in `message` aborts the read once a cancel is
    // requested for this channel. `into_gfr` cannot see the channel, so the
    // flag is checked first. A failure is classified by where it came from: a
    // cancel request, the output (a full disk), or the content itself.
    let mut output = TrackedWriter {
        inner: output,
        failed: false,
    };
    let copy_result = if was_compressed {
        let mut limited = LimitedReader::new(&mut message, decompression_cap);
        std::io::copy(&mut limited, &mut output)
    } else {
        std::io::copy(&mut message, &mut output)
    }
    .and_then(|_| output.flush());
    if let Err(err) = copy_result {
        if crate::cancel::is_cancelled(channel) {
            return Err(GfrStatus::ErrorCanceled);
        }
        if output.failed {
            set_last_error(&format!("cannot write the {} output: {err}", text.output));
            return Err(GfrStatus::ErrorIo);
        }
        return Err(on_read_error(err));
    }

    // Signatures trail the content, so they are known only now. Attribution
    // is shared with the in-memory inline verifier in `verify.rs`:
    // `signature_entries_from_message` builds one entry per signature packet
    // (issuer fingerprint→key-id fallback, no fingerprint-only de-dup), and
    // `attribute_entries` ties each `Valid` to the specific index that
    // verifies under a *usable* key (primary not revoked §5.2.1.11 / subkey
    // signing-capable and not revoked §5.2.1.12), then applies the §9.5
    // weak-hash and §5.2.3.18 expiry gates.
    let mut signatures = Vec::new();
    let mut is_verified = false;
    if message.is_signed() && fetch_pubkey_cb.is_some() {
        signatures = signature_entries_from_message(&message);
        let certs = fetch_certs_for_signatures(&signatures, fetch_pubkey_cb, user_data);
        attribute_entries(
            &mut signatures,
            &certs,
            &mut is_verified,
            |i, cert, t, now| message_index_verdict(&message, i, cert, t, now),
        );
        settle_message_entries(&mut signatures, &message);
    }

    Ok(MessageContent {
        filename,
        literal_format,
        literal_date,
        is_verified,
        signatures,
    })
}

/// Wraps the stage a file or archive decryption writes into. Production passes
/// [`plain_stage_writer`]; tests inject faults (a full disk, a cancel request)
/// here to exercise the cleanup paths.
type StageWriter = for<'a> fn(&'a mut File) -> Box<dyn Restage + Send + Sync + 'a>;

fn plain_stage_writer(file: &mut File) -> Box<dyn Restage + Send + Sync + '_> {
    Box::new(file)
}

/// Open the ciphertext and report its length, for [`Sink::Staged`].
fn open_ciphertext(in_file_path: &str) -> Result<(File, u64), GfrStatus> {
    let in_file = File::open(in_file_path).map_err(|e| {
        log::error!("Failed to open encrypted input file: {}", e);
        set_last_error(&format!("cannot open encrypted input file: {}", e));
        GfrStatus::ErrorIo
    })?;
    let len = in_file.metadata().map(|m| m.len()).unwrap_or(0);
    Ok((in_file, len))
}

fn stage_error(what: &str, e: std::io::Error) -> GfrStatus {
    log::error!("{}: {}", what, e);
    set_last_error(&format!("{what}: {e}"));
    GfrStatus::ErrorIo
}

/// Decrypt an encrypted archive and unpack its tar contents to a directory.
///
/// Transactional: the payload is decrypted (SEIPD v1 streamed, any size) into
/// an anonymous temp file in `out_dir_path`'s parent directory, so a multi-GB
/// archive never lands in a RAM-backed `/tmp`. Only after decryption and
/// integrity checking succeed is the tar extracted, into a [`StagedDir`] that
/// replaces or merges into `out_dir_path` once extraction has completed. Any
/// failure leaves `out_dir_path` exactly as it was (it is not even created).
#[allow(clippy::too_many_arguments)]
pub fn decrypt_and_verify_archive_internal(
    channel: i32,
    in_file_path: &str,
    out_dir_path: &str,
    ascii_armor: bool,
    fetch_seckey_cb: Option<crate::types::GfrSecretKeyFetchCb>,
    fetch_pwd_cb: Option<crate::types::GfrPasswordFetchCb>,
    fetch_pubkey_cb: Option<crate::types::GfrPublicKeyFetchCb>,
    user_data: *mut std::ffi::c_void,
) -> Result<DecryptAndVerifyResultInternal, crate::types::GfrStatus> {
    decrypt_archive_staged(
        channel,
        in_file_path,
        out_dir_path,
        ascii_armor,
        fetch_seckey_cb,
        fetch_pwd_cb,
        fetch_pubkey_cb,
        user_data,
        plain_stage_writer,
    )
}

#[allow(clippy::too_many_arguments)]
fn decrypt_archive_staged(
    channel: i32,
    in_file_path: &str,
    out_dir_path: &str,
    ascii_armor: bool,
    fetch_seckey_cb: Option<crate::types::GfrSecretKeyFetchCb>,
    fetch_pwd_cb: Option<crate::types::GfrPasswordFetchCb>,
    fetch_pubkey_cb: Option<crate::types::GfrPublicKeyFetchCb>,
    user_data: *mut std::ffi::c_void,
    stage_writer: StageWriter,
) -> Result<DecryptAndVerifyResultInternal, crate::types::GfrStatus> {
    let out_dir = Path::new(out_dir_path);
    let (in_file, ciphertext_len) = open_ciphertext(in_file_path)?;

    // 1. Stage the extraction next to the destination (same filesystem).
    let stage = super::staging::StagedDir::new(out_dir)
        .map_err(|e| stage_error("cannot create the extraction staging directory", e))?;

    // 2. Decrypt into an anonymous temp file beside the stage. It has no name,
    // so it disappears on every exit path, including a crash.
    let mut temp_archive = tempfile::tempfile_in(stage.work())
        .map_err(|e| stage_error("cannot create a temporary file for decryption", e))?;

    log::info!("Decrypting file into temporary archive...");
    let stream_result = decrypt_message_stream(
        channel,
        in_file,
        stage_writer(&mut temp_archive),
        ascii_armor,
        fetch_seckey_cb,
        fetch_pwd_cb,
        fetch_pubkey_cb,
        user_data,
        // Safe: nothing is extracted unless this returns `Ok`.
        Sink::Staged { ciphertext_len },
    )?;

    // 3. Extract the authenticated tar into the stage.
    temp_archive
        .seek(SeekFrom::Start(0))
        .record_err(crate::types::GfrStatus::ErrorIo)?;
    let extract_dir = stage.tree();
    log::info!(
        "Unpacking tar archive to staging directory for: {}",
        out_dir_path
    );
    let mut archive = tar::Archive::new(temp_archive);
    // The recorded modes are the sender's choice, and tar applies no umask
    // by default: never let decrypted plaintext become group or world
    // writable (the conventional 022 umask).
    archive.set_mask(0o022);
    crate::tar::unpack_contained(&mut archive, &extract_dir).map_err(|e| {
        log::error!("Failed to unpack tar archive: {}", e);
        set_last_error(&format!("decrypted data is not a valid archive: {}", e));
        crate::types::GfrStatus::ErrorInvalidData // Extraction failure may indicate the content is not a valid tar archive
    })?;
    drop(archive);

    // 4. Commit the extracted tree.
    stage
        .commit()
        .map_err(|e| stage_error("cannot move the extracted files into place", e))?;

    // 5. Assemble the return result (pure file stream operation, so payload data is empty)
    Ok(DecryptAndVerifyResultInternal {
        data: Vec::new(),
        filename: stream_result.filename,
        sym_algo: stream_result.sym_algo,
        cipher_warning: stream_result.cipher_warning,
        recipients: stream_result.recipients,
        is_verified: stream_result.is_verified,
        signatures: stream_result.signatures,
    })
}

/// Decrypt (and optionally verify) the ciphertext `input` into `stage`, a
/// file the caller deletes unless this returns `Ok` (or
/// [`through_held_stage`] for a writer that cannot take anything back, such
/// as a pipe: it holds back what it can).
///
/// Streamed like a file, so messages of any size decrypt in bounded memory:
/// SEIPD v1 plaintext is released before its integrity check, which is why
/// the output has to be a stage. `ciphertext_len` sizes the guard against
/// compression bombs (see [`Sink::Staged`]). The stage may be wrapped, by a
/// writer that refuses to grow past a limit, say: a refused write stops the
/// decryption there. A stage is emptied (see [`Restage`]) and `input` read
/// again from where it stood when a password's first key does not open the
/// payload and another key is tried.
#[allow(clippy::too_many_arguments)]
pub fn decrypt_and_verify_stream_into_stage_internal<W>(
    channel: i32,
    input: File,
    ciphertext_len: u64,
    stage: W,
    ascii_armor: bool,
    fetch_seckey_cb: Option<GfrSecretKeyFetchCb>,
    fetch_pwd_cb: Option<GfrPasswordFetchCb>,
    fetch_pubkey_cb: Option<GfrPublicKeyFetchCb>,
    user_data: *mut c_void,
) -> Result<DecryptAndVerifyStreamResultInternal, GfrStatus>
where
    W: Restage + Send + Sync,
{
    decrypt_message_stream(
        channel,
        input,
        stage,
        ascii_armor,
        fetch_seckey_cb,
        fetch_pwd_cb,
        fetch_pubkey_cb,
        user_data,
        // Safe: the caller's stage is deleted unless this returns `Ok`.
        Sink::Staged { ciphertext_len },
    )
}

/// How much output [`through_held_stage`] holds back in memory: enough for
/// any ordinary message, small enough that a large one cannot exhaust memory.
pub(crate) const STAGE_MEMORY_LIMIT: usize = 64 * 1024 * 1024;

#[cfg(test)]
thread_local! {
    /// A smaller limit on this thread, for a test of what happens past it.
    pub(crate) static TEST_STAGE_MEMORY_LIMIT: std::cell::Cell<Option<usize>> =
        const { std::cell::Cell::new(None) };
}

fn stage_memory_limit() -> usize {
    #[cfg(test)]
    if let Some(limit) = TEST_STAGE_MEMORY_LIMIT.get() {
        return limit;
    }
    STAGE_MEMORY_LIMIT
}

/// The output of a run [`through_held_stage`] holds back: in memory up to
/// its limit, so that a run that fails puts nothing out. Past the limit
/// there is no holding it: what is held goes to the output, and everything
/// after it straight through, before the run has ended. Nothing is written
/// to a disk either way.
pub(crate) struct HeldStage<W: Write> {
    output: W,
    memory: Zeroizing<Vec<u8>>,
    limit: usize,
    streaming: bool,
}

impl<W: Write> HeldStage<W> {
    pub(crate) fn new(output: W, limit: usize) -> Self {
        Self {
            output,
            memory: Zeroizing::new(Vec::new()),
            limit,
            streaming: false,
        }
    }

    /// Whether the output went past the limit, and so to the output already.
    pub(crate) fn streaming(&self) -> bool {
        self.streaming
    }

    /// Room for `more` bytes in memory, grown into a new buffer so the old
    /// one is wiped as it goes (a `Vec` growing in place leaves its old
    /// allocation unwiped).
    fn reserve(&mut self, more: usize) {
        let needed = self.memory.len() + more;
        if needed <= self.memory.capacity() {
            return;
        }
        let capacity = needed.max(self.memory.capacity() * 2).min(self.limit);
        let mut grown = Zeroizing::new(Vec::with_capacity(capacity));
        grown.extend_from_slice(&self.memory);
        self.memory = grown;
    }

    /// The run is over and went well: what is still held, to the output.
    fn release(&mut self) -> std::io::Result<()> {
        if !self.streaming {
            self.output.write_all(&self.memory)?;
            self.memory = Zeroizing::new(Vec::new());
        }
        self.output.flush()
    }
}

impl<W: Write> Write for HeldStage<W> {
    fn write(&mut self, buf: &[u8]) -> std::io::Result<usize> {
        if !self.streaming {
            if self.memory.len() + buf.len() <= self.limit {
                self.reserve(buf.len());
                self.memory.extend_from_slice(buf);
                return Ok(buf.len());
            }
            // From here on the output has bytes of a run that may still fail.
            self.streaming = true;
            self.output.write_all(&self.memory)?;
            self.memory = Zeroizing::new(Vec::new());
        }
        self.output.write(buf)
    }

    fn flush(&mut self) -> std::io::Result<()> {
        if self.streaming {
            self.output.flush()
        } else {
            Ok(())
        }
    }
}

impl<W: Write> Restage for HeldStage<W> {
    /// Only while everything is still held. A wrong session key normally
    /// fails before it puts anything out, so one that fails after more than
    /// the limit is not tried again with another: the run ends there.
    fn restage(&mut self) -> std::io::Result<()> {
        if self.streaming {
            return Err(std::io::Error::other(
                "the output already written cannot be taken back",
            ));
        }
        self.memory.restage()
    }
}

/// How a run [`through_held_stage`] ended.
pub(crate) struct Held<T> {
    pub result: Result<T, GfrStatus>,
    /// Output went past the limit, and so out before the run had ended:
    /// after a failure, what was written is not verified.
    pub streamed: bool,
}

/// Run `write` into a [`HeldStage`] in front of `output`, for a writer such
/// as a pipe, which cannot take anything back and has no directory of its
/// own. Up to [`STAGE_MEMORY_LIMIT`] bytes reach `output` only once `write`
/// has returned `Ok`, so it never sees a byte of a run that failed. A larger
/// output is not held: it streams, and when the run then fails, `output` has
/// the part written until then and the caller has to say it is worthless.
pub(crate) fn through_held_stage<W, T>(
    output: W,
    what: &str,
    write: impl FnOnce(&mut HeldStage<W>) -> Result<T, GfrStatus>,
) -> Held<T>
where
    W: Write,
{
    through_stage_with_limit(output, what, stage_memory_limit(), write)
}

fn through_stage_with_limit<W, T>(
    output: W,
    what: &str,
    limit: usize,
    write: impl FnOnce(&mut HeldStage<W>) -> Result<T, GfrStatus>,
) -> Held<T>
where
    W: Write,
{
    let mut stage = HeldStage::new(output, limit);
    let result = write(&mut stage).and_then(|value| {
        stage
            .release()
            .map(|_| value)
            .map_err(|e| stage_error(&format!("cannot write the {what} output"), e))
    });
    Held {
        result,
        streamed: stage.streaming(),
    }
}

/// Decrypt (and optionally verify) a file into `out_file_path`.
///
/// SEIPD v1 payloads are streamed, so files of any size decrypt in bounded
/// memory (rPGP's default `CheckFirst` mode rejects messages over 1 GiB).
/// Because streaming releases plaintext before the integrity check, the output
/// is written to a [`StagedFile`] next to the destination and committed (fsync,
/// then an atomic rename) only after decryption, integrity checking and every
/// write have succeeded. On any error, including cancellation, the stage is
/// deleted and an existing `out_file_path` is left untouched.
#[allow(clippy::too_many_arguments)]
pub fn decrypt_and_verify_file_internal(
    channel: i32,
    in_file_path: &str,
    out_file_path: &str,
    ascii_armor: bool,
    fetch_seckey_cb: Option<GfrSecretKeyFetchCb>,
    fetch_pwd_cb: Option<GfrPasswordFetchCb>,
    fetch_pubkey_cb: Option<GfrPublicKeyFetchCb>,
    user_data: *mut c_void,
) -> Result<DecryptAndVerifyStreamResultInternal, GfrStatus> {
    decrypt_file_staged(
        channel,
        in_file_path,
        out_file_path,
        ascii_armor,
        fetch_seckey_cb,
        fetch_pwd_cb,
        fetch_pubkey_cb,
        user_data,
        plain_stage_writer,
    )
}

#[allow(clippy::too_many_arguments)]
fn decrypt_file_staged(
    channel: i32,
    in_file_path: &str,
    out_file_path: &str,
    ascii_armor: bool,
    fetch_seckey_cb: Option<GfrSecretKeyFetchCb>,
    fetch_pwd_cb: Option<GfrPasswordFetchCb>,
    fetch_pubkey_cb: Option<GfrPublicKeyFetchCb>,
    user_data: *mut c_void,
    stage_writer: StageWriter,
) -> Result<DecryptAndVerifyStreamResultInternal, GfrStatus> {
    let (in_file, ciphertext_len) = open_ciphertext(in_file_path)?;
    let mut stage = super::staging::StagedFile::new(Path::new(out_file_path))
        .map_err(|e| stage_error("cannot create the output file", e))?;

    let stream_result = decrypt_message_stream(
        channel,
        in_file,
        stage_writer(stage.file_mut()),
        ascii_armor,
        fetch_seckey_cb,
        fetch_pwd_cb,
        fetch_pubkey_cb,
        user_data,
        // Safe: `stage` is deleted unless this returns `Ok`.
        Sink::Staged { ciphertext_len },
    )?;

    stage
        .commit()
        .map_err(|e| stage_error("cannot move the decrypted output into place", e))?;

    Ok(stream_result)
}

/// Decrypt an in-memory buffer, auto-detecting ASCII armor. SEIPD v1 is
/// authenticated before release (`CheckFirst`, up to [`IN_MEMORY_SEIPDV1_LIMIT`]).
///
/// Checks for the `-----BEGIN PGP MESSAGE-----` header to decide the format;
/// no `ascii_armor` parameter is needed on this variant.
pub fn decrypt_internal(
    channel: i32,
    encrypted_data: &[u8],
    fetch_seckey_cb: Option<GfrSecretKeyFetchCb>,
    fetch_pwd_cb: Option<GfrPasswordFetchCb>,
    user_data: *mut c_void,
) -> Result<DecryptResultInternal, GfrStatus> {
    let result = decrypt_and_verify_internal(
        channel,
        encrypted_data,
        fetch_seckey_cb,
        fetch_pwd_cb,
        None, // no signature is checked on decryption only
        user_data,
    )?;
    Ok(DecryptResultInternal {
        data: result.data,
        filename: result.filename,
        sym_algo: result.sym_algo,
        cipher_warning: result.cipher_warning,
        recipients: result.recipients,
    })
}

/// An in-memory message ready to parse: the armor's whitespace removed (RFC
/// 9580 §6), and whether it is armored at all (binary data is not UTF-8, or
/// does not start with the message header).
fn in_memory_message(data: &[u8]) -> (std::borrow::Cow<'_, [u8]>, bool) {
    let normalized = crate::utils::normalized_armor(data);
    let is_armor = std::str::from_utf8(&normalized)
        .is_ok_and(|s| s.trim_start().starts_with("-----BEGIN PGP MESSAGE-----"));
    (normalized, is_armor)
}

/// True if `data`, armored or binary, is an encrypted message only a password
/// opens: one or more SKESK packets and no PKESK (RFC 9580 §5.1, §5.3).
/// Nothing is decrypted; anything that is not such a message is false.
pub fn is_password_only_message(data: &[u8]) -> bool {
    envelope_keys(data) == Some((false, true))
}

/// True if a password is one of the ways to open the encrypted message
/// `data`, armored or binary, of which the start is enough.
pub fn takes_password(data: &[u8]) -> bool {
    envelope_keys(data).is_some_and(|(_, password)| password)
}

/// Whether the encrypted message `data` has a PKESK, and whether an SKESK.
fn envelope_keys(data: &[u8]) -> Option<(bool, bool)> {
    let (normalized, is_armor) = in_memory_message(data);
    let input = Cursor::new(&normalized[..]);
    let parsed = if is_armor {
        Message::from_armor(input).map(|(msg, _)| msg)
    } else {
        Message::from_reader(input).map(|(msg, _)| msg)
    };
    let (for_keys, for_passwords, _) = analyze_encrypted_envelope(&parsed.ok()?).ok()?;
    Some((for_keys, for_passwords))
}

/// Decrypt and verify a combined encrypt+sign in-memory buffer.
pub fn decrypt_and_verify_internal(
    channel: i32,
    encrypted_data: &[u8],
    fetch_seckey_cb: Option<GfrSecretKeyFetchCb>,
    fetch_pwd_cb: Option<GfrPasswordFetchCb>,
    fetch_pubkey_cb: Option<GfrPublicKeyFetchCb>,
    user_data: *mut std::ffi::c_void,
) -> Result<DecryptAndVerifyResultInternal, GfrStatus> {
    let (normalized, is_armor) = in_memory_message(encrypted_data);
    let encrypted_data: &[u8] = &normalized;
    // The plaintext, wiped when it goes. Sized from the ciphertext, which an
    // uncompressed plaintext never outgrows: a Vec that grows frees its old
    // allocation unwiped. A compressed one can still outgrow it.
    let mut output_data = Zeroizing::new(Vec::with_capacity(encrypted_data.len()));

    let input_cursor = Cursor::new(encrypted_data);

    let stream_result = decrypt_message_stream(
        channel,
        input_cursor,
        &mut *output_data,
        is_armor,
        fetch_seckey_cb,
        fetch_pwd_cb,
        fetch_pubkey_cb,
        user_data,
        memory_sink(encrypted_data.len()),
    )?;

    Ok(DecryptAndVerifyResultInternal {
        data: std::mem::take(&mut *output_data),
        filename: stream_result.filename,
        sym_algo: stream_result.sym_algo,
        cipher_warning: stream_result.cipher_warning,
        recipients: stream_result.recipients,
        is_verified: stream_result.is_verified,
        signatures: stream_result.signatures,
    })
}

#[cfg(test)]
mod rfc9580_envelope_tests {
    //! RFC 9580 envelope-analysis tests for `analyze_encrypted_envelope`, driven
    //! by the committed known-answer corpus (see
    //! scripts/gen_rpgp_test_vectors.sh). These unit-test the packet-level
    //! recipient/SKESK extraction and the legacy-SED rejection (finding H2)
    //! without going through the FFI decrypt entrypoint.
    use super::*;
    use std::io::Cursor;

    use crate::testutil::corpus::{
        ENC_MULTI_RECIPIENT as ENC_MULTI, ENC_SED_TAG9 as ENC_SED, ENC_SYMMETRIC_V1 as ENC_SYM_V1,
        ENC_V1SEIPD_MDC as ENC_V1, ENC_V2SEIPD_OCB as ENC_V2,
    };

    fn parse(data: &[u8]) -> Message<'_> {
        Message::from_reader(Cursor::new(data))
            .expect("parse encrypted message")
            .0
    }

    /// A v1 SEIPD message encrypted to a public key lists public-key
    /// recipients and no SKESK. (sq emits one PKESK per encryption subkey, and
    /// fixture key1 has three, so there is at least one recipient.)
    #[test]
    fn envelope_v1_seipd_lists_pk_recipients() {
        let msg = parse(ENC_V1);
        let (has_pkesk, has_skesk, recipients) = analyze_encrypted_envelope(&msg).unwrap();
        assert!(has_pkesk);
        assert!(!has_skesk);
        assert!(!recipients.is_empty());
        assert!(recipients.iter().all(|r| !r.key_id.is_empty()));
    }

    /// A message encrypted to three certificates lists at least three PKESK
    /// recipients (one per encryption subkey across key1+key2+key3).
    #[test]
    fn envelope_multi_recipient_lists_all() {
        let msg = parse(ENC_MULTI);
        let (has_pkesk, _has_skesk, recipients) = analyze_encrypted_envelope(&msg).unwrap();
        assert!(has_pkesk);
        assert!(recipients.len() >= 3, "got {}", recipients.len());
    }

    /// A password-based message carries an SKESK and no public-key recipients.
    #[test]
    fn envelope_symmetric_reports_skesk() {
        let msg = parse(ENC_SYM_V1);
        let (_has_pkesk, has_skesk, recipients) = analyze_encrypted_envelope(&msg).unwrap();
        assert!(has_skesk);
        assert!(recipients.is_empty());
    }

    #[test]
    fn only_a_password_message_is_password_only() {
        assert!(is_password_only_message(ENC_SYM_V1));
        assert!(!is_password_only_message(ENC_V1));
        assert!(!is_password_only_message(ENC_MULTI));
        assert!(!is_password_only_message(
            crate::testutil::corpus::KEY1_SECRET.as_bytes()
        ));
        assert!(!is_password_only_message(b"not OpenPGP at all"));
        assert!(!is_password_only_message(b""));
    }

    #[test]
    fn a_password_may_be_one_way_among_others() {
        assert!(takes_password(ENC_SYM_V1));
        assert!(!takes_password(ENC_MULTI));
        assert!(!takes_password(b""));

        // The packets of a password go before the ones of a key as well.
        let binary = |data: &[u8]| dearmor_all(data).to_vec();
        let (for_key, for_password) = (binary(ENC_V1), binary(ENC_SYM_V1));
        let skesk = 2 + usize::from(for_password[1]);
        let both = [&for_password[..skesk], &for_key[..]].concat();
        assert!(takes_password(&both));
        assert!(!is_password_only_message(&both));
    }

    #[test]
    fn an_openkeychain_backup_is_password_only() {
        assert!(is_password_only_message(
            crate::testutil::corpus::OKC_ECC_BACKUP.as_bytes()
        ));
    }

    /// A refused session key (wrong cipher octet or length) found for one key
    /// is not hidden by a later key that simply had no packet: the status
    /// keeps matching the detail it set.
    #[test]
    fn a_refused_session_key_outranks_a_later_missing_one() {
        use GfrStatus::*;
        assert!(!more_telling_failure(ErrorInvalidData, ErrorNoKey));
        assert!(!more_telling_failure(ErrorDecryptionFailed, ErrorNoKey));
        assert!(!more_telling_failure(ErrorBadPassphrase, ErrorInvalidData));
        assert!(more_telling_failure(ErrorNoKey, ErrorInvalidData));
    }

    /// A passphrase that could not be had for a matching key is a passphrase
    /// problem too: it outranks a later key's failure, and a tie keeps the
    /// first.
    #[test]
    fn a_missing_passphrase_outranks_a_later_failure() {
        use GfrStatus::*;
        for later in [ErrorDecryptionFailed, ErrorInvalidData, ErrorNoKey] {
            assert!(!more_telling_failure(ErrorFetchPasswordFailed, later));
            assert!(more_telling_failure(later, ErrorFetchPasswordFailed));
        }
        assert!(!more_telling_failure(
            ErrorFetchPasswordFailed,
            ErrorBadPassphrase
        ));
        assert!(!more_telling_failure(
            ErrorDecryptionFailed,
            ErrorDecryptionFailed
        ));
    }

    /// With a hidden recipient every key is tried. The matching key's missing
    /// passphrase, and its detail, are reported whichever key comes first.
    #[test]
    fn a_hidden_recipient_reports_the_missing_passphrase_in_either_key_order() {
        use crate::testutil::{cb, keys};
        use crate::types::{GfrKeyAlgo, GfrOpenPGPKeyVersion};
        // A fresh key: no passphrase of it can be in the cache.
        let right = keys::generate(
            "Hidden <hidden@example.test>",
            &keys::cfg(GfrKeyAlgo::ED25519, true, false, GfrOpenPGPKeyVersion::V4),
            &[keys::cfg(
                GfrKeyAlgo::ED25519,
                false,
                true,
                GfrOpenPGPKeyVersion::V4,
            )],
        );
        let public = pgp::composed::SignedPublicKey::from(right.clone())
            .to_armored_string(crate::utils::armor_opts())
            .unwrap();
        let mut locked = right.clone();
        let pw = pgp::types::Password::from(cb::CORRECT_PASSPHRASE);
        for sub in &mut locked.secret_subkeys {
            sub.key.set_password(&mut rand::rng(), &pw).unwrap();
        }
        locked
            .primary_key
            .set_password(&mut rand::rng(), &pw)
            .unwrap();

        let mut sealed = Vec::new();
        crate::crypto::encrypt_and_sign_stream_hiding_internal(
            0,
            "",
            Cursor::new(b"hidden".to_vec()),
            &mut sealed,
            &[&public],
            &[true],
            &[],
            None,
            false,
        )
        .expect("encrypt");

        // Several keys in one block, as the host hands them over.
        let other = keys::V4_SIGN.secret.clone();
        let mut details = Vec::new();
        for keys in [vec![locked.clone(), other.clone()], vec![other, locked]] {
            let mut block = Vec::new();
            pgp::armor::write(
                &keys,
                pgp::armor::BlockType::PrivateKey,
                &mut block,
                None,
                true,
            )
            .unwrap();
            cb::set_seckey_answer(std::str::from_utf8(&block).unwrap());
            let res = decrypt_internal(
                0,
                &sealed,
                Some(cb::seckey_fetch),
                Some(cb::pwd_failed),
                std::ptr::null_mut(),
            );
            assert_eq!(res.err(), Some(GfrStatus::ErrorFetchPasswordFailed));
            details.push(crate::err::last_error());
        }
        assert_eq!(details[0], details[1]);
    }

    /// RFC 9580 §13.7 / finding H2: a legacy Symmetrically Encrypted Data packet
    /// (Tag 9, no integrity protection) must be rejected before any decryption.
    #[test]
    fn envelope_rejects_legacy_sed() {
        let msg = parse(ENC_SED);
        assert_eq!(
            analyze_encrypted_envelope(&msg).err(),
            Some(GfrStatus::ErrorUnsupportedFeature),
            "legacy SED must be refused"
        );
    }

    /// RFC 9580 §5.1.2: a message addressed to a v6 recipient lists that
    /// recipient by fingerprint. `analyze_encrypted_envelope` falls back to
    /// `pkesk.fingerprint()` when `pkesk.id()` errors (v6), so the recipient is
    /// extracted and public-key decryption to a v6 key works.
    #[test]
    fn envelope_v6_recipient_is_extracted() {
        let msg = parse(ENC_V2);
        let (has_pkesk, _has_skesk, recipients) = analyze_encrypted_envelope(&msg).unwrap();
        assert!(has_pkesk);
        assert_eq!(
            recipients.len(),
            1,
            "the v6 PKESK recipient should be listed"
        );
        // The identifier is a full v6 fingerprint (64 hex chars), not a key ID.
        assert_eq!(recipients[0].key_id.len(), 64, "{}", recipients[0].key_id);
    }
}

#[cfg(test)]
mod decrypt_tests {
    //! Decryption across every session-key and payload container RFC 9580
    //! defines.
    //!
    //! The Appendix A vectors are the only coverage the engine has for
    //! Argon2 (§3.7.1.4), AEAD-EAX (§5.13.3) and AEAD-GCM (§5.13.5): it never
    //! *produces* any of the three, so no round-trip test could reach them.
    //! They are normative, tool-independent, and transcribed verbatim.

    use super::*;
    use crate::testutil::{cb, corpus, keys, packets, rfc9580};

    /// Decrypt with a secret key supplied through the fetch callback.
    fn decrypt_with_key(
        data: &[u8],
        secret_block: &str,
        passphrase_cb: Option<GfrPasswordFetchCb>,
    ) -> Result<DecryptResultInternal, GfrStatus> {
        cb::set_seckey_answer(secret_block);
        decrypt_internal(
            0,
            data,
            Some(cb::seckey_fetch),
            passphrase_cb,
            std::ptr::null_mut(),
        )
    }

    /// Decrypt a password-protected message.
    fn decrypt_with_password(
        data: &[u8],
        passphrase_cb: GfrPasswordFetchCb,
    ) -> Result<DecryptResultInternal, GfrStatus> {
        cb::clear_seckey_answer();
        decrypt_internal(
            0,
            data,
            Some(cb::seckey_none),
            Some(passphrase_cb),
            std::ptr::null_mut(),
        )
    }

    /// A passphrase callback bound to a specific literal.
    macro_rules! pw_cb {
        ($name:ident, $bytes:expr) => {
            extern "C" fn $name(
                _channel: i32,
                _state: crate::types::GfrPassphraseState,
                out_pwd: *mut *mut u8,
                out_status: *mut crate::types::GfrPasswordFetchStatus,
                _user_data: *mut c_void,
            ) -> i32 {
                let (ptr, len) = crate::testutil::leak_as_c_buffer($bytes);
                unsafe {
                    *out_pwd = ptr;
                    *out_status = crate::types::GfrPasswordFetchStatus::Provided;
                }
                len as i32
            }
        };
    }

    pw_cb!(pw_password, b"password");
    pw_cb!(pw_corpus, b"123456");

    // -- RFC 9580 Appendix A known-answer vectors ---------------------------

    #[test]
    fn appendix_a8_x25519_aead_ocb_decrypts() {
        // §5.1.6 X25519 PKESK + §5.13.2 v2 SEIPD with OCB (§5.13.4).
        let res = decrypt_with_key(
            rfc9580::A8_X25519_AEAD_OCB.as_bytes(),
            rfc9580::A4_V6_SECRET_UNLOCKED,
            None,
        )
        .expect("A.8 must decrypt");
        assert_eq!(res.data, rfc9580::A_PLAINTEXT_HELLO);
    }

    #[test]
    fn appendix_a8_reports_its_v6_recipient() {
        // §5.1.2: a v6 PKESK names the recipient by fingerprint.
        let recipients = crate::crypto::sniff_recipients(rfc9580::A8_X25519_AEAD_OCB.as_bytes());
        assert_eq!(recipients.len(), 1);
        assert_eq!(recipients[0].key_id.len(), 64);
    }

    #[test]
    fn appendix_a9_aead_eax_decrypts() {
        // §5.13.3 EAX -- the engine cannot produce this mode, so the RFC
        // vector is the only way to prove it can consume it.
        let res = decrypt_with_password(rfc9580::A9_EAX_SKESK.as_bytes(), pw_password)
            .expect("A.9 must decrypt");
        assert_eq!(res.data, rfc9580::A_PLAINTEXT_HELLO);
        // The container is reported in gpgme's `symkey_algo` form.
        assert_eq!(res.sym_algo, "AES128.EAX");
    }

    #[test]
    fn appendix_a10_aead_ocb_decrypts() {
        // §5.13.4 OCB, the mandatory-to-implement AEAD mode (§9.6).
        let res = decrypt_with_password(rfc9580::A10_OCB_SKESK.as_bytes(), pw_password)
            .expect("A.10 must decrypt");
        assert_eq!(res.data, rfc9580::A_PLAINTEXT_HELLO);
    }

    #[test]
    fn appendix_a11_aead_gcm_decrypts() {
        // §5.13.5 GCM.
        let res = decrypt_with_password(rfc9580::A11_GCM_SKESK.as_bytes(), pw_password)
            .expect("A.11 must decrypt");
        assert_eq!(res.data, rfc9580::A_PLAINTEXT_HELLO);
    }

    #[test]
    fn appendix_a12_argon2_with_aes128_decrypts() {
        // §3.7.1.4 Argon2 (t=1, p=4, m=2^21), the S2K the RFC recommends.
        let res = decrypt_with_password(rfc9580::A12_ARGON2_AES128.as_bytes(), pw_password)
            .expect("A.12.1 must decrypt");
        assert_eq!(res.data, rfc9580::A_PLAINTEXT_HELLO);
    }

    #[test]
    fn appendix_a12_argon2_with_aes192_decrypts() {
        let res = decrypt_with_password(rfc9580::A12_ARGON2_AES192.as_bytes(), pw_password)
            .expect("A.12.2 must decrypt");
        assert_eq!(res.data, rfc9580::A_PLAINTEXT_HELLO);
    }

    #[test]
    fn appendix_a12_argon2_with_aes256_decrypts() {
        let res = decrypt_with_password(rfc9580::A12_ARGON2_AES256.as_bytes(), pw_password)
            .expect("A.12.3 must decrypt");
        assert_eq!(res.data, rfc9580::A_PLAINTEXT_HELLO);
    }

    #[test]
    fn an_argon2_message_refuses_the_wrong_passphrase() {
        // Memory-hard or not, a wrong passphrase must still fail cleanly. The
        // A.12 password is "password", so `pw_corpus` ("123456") is wrong.
        // The v4 SKESK's encrypted session key (§5.3.1) then decrypts to
        // garbage, so the session key cannot be recovered. A password-only
        // message reports that as a wrong password, in plain words, not as
        // the garbage algorithm octet it decrypted to.
        let result = decrypt_with_password(rfc9580::A12_ARGON2_AES128.as_bytes(), pw_corpus);
        assert_eq!(
            result.err(),
            Some(GfrStatus::ErrorBadPassphrase),
            "{}",
            crate::err::last_error()
        );
        let detail = crate::err::last_error();
        assert!(detail.contains("password does not open"), "{detail}");
    }

    #[test]
    fn a_v6_password_packet_with_a_weak_s2k_hash_is_not_blamed_on_the_password() {
        // RFC 9580 §9.5: an implementation "MUST NOT decrypt a secret using
        // MD5, SHA-1, or RIPEMD-160 as a hash function in an S2K KDF in a
        // version 6 (or later) packet". rPGP refuses it; GF must report that
        // reason, not tell a user with the right password that it is wrong.
        use pgp::composed::MessageBuilder;
        use pgp::crypto::aead::{AeadAlgorithm, ChunkSize};
        use pgp::crypto::hash::HashAlgorithm;
        use pgp::crypto::sym::SymmetricKeyAlgorithm;
        use pgp::types::{Password, StringToKey};
        pw_cb!(pw_weak_s2k, b"weak-s2k-password");
        let mut rng = rand::rng();
        let mut builder = MessageBuilder::from_bytes("", &b"weak s2k"[..]).seipd_v2(
            &mut rng,
            SymmetricKeyAlgorithm::AES256,
            AeadAlgorithm::Ocb,
            ChunkSize::default(),
        );
        // rPGP will not produce such a packet either: build it with SHA2-256
        // and patch the S2K hash octet to SHA-1 (2). The receiver refuses
        // before deriving any key, so the patch changes only that decision.
        let s2k = StringToKey::new_iterated(&mut rng, HashAlgorithm::Sha256, 96);
        builder
            .encrypt_with_password(&mut rng, s2k, &Password::from("weak-s2k-password"))
            .unwrap();
        let mut msg = builder.to_vec(&mut rng).unwrap();
        // New-format SKESK (tag 3), one-octet length; body: version 6, field
        // count, cipher, AEAD, S2K length, S2K type 3, S2K hash, ...
        assert_eq!(
            (msg[0], msg[2], msg[7], msg[8]),
            (0xC3, 6, 3, 8),
            "SKESK layout"
        );
        msg[8] = 2;
        let result = decrypt_with_password(&msg, pw_weak_s2k);
        assert_eq!(result.err(), Some(GfrStatus::ErrorDecryptionFailed));
        let detail = crate::err::last_error();
        assert!(detail.contains("RFC 9580 §9.5"), "{detail}");
    }

    #[test]
    fn a_v6_skesk_message_refuses_the_wrong_passphrase() {
        // §5.3.2: a v6 SKESK wraps the session key with AEAD, so a wrong
        // passphrase fails the SKESK's own authentication tag. A.10's
        // password is "password", so `pw_corpus` ("123456") is wrong.
        let result = decrypt_with_password(rfc9580::A10_OCB_SKESK.as_bytes(), pw_corpus);
        assert_eq!(
            result.err(),
            Some(GfrStatus::ErrorBadPassphrase),
            "{}",
            crate::err::last_error()
        );
        let detail = crate::err::last_error();
        assert!(detail.contains("password does not open"), "{detail}");
    }

    /// A v4 password packet with no encrypted session key (its S2K output is
    /// the session key) for `first`, then one that wraps the same session key
    /// for `second`, over one SEIPD v1 payload. The second packet is rebuilt
    /// until `first` does not open it by chance (a v4 packet has no check
    /// beyond the algorithm octet and the key length).
    fn two_v4_password_packets(first: &str, second: &str) -> Vec<u8> {
        use pgp::composed::MessageBuilder;
        use pgp::crypto::hash::HashAlgorithm;
        use pgp::crypto::sym::SymmetricKeyAlgorithm;
        use pgp::packet::{Packet, PacketParser};
        use pgp::ser::Serialize;
        use pgp::types::{Password, StringToKey};
        let mut rng = rand::rng();
        let alg = SymmetricKeyAlgorithm::AES256;
        let s2k_first = StringToKey::new_iterated(&mut rng, HashAlgorithm::Sha256, 96);
        let session_key = s2k_first
            .derive_key(first.as_bytes(), alg.key_size())
            .unwrap();
        let mut body = vec![4, u8::from(alg)];
        s2k_first.to_writer(&mut body).unwrap();
        let no_esk = packets::packet(3, &body);
        loop {
            let mut builder = MessageBuilder::from_bytes("", &b"two password packets"[..])
                .seipd_v1(&mut rng, alg);
            builder.set_session_key(session_key.clone()).unwrap();
            let s2k = StringToKey::new_iterated(&mut rng, HashAlgorithm::Sha256, 96);
            builder
                .encrypt_with_password(s2k, &Password::from(second))
                .unwrap();
            let with_esk = builder.to_vec(&mut rng).unwrap();
            let skesk = match PacketParser::new(&with_esk[..]).next() {
                Some(Ok(Packet::SymKeyEncryptedSessionKey(s))) => s,
                other => panic!("the builder writes the SKESK first: {other:?}"),
            };
            if decrypt_session_key_with_password(&skesk, &Password::from(first)).is_err() {
                return [no_esk, with_esk].concat();
            }
        }
    }

    #[test]
    fn a_password_packet_that_cannot_confirm_the_password_does_not_shadow_one_that_can() {
        pw_cb!(pw_first, b"first-password");
        pw_cb!(pw_second, b"second-password");
        let msg = two_v4_password_packets("first-password", "second-password");
        for (pw, which) in [
            (pw_second as GfrPasswordFetchCb, "second"),
            (pw_first, "first"),
        ] {
            let out = decrypt_with_password(&msg, pw).unwrap_or_else(|e| {
                panic!(
                    "the {which} password opens it: {e:?} {}",
                    crate::err::last_error()
                )
            });
            assert_eq!(out.data, b"two password packets", "{which}");
        }
    }

    /// The length of the password packet (SKESK) at the start of `msg`: the
    /// builder writes new-format headers, and a v4 one is short.
    fn skesk_len(msg: &[u8]) -> usize {
        assert_eq!(msg[0], 0xC3, "a new-format SKESK first");
        assert!(msg[1] < 192, "a one-octet length");
        2 + usize::from(msg[1])
    }

    /// A v4 password packet with no encrypted session key, for a password
    /// of its own: it yields a key, never the message's, for any password.
    fn no_esk_packet(rng: &mut rand::rngs::StdRng) -> Vec<u8> {
        use pgp::crypto::hash::HashAlgorithm;
        use pgp::ser::Serialize;
        use pgp::types::StringToKey;
        let mut body = vec![4, u8::from(SymmetricKeyAlgorithm::AES256)];
        StringToKey::new_iterated(&mut *rng, HashAlgorithm::Sha256, 96)
            .to_writer(&mut body)
            .unwrap();
        packets::packet(3, &body)
    }

    /// `plaintext` in a SEIPD v1 payload under two v4 password packets with
    /// encrypted session keys, the first for `first` and the second for
    /// `second`. The first is rebuilt until `second` opens it too, by chance,
    /// to a key that is not the message's (its algorithm octet and key length
    /// pass, once or twice in a hundred tries). Seeded, so every run builds
    /// the same message. Returns the two packets and the payload apart.
    fn a_packet_that_opens_by_chance(
        first: &str,
        second: &str,
        plaintext: &[u8],
    ) -> (Vec<u8>, Vec<u8>, Vec<u8>) {
        use pgp::composed::MessageBuilder;
        use pgp::crypto::hash::HashAlgorithm;
        use pgp::packet::{Packet, PacketParser};
        use pgp::types::{Password, StringToKey};
        use rand::SeedableRng;
        let mut rng = rand::rngs::StdRng::seed_from_u64(0xF0306);
        let alg = SymmetricKeyAlgorithm::AES256;
        let session_key: Vec<u8> = (1..=32).collect();
        for _ in 0..10_000 {
            let mut builder =
                MessageBuilder::from_bytes("", plaintext.to_vec()).seipd_v1(&mut rng, alg);
            builder.set_session_key(session_key.clone().into()).unwrap();
            for password in [first, second] {
                let s2k = StringToKey::new_iterated(&mut rng, HashAlgorithm::Sha256, 96);
                builder
                    .encrypt_with_password(s2k, &Password::from(password))
                    .unwrap();
            }
            let msg = builder.to_vec(&mut rng).unwrap();
            let skesk = match PacketParser::new(&msg[..]).next() {
                Some(Ok(Packet::SymKeyEncryptedSessionKey(s))) => s,
                other => panic!("the builder writes the SKESKs first: {other:?}"),
            };
            let message_key = PlainSessionKey::V3_4 {
                sym_alg: alg,
                key: session_key.clone().into(),
            };
            match decrypt_session_key_with_password(&skesk, &Password::from(second)) {
                Ok(key) if key != message_key => {
                    let one = skesk_len(&msg);
                    let two = one + skesk_len(&msg[one..]);
                    return (
                        msg[..one].to_vec(),
                        msg[one..two].to_vec(),
                        msg[two..].to_vec(),
                    );
                }
                _ => {}
            }
        }
        panic!("no packet the second password opens by chance in 10000 tries");
    }

    const CHANCE_FIRST: &str = "chance-first";
    const CHANCE_SECOND: &str = "chance-second";
    pw_cb!(pw_chance_first, b"chance-first");
    pw_cb!(pw_chance_second, b"chance-second");
    pw_cb!(pw_chance_wrong, b"chance-wrong");

    /// The message the second password opens only by its own packet.
    fn chance_message(plaintext: &[u8]) -> Vec<u8> {
        let (one, two, payload) =
            a_packet_that_opens_by_chance(CHANCE_FIRST, CHANCE_SECOND, plaintext);
        [one, two, payload].concat()
    }

    #[test]
    fn a_packet_a_password_opens_by_chance_does_not_hide_the_one_it_opens() {
        let msg = chance_message(b"opened by its own packet");
        for (pw, which) in [
            (pw_chance_second as GfrPasswordFetchCb, "second"),
            (pw_chance_first, "first"),
        ] {
            let out = decrypt_with_password(&msg, pw).unwrap_or_else(|e| {
                panic!(
                    "the {which} password opens it: {e:?} {}",
                    crate::err::last_error()
                )
            });
            assert_eq!(out.data, b"opened by its own packet", "{which}");
        }
    }

    #[test]
    fn a_file_a_password_opens_by_its_second_packet_decrypts() {
        let dir = tempfile::tempdir().unwrap();
        let input = dir.path().join("in.pgp");
        let output = dir.path().join("out.txt");
        std::fs::write(&input, chance_message(b"a file")).unwrap();
        cb::clear_seckey_answer();
        decrypt_and_verify_file_internal(
            0,
            input.to_str().unwrap(),
            output.to_str().unwrap(),
            false,
            Some(cb::seckey_none),
            Some(pw_chance_second),
            None,
            std::ptr::null_mut(),
        )
        .unwrap_or_else(|e| panic!("{e:?} {}", crate::err::last_error()));
        assert_eq!(std::fs::read(&output).unwrap(), b"a file");
    }

    /// Decrypt the message in `input` with the second password into
    /// `stage`, as gfpipe does.
    fn decrypt_into_stage<W: Restage + Send + Sync>(
        input: &Path,
        stage: W,
    ) -> Result<DecryptAndVerifyStreamResultInternal, GfrStatus> {
        cb::clear_seckey_answer();
        let file = File::open(input).unwrap();
        let len = file.metadata().unwrap().len();
        decrypt_and_verify_stream_into_stage_internal(
            0,
            file,
            len,
            stage,
            false,
            Some(cb::seckey_none),
            Some(pw_chance_second),
            None,
            std::ptr::null_mut(),
        )
    }

    #[test]
    fn a_stream_a_password_opens_by_its_second_packet_decrypts() {
        let dir = tempfile::tempdir().unwrap();
        let input = dir.path().join("in.pgp");
        std::fs::write(&input, chance_message(b"a stream")).unwrap();
        // A stage file, as gfpipe writes one beside its output.
        let mut stage = tempfile::tempfile().unwrap();
        decrypt_into_stage(&input, &mut stage)
            .unwrap_or_else(|e| panic!("{e:?} {}", crate::err::last_error()));
        let mut staged = Vec::new();
        stage.seek(SeekFrom::Start(0)).unwrap();
        stage.read_to_end(&mut staged).unwrap();
        assert_eq!(staged, b"a stream");
        // Standard output, held in memory first.
        let mut out = Vec::new();
        through_held_stage(&mut out, "decrypted", |stage| {
            decrypt_into_stage(&input, stage)
        })
        .result
        .unwrap_or_else(|e| panic!("{e:?} {}", crate::err::last_error()));
        assert_eq!(out, b"a stream");
    }

    #[test]
    fn an_archive_a_password_opens_by_its_second_packet_extracts() {
        let mut tar = tar::Builder::new(Vec::new());
        let mut header = tar::Header::new_gnu();
        header.set_size(10);
        header.set_mode(0o644);
        header.set_cksum();
        tar.append_data(&mut header, "inside.txt", &b"an archive"[..])
            .unwrap();
        let dir = tempfile::tempdir().unwrap();
        let input = dir.path().join("in.pgp");
        let output = dir.path().join("out");
        std::fs::write(&input, chance_message(&tar.into_inner().unwrap())).unwrap();
        cb::clear_seckey_answer();
        decrypt_and_verify_archive_internal(
            0,
            input.to_str().unwrap(),
            output.to_str().unwrap(),
            false,
            Some(cb::seckey_none),
            Some(pw_chance_second),
            None,
            std::ptr::null_mut(),
        )
        .unwrap_or_else(|e| panic!("{e:?} {}", crate::err::last_error()));
        assert_eq!(
            std::fs::read(output.join("inside.txt")).unwrap(),
            b"an archive"
        );
    }

    /// How a decryption failed: its status and detail.
    fn failure_of(result: Result<DecryptResultInternal, GfrStatus>) -> (GfrStatus, String) {
        match result {
            Ok(_) => panic!("decrypted"),
            Err(status) => (status, crate::err::last_error()),
        }
    }

    #[test]
    fn a_wrong_password_fails_as_before() {
        // Neither packet opens: a wrong password, said plainly.
        let msg = chance_message(b"never shown");
        let (status, detail) = failure_of(decrypt_with_password(&msg, pw_chance_wrong));
        assert_eq!(status, GfrStatus::ErrorBadPassphrase, "{detail}");
        assert!(detail.contains("password does not open"), "{detail}");

        // Only the packet the password opens by chance: its wrong key fails
        // on the payload, which may be a modified message as well.
        let (one, _, payload) =
            a_packet_that_opens_by_chance(CHANCE_FIRST, CHANCE_SECOND, b"never shown");
        let alone = failure_of(decrypt_with_password(
            &[one.clone(), payload.clone()].concat(),
            pw_chance_second,
        ));
        assert_eq!(alone.0, GfrStatus::ErrorDataCorrupted, "{}", alone.1);
        assert!(alone.1.ends_with(UNCONFIRMED_PASSWORD_HINT), "{}", alone.1);

        // With another packet that yields a key for any password, both keys
        // are tried and fail: the first one's failure is what is reported.
        let mut rng = <rand::rngs::StdRng as rand::SeedableRng>::seed_from_u64(1);
        let both = failure_of(decrypt_with_password(
            &[one, no_esk_packet(&mut rng), payload].concat(),
            pw_chance_second,
        ));
        assert_eq!(both, alone);
    }

    /// A message whose payload is under the key `password` derives from a
    /// v4 packet with no encrypted session key, behind `decoys` such packets
    /// for other passwords: each yields a wrong key for any password, so the
    /// payload is tried with `decoys` wrong keys first.
    fn behind_decoys(decoys: usize, password: &str) -> Vec<u8> {
        use pgp::composed::MessageBuilder;
        use pgp::crypto::hash::HashAlgorithm;
        use pgp::ser::Serialize;
        use pgp::types::{Password, StringToKey};
        use rand::SeedableRng;
        let mut rng = rand::rngs::StdRng::seed_from_u64(0xDEC0);
        let alg = SymmetricKeyAlgorithm::AES256;
        let s2k = StringToKey::new_iterated(&mut rng, HashAlgorithm::Sha256, 96);
        let session_key = s2k.derive_key(password.as_bytes(), alg.key_size()).unwrap();
        let mut body = vec![4, u8::from(alg)];
        s2k.to_writer(&mut body).unwrap();
        let opening = packets::packet(3, &body);
        let mut builder =
            MessageBuilder::from_bytes("", &b"behind decoys"[..]).seipd_v1(&mut rng, alg);
        builder.set_session_key(session_key).unwrap();
        // The builder needs a packet of its own; it is dropped below.
        let s2k = StringToKey::new_iterated(&mut rng, HashAlgorithm::Sha256, 96);
        builder
            .encrypt_with_password(s2k, &Password::from("dropped"))
            .unwrap();
        let built = builder.to_vec(&mut rng).unwrap();
        let mut msg: Vec<u8> = (0..decoys).flat_map(|_| no_esk_packet(&mut rng)).collect();
        msg.extend(opening);
        msg.extend_from_slice(&built[skesk_len(&built)..]);
        msg
    }

    #[test]
    fn a_password_is_tried_with_no_more_than_eight_keys() {
        assert_eq!(MAX_PASSWORD_KEYS, 8);
        pw_cb!(pw_decoys, b"behind-decoys");
        // The eighth key is still tried.
        let msg = behind_decoys(MAX_PASSWORD_KEYS - 1, "behind-decoys");
        let out = decrypt_with_password(&msg, pw_decoys)
            .unwrap_or_else(|e| panic!("{e:?} {}", crate::err::last_error()));
        assert_eq!(out.data, b"behind decoys");
        // The ninth is not: the first key's failure is reported.
        let msg = behind_decoys(MAX_PASSWORD_KEYS, "behind-decoys");
        let (status, detail) = failure_of(decrypt_with_password(&msg, pw_decoys));
        assert_ne!(status, GfrStatus::ErrorBadPassphrase, "{detail}");
        assert!(another_key_may_open(status), "{status:?} {detail}");
    }

    #[test]
    fn appendix_a5_locked_v6_secret_key_unlocks_with_its_passphrase() {
        // §3.7.2.1 S2K usage octet 253 (AEAD) with an Argon2 specifier -- the
        // combination the RFC recommends for v6 secret keys.
        use pgp::composed::Deserializable;
        use pgp::types::Password;
        let (key, _) = pgp::composed::SignedSecretKey::from_string(rfc9580::A5_V6_SECRET_LOCKED)
            .expect("A.5 parses");
        let pw = String::from_utf8_lossy(rfc9580::A5_PASSPHRASE).into_owned();
        assert!(key.unlock(&Password::from(pw), |_, _| Ok(())).is_ok());
    }

    #[test]
    fn appendix_a5_locked_key_refuses_a_wrong_passphrase() {
        use pgp::composed::Deserializable;
        use pgp::types::Password;
        let (key, _) = pgp::composed::SignedSecretKey::from_string(rfc9580::A5_V6_SECRET_LOCKED)
            .expect("A.5 parses");
        assert!(key.unlock(&Password::from("wrong"), |_, _| Ok(())).is_err());
    }

    #[test]
    fn appendix_a4_and_a5_are_the_same_key() {
        // The locked and unlocked samples differ only in secret-key
        // protection, so the fingerprints must match.
        use pgp::composed::Deserializable;
        use pgp::types::KeyDetails;
        let (unlocked, _) =
            pgp::composed::SignedSecretKey::from_string(rfc9580::A4_V6_SECRET_UNLOCKED)
                .expect("A.4 parses");
        let (locked, _) = pgp::composed::SignedSecretKey::from_string(rfc9580::A5_V6_SECRET_LOCKED)
            .expect("A.5 parses");
        assert_eq!(
            unlocked.primary_key.fingerprint().to_string(),
            locked.primary_key.fingerprint().to_string()
        );
    }

    #[test]
    fn appendix_a3_and_a4_agree_on_the_fingerprint() {
        use pgp::composed::Deserializable;
        use pgp::types::KeyDetails;
        let (cert, _) =
            pgp::composed::SignedPublicKey::from_string(rfc9580::A3_V6_CERT).expect("A.3");
        let (secret, _) =
            pgp::composed::SignedSecretKey::from_string(rfc9580::A4_V6_SECRET_UNLOCKED)
                .expect("A.4");
        assert_eq!(
            cert.primary_key.fingerprint().to_string(),
            secret.primary_key.fingerprint().to_string()
        );
        assert_eq!(
            cert.primary_key.fingerprint().to_string().to_uppercase(),
            rfc9580::A3_PRIMARY_FINGERPRINT
        );
    }

    // -- the committed corpus ------------------------------------------------

    #[test]
    fn a_v1_seipd_mdc_message_decrypts() {
        // §5.13.1: CFB plus a trailing SHA-1 modification detection code.
        let res = decrypt_with_key(
            corpus::ENC_V1SEIPD_MDC,
            corpus::KEY1_SECRET,
            Some(pw_corpus),
        )
        .expect("decrypt");
        assert_eq!(res.data, corpus::PAYLOAD);
    }

    #[test]
    fn a_symmetric_v1_message_decrypts_with_its_passphrase() {
        let res = decrypt_with_password(corpus::ENC_SYMMETRIC_V1, pw_corpus).expect("decrypt");
        assert_eq!(res.data, corpus::PAYLOAD);
    }

    #[test]
    fn a_symmetric_v2_message_decrypts_with_its_passphrase() {
        // Despite its name, this vector is a v4 SKESK (§5.3.1) + v1 SEIPD
        // (§5.13.1); the v6 SKESK + v2 SEIPD path is covered by A.9 - A.11.
        let res = decrypt_with_password(corpus::ENC_SYMMETRIC_V2, pw_corpus).expect("decrypt");
        assert_eq!(res.data, corpus::PAYLOAD);
    }

    #[test]
    fn a_multi_recipient_message_decrypts_with_one_of_the_keys() {
        let res = decrypt_with_key(
            corpus::ENC_MULTI_RECIPIENT,
            corpus::KEY1_SECRET,
            Some(pw_corpus),
        )
        .expect("decrypt");
        assert_eq!(res.data, corpus::PAYLOAD);
    }

    #[test]
    fn a_decrypted_message_reports_its_recipients() {
        let res = decrypt_with_key(
            corpus::ENC_V1SEIPD_MDC,
            corpus::KEY1_SECRET,
            Some(pw_corpus),
        )
        .expect("decrypt");
        assert!(!res.recipients.is_empty());
    }

    // -- §13.7 malleable ciphertext ------------------------------------------

    #[test]
    fn a_legacy_sed_packet_is_refused() {
        // §13.7 / §5.7: "This packet is obsolete. An implementation MUST NOT
        // create this packet. An implementation SHOULD reject such a packet
        // and stop processing the message." A refusal by policy, not
        // malformed input: the packet itself is well-formed.
        assert_eq!(
            decrypt_with_key(corpus::ENC_SED_TAG9, corpus::KEY1_SECRET, Some(pw_corpus)).err(),
            Some(GfrStatus::ErrorUnsupportedFeature),
            "an unauthenticated SED payload must never be decrypted"
        );
        let detail = crate::err::last_error();
        assert!(detail.contains("Symmetrically Encrypted Data"), "{detail}");
    }

    #[test]
    fn a_pkesk_without_a_payload_fails() {
        assert!(
            decrypt_with_key(corpus::PKESK_NO_SEIPD, corpus::KEY1_SECRET, Some(pw_corpus)).is_err()
        );
    }

    #[test]
    fn a_tampered_mdc_is_detected() {
        // §5.13.1: "A mismatch of the hash indicates that the message has been
        // modified and MUST be treated as a security problem."
        let mut tampered = corpus::ENC_V1SEIPD_MDC.to_vec();
        let last = tampered.len() - 8;
        tampered[last] ^= 0xFF;
        assert_eq!(
            decrypt_with_key(&tampered, corpus::KEY1_SECRET, Some(pw_corpus)).err(),
            Some(GfrStatus::ErrorDataCorrupted),
            "a corrupted MDC must not release plaintext"
        );
        let detail = crate::err::last_error();
        assert!(detail.contains("modification detection code"), "{detail}");
    }

    #[test]
    fn a_tampered_aead_tag_is_detected() {
        // §13.7: "if the authentication tag fails to verify, the
        // implementation MUST NOT attempt to parse nor release decrypted data".
        // Tamper the binary body's final byte, which lies inside the final
        // authentication tag (§5.13.2), so the PKESK and the armor stay intact
        // and only the AEAD check can catch it.
        let binary = crate::crypto::dearmor_all(rfc9580::A8_X25519_AEAD_OCB.as_bytes());
        let tampered = crate::testutil::seipd::flipped(&binary, -1);
        assert_eq!(
            decrypt_with_key(&tampered, rfc9580::A4_V6_SECRET_UNLOCKED, None).err(),
            Some(GfrStatus::ErrorDataCorrupted)
        );
        let detail = crate::err::last_error();
        assert!(detail.contains("AEAD authentication failed"), "{detail}");
    }

    #[test]
    fn a_truncated_ciphertext_fails_cleanly() {
        for n in [16usize, 64, 128] {
            let prefix = packets::truncate_at(corpus::ENC_V1SEIPD_MDC, n);
            let outcome = std::panic::catch_unwind(|| {
                decrypt_with_key(&prefix, corpus::KEY1_SECRET, Some(pw_corpus)).is_ok()
            });
            assert_eq!(
                outcome.ok(),
                Some(false),
                "a {n}-byte prefix must not decrypt"
            );
        }
    }

    #[test]
    fn a_wrong_passphrase_on_a_symmetric_message_fails() {
        // A v4 password packet without an encrypted session key yields a key
        // for any password (RFC 9580 §5.3): a wrong one surfaces only as the
        // payload's integrity failure. The status stays an integrity failure
        // (nothing is released), but the detail must not claim tampering
        // alone when the likelier cause is a mistyped password.
        let result = decrypt_with_password(corpus::ENC_SYMMETRIC_V1, pw_password);
        assert_eq!(result.err(), Some(GfrStatus::ErrorDataCorrupted));
        let detail = crate::err::last_error();
        assert!(detail.contains("wrong password"), "{detail}");
    }

    #[test]
    fn a_missing_secret_key_fails() {
        cb::clear_seckey_answer();
        let result = decrypt_internal(
            0,
            corpus::ENC_V1SEIPD_MDC,
            Some(cb::seckey_none),
            Some(pw_corpus),
            std::ptr::null_mut(),
        );
        assert_eq!(
            result.err(),
            Some(GfrStatus::ErrorNoKey),
            "{}",
            crate::err::last_error()
        );
        let detail = crate::err::last_error();
        assert!(detail.contains("no available secret key"), "{detail}");
    }

    #[test]
    fn a_cancelled_passphrase_prompt_surfaces_as_canceled() {
        // A deliberate user cancellation must not be reported as a generic
        // failure.
        match decrypt_with_password(corpus::ENC_SYMMETRIC_V1, cb::pwd_cancelled) {
            Err(status) => assert_eq!(status, GfrStatus::ErrorCanceled),
            Ok(_) => panic!("a cancelled prompt must not yield plaintext"),
        }
    }

    #[test]
    fn decrypting_garbage_fails_cleanly() {
        assert!(decrypt_with_key(corpus::GARBAGE, corpus::KEY1_SECRET, Some(pw_corpus)).is_err());
    }

    #[test]
    fn decrypting_an_empty_buffer_fails_cleanly() {
        assert!(decrypt_with_key(corpus::EMPTY, corpus::KEY1_SECRET, Some(pw_corpus)).is_err());
    }

    #[test]
    fn decrypting_never_panics_on_adversarial_input() {
        for vector in [
            corpus::GARBAGE,
            corpus::EMPTY,
            corpus::ENC_SED_TAG9,
            corpus::PKESK_NO_SEIPD,
            corpus::TRUNCATED_ARMOR.as_bytes(),
            corpus::CORRUPT_CRC.as_bytes(),
            corpus::SIG_GOOD_DETACHED,
        ] {
            let outcome = std::panic::catch_unwind(|| {
                decrypt_with_key(vector, corpus::KEY1_SECRET, Some(pw_corpus)).is_ok()
            });
            assert!(outcome.is_ok(), "panicked on an adversarial vector");
        }
    }

    // -- §13.14 compression limits --------------------------------------------

    #[test]
    fn the_compression_nesting_cap_is_sixteen_layers() {
        assert_eq!(MAX_COMPRESSION_LAYERS, 16);
    }

    // -- round-trips against our own encryptor ---------------------------------

    #[test]
    fn a_message_we_encrypt_decrypts_back() {
        let key = &keys::V4_SIGN;
        let encrypted = crate::crypto::encrypt_internal(
            0,
            "",
            b"round trip payload",
            &[&key.public_armored],
            true,
        )
        .expect("encrypt");
        let res = decrypt_with_key(&encrypted.data, &key.secret_armored, None).expect("decrypt");
        assert_eq!(res.data, b"round trip payload");
    }

    #[test]
    fn a_v6_message_we_encrypt_decrypts_back() {
        let key = &keys::V6_SIGN;
        let encrypted =
            crate::crypto::encrypt_internal(0, "", b"v6 payload", &[&key.public_armored], true)
                .expect("encrypt");
        let res = decrypt_with_key(&encrypted.data, &key.secret_armored, None).expect("decrypt");
        assert_eq!(res.data, b"v6 payload");
    }

    #[test]
    fn a_binary_payload_survives_a_round_trip() {
        let key = &keys::V4_SIGN;
        let payload: Vec<u8> = (0..=255u8).cycle().take(8192).collect();
        let encrypted =
            crate::crypto::encrypt_internal(0, "", &payload, &[&key.public_armored], false)
                .expect("encrypt");
        let res = decrypt_with_key(&encrypted.data, &key.secret_armored, None).expect("decrypt");
        assert_eq!(res.data, payload);
    }

    // -- SEIPD v1 read mode and the file paths -----------------------------------

    /// A binary v1 SEIPD message (v4 recipient) carrying `len` bytes.
    fn v1_message(len: usize) -> (Vec<u8>, Vec<u8>) {
        let payload: Vec<u8> = (0..=255u8).cycle().take(len).collect();
        let out = crate::crypto::encrypt_internal(
            0,
            "",
            &payload,
            &[&keys::V4_SIGN.public_armored],
            false,
        )
        .expect("encrypt");
        (payload, out.data)
    }

    fn stream_decrypt(data: &[u8], sink: Sink) -> Result<Vec<u8>, GfrStatus> {
        cb::set_seckey_answer(&keys::V4_SIGN.secret_armored);
        let mut out = Vec::new();
        decrypt_message_stream(
            0,
            Cursor::new(data),
            &mut out,
            false,
            Some(cb::seckey_fetch),
            None,
            None,
            std::ptr::null_mut(),
            sink,
        )
        .map(|_| out)
    }

    const STAGED: Sink = Sink::Staged { ciphertext_len: 0 };

    /// Flip a byte inside the trailing MDC packet of a binary v1 message.
    fn tamper_mdc(data: &mut [u8]) {
        let last = data.len() - 8;
        data[last] ^= 0xFF;
    }

    #[test]
    fn check_first_mode_refuses_a_v1_message_over_its_cap() {
        // Pins the upstream trigger of the "Input stream too long for
        // ProtectedCheckFirst mode" report: rPGP buffers a v1 payload in full
        // and rejects it past `max_message_size` (1 GiB by default).
        let (_, data) = v1_message(64 * 1024);
        let sink = Sink::Memory {
            seipdv1_limit: 1024,
            ciphertext_len: data.len() as u64,
        };
        assert_eq!(
            stream_decrypt(&data, sink).err(),
            Some(GfrStatus::ErrorDataCorrupted)
        );
        let detail = crate::err::last_error();
        assert!(detail.contains("ProtectedCheckFirst"), "{detail}");
    }

    #[test]
    fn streaming_mode_decrypts_a_v1_message_over_the_check_first_cap() {
        let (payload, data) = v1_message(64 * 1024);
        assert_eq!(stream_decrypt(&data, STAGED).expect("decrypt"), payload);
    }

    #[test]
    fn streaming_mode_still_detects_a_tampered_mdc() {
        let (_, mut data) = v1_message(64 * 1024);
        tamper_mdc(&mut data);
        assert_eq!(
            stream_decrypt(&data, STAGED).err(),
            Some(GfrStatus::ErrorDataCorrupted)
        );
        let detail = crate::err::last_error();
        assert!(detail.contains("modification detection code"), "{detail}");
    }

    fn decrypt_file(in_path: &Path, out_path: &Path) -> Result<(), GfrStatus> {
        cb::set_seckey_answer(&keys::V4_SIGN.secret_armored);
        decrypt_and_verify_file_internal(
            0,
            in_path.to_str().unwrap(),
            out_path.to_str().unwrap(),
            false,
            Some(cb::seckey_fetch),
            None,
            None,
            std::ptr::null_mut(),
        )
        .map(|_| ())
    }

    fn dir_entries(dir: &Path) -> Vec<std::path::PathBuf> {
        let mut entries: Vec<_> = std::fs::read_dir(dir)
            .expect("read_dir")
            .map(|e| e.expect("entry").path())
            .collect();
        entries.sort();
        entries
    }

    #[test]
    fn a_v1_file_decrypts_to_the_output_path() {
        let dir = tempfile::tempdir().expect("tempdir");
        let (payload, data) = v1_message(64 * 1024);
        let in_path = dir.path().join("in.gpg");
        let out_path = dir.path().join("out.bin");
        std::fs::write(&in_path, &data).expect("write");

        decrypt_file(&in_path, &out_path).expect("decrypt");
        assert_eq!(std::fs::read(&out_path).expect("read"), payload);
        assert_eq!(dir_entries(dir.path()), vec![in_path, out_path]);
    }

    #[test]
    fn a_tampered_v1_file_leaves_no_output_behind() {
        // Streaming releases plaintext before the MDC is checked, so the file
        // path must stage it and never leave it under the output name.
        let dir = tempfile::tempdir().expect("tempdir");
        let (_, mut data) = v1_message(64 * 1024);
        tamper_mdc(&mut data);
        let in_path = dir.path().join("in.gpg");
        let out_path = dir.path().join("out.bin");
        std::fs::write(&in_path, &data).expect("write");

        assert_eq!(
            decrypt_file(&in_path, &out_path).err(),
            Some(GfrStatus::ErrorDataCorrupted)
        );
        assert!(!out_path.exists(), "no plaintext may reach the output path");
        assert_eq!(
            dir_entries(dir.path()),
            vec![in_path],
            "the staging file must be removed"
        );
    }

    #[test]
    fn a_failed_file_decrypt_keeps_an_existing_output_file() {
        let dir = tempfile::tempdir().expect("tempdir");
        let (_, mut data) = v1_message(1024);
        tamper_mdc(&mut data);
        let in_path = dir.path().join("in.gpg");
        let out_path = dir.path().join("out.bin");
        std::fs::write(&in_path, &data).expect("write");
        std::fs::write(&out_path, b"previous").expect("write");

        assert_eq!(
            decrypt_file(&in_path, &out_path).err(),
            Some(GfrStatus::ErrorDataCorrupted)
        );
        assert_eq!(std::fs::read(&out_path).expect("read"), b"previous");
    }

    #[test]
    fn a_tampered_v1_archive_extracts_nothing() {
        // The payload must be a real tar stream: anything else fails as
        // invalid data even if the MDC check (§5.13.1) were skipped.
        let dir = tempfile::tempdir().expect("tempdir");
        let src = dir.path().join("src");
        std::fs::create_dir_all(src.join("sub")).expect("mkdir");
        let payload: Vec<u8> = (0..=255u8).cycle().take(64 * 1024).collect();
        std::fs::write(src.join("a.bin"), &payload).expect("write");
        std::fs::write(src.join("sub/b.txt"), b"nested").expect("write");
        let in_path = dir.path().join("in.gpg");
        crate::crypto::encrypt_directory_internal(
            0,
            src.to_str().unwrap(),
            in_path.to_str().unwrap(),
            &[&keys::V4_SIGN.public_armored],
            false,
        )
        .expect("encrypt directory");
        std::fs::remove_dir_all(&src).expect("rm src");
        let mut data = std::fs::read(&in_path).expect("read");
        tamper_mdc(&mut data);
        let out_dir = dir.path().join("out");
        std::fs::write(&in_path, &data).expect("write");

        cb::set_seckey_answer(&keys::V4_SIGN.secret_armored);
        let res = decrypt_and_verify_archive_internal(
            0,
            in_path.to_str().unwrap(),
            out_dir.to_str().unwrap(),
            false,
            Some(cb::seckey_fetch),
            None,
            None,
            std::ptr::null_mut(),
        );
        assert_eq!(
            res.err(),
            Some(GfrStatus::ErrorDataCorrupted),
            "{}",
            crate::err::last_error()
        );
        assert!(
            !out_dir.exists(),
            "a failed archive decrypt creates nothing"
        );
        assert_eq!(
            dir_entries(dir.path()),
            vec![in_path],
            "the stage is removed"
        );
    }

    #[test]
    fn the_filename_hint_is_not_written_into_the_literal_packet() {
        // KNOWN GAP (upstream): `MessageBuilder::from_reader(file_name, ..)` in
        // pgp 0.20 accepts a filename and then emits an empty one, so the hint
        // the caller passes to `encrypt_internal` never reaches the wire and
        // `DecryptResultInternal::filename` comes back empty.
        //
        // This is *not* an RFC 9580 conformance problem -- §5.9 says an
        // implementation "SHOULD set the filename to the empty string", and
        // warns that the field is unauthenticated and must not be trusted. The
        // gap is only that the engine's API advertises a hint it cannot honour.
        // Pinned here so the day rPGP starts writing it, this test fails and
        // the behaviour change is noticed rather than assumed.
        let key = &keys::V4_SIGN;
        let encrypted = crate::crypto::encrypt_internal(
            0,
            "report.pdf",
            b"contents",
            &[&key.public_armored],
            false,
        )
        .expect("encrypt");
        let res = decrypt_with_key(&encrypted.data, &key.secret_armored, None).expect("decrypt");
        assert_eq!(res.data, b"contents", "the payload itself round-trips");
        assert_eq!(res.filename, "", "the hint is dropped upstream");
    }

    #[test]
    fn rpgp_itself_drops_the_filename_on_a_plain_literal_build() {
        // The isolation that identifies the previous test's cause as upstream
        // rather than a mistake at our call site.
        use pgp::composed::MessageBuilder;
        let mut out = Vec::new();
        let builder = MessageBuilder::from_reader(b"direct.txt".to_vec(), &b"x"[..]);
        builder
            .to_writer(&mut rand::rng(), &mut out)
            .expect("build");
        let msg = Message::from_bytes(std::io::Cursor::new(out)).expect("parse");
        let name = msg
            .literal_data_header()
            .expect("a readable message")
            .map(|h| String::from_utf8_lossy(h.file_name()).into_owned());
        assert_eq!(name.as_deref(), Some(""));
    }

    #[test]
    fn a_hand_built_literal_packet_does_carry_its_filename() {
        // And the parser reads it correctly when a producer actually writes
        // one -- so consuming a filename from another implementation works.
        let data = packets::literal(b'b', b"from-elsewhere.txt", 0, b"x");
        let msg = Message::from_bytes(std::io::Cursor::new(data)).expect("parse");
        assert_eq!(
            msg.literal_data_header()
                .expect("readable")
                .map(|h| h.file_name().to_vec()),
            Some(b"from-elsewhere.txt".to_vec())
        );
    }

    #[test]
    fn a_signed_message_keeps_its_filename() {
        // INV-ALL: the Literal Data packet is not always the top level. In a
        // signed message (RFC 9580 §10.3: "Signature Packet, OpenPGP
        // Message") it sits under the signature, and its filename must still
        // be reported.
        let key = &keys::V4_SIGN;
        let body = b"named and signed";
        let sig = crate::crypto::sign_internal(
            0,
            "",
            body,
            &[&key.secret_armored],
            None,
            GfrSignMode::Detached,
            false,
        )
        .unwrap()
        .data;
        let mut inner = sig;
        inner.extend_from_slice(&packets::literal(b'b', b"report.txt", 0, body));
        let msg = crate::testutil::seipd::v1_with_inner(key, &inner);
        let out = decrypt_with_key(&msg, &key.secret_armored, None).expect("decrypt");
        assert_eq!(out.data, body);
        assert_eq!(out.filename, "report.txt");
    }

    #[test]
    fn an_encrypted_message_inside_an_encrypted_message_is_never_output_as_plaintext() {
        // RFC 9580 §10.3: an Encrypted Message may contain another OpenPGP
        // Message, including an encrypted one. GF must either decrypt it too
        // or refuse; it must never hand out the inner ciphertext as the
        // decrypted plaintext.
        let key = &keys::V4_SIGN;
        let inner = crate::crypto::encrypt_internal(
            0,
            "",
            b"the real payload",
            &[&key.public_armored],
            false,
        )
        .unwrap()
        .data;
        // Directly nested, and nested under a signature (RFC 9580 §10.3:
        // "Signature Packet, OpenPGP Message").
        let sig = crate::crypto::sign_internal(
            0,
            "",
            &inner,
            &[&key.secret_armored],
            None,
            GfrSignMode::Detached,
            false,
        )
        .unwrap()
        .data;
        let mut signed_inner = sig;
        signed_inner.extend_from_slice(&inner);
        for (layout, content) in [
            ("direct", inner.clone()),
            ("under a signature", signed_inner),
        ] {
            let outer = crate::testutil::seipd::v1_with_inner(key, &content);
            match decrypt_with_key(&outer, &key.secret_armored, None) {
                Ok(out) => assert_eq!(
                    out.data, b"the real payload",
                    "{layout}: inner ciphertext returned as plaintext"
                ),
                Err(status) => assert_eq!(status, GfrStatus::ErrorUnsupportedFeature, "{layout}"),
            }
        }
    }

    #[test]
    fn a_v3_pkesk_to_x25519_must_name_an_aes_cipher() {
        // RFC 9580 §5.1.6 (X25519), §5.1.7 (X448), RFC 9980 §4.3.1 (ML-KEM):
        // with a v3 PKESK "the symmetric algorithm used MUST be AES-128,
        // AES-192, or AES-256"; the cipher octet is not protected by the
        // key wrap, so a receiver that honours another cipher lets the
        // sender (or a man in the middle) pick a weak one.
        use pgp::crypto::sym::SymmetricKeyAlgorithm;
        use pgp::types::KeyDetails;
        let key = &keys::V6_SIGN;
        assert!(
            key.secret
                .secret_subkeys
                .iter()
                .any(|s| s.key.algorithm() == pgp::crypto::public_key::PublicKeyAlgorithm::X25519),
            "precondition: the fixture encrypts to X25519"
        );
        let literal = packets::literal(b'b', b"", 0, b"cast5 payload");
        let control = crate::testutil::seipd::v1_with_inner_cipher(
            key,
            &literal,
            SymmetricKeyAlgorithm::AES128,
        );
        assert_eq!(
            decrypt_with_key(&control, &key.secret_armored, None)
                .unwrap()
                .data,
            b"cast5 payload",
            "control: an AES v3 PKESK opens"
        );
        for alg in [SymmetricKeyAlgorithm::CAST5, SymmetricKeyAlgorithm::Twofish] {
            let msg = crate::testutil::seipd::v1_with_inner_cipher(key, &literal, alg);
            assert_eq!(
                decrypt_with_key(&msg, &key.secret_armored, None).err(),
                Some(GfrStatus::ErrorInvalidData),
                "{alg:?}"
            );
        }
    }

    #[test]
    fn a_v3_session_key_whose_length_does_not_fit_its_cipher_is_refused() {
        // RFC 9980 §4.3.1: "a receiving implementation MUST check if the
        // length of the unwrapped symmetric key matches the symmetric
        // algorithm ID and abort". rPGP checks this for RSA and ECDH but not
        // for X25519, X448 and ML-KEM, whose cipher octet is outside the key
        // wrap: a 32-byte key labelled AES-128 reaches the payload.
        use pgp::composed::{Deserializable, SignedPublicKey};
        use pgp::crypto::sym::SymmetricKeyAlgorithm;
        use pgp::packet::{Packet, PublicKeyEncryptedSessionKey, SymEncryptedProtectedData};
        use pgp::ser::Serialize;
        use pgp::types::KeyDetails;
        let key = &keys::V6_SIGN;
        let cert = SignedPublicKey::from_string(&key.public_armored).unwrap().0;
        let subkey = cert
            .public_subkeys
            .iter()
            .find(|s| s.key.algorithm() == pgp::crypto::public_key::PublicKeyAlgorithm::X25519)
            .expect("precondition: an X25519 subkey");
        let mut rng = rand::rng();
        let long_key = SymmetricKeyAlgorithm::AES256.new_session_key(&mut rng);
        let alg = SymmetricKeyAlgorithm::AES128;
        let literal = packets::literal(b'b', b"", 0, b"mislabelled payload");
        let pkesk = PublicKeyEncryptedSessionKey::from_session_key_v3(
            &mut rng, &long_key, alg, subkey, false,
        )
        .expect("rPGP builds it");
        let seipd = SymEncryptedProtectedData::encrypt_seipdv1(
            &mut rng,
            SymmetricKeyAlgorithm::AES256,
            long_key.as_ref(),
            &literal,
        )
        .unwrap();
        let mut msg = Packet::from(pkesk).to_bytes().unwrap();
        msg.extend(Packet::from(seipd).to_bytes().unwrap());
        assert_eq!(
            decrypt_with_key(&msg, &key.secret_armored, None).err(),
            Some(GfrStatus::ErrorInvalidData)
        );
        assert!(
            crate::err::last_error().contains("takes 16"),
            "{}",
            crate::err::last_error()
        );
    }

    #[test]
    fn a_v6_session_key_that_does_not_fit_the_payload_is_skipped() {
        // A hidden recipient's packet is tried with every key, and RSA
        // decryption with the wrong one yields random data that can pass the
        // checksum. A session key of another length than the v2 SEIPD's
        // cipher takes must not hide the packet that does open the message.
        use pgp::composed::{Deserializable, RawSessionKey, SignedPublicKey};
        use pgp::crypto::aead::{AeadAlgorithm, ChunkSize};
        use pgp::packet::{Packet, PublicKeyEncryptedSessionKey, SymEncryptedProtectedData};
        use pgp::ser::Serialize;
        use pgp::types::KeyDetails;
        let key = &keys::V6_SIGN;
        let cert = SignedPublicKey::from_string(&key.public_armored).unwrap().0;
        let subkey = cert
            .public_subkeys
            .iter()
            .find(|s| s.key.algorithm() == pgp::crypto::public_key::PublicKeyAlgorithm::X25519)
            .expect("precondition: an X25519 subkey");
        let alg = SymmetricKeyAlgorithm::AES128;
        let session_key = alg.new_session_key(&mut rand::rng());
        let stray = RawSessionKey::from(vec![7u8; 24]);
        let seipd = SymEncryptedProtectedData::encrypt_seipdv2(
            &mut rand::rng(),
            alg,
            AeadAlgorithm::Ocb,
            ChunkSize::default(),
            session_key.as_ref(),
            &packets::literal(b'b', b"", 0, b"for the hidden"),
        )
        .unwrap();
        let seipd = Packet::from(seipd).to_bytes().unwrap();
        let sealed = |session_keys: &[&RawSessionKey]| {
            let mut msg = Vec::new();
            for session_key in session_keys {
                let pkesk = PublicKeyEncryptedSessionKey::from_session_key_v6(
                    &mut rand::rng(),
                    session_key,
                    subkey,
                    true,
                )
                .expect("rPGP builds it");
                msg.extend(Packet::from(pkesk).to_bytes().unwrap());
            }
            msg.extend_from_slice(&seipd);
            msg
        };

        assert_eq!(
            decrypt_with_key(&sealed(&[&stray, &session_key]), &key.secret_armored, None)
                .expect("the second packet opens the message")
                .data,
            b"for the hidden"
        );
        assert_eq!(
            decrypt_with_key(&sealed(&[&stray]), &key.secret_armored, None).err(),
            Some(GfrStatus::ErrorInvalidData)
        );
        assert!(
            crate::err::last_error().contains("takes 16"),
            "{}",
            crate::err::last_error()
        );
    }

    #[test]
    fn a_deprecated_or_unpreferred_cipher_is_reported() {
        // RFC 9580 §9.3: decrypting IDEA, TripleDES or CAST5 "SHOULD generate
        // a deprecation warning ... confidentiality is suspect"; §12.2: a
        // message in a cipher the keyholder does not prefer "SHOULD [be]
        // decrypt[ed] ... but it MUST warn the keyholder". V4_SIGN's ECDH
        // subkey may receive any cipher; its preferences are AES-256 and
        // AES-128.
        use pgp::crypto::sym::SymmetricKeyAlgorithm;
        let key = &keys::V4_SIGN;
        let literal = packets::literal(b'b', b"", 0, b"cipher check");
        let open = |alg| {
            let msg = crate::testutil::seipd::v1_with_inner_cipher(key, &literal, alg);
            decrypt_with_key(&msg, &key.secret_armored, None).expect("decrypts")
        };
        let aes = open(SymmetricKeyAlgorithm::AES128);
        assert_eq!(aes.cipher_warning, "", "AES-128 is always acceptable");
        let cast5 = open(SymmetricKeyAlgorithm::CAST5);
        assert_eq!(
            cast5.data, b"cipher check",
            "still decrypted (SHOULD decrypt)"
        );
        assert!(
            cast5.cipher_warning.contains("deprecated"),
            "{}",
            cast5.cipher_warning
        );
        let twofish = open(SymmetricKeyAlgorithm::Twofish);
        assert!(
            twofish.cipher_warning.contains("does not list"),
            "{}",
            twofish.cipher_warning
        );
        assert!(!twofish.cipher_warning.contains("deprecated"));
    }

    #[test]
    fn decrypting_with_the_wrong_key_fails() {
        let encrypted = crate::crypto::encrypt_internal(
            0,
            "",
            b"secret",
            &[&keys::V4_SIGN.public_armored],
            false,
        )
        .expect("encrypt");
        assert_eq!(
            decrypt_with_key(&encrypted.data, &keys::V6_SIGN.secret_armored, None).err(),
            Some(GfrStatus::ErrorNoKey)
        );
        let detail = crate::err::last_error();
        assert!(
            detail.contains("does not match any session-key packet"),
            "{detail}"
        );
    }

    #[test]
    fn decrypt_and_verify_reports_both_plaintext_and_signatures() {
        let key = &keys::V4_SIGN;
        let sealed = crate::crypto::encrypt_and_sign_internal(
            0,
            "",
            b"signed and sealed",
            &[&key.public_armored],
            &[&key.secret_armored],
            None,
            true,
        )
        .expect("encrypt+sign");

        cb::set_seckey_answer(&key.secret_armored);
        cb::set_pubkey_answer(&key.public_armored);
        let res = decrypt_and_verify_internal(
            0,
            &sealed.data,
            Some(cb::seckey_fetch),
            None,
            Some(cb::pubkey_fetch),
            std::ptr::null_mut(),
        )
        .expect("decrypt+verify");

        assert_eq!(res.data, b"signed and sealed");
        assert!(res.is_verified, "the embedded signature must verify");
        assert!(!res.signatures.is_empty());
    }

    #[test]
    fn decrypt_and_verify_without_the_signer_key_still_decrypts() {
        // Not having the signer's certificate must not block decryption; it
        // only leaves the signature unattributed.
        let key = &keys::V4_SIGN;
        let sealed = crate::crypto::encrypt_and_sign_internal(
            0,
            "",
            b"payload",
            &[&key.public_armored],
            &[&key.secret_armored],
            None,
            true,
        )
        .expect("encrypt+sign");

        cb::set_seckey_answer(&key.secret_armored);
        cb::clear_pubkey_answer();
        let res = decrypt_and_verify_internal(
            0,
            &sealed.data,
            Some(cb::seckey_fetch),
            None,
            Some(cb::pubkey_fetch),
            std::ptr::null_mut(),
        )
        .expect("decrypt+verify");

        assert_eq!(res.data, b"payload");
        assert!(!res.is_verified);
        assert_eq!(res.signatures.len(), 1, "the signature is still reported");
        assert_eq!(res.signatures[0].status, GfrSignatureStatus::NoKey);
    }
}

#[cfg(test)]
mod seipd_file_tests {
    //! SEIPD v1 / v2 file and archive decryption: the bounded-memory streaming
    //! path, its integrity guarantee (no unauthenticated plaintext is ever
    //! committed), and its interop with other implementations.
    //!
    //! Everything here is fast. Real files over the former 1 GiB `CheckFirst`
    //! limit live in `large_file_tests` (the dedicated large-file tier).

    use super::*;
    use crate::testutil::{cb, corpus, interop, keys, seipd};

    const SEED: u64 = 0x5E1D_0001;
    const PAYLOAD: usize = 256 * 1024;

    // -- helpers ---------------------------------------------------------------

    fn names(dir: &Path) -> Vec<String> {
        let mut names: Vec<String> = std::fs::read_dir(dir)
            .expect("read_dir")
            .map(|e| e.expect("entry").file_name().to_string_lossy().into_owned())
            .collect();
        names.sort();
        names
    }

    /// Decrypt `data` through the file path into `dir/out.bin`, as `key`,
    /// verifying against `signer_cert` when given.
    fn decrypt_file_as(
        dir: &Path,
        data: &[u8],
        key: &str,
        signer_cert: Option<&str>,
        stage_writer: StageWriter,
    ) -> Result<DecryptAndVerifyStreamResultInternal, GfrStatus> {
        let in_path = dir.join("in.pgp");
        std::fs::write(&in_path, data).unwrap();
        cb::set_seckey_answer(key);
        if let Some(cert) = signer_cert {
            cb::set_pubkey_answer(cert);
        }
        decrypt_file_staged(
            0,
            in_path.to_str().unwrap(),
            dir.join("out.bin").to_str().unwrap(),
            false,
            Some(cb::seckey_fetch),
            Some(cb::pwd_corpus),
            Some(if signer_cert.is_some() {
                cb::pubkey_fetch
            } else {
                cb::pubkey_none
            }),
            std::ptr::null_mut(),
            stage_writer,
        )
    }

    /// Assert a failed file decryption committed nothing: only the input is
    /// left (no output, no stage), or `out.bin` still holds `previous`.
    fn assert_nothing_committed(dir: &Path, previous: Option<&[u8]>) {
        match previous {
            None => assert_eq!(
                names(dir),
                vec!["in.pgp"],
                "no output and no stage may remain"
            ),
            Some(bytes) => {
                assert_eq!(names(dir), vec!["in.pgp", "out.bin"], "no stage may remain");
                assert_eq!(std::fs::read(dir.join("out.bin")).unwrap(), bytes);
            }
        }
    }

    fn memory_decrypt(data: &[u8], key: &str, limit: usize) -> Result<Vec<u8>, GfrStatus> {
        cb::set_seckey_answer(key);
        let mut out = Vec::new();
        decrypt_message_stream(
            0,
            Cursor::new(data),
            &mut out,
            false,
            Some(cb::seckey_fetch),
            Some(cb::pwd_corpus),
            None,
            std::ptr::null_mut(),
            Sink::Memory {
                seipdv1_limit: limit,
                ciphertext_len: data.len() as u64,
            },
        )
        .map(|_| out)
    }

    fn v1(len: usize) -> (Vec<u8>, Vec<u8>) {
        let payload = seipd::bytes(len, SEED);
        let data = seipd::message(&keys::V4_SIGN.public_armored, &payload, None);
        assert_eq!(
            crate::inspect::inspect(&data).blocks[0]
                .packets
                .last()
                .unwrap()
                .body_version(),
            Some(1)
        );
        (payload, data)
    }

    /// The smallest `CheckFirst` limit that accepts `data`.
    fn check_first_threshold(data: &[u8]) -> usize {
        let key = &keys::V4_SIGN.secret_armored;
        let (mut lo, mut hi) = (1usize, data.len() * 2);
        assert!(memory_decrypt(data, key, hi).is_ok());
        while lo < hi {
            let mid = (lo + hi) / 2;
            if memory_decrypt(data, key, mid).is_ok() {
                hi = mid;
            } else {
                lo = mid + 1;
            }
        }
        lo
    }

    // -- the read mode is fixed by the sink --------------------------------------

    #[test]
    fn only_the_staged_sink_streams_seipd_v1() {
        assert_eq!(
            memory_sink(0).seipdv1_mode(),
            Seipdv1ReadMode::CheckFirst {
                max_message_size: IN_MEMORY_SEIPDV1_LIMIT
            }
        );
        assert_eq!(IN_MEMORY_SEIPDV1_LIMIT, 1 << 30);
        assert_eq!(
            Sink::Staged { ciphertext_len: 0 }.seipdv1_mode(),
            Seipdv1ReadMode::Streaming
        );
    }

    #[test]
    fn the_staged_decompression_cap_scales_with_the_ciphertext() {
        // In memory, the cap scales with the ciphertext too: a flat 4 GiB let
        // a few kilobytes fill memory.
        assert_eq!(
            memory_sink(1024).decompression_cap(),
            crate::crypto::MIN_IN_MEMORY_DECOMPRESSION
        );
        assert_eq!(
            memory_sink(usize::MAX).decompression_cap(),
            MAX_DECOMPRESSED_OUTPUT_BYTES
        );
        // A 4.25 GiB GnuPG file must not hit the in-memory 4 GiB cap.
        let big = 4 * (1u64 << 30) + (1 << 28);
        assert!(
            Sink::Staged {
                ciphertext_len: big
            }
            .decompression_cap()
                >= big
        );
        // A tiny bomb is still stopped.
        assert_eq!(
            Sink::Staged {
                ciphertext_len: 1024
            }
            .decompression_cap(),
            MAX_DECOMPRESSED_OUTPUT_BYTES
        );
    }

    #[test]
    fn check_first_accepts_exactly_up_to_its_limit_and_the_file_path_ignores_it() {
        // Below, at and above a reduced CheckFirst limit, with the exact
        // threshold measured rather than guessed. The file path decrypts all
        // three, because it never uses CheckFirst.
        let (_, probe) = v1(16 * 1024);
        let overhead = check_first_threshold(&probe) - 16 * 1024;
        let limit = 64 * 1024;
        let at = limit - overhead;
        let key = &keys::V4_SIGN.secret_armored;

        for (len, memory_ok) in [(at / 2, true), (at, true), (at + 1, false), (at * 4, false)] {
            let (payload, data) = v1(len);
            if len == at {
                assert_eq!(
                    check_first_threshold(&data),
                    limit,
                    "payload {len} sits exactly at the limit"
                );
            }
            assert_eq!(
                memory_decrypt(&data, key, limit).is_ok(),
                memory_ok,
                "CheckFirst({limit}) on a {len}-byte payload"
            );

            let dir = tempfile::tempdir().unwrap();
            decrypt_file_as(dir.path(), &data, key, None, plain_stage_writer)
                .unwrap_or_else(|e| panic!("file path on a {len}-byte payload: {e:?}"));
            assert_eq!(std::fs::read(dir.path().join("out.bin")).unwrap(), payload);
        }
    }

    #[test]
    fn an_armored_file_decrypts_through_the_binary_file_path() {
        // The C++ layer always passes ascii=false; rPGP sniffs the armor.
        let payload = seipd::bytes(PAYLOAD, SEED);
        let armored = crate::crypto::encrypt_internal(
            0,
            "",
            &payload,
            &[&keys::V4_SIGN.public_armored],
            true,
        )
        .expect("encrypt")
        .data;
        let dir = tempfile::tempdir().unwrap();
        decrypt_file_as(
            dir.path(),
            &armored,
            &keys::V4_SIGN.secret_armored,
            None,
            plain_stage_writer,
        )
        .expect("decrypt");
        assert_eq!(std::fs::read(dir.path().join("out.bin")).unwrap(), payload);
    }

    // -- integrity: corruption never yields committed output -----------------------

    #[test]
    fn every_byte_of_the_final_mdc_is_checked() {
        // The 22 trailing ciphertext bytes encrypt the MDC packet (tag, length,
        // SHA-1). Flipping any of them must fail as corrupted data, with
        // nothing committed, through both the file and the memory path.
        let (_, data) = v1(PAYLOAD);
        let key = &keys::V4_SIGN.secret_armored;
        for back in 1..=22isize {
            let tampered = seipd::flipped(&data, -back);
            let dir = tempfile::tempdir().unwrap();
            assert_eq!(
                decrypt_file_as(dir.path(), &tampered, key, None, plain_stage_writer).err(),
                Some(GfrStatus::ErrorDataCorrupted),
                "byte -{back}"
            );
            assert_nothing_committed(dir.path(), None);
            assert_eq!(
                memory_decrypt(&tampered, key, IN_MEMORY_SEIPDV1_LIMIT).err(),
                Some(GfrStatus::ErrorDataCorrupted),
                "memory path, byte -{back}"
            );
        }
        assert!(crate::err::last_error().contains("integrity check failed"));
    }

    #[test]
    fn tampering_anywhere_in_the_payload_commits_nothing() {
        let (_, data) = v1(PAYLOAD);
        let key = &keys::V4_SIGN.secret_armored;
        let len = data.len() as isize;
        for at in [-(len / 2), -(len / 3), -1024, -23] {
            let dir = tempfile::tempdir().unwrap();
            assert_eq!(
                decrypt_file_as(
                    dir.path(),
                    &seipd::flipped(&data, at),
                    key,
                    None,
                    plain_stage_writer
                )
                .err(),
                Some(GfrStatus::ErrorDataCorrupted),
                "tamper at {at}"
            );
            assert_nothing_committed(dir.path(), None);
        }
    }

    #[test]
    fn truncated_ciphertext_commits_nothing() {
        let (_, data) = v1(PAYLOAD);
        let key = &keys::V4_SIGN.secret_armored;
        for cut in [1usize, 21, 22, 23, 4096, data.len() / 2, data.len() - 200] {
            let dir = tempfile::tempdir().unwrap();
            let short = &data[..data.len() - cut];
            assert!(
                decrypt_file_as(dir.path(), short, key, None, plain_stage_writer).is_err(),
                "truncated by {cut}"
            );
            assert_nothing_committed(dir.path(), None);
        }
    }

    #[test]
    fn malformed_ciphertext_commits_nothing() {
        let key = &keys::V4_SIGN.secret_armored;
        for data in [
            &b""[..],
            b"garbage",
            corpus::GARBAGE,
            corpus::PKESK_NO_SEIPD,
        ] {
            let dir = tempfile::tempdir().unwrap();
            assert!(decrypt_file_as(dir.path(), data, key, None, plain_stage_writer).is_err());
            assert_nothing_committed(dir.path(), None);
        }
    }

    #[test]
    fn a_failed_decryption_preserves_an_existing_output_file() {
        let (_, data) = v1(PAYLOAD);
        let dir = tempfile::tempdir().unwrap();
        std::fs::write(dir.path().join("out.bin"), b"previous").unwrap();
        assert_eq!(
            decrypt_file_as(
                dir.path(),
                &seipd::flipped(&data, -1),
                &keys::V4_SIGN.secret_armored,
                None,
                plain_stage_writer
            )
            .err(),
            Some(GfrStatus::ErrorDataCorrupted)
        );
        let detail = crate::err::last_error();
        assert!(detail.contains("modification detection code"), "{detail}");
        assert_nothing_committed(dir.path(), Some(b"previous"));
    }

    #[test]
    fn a_successful_decryption_replaces_an_existing_output_file() {
        let (payload, data) = v1(PAYLOAD);
        let dir = tempfile::tempdir().unwrap();
        std::fs::write(dir.path().join("out.bin"), b"previous").unwrap();
        decrypt_file_as(
            dir.path(),
            &data,
            &keys::V4_SIGN.secret_armored,
            None,
            plain_stage_writer,
        )
        .expect("decrypt");
        assert_eq!(std::fs::read(dir.path().join("out.bin")).unwrap(), payload);
        assert_eq!(names(dir.path()), vec!["in.pgp", "out.bin"]);
    }

    #[cfg(unix)]
    #[test]
    fn output_permissions_are_private_for_new_files_and_kept_for_replaced_ones() {
        use std::os::unix::fs::PermissionsExt;
        let (_, data) = v1(1024);
        let key = &keys::V4_SIGN.secret_armored;
        let dir = tempfile::tempdir().unwrap();
        let out = dir.path().join("out.bin");
        decrypt_file_as(dir.path(), &data, key, None, plain_stage_writer).expect("decrypt");
        assert_eq!(
            std::fs::metadata(&out).unwrap().permissions().mode() & 0o777,
            0o600
        );
        std::fs::set_permissions(&out, std::fs::Permissions::from_mode(0o644)).unwrap();
        decrypt_file_as(dir.path(), &data, key, None, plain_stage_writer).expect("decrypt");
        assert_eq!(
            std::fs::metadata(&out).unwrap().permissions().mode() & 0o777,
            0o644
        );
    }

    // -- fault injection -------------------------------------------------------------

    /// A stage that runs out of space after 64 KiB.
    struct FullDisk<'a> {
        file: &'a mut File,
        left: usize,
    }

    impl Write for FullDisk<'_> {
        fn write(&mut self, buf: &[u8]) -> std::io::Result<usize> {
            if self.left == 0 {
                return Err(std::io::Error::from(std::io::ErrorKind::StorageFull));
            }
            let n = buf.len().min(self.left);
            self.left -= n;
            self.file.write(&buf[..n])
        }
        fn flush(&mut self) -> std::io::Result<()> {
            self.file.flush()
        }
    }

    impl Restage for FullDisk<'_> {
        fn restage(&mut self) -> std::io::Result<()> {
            self.file.restage()
        }
    }

    fn full_disk_writer(file: &mut File) -> Box<dyn Restage + Send + Sync + '_> {
        Box::new(FullDisk {
            file,
            left: 64 * 1024,
        })
    }

    const CANCEL_CHANNEL: i32 = 0x5E1D;

    /// A stage that requests cancellation of [`CANCEL_CHANNEL`] after its
    /// first write, i.e. in the middle of the stream.
    struct CancelAfterFirstWrite<'a>(&'a mut File);

    impl Write for CancelAfterFirstWrite<'_> {
        fn write(&mut self, buf: &[u8]) -> std::io::Result<usize> {
            let n = self.0.write(buf)?;
            crate::cancel::set_cancelled(CANCEL_CHANNEL, true);
            Ok(n)
        }
        fn flush(&mut self) -> std::io::Result<()> {
            self.0.flush()
        }
    }

    impl Restage for CancelAfterFirstWrite<'_> {
        fn restage(&mut self) -> std::io::Result<()> {
            self.0.restage()
        }
    }

    fn cancelling_writer(file: &mut File) -> Box<dyn Restage + Send + Sync + '_> {
        Box::new(CancelAfterFirstWrite(file))
    }

    #[test]
    fn a_full_disk_is_an_output_error_and_commits_nothing() {
        let (_, data) = v1(PAYLOAD);
        let dir = tempfile::tempdir().unwrap();
        std::fs::write(dir.path().join("out.bin"), b"previous").unwrap();
        assert_eq!(
            decrypt_file_as(
                dir.path(),
                &data,
                &keys::V4_SIGN.secret_armored,
                None,
                full_disk_writer
            )
            .err(),
            Some(GfrStatus::ErrorIo)
        );
        assert!(crate::err::last_error().contains("cannot write the decrypted output"));
        assert_nothing_committed(dir.path(), Some(b"previous"));
    }

    #[test]
    fn cancelling_mid_stream_commits_nothing() {
        let (_, data) = v1(PAYLOAD);
        let dir = tempfile::tempdir().unwrap();
        let in_path = dir.path().join("in.pgp");
        std::fs::write(&in_path, &data).unwrap();
        cb::set_seckey_answer(&keys::V4_SIGN.secret_armored);
        crate::cancel::set_cancelled(CANCEL_CHANNEL, false);
        let res = decrypt_file_staged(
            CANCEL_CHANNEL,
            in_path.to_str().unwrap(),
            dir.path().join("out.bin").to_str().unwrap(),
            false,
            Some(cb::seckey_fetch),
            None,
            None,
            std::ptr::null_mut(),
            cancelling_writer,
        );
        crate::cancel::set_cancelled(CANCEL_CHANNEL, false);
        assert_eq!(res.err(), Some(GfrStatus::ErrorCanceled));
        assert_nothing_committed(dir.path(), None);
    }

    #[test]
    fn a_failed_commit_keeps_the_destination_and_removes_the_stage() {
        // The destination is a directory, which a file cannot replace.
        let (_, data) = v1(PAYLOAD);
        let dir = tempfile::tempdir().unwrap();
        std::fs::create_dir(dir.path().join("out.bin")).unwrap();
        assert_eq!(
            decrypt_file_as(
                dir.path(),
                &data,
                &keys::V4_SIGN.secret_armored,
                None,
                plain_stage_writer
            )
            .err(),
            Some(GfrStatus::ErrorIo)
        );
        assert_eq!(names(dir.path()), vec!["in.pgp", "out.bin"]);
        assert!(dir.path().join("out.bin").is_dir());
    }

    #[test]
    fn a_missing_output_directory_or_input_creates_nothing() {
        let (_, data) = v1(1024);
        let dir = tempfile::tempdir().unwrap();
        let in_path = dir.path().join("in.pgp");
        std::fs::write(&in_path, &data).unwrap();
        cb::set_seckey_answer(&keys::V4_SIGN.secret_armored);
        let run = |input: &Path, output: &Path| {
            decrypt_and_verify_file_internal(
                0,
                input.to_str().unwrap(),
                output.to_str().unwrap(),
                false,
                Some(cb::seckey_fetch),
                None,
                None,
                std::ptr::null_mut(),
            )
            .err()
        };
        assert_eq!(
            run(&in_path, &dir.path().join("missing/out.bin")),
            Some(GfrStatus::ErrorIo)
        );
        assert_eq!(
            run(&dir.path().join("absent.pgp"), &dir.path().join("out.bin")),
            Some(GfrStatus::ErrorIo)
        );
        assert_eq!(names(dir.path()), vec!["in.pgp"]);
    }

    // -- signatures are reported separately from integrity -----------------------------

    #[test]
    fn a_signed_message_reports_mdc_and_signature_results_separately() {
        let payload = seipd::bytes(PAYLOAD, SEED);
        let key = &*keys::V4_SIGN;
        let data = seipd::message(&key.public_armored, &payload, Some(key));

        // Authentic, signer known: plaintext committed and verified.
        let dir = tempfile::tempdir().unwrap();
        let res = decrypt_file_as(
            dir.path(),
            &data,
            &key.secret_armored,
            Some(&key.public_armored),
            plain_stage_writer,
        )
        .expect("decrypt");
        assert!(res.is_verified);
        assert!(
            res.signatures
                .iter()
                .all(|s| s.status == GfrSignatureStatus::Valid)
        );
        assert_eq!(std::fs::read(dir.path().join("out.bin")).unwrap(), payload);

        // Authentic, signer unknown: integrity holds, so the plaintext is
        // committed, but the signature is not reported valid.
        let dir = tempfile::tempdir().unwrap();
        let res = decrypt_file_as(
            dir.path(),
            &data,
            &key.secret_armored,
            None,
            plain_stage_writer,
        )
        .expect("an unverifiable signature does not make the data unauthentic");
        assert!(!res.is_verified);
        assert!(!res.signatures.is_empty());
        assert!(
            res.signatures
                .iter()
                .all(|s| s.status != GfrSignatureStatus::Valid)
        );
        assert_eq!(std::fs::read(dir.path().join("out.bin")).unwrap(), payload);

        // MDC broken: an integrity failure, never a signature result.
        let dir = tempfile::tempdir().unwrap();
        assert_eq!(
            decrypt_file_as(
                dir.path(),
                &seipd::flipped(&data, -1),
                &key.secret_armored,
                Some(&key.public_armored),
                plain_stage_writer
            )
            .err(),
            Some(GfrStatus::ErrorDataCorrupted)
        );
        assert_nothing_committed(dir.path(), None);
    }

    // -- formats: legacy rPGP output, post-quantum keys, SEIPD v2 ------------------------

    #[test]
    fn legacy_rpgp_v1_output_to_v4_v6_and_pq_keys_still_decrypts() {
        // What GpgFrontend wrote before format selection existed, including
        // the original report's post-quantum (ML-KEM) key.
        let payload = seipd::bytes(PAYLOAD, SEED);
        for key in [&*keys::V4_SIGN, &*keys::V6_SIGN, &*keys::V6_PQ] {
            let data = seipd::legacy_v1_message(key, Cursor::new(payload.clone()));
            let dir = tempfile::tempdir().unwrap();
            decrypt_file_as(
                dir.path(),
                &data,
                &key.secret_armored,
                None,
                plain_stage_writer,
            )
            .expect("legacy v1 file");
            assert_eq!(std::fs::read(dir.path().join("out.bin")).unwrap(), payload);

            let dir = tempfile::tempdir().unwrap();
            assert_eq!(
                decrypt_file_as(
                    dir.path(),
                    &seipd::flipped(&data, -1),
                    &key.secret_armored,
                    None,
                    plain_stage_writer
                )
                .err(),
                Some(GfrStatus::ErrorDataCorrupted)
            );
            assert_nothing_committed(dir.path(), None);
        }
    }

    #[test]
    fn seipd_v2_files_get_the_same_transactional_guarantee() {
        let payload = seipd::bytes(PAYLOAD, SEED);
        for key in [&*keys::V6_SIGN, &*keys::V6_PQ] {
            let data = seipd::message(&key.public_armored, &payload, None);
            assert_eq!(
                crate::inspect::inspect(&data).blocks[0]
                    .packets
                    .last()
                    .unwrap()
                    .body_version(),
                Some(2)
            );
            let dir = tempfile::tempdir().unwrap();
            decrypt_file_as(
                dir.path(),
                &data,
                &key.secret_armored,
                None,
                plain_stage_writer,
            )
            .expect("v2");
            assert_eq!(std::fs::read(dir.path().join("out.bin")).unwrap(), payload);

            for back in [1isize, 16, 17, 4096] {
                let dir = tempfile::tempdir().unwrap();
                assert_eq!(
                    decrypt_file_as(
                        dir.path(),
                        &seipd::flipped(&data, -back),
                        &key.secret_armored,
                        None,
                        plain_stage_writer
                    )
                    .err(),
                    Some(GfrStatus::ErrorDataCorrupted),
                    "v2 tamper at -{back}"
                );
                assert_nothing_committed(dir.path(), None);
            }
        }
    }

    // -- archives ------------------------------------------------------------------------

    fn sample_tree(root: &Path) {
        std::fs::create_dir_all(root.join("sub")).unwrap();
        std::fs::write(root.join("a.bin"), seipd::bytes(PAYLOAD, SEED)).unwrap();
        std::fs::write(root.join("sub/b.txt"), b"nested").unwrap();
    }

    fn encrypt_tree(src: &Path, out: &Path, key: &keys::Fixture) {
        crate::crypto::encrypt_directory_internal(
            0,
            src.to_str().unwrap(),
            out.to_str().unwrap(),
            &[&key.public_armored],
            false,
        )
        .expect("encrypt directory");
    }

    fn decrypt_archive(
        input: &Path,
        out_dir: &Path,
        key: &str,
        writer: StageWriter,
    ) -> Result<(), GfrStatus> {
        cb::set_seckey_answer(key);
        decrypt_archive_staged(
            0,
            input.to_str().unwrap(),
            out_dir.to_str().unwrap(),
            false,
            Some(cb::seckey_fetch),
            None,
            None,
            std::ptr::null_mut(),
            writer,
        )
        .map(|_| ())
    }

    #[test]
    fn an_archive_round_trips_into_a_new_and_an_existing_directory() {
        let dir = tempfile::tempdir().unwrap();
        let src = dir.path().join("src");
        sample_tree(&src);
        let enc = dir.path().join("tree.tar.gpg");
        encrypt_tree(&src, &enc, &keys::V4_SIGN);
        let key = &keys::V4_SIGN.secret_armored;

        let fresh = dir.path().join("fresh");
        decrypt_archive(&enc, &fresh, key, plain_stage_writer).expect("decrypt");
        // The archive holds the directory's contents at its top level.
        assert_eq!(names(&fresh), vec!["a.bin", "sub"]);
        assert_eq!(std::fs::read(fresh.join("sub/b.txt")).unwrap(), b"nested");
        assert_eq!(
            std::fs::read(fresh.join("a.bin")).unwrap(),
            seipd::bytes(PAYLOAD, SEED)
        );

        let existing = dir.path().join("existing");
        std::fs::create_dir(&existing).unwrap();
        std::fs::write(existing.join("keep.txt"), b"keep").unwrap();
        decrypt_archive(&enc, &existing, key, plain_stage_writer).expect("decrypt");
        assert_eq!(std::fs::read(existing.join("keep.txt")).unwrap(), b"keep");
        assert_eq!(
            names(&existing),
            vec!["a.bin", "keep.txt", "sub"],
            "merged into"
        );
        assert!(
            names(dir.path()).iter().all(|n| !n.starts_with(".gf-")),
            "no stage may remain"
        );
    }

    #[cfg(unix)]
    #[test]
    fn extracted_plaintext_is_never_group_or_world_writable() {
        // INV-STAGE: the archive's recorded modes are the sender's choice.
        // tar applies none of the user's umask by default, so a 0666 file or
        // a 0777 directory would land in the user's tree writable by anyone.
        use std::os::unix::fs::PermissionsExt;
        let dir = tempfile::tempdir().unwrap();
        let src = dir.path().join("src");
        sample_tree(&src);
        std::fs::set_permissions(src.join("a.bin"), std::fs::Permissions::from_mode(0o666))
            .unwrap();
        std::fs::set_permissions(src.join("sub"), std::fs::Permissions::from_mode(0o777)).unwrap();
        let enc = dir.path().join("tree.tar.gpg");
        encrypt_tree(&src, &enc, &keys::V4_SIGN);

        let out = dir.path().join("out");
        decrypt_archive(
            &enc,
            &out,
            &keys::V4_SIGN.secret_armored,
            plain_stage_writer,
        )
        .expect("decrypt");
        for path in [out.join("a.bin"), out.join("sub"), out.join("sub/b.txt")] {
            let mode = std::fs::metadata(&path).unwrap().permissions().mode();
            assert_eq!(mode & 0o022, 0, "{} is {:o}", path.display(), mode & 0o777);
        }
    }

    #[test]
    fn a_failed_archive_decryption_leaves_the_destination_untouched() {
        let dir = tempfile::tempdir().unwrap();
        let src = dir.path().join("src");
        sample_tree(&src);
        let enc = dir.path().join("tree.tar.gpg");
        encrypt_tree(&src, &enc, &keys::V4_SIGN);
        let key = &keys::V4_SIGN.secret_armored;
        let good = std::fs::read(&enc).unwrap();

        let existing = dir.path().join("existing");
        std::fs::create_dir(&existing).unwrap();
        std::fs::write(existing.join("keep.txt"), b"keep").unwrap();
        let tampered = dir.path().join("tampered.tar.gpg");
        std::fs::write(&tampered, seipd::flipped(&good, -1)).unwrap();
        let not_tar = dir.path().join("not-a-tar.gpg");
        std::fs::write(
            &not_tar,
            seipd::message(&keys::V4_SIGN.public_armored, &[0xAB; 4096], None),
        )
        .unwrap();

        let cases: [(&Path, StageWriter, GfrStatus); 3] = [
            (&tampered, plain_stage_writer, GfrStatus::ErrorDataCorrupted),
            (&enc, full_disk_writer, GfrStatus::ErrorIo),
            (&not_tar, plain_stage_writer, GfrStatus::ErrorInvalidData),
        ];
        for (input, writer, want) in cases {
            let fresh = dir.path().join("fresh");
            assert_eq!(
                decrypt_archive(input, &fresh, key, writer).err(),
                Some(want),
                "{input:?}"
            );
            assert!(
                !fresh.exists(),
                "a failed archive decryption creates nothing"
            );
            assert_eq!(
                decrypt_archive(input, &existing, key, writer).err(),
                Some(want)
            );
            assert_eq!(names(&existing), vec!["keep.txt"]);
        }
        assert!(
            names(dir.path()).iter().all(|n| !n.starts_with(".gf-")),
            "no stage may remain"
        );
    }

    // -- interop matrix ------------------------------------------------------------------

    /// SEIPD v1 messages from GnuPG, every compression it offers, signed and
    /// not: each decrypts and verifies, and each fails as corrupted with
    /// nothing committed when its MDC is broken. GnuPG compresses by default,
    /// which exercises the MDC check after a decompressor reached its end.
    #[test]
    fn gnupg_seipd_v1_matrix() {
        let Some(gnupg) = interop::Gnupg::new() else {
            return;
        };
        // GnuPG 2.4 implements neither RFC 9580's native Ed25519/X25519
        // (algorithms 27/25) nor v6 keys, so it encrypts to a P-256 v4 key.
        let key = &*keys::V4_NISTP256;
        gnupg.import(&key.public_armored);
        let payload = seipd::bytes(PAYLOAD, SEED);

        for compress in ["zlib", "zip", "bzip2", "none"] {
            for sign in [false, true] {
                let case = format!("gpg compress={compress} sign={sign}");
                let data = gnupg.encrypt(&key.primary_fpr, &payload, compress, sign);
                let nodes = crate::inspect::inspect(&data).blocks[0].packets.clone();
                let seipd = nodes
                    .iter()
                    .find(|n| n.tag == 18)
                    .unwrap_or_else(|| panic!("{case}: no SEIPD"));
                assert_eq!(seipd.body_version(), Some(1), "{case}");

                let dir = tempfile::tempdir().unwrap();
                let cert = sign.then_some(gnupg.cert.as_str());
                let res = decrypt_file_as(
                    dir.path(),
                    &data,
                    &key.secret_armored,
                    cert,
                    plain_stage_writer,
                )
                .unwrap_or_else(|e| panic!("{case}: {e:?}"));
                assert_eq!(
                    std::fs::read(dir.path().join("out.bin")).unwrap(),
                    payload,
                    "{case}"
                );
                assert_eq!(res.is_verified, sign, "{case}");
                assert_eq!(
                    memory_decrypt(&data, &key.secret_armored, IN_MEMORY_SEIPDV1_LIMIT)
                        .expect("memory"),
                    payload,
                    "{case}"
                );

                for back in [1isize, 10, 22] {
                    let dir = tempfile::tempdir().unwrap();
                    assert_eq!(
                        decrypt_file_as(
                            dir.path(),
                            &seipd::flipped(&data, -back),
                            &key.secret_armored,
                            cert,
                            plain_stage_writer
                        )
                        .err(),
                        Some(GfrStatus::ErrorDataCorrupted),
                        "{case}, MDC byte -{back}"
                    );
                    assert_nothing_committed(dir.path(), None);
                }
                let dir = tempfile::tempdir().unwrap();
                assert_eq!(
                    decrypt_file_as(
                        dir.path(),
                        &seipd::flipped(&data, -(data.len() as isize / 2)),
                        &key.secret_armored,
                        cert,
                        plain_stage_writer
                    )
                    .err(),
                    Some(GfrStatus::ErrorDataCorrupted),
                    "{case}, mid-stream tamper"
                );
                assert_nothing_committed(dir.path(), None);
            }
        }

        // And the reverse direction: GnuPG reads the v1 output we send its key,
        // plain and signed.
        for signer in [None, Some(&*keys::V4_NISTP256)] {
            let ours = seipd::message(&gnupg.cert, &payload, signer);
            assert_eq!(
                gnupg.decrypt(&ours),
                payload,
                "gnupg reads ours, signed={}",
                signer.is_some()
            );
        }
    }

    /// SEIPD v1 and v2 messages from Sequoia, signed and not.
    #[test]
    fn sequoia_seipd_v1_and_v2_matrix() {
        let Some(sq) = interop::Sq::new() else {
            return;
        };
        let payload = seipd::bytes(PAYLOAD, SEED);
        let signer_cert = SignedPublicKey::from(corpus::AUX_V6_KEY.clone())
            .to_armored_string(crate::utils::armor_opts())
            .unwrap();
        for (key, want_version) in [(&*keys::V4_SIGN, 1), (&*keys::V6_SIGN, 2)] {
            for sign in [false, true] {
                let case = format!("sq v{want_version} sign={sign}");
                let signer = sign.then_some((corpus::AUX_V6_SECRET, corpus::CORPUS_PASSPHRASE));
                let data = sq.encrypt(&key.public_armored, &payload, signer);
                let nodes = crate::inspect::inspect(&data).blocks[0].packets.clone();
                assert_eq!(
                    nodes
                        .iter()
                        .find(|n| n.tag == 18)
                        .and_then(|n| n.body_version()),
                    Some(want_version),
                    "{case}"
                );

                let dir = tempfile::tempdir().unwrap();
                let cert = sign.then_some(signer_cert.as_str());
                let res = decrypt_file_as(
                    dir.path(),
                    &data,
                    &key.secret_armored,
                    cert,
                    plain_stage_writer,
                )
                .unwrap_or_else(|e| panic!("{case}: {e:?}"));
                assert_eq!(
                    std::fs::read(dir.path().join("out.bin")).unwrap(),
                    payload,
                    "{case}"
                );
                assert_eq!(res.is_verified, sign, "{case}");

                let dir = tempfile::tempdir().unwrap();
                assert_eq!(
                    decrypt_file_as(
                        dir.path(),
                        &seipd::flipped(&data, -1),
                        &key.secret_armored,
                        cert,
                        plain_stage_writer
                    )
                    .err(),
                    Some(GfrStatus::ErrorDataCorrupted),
                    "{case}, tampered"
                );
                assert_nothing_committed(dir.path(), None);
            }
        }
    }
}

#[cfg(test)]
mod large_file_tests {
    //! The large-file tier: real SEIPD v1 and v2 files below, at and above the
    //! former 1 GiB `CheckFirst` limit, multi-GB files, and GnuPG output above
    //! the 4 GiB in-memory decompression cap. Every test checks byte-for-byte
    //! recovery, complete integrity checking and bounded peak memory, and that
    //! a failure commits nothing.
    //!
    //! `#[ignore]`d so the regular suite stays fast; run them, each in its own
    //! process so the peak-RSS measurement is clean, with
    //! `scripts/run_tests.sh --large-file-only`. Inputs are generated at run
    //! time (nothing large is committed). Knobs:
    //!   GF_LARGE_FILE_DIR  where to put the files (default: the temp dir)
    //!   GF_LARGE_FILE_GIB  size of the multi-gigabyte case (default 5)

    use super::*;
    use crate::testutil::{cb, interop, keys, memory::PeakRss, seipd};

    const GIB: u64 = 1 << 30;
    const MIB: u64 = 1 << 20;
    const SEED: u64 = 0x1A26_E000;
    /// Peak RSS growth allowed while handling a multi-GB file. CheckFirst
    /// would need the whole payload; streaming needs a few buffers.
    const MEMORY_LIMIT: u64 = 256 * MIB;

    fn workdir() -> tempfile::TempDir {
        seipd::workdir()
    }

    fn names(dir: &Path) -> Vec<String> {
        let mut names: Vec<String> = std::fs::read_dir(dir)
            .unwrap()
            .map(|e| e.unwrap().file_name().to_string_lossy().into_owned())
            .collect();
        names.sort();
        names
    }

    /// Decrypt `input` into `output` through the public file API, measuring
    /// peak memory, with `signer_cert` answering signature lookups.
    fn decrypt_measured(
        input: &Path,
        output: &Path,
        key: &keys::Fixture,
        signer_cert: Option<&str>,
    ) -> Result<DecryptAndVerifyStreamResultInternal, GfrStatus> {
        cb::set_seckey_answer(&key.secret_armored);
        if let Some(cert) = signer_cert {
            cb::set_pubkey_answer(cert);
        }
        let size = std::fs::metadata(input).unwrap().len();
        let peak = PeakRss::start();
        let res = decrypt_and_verify_file_internal(
            0,
            input.to_str().unwrap(),
            output.to_str().unwrap(),
            false,
            Some(cb::seckey_fetch),
            None,
            Some(if signer_cert.is_some() {
                cb::pubkey_fetch
            } else {
                cb::pubkey_none
            }),
            std::ptr::null_mut(),
        );
        peak.assert_below(MEMORY_LIMIT, size);
        res
    }

    /// Encrypt `len` bytes to `key` with our engine, decrypt through the file
    /// path, and check the result; then break the final MDC/tag byte and check
    /// that nothing is committed.
    fn round_trip(key: &keys::Fixture, len: u64, want_version: u32, signed: bool) {
        let dir = workdir();
        let input = dir.path().join("in.pgp");
        let output = dir.path().join("out.bin");
        let signer = signed.then_some(key);

        let peak = PeakRss::start();
        seipd::encrypt_payload_to_file(&input, key, len, SEED, signer);
        peak.assert_below(MEMORY_LIMIT, len);
        assert_eq!(seipd::seipd_version_of_file(&input), want_version);

        let cert = signed.then_some(key.public_armored.as_str());
        let res = decrypt_measured(&input, &output, key, cert).expect("decrypt the large file");
        assert_eq!(res.is_verified, signed);
        seipd::assert_file_is_payload(&output, len, SEED);
        std::fs::remove_file(&output).unwrap();

        seipd::flip_in_file(&input, 1);
        let res = decrypt_measured(&input, &output, key, cert);
        assert!(res.is_err(), "a tampered large file must fail");
        if want_version == 1 {
            assert_eq!(res.err(), Some(GfrStatus::ErrorDataCorrupted));
        }
        assert_eq!(
            names(dir.path()),
            vec!["in.pgp"],
            "nothing committed, no stage left"
        );
    }

    #[test]
    #[ignore = "large-file tier: run with scripts/run_tests.sh --large-file-only"]
    fn large_file_seipd_v1_below_the_former_limit() {
        round_trip(&keys::V4_SIGN, GIB - MIB, 1, false);
    }

    #[test]
    #[ignore = "large-file tier: run with scripts/run_tests.sh --large-file-only"]
    fn large_file_seipd_v1_at_the_former_limit() {
        round_trip(&keys::V4_SIGN, GIB, 1, false);
    }

    #[test]
    #[ignore = "large-file tier: run with scripts/run_tests.sh --large-file-only"]
    fn large_file_seipd_v1_above_the_former_limit() {
        round_trip(&keys::V4_SIGN, GIB + MIB, 1, false);
    }

    #[test]
    #[ignore = "large-file tier: run with scripts/run_tests.sh --large-file-only"]
    fn large_file_seipd_v1_signed_above_the_former_limit() {
        round_trip(&keys::V4_SIGN, GIB + MIB, 1, true);
    }

    #[test]
    #[ignore = "large-file tier: run with scripts/run_tests.sh --large-file-only"]
    fn large_file_seipd_v2_above_the_former_limit() {
        round_trip(&keys::V6_SIGN, GIB + MIB, 2, false);
    }

    /// The original report: a multi-GB SEIPD v1 file (legacy rPGP format) for
    /// a post-quantum key.
    #[test]
    #[ignore = "large-file tier: run with scripts/run_tests.sh --large-file-only"]
    fn large_file_legacy_seipd_v1_multi_gigabyte_for_a_pq_key() {
        let gib: f64 = std::env::var("GF_LARGE_FILE_GIB")
            .ok()
            .and_then(|v| v.parse().ok())
            .unwrap_or(5.0);
        let len = (gib * GIB as f64) as u64;
        assert!(
            len > GIB,
            "the multi-gigabyte case must exceed the former limit"
        );
        let key = &*keys::V6_PQ;
        let dir = workdir();
        let input = dir.path().join("in.pgp");
        let output = dir.path().join("out.bin");

        let file = std::io::BufWriter::new(File::create(&input).unwrap());
        seipd::write_legacy_v1(key, seipd::Payload::new(len, SEED), file);
        assert_eq!(seipd::seipd_version_of_file(&input), 1);

        decrypt_measured(&input, &output, key, None).expect("decrypt the multi-GB file");
        seipd::assert_file_is_payload(&output, len, SEED);
        std::fs::remove_file(&output).unwrap();

        seipd::flip_in_file(&input, 10);
        assert_eq!(
            decrypt_measured(&input, &output, key, None).err(),
            Some(GfrStatus::ErrorDataCorrupted)
        );
        assert_eq!(names(dir.path()), vec!["in.pgp"]);
    }

    /// GnuPG compresses by default; a compressed file over 4 GiB used to hit
    /// the in-memory decompression cap even on the file path.
    #[test]
    #[ignore = "large-file tier: run with scripts/run_tests.sh --large-file-only"]
    fn large_file_gnupg_compressed_seipd_v1_above_4_gib() {
        let Some(gnupg) = interop::Gnupg::new() else {
            return;
        };
        let key = &*keys::V4_NISTP256;
        gnupg.import(&key.public_armored);
        let len = 4 * GIB + 256 * MIB;
        let dir = workdir();
        let input = dir.path().join("in.pgp");
        let output = dir.path().join("out.bin");
        gnupg.encrypt_stream(
            &key.primary_fpr,
            seipd::Payload::new(len, SEED),
            &input,
            "zlib",
            true,
        );
        assert_eq!(seipd::seipd_version_of_file(&input), 1);

        let res = decrypt_measured(&input, &output, key, Some(&gnupg.cert)).expect("decrypt");
        assert!(res.is_verified, "GnuPG's signature verifies");
        seipd::assert_file_is_payload(&output, len, SEED);
        std::fs::remove_file(&output).unwrap();

        seipd::flip_in_file(&input, 1);
        assert_eq!(
            decrypt_measured(&input, &output, key, Some(&gnupg.cert)).err(),
            Some(GfrStatus::ErrorDataCorrupted)
        );
        assert_eq!(names(dir.path()), vec!["in.pgp"]);
    }

    #[test]
    #[ignore = "large-file tier: run with scripts/run_tests.sh --large-file-only"]
    fn large_file_archive_above_the_former_limit() {
        let dir = workdir();
        let src = dir.path().join("src");
        std::fs::create_dir(&src).unwrap();
        let len = GIB + MIB;
        std::io::copy(
            &mut seipd::Payload::new(len, SEED),
            &mut std::io::BufWriter::new(File::create(src.join("big.bin")).unwrap()),
        )
        .unwrap();
        let enc = dir.path().join("src.tar.gpg");
        crate::crypto::encrypt_directory_internal(
            0,
            src.to_str().unwrap(),
            enc.to_str().unwrap(),
            &[&keys::V4_SIGN.public_armored],
            false,
        )
        .expect("encrypt directory");
        std::fs::remove_dir_all(&src).unwrap();
        assert_eq!(seipd::seipd_version_of_file(&enc), 1);

        let out = dir.path().join("out");
        cb::set_seckey_answer(&keys::V4_SIGN.secret_armored);
        let peak = PeakRss::start();
        decrypt_and_verify_archive_internal(
            0,
            enc.to_str().unwrap(),
            out.to_str().unwrap(),
            false,
            Some(cb::seckey_fetch),
            None,
            None,
            std::ptr::null_mut(),
        )
        .expect("decrypt archive");
        peak.assert_below(MEMORY_LIMIT, len);
        seipd::assert_file_is_payload(&out.join("big.bin"), len, SEED);
        std::fs::remove_dir_all(&out).unwrap();

        seipd::flip_in_file(&enc, 1);
        assert_eq!(
            decrypt_and_verify_archive_internal(
                0,
                enc.to_str().unwrap(),
                out.to_str().unwrap(),
                false,
                Some(cb::seckey_fetch),
                None,
                None,
                std::ptr::null_mut(),
            )
            .err(),
            Some(GfrStatus::ErrorDataCorrupted)
        );
        assert_eq!(
            names(dir.path()),
            vec!["src.tar.gpg"],
            "nothing extracted, no stage left"
        );
    }
}

#[cfg(test)]
mod esk_and_integrity_tests {
    //! Messages carrying both a password (SKESK) and public-key (PKESK)
    //! session-key packets, and how a failed authentication is reported.
    //!
    //! Mixed messages follow the product decision in key-validity.md: a
    //! matching private key is tried first, the message password second; a
    //! cancelled prompt aborts; when both fail one uniform error is reported.

    use super::*;
    use crate::testutil::{cb, keys, packets, seipd};

    const PAYLOAD: &[u8] = b"mixed session keys\n";

    fn decrypt(
        data: &[u8],
        seckey: Option<&str>,
        pwd: GfrPasswordFetchCb,
    ) -> Result<DecryptResultInternal, GfrStatus> {
        match seckey {
            Some(block) => cb::set_seckey_answer(block),
            None => cb::clear_seckey_answer(),
        }
        decrypt_internal(
            0,
            data,
            Some(cb::seckey_fetch),
            Some(pwd),
            std::ptr::null_mut(),
        )
    }

    fn failure(result: Result<DecryptResultInternal, GfrStatus>, what: &str) -> GfrStatus {
        match result {
            Ok(_) => panic!("{what}: must not decrypt"),
            Err(status) => status,
        }
    }

    #[test]
    fn a_message_to_a_key_not_marked_for_encryption_is_refused() {
        // RFC 9580 §5.2.3.29: a component whose self-signature does not mark
        // it for encryption is not used to decrypt. V4_RSA2048's primary
        // signs and certifies only; RSA itself could decrypt, so only the
        // gate refuses the message.
        use pgp::composed::{Deserializable, MessageBuilder, SignedPublicKey};
        use pgp::crypto::sym::SymmetricKeyAlgorithm;
        let fixture = &keys::V4_RSA2048;
        let cert = SignedPublicKey::from_string(&fixture.public_armored)
            .unwrap()
            .0;
        let mut rng = rand::rng();
        let mut builder = MessageBuilder::from_bytes("", PAYLOAD.to_vec())
            .seipd_v1(&mut rng, SymmetricKeyAlgorithm::AES256);
        builder
            .encrypt_to_key(&mut rng, &cert.primary_key)
            .expect("rPGP encrypts to the signing key");
        let msg = builder.to_vec(&mut rng).expect("write");

        let err = failure(
            decrypt(&msg, Some(&fixture.secret_armored), cb::pwd_failed),
            "a key not marked for encryption",
        );
        assert_eq!(err, GfrStatus::ErrorNoKey);
        let detail = crate::err::last_error();
        assert!(detail.contains("not marked for encryption"), "{detail}");
        assert!(
            detail.to_uppercase().contains(&fixture.primary_fpr),
            "{detail}"
        );
    }

    // -- several secret keys (INV-MIX) ---------------------------------------

    fn decrypt_with_keyring(
        data: &[u8],
        keyring: &[&str],
        pwd: GfrPasswordFetchCb,
    ) -> Result<DecryptResultInternal, GfrStatus> {
        cb::set_seckey_keyring(keyring);
        decrypt_internal(
            0,
            data,
            Some(cb::seckey_by_id),
            Some(pwd),
            std::ptr::null_mut(),
        )
    }

    #[test]
    fn a_key_that_cannot_be_unlocked_does_not_hide_another_usable_key() {
        // The message is for two of the user's keys. The first one found is
        // locked and its passphrase is not available; the second is usable
        // and must open the message.
        let locked = crate::testutil::corpus::KEY1_SECRET;
        let locked_cert =
            pgp::composed::SignedPublicKey::from(crate::testutil::corpus::KEY1.clone())
                .to_armored_string(crate::utils::armor_opts())
                .unwrap();
        let usable = &keys::V4_SIGN;
        let msg = crate::crypto::encrypt_internal(
            0,
            "",
            PAYLOAD,
            &[&locked_cert, &usable.public_armored],
            false,
        )
        .expect("encrypt to both");
        assert!(msg.invalid_recipients.is_empty());
        let out = decrypt_with_keyring(&msg.data, &[locked, &usable.secret_armored], cb::pwd_wrong)
            .expect("the usable key opens the message");
        assert_eq!(out.data, PAYLOAD);
    }

    /// The first packet of a binary OpenPGP stream, header included.
    fn first_packet(bin: &[u8]) -> &[u8] {
        assert!(bin[0] & 0xC0 == 0xC0, "new-format header expected");
        let (len, hdr) = match bin[1] {
            n @ 0..=191 => (n as usize, 2),
            n @ 192..=223 => ((((n as usize) - 192) << 8) + bin[2] as usize + 192, 3),
            255 => (
                u32::from_be_bytes([bin[2], bin[3], bin[4], bin[5]]) as usize,
                6,
            ),
            _ => panic!("partial length in an ESK"),
        };
        &bin[..hdr + len]
    }

    #[test]
    fn an_esk_that_does_not_fit_the_container_is_discarded() {
        // RFC 9580 §10.3.2.1: a v3 PKESK with a v2 SEIPD (or a v6 one with a
        // v1 SEIPD) is misaligned and MUST be discarded. Here a stray v3
        // PKESK to one of the user's keys precedes the genuine v6 PKESK; it
        // must not stop the matching key from opening the message.
        let v4 = &keys::V4_SIGN;
        let v6 = &keys::V6_SIGN;
        let stray = crate::crypto::encrypt_internal(0, "", b"other", &[&v4.public_armored], false)
            .unwrap()
            .data;
        let genuine = crate::crypto::encrypt_internal(0, "", PAYLOAD, &[&v6.public_armored], false)
            .unwrap()
            .data;
        assert_eq!(stray[0] & 0x3F, 1, "a PKESK leads the stray message");
        let mut spliced = first_packet(&stray).to_vec();
        spliced.extend_from_slice(&genuine);
        let out = decrypt_with_keyring(
            &spliced,
            &[&v4.secret_armored, &v6.secret_armored],
            cb::pwd_wrong,
        )
        .expect("the aligned v6 PKESK opens the message");
        assert_eq!(out.data, PAYLOAD);
    }

    // -- mixed SKESK + PKESK ------------------------------------------------

    #[test]
    fn a_mixed_message_opens_with_the_private_key_without_asking_for_the_password() {
        for (fixture, v2) in [(&*keys::V4_SIGN, false), (&*keys::V6_SIGN, true)] {
            let msg = seipd::mixed_message(fixture, "message password", PAYLOAD, v2);
            cb::reset_prompt_count();
            let out = decrypt(&msg, Some(&fixture.secret_armored), cb::pwd_failed)
                .unwrap_or_else(|e| panic!("v2={v2}: {e:?}"));
            assert_eq!(out.data, PAYLOAD);
            assert_eq!(
                cb::prompt_count(),
                0,
                "v2={v2}: no prompt for an unlocked key"
            );
        }
    }

    #[test]
    fn a_mixed_message_falls_back_to_the_password_without_a_matching_key() {
        for (fixture, v2) in [(&*keys::V4_SIGN, false), (&*keys::V6_SIGN, true)] {
            let msg = seipd::mixed_message(fixture, cb::CORRECT_PASSPHRASE, PAYLOAD, v2);
            let out =
                decrypt(&msg, None, cb::pwd_correct).unwrap_or_else(|e| panic!("v2={v2}: {e:?}"));
            assert_eq!(out.data, PAYLOAD);
        }
    }

    #[test]
    fn a_mixed_message_falls_back_to_the_password_when_the_key_does_not_fit() {
        // The fetch callback hands back a key that does not decrypt the
        // session key (it answers for any recipient).
        let msg = seipd::mixed_message(&keys::V4_SIGN, cb::CORRECT_PASSPHRASE, PAYLOAD, false);
        let out = decrypt(
            &msg,
            Some(&keys::V4_NISTP256.secret_armored),
            cb::pwd_correct,
        )
        .expect("the password still opens it");
        assert_eq!(out.data, PAYLOAD);
    }

    #[test]
    fn a_cancelled_password_prompt_on_a_mixed_message_aborts() {
        let msg = seipd::mixed_message(&keys::V4_SIGN, "message password", PAYLOAD, false);
        assert_eq!(
            decrypt(&msg, None, cb::pwd_cancelled).err(),
            Some(GfrStatus::ErrorCanceled)
        );
    }

    #[test]
    fn a_mixed_message_neither_mechanism_opens_reports_one_uniform_error() {
        // A v6 SKESK, whose AEAD tag refuses every wrong password. A v4 one
        // cannot: about one wrong password in a hundred decrypts to a valid
        // algorithm and key length, and the message then fails as corrupted.
        let msg = seipd::mixed_message(&keys::V6_SIGN, "message password", PAYLOAD, true);
        let err = failure(
            decrypt(&msg, Some(&keys::V4_NISTP256.secret_armored), cb::pwd_wrong),
            "nothing opens it",
        );
        assert_eq!(err, GfrStatus::ErrorDecryptionFailed);
        assert!(
            crate::err::last_error().contains("no usable private key or password"),
            "{}",
            crate::err::last_error()
        );
    }

    #[test]
    fn the_container_cipher_and_mode_are_reported() {
        // What the GUI shows next to "Symmetric algorithm" for GnuPG.
        let v2 = seipd::message(&keys::V6_SIGN.public_armored, PAYLOAD, None);
        let out = decrypt(&v2, Some(&keys::V6_SIGN.secret_armored), cb::pwd_failed)
            .unwrap_or_else(|e| panic!("{e:?}"));
        assert_eq!(out.sym_algo, "AES256.OCB");

        let v1 = seipd::message(&keys::V4_SIGN.public_armored, PAYLOAD, None);
        let out = decrypt(&v1, Some(&keys::V4_SIGN.secret_armored), cb::pwd_failed)
            .unwrap_or_else(|e| panic!("{e:?}"));
        assert_eq!(out.sym_algo, "AES256.CFB");
    }

    // -- integrity failures (RFC 9580 §13.7) ---------------------------------

    /// A SEIPD v2 (AES-256/OCB, 4 KiB chunks) message of several chunks.
    fn v2_message() -> (Vec<u8>, Vec<u8>) {
        let payload = seipd::bytes(5 * 4096 + 17, 7);
        let msg = seipd::message(&keys::V6_SIGN.public_armored, &payload, None);
        (msg, payload)
    }

    fn assert_integrity_failure(data: &[u8], fixture: &keys::Fixture, what: &str) {
        let err = failure(
            decrypt(data, Some(&fixture.secret_armored), cb::pwd_failed),
            what,
        );
        assert_eq!(err, GfrStatus::ErrorDataCorrupted, "{what}");
        assert!(
            crate::err::last_error().contains("integrity check failed"),
            "{what}: {}",
            crate::err::last_error()
        );
    }

    #[test]
    fn an_aead_tag_failure_in_any_chunk_is_an_integrity_failure() {
        // "If the authentication tag fails to verify, the implementation MUST
        // NOT attempt to parse nor release decrypted data ... and it MUST halt
        // with an error." The failure is about the message, never a password.
        let (msg, _) = v2_message();
        let n = msg.len() as isize;
        for (what, at) in [
            ("first chunk", n - (5 * 4096 + 17) - 16 * 7 + 10),
            ("middle chunk", n / 2),
            ("last data chunk", n - 40),
            ("final tag", n - 1),
        ] {
            assert_integrity_failure(&seipd::flipped(&msg, at), &keys::V6_SIGN, what);
        }
    }

    #[test]
    fn a_truncated_aead_message_is_an_integrity_failure() {
        let (msg, _) = v2_message();
        for cut in [msg.len() - 1, msg.len() - 16, msg.len() / 2] {
            assert_integrity_failure(&msg[..cut], &keys::V6_SIGN, &format!("cut at {cut}"));
        }
    }

    #[test]
    fn an_unknown_critical_packet_in_a_decrypted_message_is_invalid_data() {
        // RFC 9580 §4.3: an unknown critical packet (Type ID 0-39) means "it
        // MUST reject the whole packet sequence". Not an integrity failure
        // (§13.7 does not list it): an invalid message.
        let mut inner = packets::unknown_packet(30, b"unknown");
        inner.extend(packets::literal(b'b', b"", 0, PAYLOAD));
        let msg = seipd::v1_with_inner(&keys::V4_SIGN, &inner);
        let err = failure(
            decrypt(&msg, Some(&keys::V4_SIGN.secret_armored), cb::pwd_failed),
            "an unknown critical packet",
        );
        assert_eq!(err, GfrStatus::ErrorInvalidData);
    }

    #[test]
    fn an_unknown_non_critical_packet_in_a_decrypted_message_is_ignored() {
        // RFC 9580 §4.3: "an unknown non-critical packet MUST be ignored".
        let mut inner = packets::unknown_packet(60, b"private use");
        inner.extend(packets::literal(b'b', b"", 0, PAYLOAD));
        let msg = seipd::v1_with_inner(&keys::V4_SIGN, &inner);
        let out = decrypt(&msg, Some(&keys::V4_SIGN.secret_armored), cb::pwd_failed)
            .unwrap_or_else(|e| panic!("{e:?}"));
        assert_eq!(out.data, PAYLOAD);
    }

    #[test]
    fn a_deeply_nested_compressed_message_is_refused_inside_the_container() {
        // §13.14 (SHOULD limit the layers): 32 layers is twice the cap. The
        // layers sit inside the SEIPD, where the cap actually applies.
        let inner = packets::nested_compressed(32, &packets::literal(b'b', b"", 0, PAYLOAD));
        let msg = seipd::v1_with_inner(&keys::V4_SIGN, &inner);
        let err = failure(
            decrypt(&msg, Some(&keys::V4_SIGN.secret_armored), cb::pwd_failed),
            "32 compression layers",
        );
        assert_eq!(err, GfrStatus::ErrorInvalidData);
        assert!(crate::err::last_error().contains("too many nested compression layers"));
    }

    #[test]
    fn a_decompression_failure_inside_an_encrypted_message_is_reported_as_integrity_suspect() {
        // §13.7 lists "any Compressed Data packet where there is a
        // decompression failure" among the malleability indicators that MUST
        // produce a clear integrity-suspect error.
        let inner = packets::packet(8, &[2, 0xde, 0xad, 0xbe, 0xef, 0x00, 0x11]);
        let msg = seipd::v1_with_inner(&keys::V4_SIGN, &inner);
        let err = failure(
            decrypt(&msg, Some(&keys::V4_SIGN.secret_armored), cb::pwd_failed),
            "a malformed compressed packet",
        );
        assert_eq!(err, GfrStatus::ErrorDataCorrupted);
        assert!(
            crate::err::last_error().contains("integrity"),
            "{}",
            crate::err::last_error()
        );
    }
}

#[cfg(test)]
mod mixed_esk_interop_tests {
    //! Messages carrying both a PKESK and an SKESK, produced by GnuPG and
    //! Sequoia, opened by GF either way (RFC 9580 §3.7.2.2).

    use super::*;
    use crate::testutil::{cb, interop, keys};

    const PAYLOAD: &[u8] = b"mixed from another implementation\n";

    fn decrypt(data: &[u8], seckey: Option<&str>, pwd: GfrPasswordFetchCb) -> Vec<u8> {
        match seckey {
            Some(block) => cb::set_seckey_answer(block),
            None => cb::clear_seckey_answer(),
        }
        match decrypt_internal(
            0,
            data,
            Some(cb::seckey_fetch),
            Some(pwd),
            std::ptr::null_mut(),
        ) {
            Ok(out) => out.data,
            Err(e) => panic!("decrypt: {e:?} ({})", crate::err::last_error()),
        }
    }

    #[test]
    fn we_open_a_sequoia_mixed_message_with_either_mechanism() {
        let Some(sq) = interop::Sq::new() else {
            return;
        };
        for fixture in [&*keys::V4_SIGN, &*keys::V6_SIGN] {
            let msg = sq.encrypt_mixed(&fixture.public_armored, cb::CORRECT_PASSPHRASE, PAYLOAD);
            assert_eq!(
                decrypt(&msg, Some(&fixture.secret_armored), cb::pwd_failed),
                PAYLOAD
            );
            assert_eq!(decrypt(&msg, None, cb::pwd_correct), PAYLOAD);
        }
    }

    #[test]
    fn we_open_a_gnupg_mixed_message_with_either_mechanism() {
        let Some(gpg) = interop::Gnupg::new() else {
            return;
        };
        let fixture = &keys::V4_NISTP256;
        gpg.import(&fixture.public_armored);
        let msg = gpg.encrypt_mixed(&fixture.primary_fpr, cb::CORRECT_PASSPHRASE, PAYLOAD);
        assert_eq!(
            decrypt(&msg, Some(&fixture.secret_armored), cb::pwd_failed),
            PAYLOAD
        );
        assert_eq!(decrypt(&msg, None, cb::pwd_correct), PAYLOAD);
    }
}

#[cfg(test)]
mod skesk_container_tests {
    //! [`skesk_container`]: the cipher and mode a passphrase packet names,
    //! read before any passphrase is tried.

    use super::*;
    use crate::testutil::rfc9580;

    fn first_skesk(message: &[u8]) -> pgp::packet::SymKeyEncryptedSessionKey {
        let packets = crate::crypto::dearmor_all(message);
        pgp::packet::PacketParser::new(std::io::Cursor::new(packets.as_ref()))
            .find_map(|p| match p {
                Ok(pgp::packet::Packet::SymKeyEncryptedSessionKey(s)) => Some(s),
                _ => None,
            })
            .expect("a passphrase packet")
    }

    #[test]
    fn a_v6_packet_names_its_aead_mode() {
        // RFC 9580 A.9, A.10, A.11: the same cipher in all three modes.
        for (vector, want) in [
            (rfc9580::A9_EAX_SKESK, "AES128.EAX"),
            (rfc9580::A10_OCB_SKESK, "AES128.OCB"),
            (rfc9580::A11_GCM_SKESK, "AES128.GCM"),
        ] {
            assert_eq!(skesk_container(&first_skesk(vector.as_bytes())), want);
        }
    }

    #[test]
    fn a_v4_packet_protects_a_cfb_container() {
        // What gfpipe -c writes, so that gpg 2.4 reads it: a v4 packet in
        // front of a SEIPD v1.
        use pgp::composed::MessageBuilder;
        use pgp::crypto::{hash::HashAlgorithm, sym::SymmetricKeyAlgorithm};
        use pgp::types::{Password, StringToKey};
        let mut rng = rand::rng();
        let mut builder = MessageBuilder::from_bytes("", b"data".to_vec())
            .seipd_v1(&mut rng, SymmetricKeyAlgorithm::AES256);
        let s2k = StringToKey::new_iterated(&mut rng, HashAlgorithm::Sha256, 96);
        builder
            .encrypt_with_password(s2k, &Password::from("pw"))
            .expect("v4 SKESK");
        let sealed = builder.to_vec(&mut rng).expect("write");
        let skesk = first_skesk(&sealed);
        assert_eq!(skesk.version(), pgp::types::SkeskVersion::V4);
        assert_eq!(skesk_container(&skesk), "AES256.CFB");
    }
}

#[cfg(test)]
mod held_stage_tests {
    use super::*;

    fn put<W: Write>(stage: &mut HeldStage<W>, bytes: &[u8]) -> Result<(), GfrStatus> {
        stage.write_all(bytes).map_err(|_| GfrStatus::ErrorIo)
    }

    #[test]
    fn the_memory_limit_is_64_mib() {
        assert_eq!(STAGE_MEMORY_LIMIT, 64 << 20);
        assert_eq!(stage_memory_limit(), STAGE_MEMORY_LIMIT);
    }

    #[test]
    fn output_up_to_the_limit_is_held_until_the_run_went_well() {
        let mut out = Vec::new();
        let held = through_stage_with_limit(&mut out, "test", 16, |stage| {
            put(stage, b"0123456789")?;
            put(stage, b"abcdef")?;
            stage.flush().map_err(|_| GfrStatus::ErrorIo)?;
            assert!(!stage.streaming(), "16 bytes fit a 16-byte limit");
            assert!(stage.output.is_empty(), "nothing is out yet");
            Ok(())
        });
        assert!(held.result.is_ok());
        assert!(!held.streamed);
        assert_eq!(out, b"0123456789abcdef");
    }

    #[test]
    fn output_past_the_limit_streams_whole_and_in_order() {
        let expected: Vec<u8> = (0..200u8).collect();
        let mut out = Vec::new();
        let held = through_stage_with_limit(&mut out, "test", 16, |stage| {
            put(stage, &expected[..10])?;
            assert!(!stage.streaming());
            assert!(stage.output.is_empty());
            // Crosses the limit: what is held goes out first, then this.
            put(stage, &expected[10..30])?;
            assert!(stage.streaming());
            assert_eq!(**stage.output, expected[..30]);
            assert!(stage.memory.is_empty(), "nothing is held twice");
            put(stage, &expected[30..])?;
            assert_eq!(**stage.output, expected[..]);
            Ok(())
        });
        assert!(held.result.is_ok());
        assert!(held.streamed);
        assert_eq!(out, expected);
    }

    #[test]
    fn a_failed_run_under_the_limit_puts_nothing_out() {
        let mut out = Vec::new();
        let held: Held<()> = through_stage_with_limit(&mut out, "test", 1024, |stage| {
            put(stage, b"never released")?;
            Err(GfrStatus::ErrorBadSignature)
        });
        assert_eq!(held.result, Err(GfrStatus::ErrorBadSignature));
        assert!(!held.streamed);
        assert!(out.is_empty());
    }

    #[test]
    fn a_failed_run_past_the_limit_fails_with_its_first_part_out() {
        // Not held back: the caller is told, and says the output is worthless.
        let mut out = Vec::new();
        let held: Held<()> = through_stage_with_limit(&mut out, "test", 4, |stage| {
            put(stage, b"not verified")?;
            Err(GfrStatus::ErrorBadSignature)
        });
        assert_eq!(held.result, Err(GfrStatus::ErrorBadSignature));
        assert!(held.streamed);
        assert_eq!(out, b"not verified");
    }

    #[test]
    fn a_restaged_stage_puts_out_only_what_followed() {
        let mut out = Vec::new();
        let held = through_stage_with_limit(&mut out, "test", 1024, |stage| {
            put(stage, b"from a wrong key")?;
            stage.restage().map_err(|_| GfrStatus::ErrorIo)?;
            put(stage, b"right")
        });
        assert!(held.result.is_ok());
        assert_eq!(out, b"right");
    }

    #[test]
    fn a_stage_that_streamed_cannot_be_restaged() {
        let mut out = Vec::new();
        let held = through_stage_with_limit(&mut out, "test", 4, |stage| {
            put(stage, b"from a wrong key")?;
            assert!(stage.restage().is_err(), "the bytes are out");
            Ok(())
        });
        assert!(held.result.is_ok());
        assert!(held.streamed);
        assert_eq!(out, b"from a wrong key");
    }

    #[test]
    fn an_output_that_refuses_fails_the_run() {
        struct Closed;
        impl Write for Closed {
            fn write(&mut self, _: &[u8]) -> std::io::Result<usize> {
                Err(std::io::ErrorKind::BrokenPipe.into())
            }
            fn flush(&mut self) -> std::io::Result<()> {
                Ok(())
            }
        }
        // As it streams, and when what was held is released at the end.
        let held = through_stage_with_limit(Closed, "test", 4, |stage| {
            assert!(put(stage, b"past the limit").is_err());
            Ok(())
        });
        assert!(held.result.is_ok(), "the run's own answer");
        let held = through_stage_with_limit(Closed, "test", 1024, |stage| put(stage, b"held"));
        assert_eq!(held.result, Err(GfrStatus::ErrorIo));
        assert!(!held.streamed);
    }

    #[test]
    fn a_restaged_file_or_buffer_is_empty() {
        let mut file = tempfile::tempfile().unwrap();
        file.write_all(b"from a wrong key").unwrap();
        file.restage().unwrap();
        file.write_all(b"right").unwrap();
        file.seek(SeekFrom::Start(0)).unwrap();
        let mut read = Vec::new();
        file.read_to_end(&mut read).unwrap();
        assert_eq!(read, b"right");

        let mut buffer = b"from a wrong key".to_vec();
        buffer.restage().unwrap();
        assert!(buffer.is_empty());
    }
}
