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

//! Third-party certifications of User IDs (RFC 9580 §5.2.1, types 0x10-0x13):
//! making one with a certifier's primary key, and listing those a key carries.
//!
//! Both directions judge the certifier the same way
//! ([`primary_certifying_verdict`]): forbidden algorithm, revocation (hard, or
//! soft from its date on), a missing self-signature, expiry and the Certify
//! key flag, all at the instant the certification is made.

use pgp::{
    composed::{Deserializable, SignedKeyDetails, SignedPublicKey, SignedSecretKey},
    packet::{PublicKey, Signature, SignatureConfig, SignatureType, Subpacket, SubpacketData},
    types::{ExpirationDuration, KeyDetails, SecretParams, SignedUser, Tag, Timestamp},
};
use serde::Serialize;
use zeroize::Zeroizing;

use crate::{
    cache::{PASSWORD_CACHE, PasswordCachePolicy},
    err::{IntoGfrResult, set_last_error},
    key::{
        KeyVerdict, created_secs, has_verified_uid_certification, is_gnu_stub, key_forbidden,
        primary_certifying_verdict, primary_verdict, refuse_forbidden_signer,
        require_unlocking_passphrase, sig_alive_at, user_id_revoked_at,
    },
    types::{GfrPasswordFetchCb, GfrStatus},
    utils::{
        PassphraseStateInternal, fetch_password_with_cache, key_armor_opts,
        password_from_zeroizing_bytes, push_issuer,
    },
};

/// The certification types a User ID can carry (§5.2.1.4-7).
fn is_uid_certification(sig: &Signature) -> bool {
    matches!(
        sig.typ(),
        Some(
            SignatureType::CertGeneric
                | SignatureType::CertPersona
                | SignatureType::CertCasual
                | SignatureType::CertPositive
        )
    )
}

/// True if `sig`'s hash is fit for a certification by another key.
///
/// The issuer did not choose what it signed: the User ID and key came from the
/// key holder, who could have prepared them for a collision. So the hash must
/// resist collisions, not only second preimages, and that rules out MD5, SHA-1
/// and RIPEMD-160 today, whenever the certification was made (RFC 9580 §9.5,
/// "SHA-1 is a Shambles" forged exactly a key certification). This is
/// Sequoia's collision-resistance list judged at the present, as sq does for
/// certifications; self-signatures keep their own, softer rule
/// ([`crate::key::certification_hash_acceptable`]).
fn third_party_hash_acceptable(sig: &Signature) -> bool {
    use pgp::crypto::hash::HashAlgorithm;
    matches!(
        sig.hash_alg(),
        Some(
            HashAlgorithm::Sha224
                | HashAlgorithm::Sha256
                | HashAlgorithm::Sha384
                | HashAlgorithm::Sha512
                | HashAlgorithm::Sha3_256
                | HashAlgorithm::Sha3_512
        )
    )
}

/// RFC 9580 §5.2.3.7: a signature carrying a critical subpacket the reader
/// does not handle is in error.
///
/// Which ones are handled follows Sequoia's standard policy, which is what sq
/// judges certifications by. Every subpacket RFC 9580 defines is fine as
/// critical, a Trust Signature and its Regular Expression included (sq marks
/// a Trust Signature critical): they only scope the trust delegated to the
/// certified key, which GF never grants, so they leave the certification
/// itself standing. Not fine: a critical Notation (none is known), a
/// Signature Target, the withdrawn Preferred AEAD Algorithms (34), and any
/// experimental, reserved or unknown subpacket. Approved Certifications (37)
/// is defined, so it passes.
fn has_critical_unknown_subpacket(sig: &Signature) -> bool {
    sig.config().is_some_and(|c| {
        c.hashed_subpackets.iter().any(|sp| {
            sp.is_critical
                && match &sp.data {
                    SubpacketData::Notation(_)
                    | SubpacketData::SignatureTarget(..)
                    | SubpacketData::PreferredEncryptionModes(_)
                    | SubpacketData::Experimental(..) => true,
                    SubpacketData::Other(tag, _) => *tag != 37,
                    _ => false,
                }
        })
    })
}

/// True if `sig`, made over `key`, has the signature version of that key's
/// version: v4 over v4, v6 over v6. Sequoia discards any other pairing, and
/// GnuPG reads no v6 signature at all.
fn sig_version_fits(sig: &Signature, key: &PublicKey) -> bool {
    use pgp::packet::SignatureVersion;
    matches!(
        (sig.version(), key.version()),
        (SignatureVersion::V4, pgp::types::KeyVersion::V4)
            | (SignatureVersion::V6, pgp::types::KeyVersion::V6)
    )
}

/// Upper-case hex of a fingerprint, the spelling the key database uses.
fn fpr_hex(key: &impl KeyDetails) -> String {
    key.fingerprint().to_string().to_uppercase()
}

/// Upper-case hex of a key ID.
fn key_id_hex(key: &impl KeyDetails) -> String {
    key.legacy_key_id().to_string().to_uppercase()
}

/// True if `sig` names `key` as its issuer, by Issuer Fingerprint or Issuer
/// Key ID. Says nothing about validity.
fn names_issuer(sig: &Signature, key: &impl KeyDetails) -> bool {
    let fpr = key.fingerprint();
    let key_id = key.legacy_key_id();
    sig.issuer_fingerprint().iter().any(|f| **f == fpr)
        || sig.issuer_key_id().iter().any(|id| **id == key_id)
}

/// Map a verdict on a key that is to act now to the status the caller sees.
fn refuse_unless_authorized(verdict: KeyVerdict, what: &str) -> Result<(), GfrStatus> {
    let (status, why) = match verdict {
        KeyVerdict::Authorized => return Ok(()),
        KeyVerdict::Revoked => (GfrStatus::ErrorRevokedKey, "is revoked"),
        KeyVerdict::Expired => (GfrStatus::ErrorExpiredKey, "has expired"),
        KeyVerdict::NotAuthorized | KeyVerdict::NoMatch => (
            GfrStatus::ErrorUnusableKey,
            "has no valid self-signature, uses a forbidden algorithm, or may not certify",
        ),
    };
    set_last_error(&format!("the {what} {why}"));
    Err(status)
}

/// The key being certified: its block parsed as a secret key when it is one,
/// so a key whose secret is held keeps it, else as a public key.
enum Target {
    Secret(Box<SignedSecretKey>),
    Public(Box<SignedPublicKey>),
}

impl Target {
    fn parse(block: &str) -> Result<Self, GfrStatus> {
        if let Ok((skey, _)) = SignedSecretKey::from_string(block) {
            return Ok(Target::Secret(Box::new(skey)));
        }
        let (pkey, _) = SignedPublicKey::from_string(block).map_err(|e| {
            set_last_error(&format!("cannot read the key to certify: {e}"));
            GfrStatus::ErrorInvalidData
        })?;
        Ok(Target::Public(Box::new(pkey)))
    }

    fn primary(&self) -> PublicKey {
        match self {
            Target::Secret(skey) => skey.primary_key.public_key().clone(),
            Target::Public(pkey) => pkey.primary_key.clone(),
        }
    }

    fn details_mut(&mut self) -> &mut SignedKeyDetails {
        match self {
            Target::Secret(skey) => &mut skey.details,
            Target::Public(pkey) => &mut pkey.details,
        }
    }

    fn details(&self) -> &SignedKeyDetails {
        match self {
            Target::Secret(skey) => &skey.details,
            Target::Public(pkey) => &pkey.details,
        }
    }

    fn armored(&self) -> Result<Zeroizing<String>, GfrStatus> {
        match self {
            Target::Secret(skey) => skey
                .to_armored_string(key_armor_opts(skey.primary_key.version()))
                .into_gfr()
                .map(Zeroizing::new),
            Target::Public(pkey) => pkey
                .to_armored_string(key_armor_opts(pkey.primary_key.version()))
                .into_gfr()
                .map(Zeroizing::new),
        }
    }
}

