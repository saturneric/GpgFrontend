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

use crate::card::{
    CardSerial, change_code, link_key, read_cards, set_attribute, set_host, unlink_key,
};
use crate::err::{clear_last_error, set_last_error};
use crate::ffi::key::c_str_array;
use crate::types::{GfrBuffer, GfrCardCode, GfrCardHost, GfrPasswordFetchCb, GfrStatus};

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

/// Read every OpenPGP card present.
///
/// On success `*out_lines` has the status lines of every card, as scdaemon's
/// `LEARN` gives them; each card begins with its `SERIALNO`. Empty if no card
/// is present. Free it with `gfr_crypto_free_string`.
///
/// # Safety
/// `out_lines` must be non-null.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn gfr_card_read(channel: i32, out_lines: *mut *mut c_char) -> GfrStatus {
    clear_last_error();
    if out_lines.is_null() {
        return GfrStatus::ErrorInvalidInput;
    }
    // SAFETY: checked for null above.
    unsafe { *out_lines = std::ptr::null_mut() };
    let read = hand_over(out_lines, || {
        let cards = read_cards(channel).map_err(|e| e.report())?;
        Ok(cards.concat())
    });
    read.map_or_else(|status| status, |_| GfrStatus::Success)
}

/// Set what the card with the hex serial number `serial` says about its holder:
/// `name` is one of scdaemon's `DISP-NAME`, `DISP-LANG`, `DISP-SEX`,
/// `LOGIN-DATA` and `PUBKEY-URL`. The Admin PIN is asked for with `fetch_pwd_cb`
/// and not kept.
///
/// `ErrorInvalidInput` if the card could not hold `value`; nothing is asked
/// then.
///
/// # Safety
/// `serial`, `name` and `value` must be C strings.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn gfr_card_set_attribute(
    channel: i32,
    serial: *const c_char,
    name: *const c_char,
    value: *const c_char,
    fetch_pwd_cb: GfrPasswordFetchCb,
) -> GfrStatus {
    clear_last_error();
    if serial.is_null() || name.is_null() || value.is_null() {
        return GfrStatus::ErrorInvalidInput;
    }
    done(|| {
        // SAFETY: checked for null above, and by the contract.
        let (serial, name, value) = unsafe {
            (
                card_serial(serial)?,
                CStr::from_ptr(name),
                CStr::from_ptr(value),
            )
        };
        let text = |text: &CStr| text.to_str().map(str::to_owned);
        let name = text(name).map_err(|_| GfrStatus::ErrorInvalidInput)?;
        let value = text(value).map_err(|_| GfrStatus::ErrorInvalidInput)?;
        set_attribute(channel, &serial, &name, &value, Some(fetch_pwd_cb))
    })
}

/// Change `code` of the card with the hex serial number `serial`: the PIN and
/// the Admin PIN with the one the card has, the Reset Code with the Admin PIN.
/// Both the old and the new one are asked for with `fetch_pwd_cb`.
///
/// # Safety
/// `serial` must be a C string.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn gfr_card_change_code(
    channel: i32,
    serial: *const c_char,
    code: GfrCardCode,
    fetch_pwd_cb: GfrPasswordFetchCb,
) -> GfrStatus {
    clear_last_error();
    if serial.is_null() {
        return GfrStatus::ErrorInvalidInput;
    }
    done(|| {
        // SAFETY: checked for null above, and by the contract.
        let serial = unsafe { card_serial(serial) }?;
        change_code(channel, &serial, code, Some(fetch_pwd_cb))
    })
}

/// The status of `work`, which gives nothing else.
fn done(work: impl FnOnce() -> Result<(), GfrStatus> + std::panic::UnwindSafe) -> GfrStatus {
    match catch_unwind(work).unwrap_or(Err(GfrStatus::ErrorPanic)) {
        Ok(()) => GfrStatus::Success,
        Err(status) => status,
    }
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
    use crate::card::soft::{ADMIN_PIN, PIN, SoftCard, SoftReader, ask_pin, set_pins};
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

        let mut lines = std::ptr::null_mut();
        assert_eq!(unsafe { gfr_card_read(0, &mut lines) }, GfrStatus::Success);
        let lines = take(lines);
        let first = lines.lines().next().expect("a line");
        let serial = first.strip_prefix("SERIALNO ").expect("serial").to_string();
        let held = format!("\nKEY-FPR 1 {}\n", key.sign_subkey_fpr());
        assert!(lines.contains(&held), "{lines}");

        let c_serial = CString::new(serial.as_str()).expect("serial");
        let ident = take(unsafe { gfr_card_ident(c_serial.as_ptr()) });
        assert_eq!(ident, format!("{} {}", &serial[16..20], &serial[20..28]));
        let c_fpr = CString::new(key.sign_subkey_fpr()).expect("fingerprint");
        let fprs = [c_fpr.as_ptr()];
        set_pins(&[Some(ADMIN_PIN), Some(PIN), Some("654321")]);
        let status = unsafe {
            gfr_card_set_attribute(
                0,
                c_serial.as_ptr(),
                c"LOGIN-DATA".as_ptr(),
                c"ann".as_ptr(),
                ask_pin,
            )
        };
        assert_eq!(status, GfrStatus::Success);
        let status =
            unsafe { gfr_card_change_code(0, c_serial.as_ptr(), GfrCardCode::Pin, ask_pin) };
        assert_eq!(status, GfrStatus::Success);
        assert!(reader.lock().cards[0].has_code(GfrCardCode::Pin, "654321"));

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
                gfr_card_read(0, std::ptr::null_mut()),
                GfrStatus::ErrorInvalidInput
            );
            for serial in [std::ptr::null(), text.as_ptr()] {
                assert_eq!(
                    gfr_card_set_attribute(0, serial, text.as_ptr(), text.as_ptr(), ask_pin),
                    GfrStatus::ErrorInvalidInput
                );
                assert_eq!(
                    gfr_card_change_code(0, serial, GfrCardCode::Pin, ask_pin),
                    GfrStatus::ErrorInvalidInput
                );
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
