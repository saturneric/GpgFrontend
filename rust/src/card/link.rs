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

//! Linking a stored key to the card that holds its secret, and unlinking it.

use pgp::composed::{
    Deserializable, SignedPublicKey, SignedPublicSubKey, SignedSecretKey, SignedSecretSubKey,
};
use pgp::packet::{SecretKey, SecretSubkey};
use pgp::types::{KeyDetails, KeyVersion, SecretParams};
use zeroize::Zeroizing;

use super::stub::{CardSerial, card_secret_params, card_serial};
use super::unsupported_reason;
use crate::err::set_last_error;
use crate::key::{gnu_dummy_secret_params, is_gnu_stub};
use crate::types::GfrStatus;
use crate::utils::armored_secret_key;

/// A key linked to a card, or unlinked from one.
pub(crate) struct LinkedKey {
    /// The block to store: a secret one, or a public one when nothing of the
    /// key's secret is known any more.
    pub(crate) block: Zeroizing<String>,
    /// Whether [`LinkedKey::block`] is a secret block.
    pub(crate) is_secret: bool,
    /// The parts whose link changed, as fingerprints.
    pub(crate) changed: Vec<String>,
    /// The parts on the card that keep the secret held here.
    pub(crate) kept: Vec<String>,
}

impl AsRef<str> for LinkedKey {
    fn as_ref(&self) -> &str {
        &self.block
    }
}

/// The key in `block`, with a stub for its primary if it is a public one, so
/// that parts of it can be linked.
fn as_secret_key(block: &str) -> Result<SignedSecretKey, GfrStatus> {
    if let Ok((key, _)) = SignedSecretKey::from_string(block) {
        return Ok(key);
    }
    let (key, _) = SignedPublicKey::from_string(block).map_err(|e| {
        log::error!("Failed to parse the key block to link: {e}");
        GfrStatus::ErrorInvalidData
    })?;
    let stub = gnu_dummy_secret_params(key.primary_key.version());
    let primary = SecretKey::new(key.primary_key, stub).map_err(broken_stub)?;
    Ok(SignedSecretKey::new(
        primary,
        key.details,
        key.public_subkeys,
        Vec::new(),
    ))
}

fn broken_stub(e: pgp::errors::Error) -> GfrStatus {
    log::error!("Failed to build a card stub: {e}");
    GfrStatus::ErrorInternal
}

/// `key` as it is stored: public if none of its parts has more than a stub
/// that names nothing.
fn finish(
    key: SignedSecretKey,
    changed: Vec<String>,
    kept: Vec<String>,
) -> Result<LinkedKey, GfrStatus> {
    let worth_keeping =
        |params: &SecretParams| !is_gnu_stub(params) || card_serial(params).is_some();
    let is_secret = worth_keeping(key.primary_key.secret_params())
        || key
            .secret_subkeys
            .iter()
            .any(|sub| worth_keeping(sub.key.secret_params()));
    let block = if is_secret {
        armored_secret_key(&key)
    } else {
        let opts = crate::utils::key_armor_opts(key.primary_key.version());
        SignedPublicKey::from(key)
            .to_armored_string(opts)
            .map(Zeroizing::new)
    };
    Ok(LinkedKey {
        block: block.map_err(|e| {
            log::error!("Failed to write the linked key: {e}");
            GfrStatus::ErrorArmorFailed
        })?,
        is_secret,
        changed,
        kept,
    })
}

/// Name the card `serial` in the parts of the key `block` whose fingerprints
/// are in `held`: what the card says it holds. A part linked to another card
/// is moved to this one, such as a copy of the first.
///
/// A secret held here is never replaced. `ErrorNoKey` if the card holds
/// no part of the key, `ErrorUnsupportedAlgorithm` if it holds only parts that
/// this engine cannot use on a card.
pub(crate) fn link_key(
    block: &str,
    serial: &CardSerial,
    held: &[&str],
) -> Result<LinkedKey, GfrStatus> {
    let mut key = as_secret_key(block)?;
    let mut changed = Vec::new();
    let mut kept = Vec::new();
    let mut unsupported = None;

    // Whether the part `key` with the secret `params`, if any, is to be linked.
    let mut wanted = |key: &dyn KeyDetails, params: Option<&SecretParams>| {
        let fpr = key.fingerprint().to_string().to_uppercase();
        if !held.iter().any(|held| held.eq_ignore_ascii_case(&fpr)) {
            return false;
        }
        if params.is_some_and(|params| !is_gnu_stub(params)) {
            kept.push(fpr);
            return false;
        }
        if let Some(reason) = unsupported_reason(key.version(), key.public_params()) {
            log::warn!("{fpr} is not linked to the card: {reason}");
            unsupported = Some(reason);
            return false;
        }
        changed.push(fpr);
        true
    };

    if wanted(&key.primary_key, Some(key.primary_key.secret_params())) {
        let public = key.primary_key.public_key().clone();
        key.primary_key =
            SecretKey::new(public, card_secret_params(serial)).map_err(broken_stub)?;
    }
    for sub in &mut key.secret_subkeys {
        if wanted(&sub.key, Some(sub.key.secret_params())) {
            let public = sub.key.public_key().clone();
            sub.key = SecretSubkey::new(public, card_secret_params(serial)).map_err(broken_stub)?;
        }
    }
    for sub in std::mem::take(&mut key.public_subkeys) {
        if !wanted(&sub.key, None) {
            key.public_subkeys.push(sub);
            continue;
        }
        let secret = SecretSubkey::new(sub.key, card_secret_params(serial)).map_err(broken_stub)?;
        key.secret_subkeys
            .push(SignedSecretSubKey::new(secret, sub.signatures));
    }

    if changed.is_empty() && kept.is_empty() {
        return Err(match unsupported {
            Some(reason) => {
                set_last_error(&reason);
                GfrStatus::ErrorUnsupportedAlgorithm
            }
            None => {
                set_last_error("the smart card holds no part of this key");
                GfrStatus::ErrorNoKey
            }
        });
    }
    finish(key, changed, kept)
}

/// Forget the card `serial` in the parts of the key `block` that are linked to
/// it. Links to other cards and secrets held here stay. `ErrorNoKey` if no part
/// is linked to this card.
pub(crate) fn unlink_key(block: &str, serial: &CardSerial) -> Result<LinkedKey, GfrStatus> {
    let mut key = as_secret_key(block)?;
    let mut changed = Vec::new();
    let mut linked = |key: &dyn KeyDetails, params: &SecretParams| {
        let linked = card_serial(params).is_some_and(|named| named.same_card(serial));
        if linked {
            changed.push(key.fingerprint().to_string().to_uppercase());
        }
        linked
    };

    if linked(&key.primary_key, key.primary_key.secret_params()) {
        let public = key.primary_key.public_key().clone();
        let stub = gnu_dummy_secret_params(KeyVersion::V4);
        key.primary_key = SecretKey::new(public, stub).map_err(broken_stub)?;
    }
    for sub in std::mem::take(&mut key.secret_subkeys) {
        if linked(&sub.key, sub.key.secret_params()) {
            key.public_subkeys.push(SignedPublicSubKey::new(
                sub.key.public_key().clone(),
                sub.signatures,
            ));
        } else {
            key.secret_subkeys.push(sub);
        }
    }
    if changed.is_empty() {
        set_last_error("no part of this key is linked to this smart card");
        return Err(GfrStatus::ErrorNoKey);
    }
    finish(key, changed, Vec::new())
}