/// The indexes of the User IDs of `details` to certify: the one whose bytes
/// equal `uid`, or every one for `None`. Only a User ID the key holder
/// certified belongs to the key, and a revoked one is no longer claimed, so
/// neither is certified: named, that is an error; under "all" it is skipped.
fn select_user_ids(
    primary: &PublicKey,
    details: &SignedKeyDetails,
    uid: Option<&str>,
    now: u32,
) -> Result<Vec<usize>, GfrStatus> {
    let claimed = |user: &SignedUser| {
        has_verified_uid_certification(primary, user)
            && !user_id_revoked_at(primary, user, Some(now))
    };

    let selected: Vec<usize> = match uid {
        Some(uid) => {
            let named: Vec<usize> = details
                .users
                .iter()
                .enumerate()
                .filter(|(_, user)| user.id.id() == uid.as_bytes())
                .map(|(idx, _)| idx)
                .collect();
            if named.is_empty() {
                set_last_error("the key has no such user ID");
                return Err(GfrStatus::ErrorInvalidInput);
            }
            let usable: Vec<usize> = named
                .into_iter()
                .filter(|idx| claimed(&details.users[*idx]))
                .collect();
            if usable.is_empty() {
                set_last_error(
                    "the user ID is revoked or not certified by the key holder, so it cannot be certified",
                );
                return Err(GfrStatus::ErrorInvalidInput);
            }
            usable
        }
        None => details
            .users
            .iter()
            .enumerate()
            .filter(|(_, user)| claimed(user))
            .map(|(idx, _)| idx)
            .collect(),
    };

    if selected.is_empty() {
        set_last_error("the key has no valid user ID to certify");
        return Err(GfrStatus::ErrorInvalidInput);
    }
    Ok(selected)
}

/// The Signature Expiration Time of a certification made at `now` that
/// expires at the absolute time `expires_epoch` (`0`: never).
fn validity_period(now: u32, expires_epoch: u64) -> Result<ExpirationDuration, GfrStatus> {
    if expires_epoch == 0 {
        return Ok(ExpirationDuration::NoExpiration);
    }
    let secs = expires_epoch
        .checked_sub(u64::from(now))
        .filter(|secs| *secs > 0)
        .and_then(|secs| u32::try_from(secs).ok())
        .and_then(std::num::NonZero::new)
        .ok_or_else(|| {
            set_last_error("the certification must expire after it is made, within 136 years");
            GfrStatus::ErrorInvalidInput
        })?;
    Ok(ExpirationDuration::from_secs(secs))
}

/// Certify User IDs of the key in `target_block` with the primary key of each
/// secret key in `signer_blocks`, at `now`.
///
/// `uid` names one User ID by its exact bytes; `None` certifies every valid
/// one. `expires_epoch` is the absolute expiry of the certifications, `0` for
/// none. Each certification is a Generic certification (0x10) carrying its
/// creation time, the certifier's Issuer Fingerprint (and Issuer Key ID for
/// v4) and, when it expires, a Signature Expiration Time; nothing else, so it
/// is exportable and revocable. Earlier certifications are kept: the newest
/// from one certifier is the one in force.
///
/// The target must be valid now: neither revoked nor expired, with a valid
/// self-signature and a permitted algorithm. Each certifier must be another
/// key whose primary may certify now and whose secret is held (not a stub).
/// The block comes back as it came in, secret or public.
pub fn certify_user_ids_internal(
    channel: i32,
    target_block: &str,
    signer_blocks: &[&str],
    uid: Option<&str>,
    expires_epoch: u64,
    now: u32,
    fetch_cb: Option<GfrPasswordFetchCb>,
) -> Result<Zeroizing<String>, GfrStatus> {
    if signer_blocks.is_empty() {
        set_last_error("no key to certify with");
        return Err(GfrStatus::ErrorNoSecretKey);
    }

    let mut target = Target::parse(target_block)?;
    let target_pk = target.primary();
    if key_forbidden(target_pk.public_params()) {
        set_last_error(
            "a DSA or sub-2048-bit RSA key is not valid (RFC 9580 §12.4, §12.5) and cannot be certified",
        );
        return Err(GfrStatus::ErrorUnusableKey);
    }
    refuse_unless_authorized(
        primary_verdict(&target_pk, target.details(), now),
        "key to certify",
    )?;

    let user_indexes = select_user_ids(&target_pk, target.details(), uid, now)?;
    let validity = validity_period(now, expires_epoch)?;

    let mut certifications: Vec<(usize, Signature)> = Vec::new();
    for block in signer_blocks {
        let (signer, _) = SignedSecretKey::from_string(block).map_err(|e| {
            set_last_error(&format!("cannot read the certifying key: {e}"));
            GfrStatus::ErrorInvalidData
        })?;
        let signer_pk = signer.primary_key.public_key().clone();
        let signer_fpr = fpr_hex(&signer_pk);

        if signer_pk.fingerprint() == target_pk.fingerprint() {
            set_last_error("a key cannot certify itself");
            return Err(GfrStatus::ErrorInvalidInput);
        }
        // RFC 9580 §5.2 makes the signature the signer's version, and
        // Sequoia accepts on a certificate only signatures of its own version,
        // so a v4 key certifying a v6 key, or the reverse, would be thrown
        // away by the recipient.
        if signer_pk.version() != target_pk.version() {
            set_last_error(&format!(
                "a version {} key cannot certify a version {} key: other OpenPGP programs would reject the certification",
                u8::from(signer_pk.version()),
                u8::from(target_pk.version())
            ));
            return Err(GfrStatus::ErrorUnsupportedFeature);
        }
        if is_gnu_stub(signer.primary_key.secret_params()) {
            set_last_error("the primary secret key of the certifying key is not held here");
            return Err(GfrStatus::ErrorNoSecretKey);
        }
        refuse_forbidden_signer(signer_pk.public_params())?;
        refuse_unless_authorized(
            primary_certifying_verdict(&signer_pk, &signer.details, now),
            "certifying key",
        )?;

        // A certification by this key made at or after `now` would tie with
        // the new one (one-second resolution), leaving no newest to speak.
        for idx in &user_indexes {
            let tie = target.details().users[*idx].signatures.iter().any(|sig| {
                is_uid_certification(sig)
                    && names_issuer(sig, &signer_pk)
                    && created_secs(sig) >= now
            });
            if tie {
                set_last_error("this key certified the user ID a moment ago; try again");
                return Err(GfrStatus::ErrorInvalidInput);
            }
        }

        let is_enc = matches!(
            signer.primary_key.secret_params(),
            SecretParams::Encrypted(_)
        );
        let pwd_bytes = if is_enc {
            fetch_password_with_cache(
                Some(&PASSWORD_CACHE),
                PasswordCachePolicy::Default,
                channel,
                PassphraseStateInternal {
                    fpr: signer_fpr.clone(),
                    info: "Certify Key".to_string(),
                    retry: false,
                    ask_for_new: false,
                    should_confirm: false,
                },
                fetch_cb,
            )?
        } else {
            Zeroizing::new(Vec::new())
        };
        let pwd = password_from_zeroizing_bytes(pwd_bytes);
        require_unlocking_passphrase(&signer.primary_key, &pwd, &signer_fpr)?;

        for idx in &user_indexes {
            let user = &target.details().users[*idx];
            let mut cfg = SignatureConfig::from_key(
                rand::thread_rng(),
                &signer.primary_key,
                SignatureType::CertGeneric,
            )
            .into_gfr()?;
            cfg.hashed_subpackets.push(
                Subpacket::regular(SubpacketData::SignatureCreationTime(Timestamp::from_secs(
                    now,
                )))
                .into_gfr()?,
            );
            push_issuer(&mut cfg, &signer.primary_key)?;
            if validity != ExpirationDuration::NoExpiration {
                cfg.hashed_subpackets.push(
                    Subpacket::regular(SubpacketData::SignatureExpirationTime(validity))
                        .into_gfr()?,
                );
            }
            let sig = cfg
                .sign_certification_third_party(
                    &signer.primary_key,
                    &pwd,
                    &target_pk,
                    Tag::UserId,
                    &user.id,
                )
                .into_gfr()?;
            if !third_party_hash_acceptable(&sig) {
                set_last_error("the certifying key would sign with a hash that is no longer safe");
                return Err(GfrStatus::ErrorUnsupportedAlgorithm);
            }
            certifications.push((*idx, sig));
        }
    }

    let details = target.details_mut();
    for (idx, sig) in certifications {
        details.users[idx].signatures.push(sig);
    }
    target.armored()
}

