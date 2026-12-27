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

//! The smart card calls of the FFI boundary.

use std::ffi::{CStr, CString, c_char};
use std::panic::catch_unwind;

use crate::card::{CardSerial, link_key, read_cards, set_host, unlink_key};
use crate::err::{clear_last_error, set_last_error};
use crate::ffi::key::c_str_array;
use crate::types::{GfrBuffer, GfrCardHost, GfrStatus};

/// Give the engine access to smart cards, or take it away with a null `host`.
///
/// The table is copied. Its functions may be called from any thread that runs
/// an engine operation, and must stay callable until another table, or none,
/// was set and every operation that began before has ended.
///
/// Without a host, a key on a card counts as one whose secret is not here.
///
/// # Safety
/// `host` must be null or point to a complete [`GfrCardHost`].
#[unsafe(no_mangle)]
pub unsafe extern "C" fn gfr_card_set_host(host: *const GfrCardHost) {
    // SAFETY: by the contract above.
    set_host(unsafe { host.as_ref() }.copied());
}

/// Read every OpenPGP card present. With `wait`, the user is asked for a card
/// and it is waited for if there is none.
///
/// On success `*out_json` is a heap-allocated UTF-8 JSON array with an object
/// per card (see `CardReport` in `card/read.rs`), empty if no card is present.
/// Free it with `gfr_crypto_free_string`.
///
/// # Safety
/// `out_json` must be non-null.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn gfr_card_read(
    channel: i32,
    wait: bool,
    out_json: *mut *mut c_char,
) -> GfrStatus {
    clear_last_error();
    if out_json.is_null() {
        return GfrStatus::ErrorInvalidInput;
    }
    // SAFETY: checked for null above.
    unsafe { *out_json = std::ptr::null_mut() };
    let read = hand_over(out_json, || {
        let cards = read_cards(channel, wait).map_err(|e| e.report())?;
        serde_json::to_string(&cards).map_err(|_| GfrStatus::ErrorInternal)
    });
    read.map_or_else(|status| status, |_| GfrStatus::Success)
}

/// The short number of the card with the hex serial number `serial`, as it is
/// printed on most cards: manufacturer and number. Null if `serial` is not an
/// OpenPGP card's. Free it with `gfr_crypto_free_string`.
///
/// # Safety
/// `serial` must be null or a C string.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn gfr_card_ident(serial: *const c_char) -> *mut c_char {
    clear_last_error();
    if serial.is_null() {
        return std::ptr::null_mut();
    }
    let mut out = std::ptr::null_mut();
    // Null is the answer for a failure too.
    let _ = hand_over(&mut out, || {
        // SAFETY: checked for null above, and by the contract.
        unsafe { card_serial(serial) }.map(|serial| serial.ident())
    });
    out
}

/// Link the key `key_block`, public or secret, to the card with the hex serial
/// number `serial`, which holds the keys with the fingerprints `fprs`.
///
/// On success `*out_block` is the block to store in place of `key_block`: a
/// secret block that names the card in each part it holds. `*out_changed` is
/// the number of parts linked, `*out_kept` that of parts whose secret is held
/// here already and was left alone; with no part linked, the block is as it
/// was. Free it with `gfr_crypto_free_string`.
///
/// `ErrorNoKey` if the card holds no part of the key,
/// `ErrorUnsupportedAlgorithm` if this engine cannot use what it holds.
///
/// # Safety
/// `serial` must be a C string, `fprs` point to `fprs_len` C strings, and the
/// out pointers must be non-null.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn gfr_card_link_key(
    key_block: GfrBuffer,
    serial: *const c_char,
    fprs: *const *const c_char,
    fprs_len: usize,
    out_block: *mut *mut c_char,
    out_changed: *mut usize,
    out_kept: *mut usize,
) -> GfrStatus {
    clear_last_error();
    if serial.is_null() || out_block.is_null() || out_changed.is_null() || out_kept.is_null() {
        return GfrStatus::ErrorInvalidInput;
    }
    // SAFETY: checked for null above.
    unsafe {
        *out_block = std::ptr::null_mut();
        *out_changed = 0;
        *out_kept = 0;
    }
    let linked = hand_over(out_block, || {
        // SAFETY: by the contract above.
        let serial = unsafe { card_serial(serial) }?;
        let fprs = unsafe { c_str_array(fprs, fprs_len) }?;
        let block = unsafe { key_block.as_key_input() }?;
        link_key(&block, &serial, &fprs)
    });
    linked.map_or_else(
        |status| status,
        |key| {
            // SAFETY: checked for null above.
            unsafe {
                *out_changed = key.changed.len();
                *out_kept = key.kept.len();
            }
            GfrStatus::Success
        },
    )
}

/// Forget the card with the hex serial number `serial` in the parts of the
/// secret key `key_block` that are linked to it. Links to other cards stay.
///
/// On success `*out_block` is the block to store in its place, and
/// `*out_is_secret` whether that is a secret block still: secrets held here
/// stay. Free it with `gfr_crypto_free_string`. `ErrorNoKey` if no part of the
/// key is linked to this card.
///
/// # Safety
/// `serial` must be a C string and the out pointers must be non-null.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn gfr_card_unlink_key(
    key_block: GfrBuffer,
    serial: *const c_char,
    out_block: *mut *mut c_char,
    out_is_secret: *mut bool,
) -> GfrStatus {
    clear_last_error();
    if serial.is_null() || out_block.is_null() || out_is_secret.is_null() {
        return GfrStatus::ErrorInvalidInput;
    }
    // SAFETY: checked for null above.
    unsafe {
        *out_block = std::ptr::null_mut();
        *out_is_secret = false;
    }
    let unlinked = hand_over(out_block, || {
        // SAFETY: by the contract above.
        let serial = unsafe { card_serial(serial) }?;
        let block = unsafe { key_block.as_key_input() }?;
        unlink_key(&block, &serial)
    });
    unlinked.map_or_else(
        |status| status,
        |key| {
            // SAFETY: checked for null above.
            unsafe { *out_is_secret = key.is_secret };
            GfrStatus::Success
        },
    )
}

