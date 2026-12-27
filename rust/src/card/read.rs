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

//! What a card says about itself, for the interface to show and to link by: in
//! the status lines of scdaemon's `LEARN`, so that one parser reads the cards
//! of both engines.

use std::fmt::{Display, Write};

use openpgp_card::Card;
use openpgp_card::ocard::KeyType;
use openpgp_card::ocard::algorithm::{AlgorithmAttributes, Curve};
use openpgp_card::state::Transaction;

use super::{
    CardFailure, CardSerial, CardSession, OpenCard, cards_in, open_application, read_pin_facts,
    refused,
};

/// The name GnuPG gives the algorithm of a card's key. Empty for one that no
/// OpenPGP key of ours can have.
pub(super) fn algorithm_name(attributes: &AlgorithmAttributes) -> String {
    let curve = match attributes {
        AlgorithmAttributes::Rsa(rsa) => return format!("rsa{}", rsa.len_n()),
        AlgorithmAttributes::Ecc(ecc) => ecc.curve(),
        _ => return String::new(),
    };
    match curve {
        Curve::NistP256r1 => "nistp256",
        Curve::NistP384r1 => "nistp384",
        Curve::NistP521r1 => "nistp521",
        Curve::BrainpoolP256r1 => "brainpoolP256r1",
        Curve::BrainpoolP384r1 => "brainpoolP384r1",
        Curve::BrainpoolP512r1 => "brainpoolP512r1",
        Curve::Secp256k1 => "secp256k1",
        Curve::Ed25519 => "ed25519",
        Curve::Curve25519 => "cv25519",
        Curve::Ed448 => "ed448",
        Curve::X448 => "cv448",
        _ => "",
    }
    .to_string()
}

/// The status lines of one card.
#[derive(Default)]
struct Report(String);

impl Report {
    fn line(&mut self, name: &str, value: impl Display) {
        let _ = writeln!(self.0, "{name} {value}");
    }
}

/// Text from the card, which holds whatever was written to it. Escaped as
/// scdaemon does: a space is a `+`, and what would be read as something else is
/// `%XX`.
fn escaped(text: &[u8]) -> String {
    let mut out = String::new();
    for c in String::from_utf8_lossy(text).chars() {
        match c {
            ' ' => out.push('+'),
            '\0'..='\x1F' | '%' | '+' => {
                let _ = write!(out, "%{:02X}", u32::from(c));
            }
            c => out.push(c),
        }
    }
    out
}

fn report(open: &mut OpenCard) -> Result<String, CardFailure> {
    let serial = open.serial;
    let report = open.with(|tx| read(tx, &serial))?;
    // A card that went away in between answered nothing to the last questions.
    match open.link.failure() {
        Some(lost) => Err(lost),
        None => Ok(report.0),
    }
}