/// How one listed certification stands.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Serialize)]
#[serde(rename_all = "snake_case")]
pub enum CertificationStatus {
    /// Made by the issuer, who could certify then, under an acceptable hash.
    Good,
    /// The issuer is known but this certification does not hold.
    Bad,
    /// The issuer's key is not available: nothing could be checked.
    NoKey,
}

/// One certification of a User ID, the one in force for its issuer.
#[derive(Debug, Clone, Serialize)]
pub struct ListedCertification {
    /// The issuer's primary fingerprint, upper-case hex; empty when unknown.
    pub issuer_fpr: String,
    /// The issuer's key ID, upper-case hex.
    pub issuer_key_id: String,
    pub pubkey_algo: String,
    pub created: u32,
    /// Absolute expiry, `0` for never.
    pub expires: u32,
    pub exportable: bool,
    pub revoked: bool,
    pub expired: bool,
    pub status: CertificationStatus,
}

/// The certifications of one User ID.
#[derive(Debug, Clone, Serialize)]
pub struct ListedUserId {
    /// The User ID bytes, as UTF-8 (lossy).
    pub uid: String,
    pub certifications: Vec<ListedCertification>,
}

/// The issuer a certification names, from its Issuer Fingerprints, else its
/// Issuer Key IDs; upper-case hex.
fn issuer_ids(sig: &Signature) -> Vec<String> {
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
        .map(|id| id.to_string().to_uppercase())
        .collect()
}

/// True if `cert`'s primary key is what `id` (fingerprint or key ID) names.
fn primary_is(cert: &SignedPublicKey, id: &str) -> bool {
    fpr_hex(&cert.primary_key) == id || key_id_hex(&cert.primary_key) == id
}

/// Absolute expiry of `sig` from its Signature Expiration Time; `0`: never.
fn sig_expires_at(sig: &Signature) -> u32 {
    sig.signature_expiration_time()
        .and_then(ExpirationDuration::as_secs)
        .map_or(0, |secs| created_secs(sig).saturating_add(secs))
}

/// A certification read against its issuer.
struct Judged<'a> {
    sig: &'a Signature,
    /// The issuer's certificate, when one verified the signature.
    issuer: Option<&'a SignedPublicKey>,
    /// How the issuer is spelled for grouping and display.
    issuer_id: String,
    status: CertificationStatus,
    /// Withdrawn by a later certification revocation of its issuer.
    revoked: bool,
}

/// True if `issuer` withdrew `sig`, its certification of `user`, by `now`.
///
/// As sequoia-wot judges it: a certification revocation (0x30) the issuer
/// made on that User ID strictly after the certification, and not after
/// `now`, verifies; its own expiry does not matter, and a certification made
/// after it stands again. RFC 9580 §5.2.3.20 leaves a certification marked
/// non-revocable standing. Revocations are honoured whatever their hash:
/// honouring one can only withdraw trust.
fn revoked_by_issuer(
    sig: &Signature,
    user: &SignedUser,
    target_pk: &PublicKey,
    issuer: &SignedPublicKey,
    now: u32,
) -> bool {
    let created = created_secs(sig);
    sig.is_revocable()
        && user.signatures.iter().any(|rev| {
            matches!(rev.typ(), Some(SignatureType::CertRevocation))
                && rev.created().is_some()
                && created_secs(rev) > created
                && created_secs(rev) <= now
                && rev
                    .verify_third_party_certification(
                        target_pk,
                        &issuer.primary_key,
                        Tag::UserId,
                        &user.id,
                    )
                    .is_ok()
        })
}

/// List the third-party certifications on each User ID of the key in
/// `key_block`, as judged at `now`.
///
/// The rules are sequoia-wot's, the ones sq judges certifications by.
/// `lookup` returns the certificates the key database holds for an issuer
/// fingerprint or key ID. A certification counts (`good`) when it verifies
/// against the primary key of the certificate it names, in that key's
/// signature version, uses a collision-resistant hash
/// ([`third_party_hash_acceptable`]), has no critical subpacket the engine
/// does not handle, and its issuer was valid when it was made
/// ([`primary_verdict`] at that time: neither expired nor revoked then, so a
/// key retired later still vouches for earlier certifications, a compromised
/// one for none). Readers do not ask the issuer for the Certify flag here; GF
/// only asks it of its own keys before certifying with them. A certification
/// without a creation time, from the future, or older than the key it
/// certifies is malformed or not yet made, and is ignored.
///
/// For each issuer one certification is listed. A good one that is neither
/// expired nor revoked ([`revoked_by_issuer`]) is live, and the newest live
/// one is in force: an expired or revoked newer one does not hide it. Without
/// a live one, the newest good one is listed (`expired` past its Signature
/// Expiration Time, `revoked` when withdrawn); without a good one, the newest
/// the issuer has (`bad` or, with no certificate at hand, `no_key`). A good
/// certification carrying a Trust Signature of amount 0 is a retraction: it
/// is in force like any other, and listed as `revoked`.
pub fn list_certifications_internal(
    key_block: &str,
    now: u32,
    mut lookup: impl FnMut(&str) -> Vec<SignedPublicKey>,
) -> Result<Vec<ListedUserId>, GfrStatus> {
    let target = match SignedPublicKey::from_string(key_block) {
        Ok((pkey, _)) => pkey,
        Err(e) => match SignedSecretKey::from_string(key_block) {
            Ok((skey, _)) => SignedPublicKey::from(skey),
            Err(_) => {
                set_last_error(&format!("cannot read the key: {e}"));
                return Err(GfrStatus::ErrorInvalidData);
            }
        },
    };
    let target_pk = &target.primary_key;
    let target_created = target_pk.created_at().as_secs();

    // Each issuer is looked up once, whatever spelling names it.
    let mut fetched: Vec<(String, Vec<SignedPublicKey>)> = Vec::new();
    let mut certs_for = |id: &str| -> Vec<SignedPublicKey> {
        if let Some((_, certs)) = fetched.iter().find(|(k, _)| k == id) {
            return certs.clone();
        }
        let certs: Vec<SignedPublicKey> = lookup(id)
            .into_iter()
            .filter(|c| primary_is(c, id))
            .collect();
        fetched.push((id.to_string(), certs.clone()));
        certs
    };

    let self_issued = |sig: &Signature| {
        names_issuer(sig, target_pk)
            || target
                .public_subkeys
                .iter()
                .any(|sub| names_issuer(sig, &sub.key))
    };

    let mut listed = Vec::new();
    for user in &target.details.users {
        // Every distinct third-party certification made by now.
        let mut candidates: Vec<&Signature> = Vec::new();
        for sig in &user.signatures {
            if is_uid_certification(sig)
                && !self_issued(sig)
                && sig.created().is_some()
                && created_secs(sig) <= now
                && created_secs(sig) >= target_created
                && !candidates.contains(&sig)
            {
                candidates.push(sig);
            }
        }

        // The issuers' certificates outlive this loop's borrows.
        let issuer_certs: Vec<Vec<SignedPublicKey>> = candidates
            .iter()
            .map(|sig| {
                issuer_ids(sig)
                    .iter()
                    .flat_map(|id| certs_for(id))
                    .collect()
            })
            .collect();

        let mut judged: Vec<Judged> = Vec::new();
        for (sig, certs) in candidates.iter().zip(&issuer_certs) {
            let ids = issuer_ids(sig);
            let verifier = certs.iter().find(|cert| {
                sig.verify_third_party_certification(
                    target_pk,
                    &cert.primary_key,
                    Tag::UserId,
                    &user.id,
                )
                .is_ok()
            });
            let judged_sig = match verifier {
                Some(cert) => {
                    let holds = sig_version_fits(sig, target_pk)
                        && third_party_hash_acceptable(sig)
                        && !has_critical_unknown_subpacket(sig)
                        && primary_verdict(&cert.primary_key, &cert.details, created_secs(sig))
                            == KeyVerdict::Authorized;
                    Judged {
                        sig,
                        issuer: Some(cert),
                        issuer_id: fpr_hex(&cert.primary_key),
                        status: if holds {
                            CertificationStatus::Good
                        } else {
                            CertificationStatus::Bad
                        },
                        revoked: holds && revoked_by_issuer(sig, user, target_pk, cert, now),
                    }
                }
                None => Judged {
                    sig,
                    issuer: None,
                    issuer_id: ids.first().cloned().unwrap_or_default(),
                    status: if certs.is_empty() {
                        CertificationStatus::NoKey
                    } else {
                        CertificationStatus::Bad
                    },
                    revoked: false,
                },
            };
            judged.push(judged_sig);
        }

        // One per issuer: the newest live one, else the newest good one,
        // else the newest of the rest.
        let mut issuers: Vec<String> = Vec::new();
        for j in &judged {
            if !issuers.contains(&j.issuer_id) {
                issuers.push(j.issuer_id.clone());
            }
        }
        let mut certifications = Vec::new();
        for issuer in &issuers {
            let of_issuer = judged.iter().filter(|j| &j.issuer_id == issuer);
            let good = of_issuer
                .clone()
                .filter(|j| j.status == CertificationStatus::Good);
            let newest_live = good
                .clone()
                .filter(|j| !j.revoked && sig_alive_at(j.sig, now))
                .max_by_key(|j| created_secs(j.sig));
            let Some(active) = newest_live
                .or_else(|| good.max_by_key(|j| created_secs(j.sig)))
                .or_else(|| of_issuer.max_by_key(|j| created_secs(j.sig)))
            else {
                continue;
            };
            certifications.push(describe(active, now));
        }
        certifications.sort_by_key(|c| c.created);

        listed.push(ListedUserId {
            uid: String::from_utf8_lossy(user.id.id()).into_owned(),
            certifications,
        });
    }
    Ok(listed)
}