/// The card with the hex serial number `text`.
///
/// # Safety
/// `text` must be a C string.
unsafe fn card_serial(text: *const c_char) -> Result<CardSerial, GfrStatus> {
    // SAFETY: by the contract above.
    unsafe { CStr::from_ptr(text) }
        .to_str()
        .ok()
        .and_then(CardSerial::from_hex)
        .ok_or_else(|| {
            set_last_error("not the serial number of an OpenPGP card");
            GfrStatus::ErrorInvalidInput
        })
}

/// Run `work` and give its text to C in `out_text`, which is not null.
fn hand_over<T: AsRef<str>>(
    out_text: *mut *mut c_char,
    work: impl FnOnce() -> Result<T, GfrStatus> + std::panic::UnwindSafe,
) -> Result<T, GfrStatus> {
    let made = catch_unwind(work).unwrap_or(Err(GfrStatus::ErrorPanic))?;
    let text = CString::new(made.as_ref()).map_err(|_| GfrStatus::ErrorInternal)?;
    // SAFETY: by the contract above.
    unsafe { *out_text = text.into_raw() };
    Ok(made)
}

#[cfg(test)]
mod ffi_card_tests {
    use super::*;
    use crate::card::soft::{SoftCard, SoftReader};
    use crate::ffi::mem::gfr_crypto_free_string;
    use crate::testutil::keys;

    fn buffer(text: &str) -> GfrBuffer {
        GfrBuffer {
            data: text.as_ptr(),
            len: text.len(),
        }
    }

    fn take(text: *mut c_char) -> String {
        assert!(!text.is_null());
        let owned = unsafe { CStr::from_ptr(text) }
            .to_str()
            .expect("UTF-8")
            .to_string();
        gfr_crypto_free_string(text);
        owned
    }

    #[test]
    fn a_key_is_read_linked_and_unlinked_through_the_boundary() {
        let key = &keys::V4_SIGN_GNUPG24;
        let card = SoftCard::new().hold(0, &key.secret, key.sign_subkey_fpr());
        let reader = SoftReader::with([card]);

        let mut json = std::ptr::null_mut();
        assert_eq!(
            unsafe { gfr_card_read(0, false, &mut json) },
            GfrStatus::Success
        );
        let cards: serde_json::Value = serde_json::from_str(&take(json)).expect("JSON");
        let serial = cards[0]["serial"].as_str().expect("serial").to_string();
        assert_eq!(cards[0]["keys"][0]["slot"], 1);
        assert_eq!(cards[0]["keys"][0]["fingerprint"], key.sign_subkey_fpr());

        let c_serial = CString::new(serial.as_str()).expect("serial");
        let ident = take(unsafe { gfr_card_ident(c_serial.as_ptr()) });
        assert_eq!(ident, format!("{} {}", &serial[16..20], &serial[20..28]));
        let c_fpr = CString::new(key.sign_subkey_fpr()).expect("fingerprint");
        let fprs = [c_fpr.as_ptr()];
        let (mut block, mut changed, mut kept) = (std::ptr::null_mut(), 0, 0);
        let status = unsafe {
            gfr_card_link_key(
                buffer(&key.public_armored),
                c_serial.as_ptr(),
                fprs.as_ptr(),
                fprs.len(),
                &mut block,
                &mut changed,
                &mut kept,
            )
        };
        assert_eq!((status, changed, kept), (GfrStatus::Success, 1, 0));
        let linked = take(block);
        assert!(linked.contains("PRIVATE KEY BLOCK"));

        let (mut block, mut is_secret) = (std::ptr::null_mut(), true);
        let status = unsafe {
            gfr_card_unlink_key(
                buffer(&linked),
                c_serial.as_ptr(),
                &mut block,
                &mut is_secret,
            )
        };
        assert_eq!((status, is_secret), (GfrStatus::Success, false));
        assert!(take(block).contains("PUBLIC KEY BLOCK"));
        drop(reader);
    }

    #[test]
    fn the_card_calls_refuse_missing_arguments() {
        let block = buffer("x");
        let text = c"no serial number";
        let mut out = std::ptr::null_mut();
        let (mut changed, mut kept, mut is_secret) = (7, 7, true);
        unsafe {
            assert_eq!(
                gfr_card_read(0, false, std::ptr::null_mut()),
                GfrStatus::ErrorInvalidInput
            );
            for serial in [std::ptr::null(), text.as_ptr()] {
                assert_eq!(
                    gfr_card_link_key(
                        block,
                        serial,
                        std::ptr::null(),
                        0,
                        &mut out,
                        &mut changed,
                        &mut kept
                    ),
                    GfrStatus::ErrorInvalidInput
                );
            }
            assert_eq!(
                gfr_card_unlink_key(block, text.as_ptr(), std::ptr::null_mut(), &mut is_secret),
                GfrStatus::ErrorInvalidInput
            );
            for serial in [std::ptr::null(), text.as_ptr()] {
                assert_eq!(
                    gfr_card_unlink_key(block, serial, &mut out, &mut is_secret),
                    GfrStatus::ErrorInvalidInput
                );
            }
        }
        for serial in [std::ptr::null(), text.as_ptr()] {
            assert!(unsafe { gfr_card_ident(serial) }.is_null());
        }
        assert!(out.is_null() && !is_secret);
        assert_eq!((changed, kept), (0, 0));
    }
}
