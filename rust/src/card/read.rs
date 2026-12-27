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

//! What a card says about itself, for the interface to show and to link by.

use openpgp_card::Card;
use openpgp_card::ocard::KeyType;
use openpgp_card::ocard::algorithm::{AlgorithmAttributes, Curve};
use openpgp_card::state::Transaction;
use serde::Serialize;

use super::{
    CardFailure, CardSerial, CardSession, OpenCard, cards_in, open_application, read_pin_facts,
    refused, touch_required,
};
use crate::types::GfrCardPrompt;

/// One key of a card.
#[derive(Debug, Clone, PartialEq, Eq, Serialize)]
pub(crate) struct CardSlotReport {
    /// The number GnuPG gives the slot: 1 to sign, 2 to decrypt, 3 to
    /// authenticate.
    pub(crate) slot: u8,
    pub(crate) fingerprint: String,
    /// Creation time (Unix epoch, seconds); 0 if the card does not say.
    pub(crate) created: u32,
    pub(crate) algorithm: String,
    /// The card wants to be touched when this key is used.
    pub(crate) touch: bool,
}

/// A card and what is on it.
#[derive(Debug, Clone, PartialEq, Eq, Serialize)]
pub(crate) struct CardReport {
    /// The application identifier in hex, which GnuPG calls the serial number.
    pub(crate) serial: String,
    /// The version of the card specification, major in the high octet.
    pub(crate) version: u16,
    pub(crate) manufacturer_id: u16,
    pub(crate) manufacturer: String,
    pub(crate) holder: String,
    pub(crate) languages: String,
    pub(crate) url: String,
    pub(crate) signatures: u32,
    /// Tries left for the PIN, the reset code and the Admin PIN.
    pub(crate) tries: [u8; 3],
    /// The card wants the PIN for every signature.
    pub(crate) pin_each_signature: bool,
    /// The keys on the card; an empty slot is left out.
    pub(crate) keys: Vec<CardSlotReport>,
}

/// What the application calls an algorithm of a card's: the names that
/// `GfrKeyAlgo2KeyAlgoName()` gives the keys in its lists. Empty for one that
/// no OpenPGP key of ours can have.
pub(super) fn algorithm_name(attributes: &AlgorithmAttributes) -> String {
    let curve = match attributes {
        AlgorithmAttributes::Rsa(rsa) => return format!("RSA {}", rsa.len_n()),
        AlgorithmAttributes::Ecc(ecc) => ecc.curve(),
        _ => return String::new(),
    };
    match curve {
        Curve::NistP256r1 => "NIST P-256",
        Curve::NistP384r1 => "NIST P-384",
        Curve::NistP521r1 => "NIST P-521",
        Curve::BrainpoolP256r1 => "Brainpool P-256",
        Curve::BrainpoolP384r1 => "Brainpool P-384",
        Curve::BrainpoolP512r1 => "Brainpool P-512",
        Curve::Secp256k1 => "SECP256K1",
        Curve::Ed25519 => "ED25519",
        Curve::Curve25519 => "CV25519",
        Curve::Ed448 => "ED448",
        Curve::X448 => "X448",
        _ => "",
    }
    .to_string()
}

/// A text field: a card holds whatever was written to it.
fn text(bytes: &[u8]) -> String {
    String::from_utf8_lossy(bytes)
        .chars()
        .filter(|c| !c.is_control())
        .collect()
}

/// The holder's name, stored as `Family<<Given<Names`, the way it is spoken.
fn spoken_name(stored: &[u8]) -> String {
    // The card specification has it in ISO 8859-1.
    let stored: String = stored.iter().map(|byte| char::from(*byte)).collect();
    let mut parts: Vec<&str> = stored.split("<<").filter(|part| !part.is_empty()).collect();
    parts.reverse();
    text(parts.join(" ").replace('<', " ").as_bytes())
        .trim()
        .to_string()
}

fn report(open: &mut OpenCard) -> Result<CardReport, CardFailure> {
    let serial = open.serial;
    let report = open.with(|tx| read(tx, &serial))?;
    // A card that went away in between answered nothing to the last questions.
    match open.link.failure() {
        Some(lost) => Err(lost),
        None => Ok(report),
    }
}

fn read(tx: &mut Card<Transaction<'_>>, serial: &CardSerial) -> Result<CardReport, CardFailure> {
    let failed = |e: openpgp_card::Error| refused(&e);
    let aid = tx.application_identifier().map_err(failed)?;
    let facts = read_pin_facts(tx, serial).map_err(failed)?;
    let status = tx.pw_status_bytes().map_err(failed)?;

    let mut keys = Vec::new();
    for (slot, key_type) in [
        (1, KeyType::Signing),
        (2, KeyType::Decryption),
        (3, KeyType::Authentication),
    ] {
        let Some(fingerprint) = tx.fingerprint(key_type).map_err(failed)? else {
            continue;
        };
        keys.push(CardSlotReport {
            slot,
            fingerprint: hex::encode_upper(fingerprint.as_bytes()),
            created: tx
                .key_generation_time(key_type)
                .ok()
                .flatten()
                .map_or(0, |time| time.get()),
            algorithm: tx
                .algorithm_attributes(key_type)
                .map(|algo| algorithm_name(&algo))
                .unwrap_or_default(),
            touch: touch_required(tx, key_type),
        });
    }

    // What the holder wrote may be missing, and nothing depends on it.
    let holder = tx.cardholder_related_data().ok();
    let languages = holder
        .as_ref()
        .and_then(|holder| holder.lang())
        .map(|langs| {
            let langs: Vec<String> = langs.iter().map(ToString::to_string).collect();
            langs.join(" ")
        })
        .unwrap_or_default();
    Ok(CardReport {
        serial: serial.hex(),
        version: aid.version(),
        manufacturer_id: aid.manufacturer(),
        manufacturer: aid.manufacturer_name().to_string(),
        holder: holder
            .as_ref()
            .and_then(|holder| holder.name())
            .map(spoken_name)
            .unwrap_or_default(),
        languages: text(languages.as_bytes()),
        url: tx.url().map(|url| text(url.as_bytes())).unwrap_or_default(),
        signatures: tx.digital_signature_count().unwrap_or_default(),
        tries: [
            facts.tries_left,
            status.err_count_rc(),
            status.err_count_pw3(),
        ],
        pin_each_signature: facts.each_signature,
        keys,
    })
}

/// Every OpenPGP card present. With `wait`, the user is asked for one if there
/// is none. A card that cannot be read is left out, unless it is the only one:
/// then the error says why.
pub(crate) fn read_cards(channel: i32, wait: bool) -> Result<Vec<CardReport>, CardFailure> {
    let mut session = CardSession::begin(channel)?;
    if wait {
        drop(session.wait_for(None)?);
        session.show(GfrCardPrompt::Working, None);
    }
    let mut reports: Vec<CardReport> = Vec::new();
    let mut why = None;
    for (index, card) in cards_in(session.host) {
        let read = card
            .map_err(CardFailure::of_host)
            .and_then(open_application)
            .and_then(|mut open| report(&mut open));
        match read {
            Ok(report) => reports.push(report),
            Err(e) => {
                log::info!("the card at {index} cannot be read: {}", e.detail);
                why.get_or_insert(e);
            }
        }
    }
    match why {
        Some(why) if reports.is_empty() => Err(why),
        _ => Ok(reports),
    }
}