/// What the list says about the certification `j` in force on `user`.
fn describe(j: &Judged, now: u32) -> ListedCertification {
    let sig = j.sig;
    let created = created_secs(sig);
    let issuer_key_id = match j.issuer {
        Some(cert) => key_id_hex(&cert.primary_key),
        None => sig
            .issuer_key_id()
            .first()
            .map(|id| id.to_string().to_uppercase())
            .or_else(|| {
                // A v6 issuer is named by fingerprint only; its key ID is the
                // fingerprint's first eight octets (§5.5.4.3).
                sig.issuer_fingerprint()
                    .first()
                    .map(|fpr| fpr.to_string().to_uppercase().chars().take(16).collect())
            })
            .unwrap_or_default(),
    };

    let retracted = sig.trust_signature().is_some_and(|(_, amount)| amount == 0);

    ListedCertification {
        issuer_fpr: j
            .issuer
            .map(|cert| fpr_hex(&cert.primary_key))
            .or_else(|| {
                sig.issuer_fingerprint()
                    .first()
                    .map(|fpr| fpr.to_string().to_uppercase())
            })
            .unwrap_or_default(),
        issuer_key_id,
        pubkey_algo: sig
            .config()
            .map(|c| format!("{:?}", c.pub_alg))
            .unwrap_or_default(),
        created,
        expires: sig_expires_at(sig),
        exportable: sig.exportable_certification(),
        revoked: j.revoked || (j.status == CertificationStatus::Good && retracted),
        expired: !sig_alive_at(sig, now),
        status: j.status,
    }
}

#[cfg(test)]
mod certify_tests {
    //! Third-party certification: RFC 9580 §5.2.1 (types 0x10-0x13, 0x30),
    //! §5.2.3.18 (Signature Expiration Time), §5.2.3.31 (hard and soft key
    //! revocation), §5.2.3.7 (critical subpackets) and §9.5 (weak hashes).

    use super::*;
    use crate::key::{generate_key_rev_cert_internal, import_rev_cert_internal};
    use crate::testutil::{cb, interop, keys};
    use crate::types::GfrRevocationCode;
    use crate::user_id::{add_user_id_internal, revoke_user_id_internal};
    use pgp::crypto::hash::HashAlgorithm;
    use pgp::types::Password;

    fn now() -> u32 {
        Timestamp::now().as_secs()
    }

    /// The certificate of a public or secret key block.
    fn public(block: &str) -> SignedPublicKey {
        SignedPublicKey::from_string(block)
            .map(|(pkey, _)| pkey)
            .or_else(|_| SignedSecretKey::from_string(block).map(|(skey, _)| skey.into()))
            .expect("parses")
    }

    fn uid_of(key: &SignedPublicKey, idx: usize) -> String {
        String::from_utf8_lossy(key.details.users[idx].id.id()).into_owned()
    }

    /// A lookup that knows the certificates `certs`, whatever it is asked.
    fn knows(certs: &[&str]) -> impl FnMut(&str) -> Vec<SignedPublicKey> + use<> {
        let certs: Vec<SignedPublicKey> = certs.iter().map(|c| public(c)).collect();
        move |_| certs.clone()
    }

    /// The certifications listed for the User ID at `idx` of `block`.
    fn listed(block: &str, idx: usize, at: u32, certs: &[&str]) -> Vec<ListedCertification> {
        list_certifications_internal(block, at, knows(certs)).expect("lists")[idx]
            .certifications
            .clone()
    }

    /// `signer` certifies `uid` (every valid one for `None`) of `target` at `at`.
    fn certify(
        target: &str,
        signer: &keys::Fixture,
        uid: Option<&str>,
        expires: u64,
        at: u32,
    ) -> Result<Zeroizing<String>, GfrStatus> {
        certify_user_ids_internal(
            0,
            target,
            &[signer.secret_armored.as_str()],
            uid,
            expires,
            at,
            None,
        )
    }

    /// A fresh unprotected key with two User IDs, as a secret block.
    fn two_uid_key() -> String {
        let key = keys::generate(
            "First <first@example.test>",
            &keys::cfg(
                crate::types::GfrKeyAlgo::ED25519,
                true,
                false,
                crate::types::GfrOpenPGPKeyVersion::V4,
            ),
            &[],
        );
        let armored = key
            .to_armored_string(key_armor_opts(key.primary_key.version()))
            .unwrap();
        add_user_id_internal(0, &armored, "Second <second@example.test>", None)
            .expect("adds a user ID")
            .to_string()
    }

    /// A Generic certification of `target`'s User ID `idx`, signed by
    /// `signer`'s primary with `hashed` subpackets after the creation time
    /// and Issuer Fingerprint of `issuer`.
    fn crafted(
        signer: &SignedSecretKey,
        target: &SignedPublicKey,
        idx: usize,
        typ: SignatureType,
        created: u32,
        issuer: pgp::types::Fingerprint,
        hashed: Vec<Subpacket>,
        hash: Option<HashAlgorithm>,
    ) -> Signature {
        let signing = &signer.primary_key;
        let mut cfg = SignatureConfig::from_key(rand::thread_rng(), signing, typ).unwrap();
        if let Some(hash) = hash {
            cfg.hash_alg = hash;
        }
        cfg.hashed_subpackets = vec![
            Subpacket::regular(SubpacketData::SignatureCreationTime(Timestamp::from_secs(
                created,
            )))
            .unwrap(),
            Subpacket::regular(SubpacketData::IssuerFingerprint(issuer)).unwrap(),
        ];
        cfg.hashed_subpackets.extend(hashed);
        cfg.sign_certification_third_party(
            signing,
            &Password::empty(),
            &target.primary_key,
            Tag::UserId,
            &target.details.users[idx].id,
        )
        .unwrap()
    }

