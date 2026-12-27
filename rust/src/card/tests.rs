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

use pgp::types::{KeyVersion, SecretParams};

use super::stub::{card_secret_params, card_serial};
use super::*;
use crate::key::gnu_dummy_secret_params;

// ------------------------------------------------------- the card in the way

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