fn read(tx: &mut Card<Transaction<'_>>, serial: &CardSerial) -> Result<Report, CardFailure> {
    let failed = |e: openpgp_card::Error| refused(&e);
    let aid = tx.application_identifier().map_err(failed)?;
    let facts = read_pin_facts(tx, serial).map_err(failed)?;
    let status = tx.pw_status_bytes().map_err(failed)?;
    let abilities = tx.extended_capabilities().map_err(failed)?;

    let mut out = Report::default();
    out.line("SERIALNO", serial.hex());
    out.line("APPTYPE", "openpgp");
    out.line("APPVERSION", format_args!("{:X}", aid.version()));
    let maker = aid.manufacturer_name().to_string();
    out.line(
        "MANUFACTURER",
        format_args!("{} {}", aid.manufacturer(), escaped(maker.as_bytes())),
    );
    let [pin, reset_code, admin_pin] = facts.tries;
    out.line(
        "CHV-STATUS",
        format_args!(
            "+{}+{}+{}+{}+{pin}+{reset_code}+{admin_pin}",
            u8::from(!facts.each_signature),
            status.pw1_max_len(),
            status.rc_max_len(),
            status.pw3_max_len(),
        ),
    );

    let mut has_button = false;
    for (slot, key_type, usage) in [
        (1, KeyType::Signing, "sc"),
        (2, KeyType::Decryption, "e"),
        (3, KeyType::Authentication, "sa"),
    ] {
        if let Ok(Some(flag)) = tx.user_interaction_flag(key_type) {
            has_button = true;
            let on = flag.touch_policy().touch_required();
            out.line(
                &format!("UIF-{slot}"),
                format_args!("%{:02X}+", u8::from(on)),
            );
        }
        let Some(fingerprint) = tx.fingerprint(key_type).map_err(failed)? else {
            continue;
        };
        out.line(
            "KEY-FPR",
            format_args!("{slot} {}", hex::encode_upper(fingerprint.as_bytes())),
        );
        let created = tx.key_generation_time(key_type).ok().flatten();
        if let Some(created) = created.map(|time| time.get()).filter(|time| *time > 0) {
            out.line("KEY-TIME", format_args!("{slot} {created}"));
        }
        let algorithm = tx
            .algorithm_attributes(key_type)
            .map(|a| algorithm_name(&a));
        // `X` is a keygrip that is not known; only GnuPG has them.
        out.line(
            "KEYPAIRINFO",
            format_args!(
                "X OPENPGP.{slot} {usage} - {}",
                algorithm.unwrap_or_default()
            ),
        );
    }

    out.line(
        "EXTCAP",
        format_args!(
            "ki={}+aac={}+bt={}+kdf={}",
            u8::from(abilities.key_import()),
            u8::from(abilities.algo_attrs_changeable()),
            u8::from(has_button),
            u8::from(abilities.kdf_do())
        ),
    );

    // What the holder wrote may be missing, and nothing depends on it.
    if let Ok(holder) = tx.cardholder_related_data() {
        if let Some(name) = holder.name() {
            // In ISO 8859-1 by the card specification; GnuPG writes UTF-8.
            let latin1 = || name.iter().map(|byte| char::from(*byte)).collect();
            let name = std::str::from_utf8(name).map_or_else(|_| latin1(), str::to_string);
            out.line("DISP-NAME", escaped(name.as_bytes()));
        }
        if let Some(languages) = holder.lang() {
            let languages: Vec<u8> = languages.iter().flat_map(|l| Vec::from(*l)).collect();
            out.line("DISP-LANG", escaped(&languages));
        }
        if let Some(sex) = holder.sex() {
            out.line("DISP-SEX", escaped(&[u8::from(&sex)]));
        }
    }
    for (name, value) in [
        ("LOGIN-DATA", tx.card().login_data()),
        ("PUBKEY-URL", tx.card().url()),
    ] {
        if let Some(value) = value.ok().filter(|value| !value.is_empty()) {
            out.line(name, escaped(&value));
        }
    }
    if let Ok(count) = tx.digital_signature_count() {
        out.line("SIG-COUNTER", count);
    }
    if let Ok(kdf) = tx.kdf_do() {
        let algorithm = [kdf.kdf_algo()];
        let hash = kdf.hash_algo().map(|hash| [hash]);
        let count = kdf.iter_count().map(u32::to_be_bytes);
        let parts = [
            Some(&algorithm[..]),
            hash.as_ref().map(<[u8; 1]>::as_slice),
            count.as_ref().map(<[u8; 4]>::as_slice),
            kdf.salt_pw1(),
            kdf.salt_rc(),
            kdf.salt_pw3(),
        ];
        let mut object = String::new();
        for (tag, part) in (0x81u8..).zip(parts) {
            let Some(part) = part else { continue };
            for byte in [tag, part.len() as u8].iter().chain(part) {
                let _ = write!(object, "%{byte:02X}");
            }
        }
        out.line("KDF", object);
    }
    Ok(out)
}

/// Every OpenPGP card present, each as its status lines. A card that cannot be
/// read is left out, unless it is the only one: then the error says why.
pub(crate) fn read_cards(channel: i32) -> Result<Vec<String>, CardFailure> {
    let session = CardSession::begin(channel)?;
    let mut reports = Vec::new();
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