    /// `target` with `sigs` appended to its User ID `idx`, armored.
    fn with_sigs(target: &SignedPublicKey, idx: usize, sigs: Vec<Signature>) -> String {
        let mut target = target.clone();
        target.details.users[idx].signatures.extend(sigs);
        target
            .to_armored_string(key_armor_opts(target.primary_key.version()))
            .unwrap()
    }

    // -- making a certification -----------------------------------------------

    #[test]
    fn a_certification_of_one_user_id_is_listed_good() {
        let signer = &*keys::V4_SIGN;
        let target = &*keys::V4_PRIMARY_ONLY;
        let at = now();
        let uid = uid_of(&public(&target.public_armored), 0);

        let out = certify(&target.public_armored, signer, Some(&uid), 0, at).unwrap();
        let cert = public(&out);
        let sig = cert.details.users[0].signatures.last().unwrap();
        assert_eq!(sig.typ(), Some(SignatureType::CertGeneric));
        assert_eq!(created_secs(sig), at);
        assert!(sig.signature_expiration_time().is_none());
        assert!(sig.exportable_certification() && sig.is_revocable());
        assert!(sig.trust_signature().is_none());

        let list = listed(&out, 0, at, &[&signer.public_armored]);
        assert_eq!(list.len(), 1, "the key's own self-signature is not listed");
        let c = &list[0];
        assert_eq!(c.status, CertificationStatus::Good);
        assert_eq!(c.issuer_fpr, signer.primary_fpr);
        assert_eq!(c.issuer_key_id, key_id_hex(&signer.secret.primary_key));
        assert_eq!((c.created, c.expires), (at, 0));
        assert!(c.exportable && !c.revoked && !c.expired);
    }

    #[test]
    fn every_valid_user_id_is_certified_and_a_revoked_one_skipped() {
        let signer = &*keys::V4_SIGN;
        let key = two_uid_key();
        let at = now();
        let out = certify(&key, signer, None, 0, at).unwrap();
        for idx in 0..2 {
            let list = listed(&out, idx, at, &[&signer.public_armored]);
            assert_eq!(list.len(), 1);
            assert_eq!(list[0].status, CertificationStatus::Good);
        }

        let second = uid_of(&public(&key), 1);
        let revoked = revoke_user_id_internal(
            0,
            &key,
            &second,
            GfrRevocationCode::UserIdInvalid,
            None,
            None,
        )
        .unwrap();
        let at = now();
        let out = certify(&revoked, signer, None, 0, at).unwrap();
        assert_eq!(listed(&out, 0, at, &[&signer.public_armored]).len(), 1);
        assert!(listed(&out, 1, at, &[&signer.public_armored]).is_empty());

        // Named, a revoked User ID is an error.
        let named = certify(&revoked, signer, Some(&second), 0, at + 1);
        assert_eq!(named.err(), Some(GfrStatus::ErrorInvalidInput));
    }

    #[test]
    fn a_user_id_the_key_holder_never_certified_is_not_certified() {
        let signer = &*keys::V4_SIGN;
        let mut target = public(&keys::V4_PRIMARY_ONLY.public_armored);
        let stranger = pgp::packet::UserId::from_str(
            pgp::types::PacketHeaderVersion::New,
            "Stranger <stranger@example.test>",
        )
        .unwrap();
        // Carried by a certification from someone else, but no self-signature.
        target.details.users.push(SignedUser::new(stranger, vec![]));
        let at = now();
        let by_other = crafted(
            &keys::V4_NISTP256.secret,
            &target,
            1,
            SignatureType::CertGeneric,
            at - 1,
            keys::V4_NISTP256.secret.primary_key.fingerprint(),
            vec![],
            None,
        );
        let block = with_sigs(&target, 1, vec![by_other]);

        let named = certify(
            &block,
            signer,
            Some("Stranger <stranger@example.test>"),
            0,
            at,
        );
        assert_eq!(named.err(), Some(GfrStatus::ErrorInvalidInput));

        let out = certify(&block, signer, None, 0, at).unwrap();
        let cert = public(&out);
        let stranger = cert
            .details
            .users
            .iter()
            .find(|u| u.id.id() == b"Stranger <stranger@example.test>")
            .unwrap();
        assert_eq!(stranger.signatures.len(), 1, "only the other key's");

        let missing = certify(&block, signer, Some("Nobody <n@example.test>"), 0, at + 1);
        assert_eq!(missing.err(), Some(GfrStatus::ErrorInvalidInput));
    }

    #[test]
    fn keys_of_one_version_certify_each_other_but_not_across_versions() {
        for (signer, target) in [
            (&*keys::V4_SIGN, &*keys::V4_NISTP256),
            (&*keys::V6_SIGN, &*keys::V6_PQ),
        ] {
            let at = now();
            let out = certify(&target.public_armored, signer, None, 0, at).unwrap();
            let cert = public(&out);
            let sig = cert.details.users[0].signatures.last().unwrap();
            assert!(sig_version_fits(sig, &cert.primary_key));
            assert!(third_party_hash_acceptable(sig));
            let list = listed(&out, 0, at, &[&signer.public_armored]);
            assert_eq!(list[0].status, CertificationStatus::Good);
        }

        for (signer, target) in [
            (&*keys::V4_SIGN, &*keys::V6_SIGN),
            (&*keys::V6_SIGN, &*keys::V4_PRIMARY_ONLY),
        ] {
            let out = certify(&target.public_armored, signer, None, 0, now());
            assert_eq!(out.err(), Some(GfrStatus::ErrorUnsupportedFeature));
        }

        // One made across versions anyway is not counted.
        let target = public(&keys::V4_PRIMARY_ONLY.public_armored);
        let at = now();
        let mut cfg = SignatureConfig::from_key(
            rand::thread_rng(),
            &keys::V6_SIGN.secret.primary_key,
            SignatureType::CertGeneric,
        )
        .unwrap();
        cfg.hashed_subpackets = vec![
            Subpacket::regular(SubpacketData::SignatureCreationTime(Timestamp::from_secs(
                at,
            )))
            .unwrap(),
            Subpacket::regular(SubpacketData::IssuerFingerprint(
                keys::V6_SIGN.secret.primary_key.fingerprint(),
            ))
            .unwrap(),
        ];
        let sig = cfg
            .sign_certification_third_party(
                &keys::V6_SIGN.secret.primary_key,
                &Password::empty(),
                &target.primary_key,
                Tag::UserId,
                &target.details.users[0].id,
            )
            .unwrap();
        let block = with_sigs(&target, 0, vec![sig]);
        let c = &listed(&block, 0, at, &[&keys::V6_SIGN.public_armored])[0];
        assert_eq!(c.status, CertificationStatus::Bad);
    }

    #[test]
    fn a_secret_target_stays_secret() {
        let signer = &*keys::V6_SIGN;
        let target = &*keys::V6_PQ;
        let out = certify(&target.secret_armored, signer, None, 0, now()).unwrap();
        let (skey, _) = SignedSecretKey::from_string(&out).expect("still a secret key");
        assert!(!is_gnu_stub(skey.primary_key.secret_params()));
        assert_eq!(
            skey.secret_subkeys.len(),
            target.secret.secret_subkeys.len()
        );
        assert_eq!(
            skey.details.users[0].signatures.len(),
            target.secret.details.users[0].signatures.len() + 1
        );
    }

    #[test]
    fn an_expiry_is_a_signature_expiration_time() {
        let signer = &*keys::V4_SIGN;
        let target = &*keys::V4_PRIMARY_ONLY;
        let at = now();
        let out = certify(
            &target.public_armored,
            signer,
            None,
            u64::from(at) + 3600,
            at,
        )
        .unwrap();
        let sig = public(&out).details.users[0]
            .signatures
            .last()
            .unwrap()
            .clone();
        assert_eq!(
            sig.signature_expiration_time()
                .and_then(ExpirationDuration::as_secs),
            Some(3600)
        );
        assert!(sig.key_expiration_time().is_none());

        let c = &listed(&out, 0, at, &[&signer.public_armored])[0];
        assert_eq!((c.expires, c.expired), (at + 3600, false));
        let c = &listed(&out, 0, at + 3600, &[&signer.public_armored])[0];
        assert!(c.expired);

        for expires in [u64::from(at), u64::from(at) - 1] {
            let past = certify(&target.public_armored, signer, None, expires, at);
            assert_eq!(past.err(), Some(GfrStatus::ErrorInvalidInput));
        }
    }

    #[test]
    fn a_newer_certification_supersedes_the_older_one() {
        let signer = &*keys::V4_SIGN;
        let target = &*keys::V4_PRIMARY_ONLY;
        let at = now();
        let first = certify(&target.public_armored, signer, None, 0, at).unwrap();

        // Again within the same second: refused, it would tie.
        let tie = certify(&first, signer, None, 0, at);
        assert_eq!(tie.err(), Some(GfrStatus::ErrorInvalidInput));

        let second = certify(&first, signer, None, u64::from(at) + 7200, at + 5).unwrap();
        let cert = public(&second);
        let by_signer = cert.details.users[0]
            .signatures
            .iter()
            .filter(|sig| names_issuer(sig, &signer.secret.primary_key))
            .count();
        assert_eq!(by_signer, 2, "the older certification is kept");

        let list = listed(&second, 0, at + 10, &[&signer.public_armored]);
        assert_eq!(list.len(), 1);
        assert_eq!((list[0].created, list[0].expires), (at + 5, at + 7200));
    }

    #[test]
    fn a_target_that_is_not_valid_now_is_refused() {
        let signer = &*keys::V4_SIGN;
        let cases = [
            (&*keys::V4_REVOKED_PRIMARY, GfrStatus::ErrorRevokedKey),
            (&*keys::V4_DAY_OLD_EXPIRED, GfrStatus::ErrorExpiredKey),
            (&*keys::V4_RSA1024, GfrStatus::ErrorUnusableKey),
        ];
        for (target, status) in cases {
            let out = certify(&target.public_armored, signer, None, 0, now());
            assert_eq!(out.err(), Some(status), "{}", target.primary_fpr);
        }
    }

    #[test]
    fn a_certifier_that_may_not_certify_now_is_refused() {
        let target = &*keys::V4_PRIMARY_ONLY;
        let cases = [
            (&*keys::V4_REVOKED_PRIMARY, GfrStatus::ErrorRevokedKey),
            (&*keys::V4_DAY_OLD_EXPIRED, GfrStatus::ErrorExpiredKey),
            (&*keys::V4_RSA1024, GfrStatus::ErrorUnusableKey),
        ];
        for (signer, status) in cases {
            let out = certify(&target.public_armored, signer, None, 0, now());
            assert_eq!(out.err(), Some(status), "{}", signer.primary_fpr);
        }

        // Itself.
        let own = certify(&target.public_armored, target, None, 0, now());
        assert_eq!(own.err(), Some(GfrStatus::ErrorInvalidInput));

        // No signer at all.
        let none = certify_user_ids_internal(0, &target.public_armored, &[], None, 0, now(), None);
        assert_eq!(none.err(), Some(GfrStatus::ErrorNoSecretKey));
    }

    #[test]
    fn a_certifier_without_the_certify_flag_is_refused_but_its_certifications_count() {
        use pgp::composed::SecretKeyParamsBuilder;
        let key = SecretKeyParamsBuilder::default()
            .key_type(pgp::composed::KeyType::Ed25519)
            .can_certify(false)
            .can_sign(true)
            .primary_user_id("Signs Only <signs@example.test>".into())
            .build()
            .unwrap()
            .generate(rand::thread_rng())
            .unwrap();
        let signer = key
            .to_armored_string(key_armor_opts(key.primary_key.version()))
            .unwrap();
        let out = certify_user_ids_internal(
            0,
            &keys::V4_PRIMARY_ONLY.public_armored,
            &[&signer],
            None,
            0,
            now(),
            None,
        );
        assert_eq!(out.err(), Some(GfrStatus::ErrorUnusableKey));

        // Readers ask the issuer only to be valid when it certified, as
        // sequoia-wot and GnuPG do, so one it made elsewhere is good.
        let target = public(&keys::V4_PRIMARY_ONLY.public_armored);
        let at = now();
        let made = crafted(
            &key,
            &target,
            0,
            SignatureType::CertGeneric,
            at,
            key.primary_key.fingerprint(),
            vec![],
            None,
        );
        let block = with_sigs(&target, 0, vec![made]);
        let c = &listed(&block, 0, at, &[&signer])[0];
        assert_eq!(c.status, CertificationStatus::Good);
    }

    #[test]
    fn a_certifier_whose_primary_secret_is_a_stub_is_refused() {
        let signer = &*keys::V4_SIGN;
        let stubbed = crate::key::export_secret_subkeys(
            &signer.secret_armored,
            &[signer.sign_subkey_fpr()],
            true,
        )
        .unwrap();
        let stubbed = String::from_utf8(stubbed.to_vec()).unwrap();
        let out = certify_user_ids_internal(
            0,
            &keys::V4_PRIMARY_ONLY.public_armored,
            &[&stubbed],
            None,
            0,
            now(),
            None,
        );
        assert_eq!(out.err(), Some(GfrStatus::ErrorNoSecretKey));
    }

    #[test]
    fn a_protected_certifier_asks_for_its_passphrase() {
        let key = keys::generate(
            "Locked <locked@example.test>",
            &keys::cfg(
                crate::types::GfrKeyAlgo::ED25519,
                true,
                false,
                crate::types::GfrOpenPGPKeyVersion::V4,
            ),
            &[],
        );
        let mut locked = key.clone();
        locked
            .primary_key
            .set_password(rand::thread_rng(), &Password::from(cb::CORRECT_PASSPHRASE))
            .unwrap();
        let locked = locked
            .to_armored_string(key_armor_opts(locked.primary_key.version()))
            .unwrap();
        let fpr = fpr_hex(&key.primary_key);
        let target = &keys::V4_PRIMARY_ONLY.public_armored;
        let run = |cb: GfrPasswordFetchCb| {
            PASSWORD_CACHE.remove_by_fpr(&fpr);
            certify_user_ids_internal(0, target, &[&locked], None, 0, now(), Some(cb))
        };

        assert_eq!(
            run(cb::pwd_wrong).err(),
            Some(GfrStatus::ErrorBadPassphrase)
        );
        assert_eq!(run(cb::pwd_cancelled).err(), Some(GfrStatus::ErrorCanceled));
        assert!(run(cb::pwd_correct).is_ok());
        PASSWORD_CACHE.remove_by_fpr(&fpr);
    }

    // -- listing --------------------------------------------------------------

    #[test]
    fn an_unknown_issuer_is_listed_unchecked() {
        let signer = &*keys::V4_SIGN;
        let at = now();
        let out = certify(&keys::V4_PRIMARY_ONLY.public_armored, signer, None, 0, at).unwrap();
        let c = &listed(&out, 0, at, &[])[0];
        assert_eq!(c.status, CertificationStatus::NoKey);
        assert_eq!(c.issuer_fpr, signer.primary_fpr);
        assert!(!c.revoked);
    }

    #[test]
    fn a_certification_naming_another_issuer_is_bad() {
        // Signed by V4_SIGN, claiming to come from V4_NISTP256.
        let target = public(&keys::V4_PRIMARY_ONLY.public_armored);
        let at = now();
        let forged = crafted(
            &keys::V4_SIGN.secret,
            &target,
            0,
            SignatureType::CertGeneric,
            at,
            keys::V4_NISTP256.secret.primary_key.fingerprint(),
            vec![],
            None,
        );
        let block = with_sigs(&target, 0, vec![forged]);
        let c = &listed(&block, 0, at, &[&keys::V4_NISTP256.public_armored])[0];
        assert_eq!(c.status, CertificationStatus::Bad);
        assert_eq!(c.issuer_fpr, keys::V4_NISTP256.primary_fpr);
    }

    #[test]
    fn a_sha1_certification_is_bad_whenever_it_was_made() {
        let signer = &*keys::V4_RSA2048;
        let target = public(&keys::V4_PRIMARY_ONLY.public_armored);
        let at = now();
        let sha1 = crafted(
            &signer.secret,
            &target,
            0,
            SignatureType::CertGeneric,
            at,
            signer.secret.primary_key.fingerprint(),
            vec![],
            Some(HashAlgorithm::Sha1),
        );
        let block = with_sigs(&target, 0, vec![sha1]);
        let c = &listed(&block, 0, at, &[&signer.public_armored])[0];
        assert_eq!(c.status, CertificationStatus::Bad);

        // A certification needs collision resistance, which SHA-1 lacks
        // whatever its date: one from 2021, when self-signatures could still
        // use SHA-1, is bad as well, and the same one under SHA-256 good.
        let in_2021 = 1_609_459_200;
        // EdDSA refuses SHA-1 outright; an RSA key can still be made to use it.
        let signer = pgp::composed::SecretKeyParamsBuilder::default()
            .key_type(pgp::composed::KeyType::Rsa(2048))
            .can_certify(true)
            .can_sign(true)
            .primary_user_id("Old RSA <old-rsa@example.test>".into())
            .created_at(Timestamp::from_secs(in_2021))
            .build()
            .unwrap()
            .generate(rand::thread_rng())
            .unwrap();
        let target: SignedPublicKey = keys::generate_created_at(in_2021).into();
        let signer_public = SignedPublicKey::from(signer.clone())
            .to_armored_string(key_armor_opts(signer.primary_key.version()))
            .unwrap();
        for (hash, status) in [
            (HashAlgorithm::Sha1, CertificationStatus::Bad),
            (HashAlgorithm::Sha256, CertificationStatus::Good),
        ] {
            let old = crafted(
                &signer,
                &target,
                0,
                SignatureType::CertGeneric,
                in_2021 + keys::DAY,
                signer.primary_key.fingerprint(),
                vec![],
                Some(hash),
            );
            let block = with_sigs(&target, 0, vec![old]);
            let c = &listed(&block, 0, now(), &[&signer_public])[0];
            assert_eq!(c.status, status, "{hash:?}");
        }
    }

    #[test]
    fn a_certification_older_than_its_key_or_without_a_date_is_ignored() {
        let created = now() - keys::DAY;
        let signer = keys::generate_created_at(created - keys::DAY);
        let target: SignedPublicKey = keys::generate_created_at(created).into();
        let signer_public = SignedPublicKey::from(signer.clone())
            .to_armored_string(key_armor_opts(signer.primary_key.version()))
            .unwrap();
        let early = crafted(
            &signer,
            &target,
            0,
            SignatureType::CertGeneric,
            created - 60,
            signer.primary_key.fingerprint(),
            vec![],
            None,
        );
        let block = with_sigs(&target, 0, vec![early]);
        assert!(listed(&block, 0, now(), &[&signer_public]).is_empty());

        let mut cfg = SignatureConfig::from_key(
            rand::thread_rng(),
            &signer.primary_key,
            SignatureType::CertGeneric,
        )
        .unwrap();
        cfg.hashed_subpackets = vec![
            Subpacket::regular(SubpacketData::IssuerFingerprint(
                signer.primary_key.fingerprint(),
            ))
            .unwrap(),
        ];
        let undated = cfg
            .sign_certification_third_party(
                &signer.primary_key,
                &Password::empty(),
                &target.primary_key,
                Tag::UserId,
                &target.details.users[0].id,
            )
            .unwrap();
        assert!(undated.created().is_none());
        let block = with_sigs(&target, 0, vec![undated]);
        assert!(listed(&block, 0, now(), &[&signer_public]).is_empty());
    }

    #[test]
    fn a_critical_notation_makes_a_certification_bad_but_a_trust_signature_does_not() {
        let signer = &*keys::V4_SIGN;
        let target = public(&keys::V4_PRIMARY_ONLY.public_armored);
        let at = now();
        let notation = Subpacket::critical(SubpacketData::Notation(pgp::packet::Notation {
            readable: true,
            name: "policy@example.test".into(),
            value: "strict".into(),
        }))
        .unwrap();
        let bad = crafted(
            &signer.secret,
            &target,
            0,
            SignatureType::CertGeneric,
            at,
            signer.secret.primary_key.fingerprint(),
            vec![notation],
            None,
        );
        let block = with_sigs(&target, 0, vec![bad]);
        assert_eq!(
            listed(&block, 0, at, &[&signer.public_armored])[0].status,
            CertificationStatus::Bad
        );

        // sq marks a partial-trust Trust Signature critical.
        let trust = Subpacket::critical(SubpacketData::TrustSignature(0, 60)).unwrap();
        let partial = crafted(
            &signer.secret,
            &target,
            0,
            SignatureType::CertGeneric,
            at,
            signer.secret.primary_key.fingerprint(),
            vec![trust],
            None,
        );
        let block = with_sigs(&target, 0, vec![partial]);
        let c = &listed(&block, 0, at, &[&signer.public_armored])[0];
        assert_eq!(c.status, CertificationStatus::Good);
        assert!(!c.revoked);

        // Any subpacket RFC 9580 defines may be critical (Sequoia's standard
        // policy); an experimental one may not. (pgp signs no unknown critical
        // subpacket, so that case cannot be made here.)
        for (sp, status) in [
            (
                SubpacketData::PolicyURI("https://example.test/policy".into()),
                CertificationStatus::Good,
            ),
            (
                SubpacketData::Experimental(101, vec![1].into()),
                CertificationStatus::Bad,
            ),
        ] {
            let sig = crafted(
                &signer.secret,
                &target,
                0,
                SignatureType::CertGeneric,
                at,
                signer.secret.primary_key.fingerprint(),
                vec![Subpacket::critical(sp.clone()).unwrap()],
                None,
            );
            let block = with_sigs(&target, 0, vec![sig]);
            let c = &listed(&block, 0, at, &[&signer.public_armored])[0];
            assert_eq!(c.status, status, "{sp:?}");
        }
    }

    #[test]
    fn an_expired_newer_certification_does_not_hide_a_live_older_one() {
        let signer = &*keys::V4_SIGN;
        let target = public(&keys::V4_PRIMARY_ONLY.public_armored);
        let issuer = signer.secret.primary_key.fingerprint();
        let at = now();
        let lasting = crafted(
            &signer.secret,
            &target,
            0,
            SignatureType::CertGeneric,
            at,
            issuer.clone(),
            vec![],
            None,
        );
        let brief = crafted(
            &signer.secret,
            &target,
            0,
            SignatureType::CertGeneric,
            at + 5,
            issuer,
            vec![
                Subpacket::regular(SubpacketData::SignatureExpirationTime(
                    ExpirationDuration::from_secs(std::num::NonZero::new(10).unwrap()),
                ))
                .unwrap(),
            ],
            None,
        );
        let block = with_sigs(&target, 0, vec![lasting, brief]);

        // While the newer one lives, it is in force.
        let c = &listed(&block, 0, at + 10, &[&signer.public_armored])[0];
        assert_eq!((c.created, c.expired), (at + 5, false));
        // Once it expired, the older one, which never expires, speaks again.
        let c = &listed(&block, 0, at + 60, &[&signer.public_armored])[0];
        assert_eq!((c.created, c.expired), (at, false));
        assert_eq!(c.status, CertificationStatus::Good);
    }

    #[test]
    fn a_retraction_or_a_later_revocation_withdraws_a_certification() {
        let signer = &*keys::V4_SIGN;
        let target = public(&keys::V4_PRIMARY_ONLY.public_armored);
        let issuer = signer.secret.primary_key.fingerprint();
        let at = now();

        let retraction = Subpacket::critical(SubpacketData::TrustSignature(0, 0)).unwrap();
        let retracted = crafted(
            &signer.secret,
            &target,
            0,
            SignatureType::CertGeneric,
            at,
            issuer.clone(),
            vec![retraction],
            None,
        );
        let block = with_sigs(&target, 0, vec![retracted]);
        assert!(listed(&block, 0, at, &[&signer.public_armored])[0].revoked);

        let cert = crafted(
            &signer.secret,
            &target,
            0,
            SignatureType::CertGeneric,
            at,
            issuer.clone(),
            vec![],
            None,
        );
        let revocation = crafted(
            &signer.secret,
            &target,
            0,
            SignatureType::CertRevocation,
            at + 5,
            issuer.clone(),
            vec![],
            None,
        );
        let block = with_sigs(&target, 0, vec![cert.clone(), revocation.clone()]);
        assert!(!listed(&block, 0, at + 4, &[&signer.public_armored])[0].revoked);
        assert!(listed(&block, 0, at + 10, &[&signer.public_armored])[0].revoked);

        // A revocation must come strictly after the certification, and its
        // own expiry does not bring the certification back (sequoia-wot).
        let same_second = crafted(
            &signer.secret,
            &target,
            0,
            SignatureType::CertRevocation,
            at,
            issuer.clone(),
            vec![],
            None,
        );
        let block = with_sigs(&target, 0, vec![cert.clone(), same_second]);
        assert!(!listed(&block, 0, at + 10, &[&signer.public_armored])[0].revoked);
        let expiring = crafted(
            &signer.secret,
            &target,
            0,
            SignatureType::CertRevocation,
            at + 5,
            issuer.clone(),
            vec![
                Subpacket::regular(SubpacketData::SignatureExpirationTime(
                    ExpirationDuration::from_secs(std::num::NonZero::new(10).unwrap()),
                ))
                .unwrap(),
            ],
            None,
        );
        let block = with_sigs(&target, 0, vec![cert.clone(), expiring]);
        assert!(listed(&block, 0, at + 60, &[&signer.public_armored])[0].revoked);

        // A certification made after the revocation stands again.
        let renewed = crafted(
            &signer.secret,
            &target,
            0,
            SignatureType::CertGeneric,
            at + 8,
            issuer.clone(),
            vec![],
            None,
        );
        let block = with_sigs(&target, 0, vec![cert, revocation.clone(), renewed]);
        let c = &listed(&block, 0, at + 10, &[&signer.public_armored])[0];
        assert_eq!((c.created, c.revoked), (at + 8, false));

        // A non-revocable certification ignores it.
        let fixed = crafted(
            &signer.secret,
            &target,
            0,
            SignatureType::CertGeneric,
            at,
            issuer,
            vec![Subpacket::regular(SubpacketData::Revocable(false)).unwrap()],
            None,
        );
        let block = with_sigs(&target, 0, vec![fixed, revocation]);
        assert!(!listed(&block, 0, at + 10, &[&signer.public_armored])[0].revoked);
    }

    #[test]
    fn a_certification_from_the_future_is_ignored() {
        let signer = &*keys::V4_SIGN;
        let at = now();
        let out = certify(
            &keys::V4_PRIMARY_ONLY.public_armored,
            signer,
            None,
            0,
            at + 600,
        )
        .unwrap();
        assert!(listed(&out, 0, at, &[&signer.public_armored]).is_empty());
    }

    #[test]
    fn a_retired_certifier_still_vouches_for_older_certifications_a_compromised_one_not() {
        // Made an hour ago by a key created a day ago, revoked now.
        let signer = &*keys::V4_DAY_OLD;
        let target = keys::generate_created_at(now() - keys::DAY);
        let target = target
            .to_armored_string(key_armor_opts(target.primary_key.version()))
            .unwrap();
        let made = now() - 3600;
        let out = certify(&target, signer, None, 0, made).unwrap();

        for (code, status) in [
            (GfrRevocationCode::Retired, CertificationStatus::Good),
            (GfrRevocationCode::Superseded, CertificationStatus::Good),
            (GfrRevocationCode::Compromised, CertificationStatus::Bad),
        ] {
            let rev = generate_key_rev_cert_internal(0, &signer.secret_armored, code, None, None)
                .unwrap();
            let revoked = import_rev_cert_internal(&signer.secret_armored, &rev).unwrap();
            let c = &listed(&out, 0, now(), &[&revoked.public])[0];
            assert_eq!(c.status, status, "{code:?}");
        }
    }

    #[test]
    fn json_names_every_field() {
        let signer = &*keys::V4_SIGN;
        let at = now();
        let out = certify(&keys::V4_PRIMARY_ONLY.public_armored, signer, None, 0, at).unwrap();
        let listed =
            list_certifications_internal(&out, at, knows(&[&signer.public_armored])).unwrap();
        let json: serde_json::Value = serde_json::to_value(&listed).unwrap();
        let c = &json[0]["certifications"][0];
        for field in [
            "issuer_fpr",
            "issuer_key_id",
            "pubkey_algo",
            "created",
            "expires",
            "exportable",
            "revoked",
            "expired",
        ] {
            assert!(!c[field].is_null(), "{field}");
        }
        assert_eq!(c["status"], "good");
        assert!(json[0]["uid"].is_string());
    }

    // -- interop --------------------------------------------------------------

    #[test]
    fn sq_verifies_what_the_engine_certifies() {
        let Some(sq) = interop::Sq::new() else {
            return;
        };
        for (signer, target) in [
            (&*keys::V4_SIGN, &*keys::V4_PRIMARY_ONLY),
            (&*keys::V6_SIGN, &*keys::V6_PQ),
        ] {
            let at = now();
            let out = certify(
                &target.public_armored,
                signer,
                None,
                u64::from(at) + 86400,
                at,
            )
            .unwrap();
            let report = sq.vouch_list(
                &[&signer.public_armored, &out],
                &signer.primary_fpr,
                &target.primary_fpr,
            );
            assert!(report.contains("Certified the binding"), "{report}");
            assert!(!report.contains("Invalid"), "{report}");
        }
    }

    #[test]
    fn the_engine_lists_what_sq_certifies() {
        let Some(sq) = interop::Sq::new() else {
            return;
        };
        for (signer, target) in [
            (&*keys::V4_SIGN, &*keys::V4_PRIMARY_ONLY),
            (&*keys::V6_SIGN, &*keys::V6_PQ),
        ] {
            let uid = uid_of(&public(&target.public_armored), 0);
            let out = sq.vouch_add(&signer.secret_armored, &target.public_armored, &uid);
            let list = listed(&out, 0, now() + 1, &[&signer.public_armored]);
            assert_eq!(list.len(), 1);
            assert_eq!(list[0].status, CertificationStatus::Good);
            assert_eq!(list[0].issuer_fpr, signer.primary_fpr);
            assert!(list[0].expires > now(), "sq defaults to ten years");
        }
    }

    #[test]
    fn gnupg_verifies_what_the_engine_certifies() {
        let Some(gpg) = interop::Gnupg::new() else {
            return;
        };
        let signer = &*keys::V4_SIGN_GNUPG24;
        let target = &*keys::V4_NISTP256;
        let out = certify(&target.public_armored, signer, None, 0, now()).unwrap();
        gpg.import(&signer.public_armored);
        gpg.import(&out);
        let check = gpg.gpg(["--with-colons", "--check-sigs", target.primary_fpr.as_str()]);
        let text = String::from_utf8_lossy(&check.stdout);
        let signer_id = key_id_hex(&signer.secret.primary_key);
        assert!(
            text.lines()
                .any(|l| l.starts_with("sig:!:") && l.split(':').nth(4) == Some(&signer_id)),
            "{text}"
        );
    }
}
