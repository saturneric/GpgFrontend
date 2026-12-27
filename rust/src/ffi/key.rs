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

//! FFI entry points for key block manipulation.
//!
//! Covers metadata extraction, public-key derivation, recipient sniffing,
//! passphrase changes, subkey deletion/revocation, revocation certificate
//! generation and import, and key block merging.

use crate::certify::{certify_user_ids_internal, list_certifications_internal};
use crate::crypto::{sniff_recipients, sniff_signers};
use crate::err::clear_last_error;
use crate::key::{
    canonicalize_key_block_report, delete_subkey_internal, detect_key_version_internal,
    extract_rev_cert_target_fpr_internal, generate_key_rev_cert_internal,
    get_ecdh_kdf_params_internal, import_rev_cert_internal, merge_key_block_report,
    modify_key_password_internal, revoke_subkey_internal, update_key_expiration_internal,
};
use crate::key::{export_merged_keys, export_secret_subkeys, extract_public_key_internal};
use crate::types::{
    GfrBuffer, GfrKeyMetadataC, GfrOpenPGPKeyVersion, GfrPasswordFetchCb, GfrPublicKeyFetchCb,
    GfrRecipientResultC, GfrRevocationCode, GfrStatus, GfrSubkeyMetadataC, GfrUserIdC,
};
use std::slice;
use std::{
    ffi::{CStr, CString, c_char, c_void},
    panic::catch_unwind,
};

/// `text` for C, or null for `None`.
fn optional_c_string(text: Option<String>) -> *mut c_char {
    text.map_or(std::ptr::null_mut(), |text| {
        CString::new(text).unwrap_or_default().into_raw()
    })
}

/// Parse an armored key block and return an array of key metadata structs.
///
/// On success `*out_metadata` points to a heap-allocated array of
/// `*out_metadata_count` `GfrKeyMetadataC` structs. Free the array with
/// `gfr_free_metadata_array`.
///
/// `*out_skipped`, when given, is set to the number of keys of the block left
/// out because the engine cannot read them, on failure too: a block of only
/// such keys fails with a count.
///
/// # Safety
/// `out_metadata` and `out_metadata_count` must be non-null; `out_skipped`
/// may be null.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_crypto_extract_metadata(
    key_block: GfrBuffer,
    out_metadata: *mut *mut GfrKeyMetadataC,
    out_metadata_count: *mut usize,
    out_skipped: *mut usize,
) -> GfrStatus {
    clear_last_error();
    if out_metadata.is_null() || out_metadata_count.is_null() {
        return GfrStatus::ErrorInvalidInput;
    }
    if !out_skipped.is_null() {
        unsafe { *out_skipped = 0 };
    }

    let result = std::panic::catch_unwind(|| -> Result<(), GfrStatus> {
        let block_str = unsafe { key_block.as_key_input() }?;

        // Get the list of metadata from the internal function
        let (meta_list, skipped) = crate::key::extract_metadata_counting_internal(&block_str)?;
        if !out_skipped.is_null() {
            unsafe { *out_skipped = skipped };
        }
        if meta_list.is_empty() {
            crate::err::set_last_error("the engine cannot read any key of the block");
            return Err(GfrStatus::ErrorInvalidInput);
        }

        // Prepare a vector to hold the C-compatible metadata structs
        let mut c_metadata_list = Vec::with_capacity(meta_list.len());

        for meta in meta_list {
            // Use `unwrap_or_default` rather than `?` here: a fallible early
            // return mid-loop would leak every C string and array already built
            // (including secret key blocks). Interior NULs cannot occur in
            // fingerprints/key IDs/armor; an empty string is a safe fallback.
            let c_fpr = CString::new(meta.fpr).unwrap_or_default();
            let c_key_id = CString::new(meta.key_id).unwrap_or_default();

            // Convert the new armored key blocks
            let c_pub_block = CString::new(meta.public_key_block)
                .unwrap_or_default()
                .into_raw();

            // `secret_str` is `Zeroizing<String>`: copy its bytes into the C
            // string, then let the source wipe itself on drop at the arm's end.
            let c_sec_block = match meta.secret_key_block {
                Some(secret_str) => CString::new(secret_str.as_bytes())
                    .unwrap_or_default()
                    .into_raw(),
                None => std::ptr::null_mut(), // Safe to use NULL for Option::None in C
            };

            // Convert the subkeys Vec into a C-compatible array
            let mut c_subkeys = Vec::with_capacity(meta.subkeys.len());
            for sub in meta.subkeys {
                c_subkeys.push(GfrSubkeyMetadataC {
                    ver: sub.ver,
                    fpr: CString::new(sub.fpr).unwrap_or_default().into_raw(),
                    key_id: CString::new(sub.key_id).unwrap_or_default().into_raw(),
                    algo: sub.algo,
                    created_at: sub.created_at,
                    expires_at: sub.expires_at,
                    has_secret: sub.has_secret,
                    is_revoked: sub.is_revoked,
                    can_sign: sub.can_sign,
                    can_encrypt: sub.can_encrypt,
                    can_auth: sub.can_auth,
                    can_certify: sub.can_certify,
                    can_renc: sub.can_renc,
                    key_length: sub.key_length,
                    card_serial: optional_c_string(sub.card_serial),
                });
            }

            // Prevent Rust from deallocating the subkeys array, transfer ownership to C
            let mut boxed_subkeys = c_subkeys.into_boxed_slice();
            let subkeys_ptr = boxed_subkeys.as_mut_ptr();
            let subkey_count = boxed_subkeys.len();
            std::mem::forget(boxed_subkeys); // Leak it deliberately

            let mut c_user_ids = Vec::with_capacity(meta.user_ids.len());
            for uid in meta.user_ids {
                c_user_ids.push(GfrUserIdC {
                    user_id: CString::new(uid.user_id).unwrap_or_default().into_raw(),
                    is_primary: uid.is_primary,
                    is_revoked: uid.is_revoked,
                });
            }

            let mut boxed_user_ids = c_user_ids.into_boxed_slice();
            let user_ids_ptr = boxed_user_ids.as_mut_ptr();
            let user_id_count = boxed_user_ids.len();
            std::mem::forget(boxed_user_ids); // Leak it deliberately

            // Assemble the C-compatible metadata struct
            c_metadata_list.push(GfrKeyMetadataC {
                ver: meta.ver,
                fpr: c_fpr.into_raw(),
                key_id: c_key_id.into_raw(),
                user_ids: user_ids_ptr,
                user_id_count,
                algo: meta.algo,
                key_length: meta.key_length,
                created_at: meta.created_at,
                expires_at: meta.expires_at,
                has_secret: meta.has_secret,
                primary_has_secret: meta.primary_has_secret,
                card_serial: optional_c_string(meta.card_serial),
                is_revoked: meta.is_revoked,
                can_sign: meta.can_sign,
                can_encrypt: meta.can_encrypt,
                can_auth: meta.can_auth,
                can_certify: meta.can_certify,
                subkeys: subkeys_ptr,
                subkey_count,
                public_key_block: c_pub_block,
                secret_key_block: c_sec_block,
            });
        }

        // Prevent Rust from deallocating the outer metadata array
        let mut boxed_metadata = c_metadata_list.into_boxed_slice();
        unsafe {
            // Write to output pointers
            *out_metadata = boxed_metadata.as_mut_ptr();
            *out_metadata_count = boxed_metadata.len();
        }
        std::mem::forget(boxed_metadata); // Leak outer array to FFI

        Ok(())
    });

    match result {
        Ok(Ok(_)) => GfrStatus::Success, // Replace with your actual success enum variant
        Ok(Err(e)) => e,
        Err(_) => GfrStatus::ErrorPanic,
    }
}

/// Report the packet version (v4 / v6) of the primary key in an armored block.
///
/// Only the first armor block is inspected. Nothing is allocated across the
/// boundary, so there is no matching `gfr_crypto_free_*` call.
///
/// `*out_version` is set to `Unknown` for a version rPGP does not model.
///
/// # Safety
/// `out_version` must be non-null.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_crypto_detect_key_version(
    key_block: GfrBuffer,
    out_version: *mut GfrOpenPGPKeyVersion,
) -> GfrStatus {
    clear_last_error();
    if out_version.is_null() {
        return GfrStatus::ErrorInvalidInput;
    }

    let result = catch_unwind(|| -> Result<GfrOpenPGPKeyVersion, GfrStatus> {
        let block_str = unsafe { key_block.as_str() }?;
        detect_key_version_internal(block_str)
    });

    match result {
        Ok(Ok(ver)) => {
            unsafe {
                *out_version = ver;
            }
            GfrStatus::Success
        }
        Ok(Err(e)) => e,
        Err(_) => GfrStatus::ErrorPanic,
    }
}

/// Extract the public key from an armored secret key block.
///
/// On success `*out_public_block` is set to a heap-allocated armored public
/// key string. Free it with `gfr_crypto_free_string`.
///
/// # Safety
/// `secret_block` and `out_public_block` must be non-null.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_crypto_extract_public_key(
    secret_block: GfrBuffer,
    out_public_block: *mut *mut c_char,
) -> GfrStatus {
    clear_last_error();
    let result = catch_unwind(|| -> Result<(), GfrStatus> {
        if out_public_block.is_null() {
            return Err(GfrStatus::ErrorInvalidInput);
        }

        let block_str = unsafe { secret_block.as_str() }?;

        // Perform the extraction
        let pub_key_str = extract_public_key_internal(block_str)?;

        // Convert the result back to CString
        let c_pub = CString::new(pub_key_str).map_err(|_| GfrStatus::ErrorInternal)?;

        // Transfer ownership to C++
        unsafe {
            *out_public_block = c_pub.into_raw();
        }

        Ok(())
    });

    match result {
        Ok(Ok(_)) => GfrStatus::Success,
        Ok(Err(e)) => e,
        Err(_) => GfrStatus::ErrorPanic,
    }
}

/// Name who signed a buffer without verifying it: the issuer of each
/// signature, one per line, an uppercase fingerprint or else a key ID (see
/// `sniff_signers`). A detached signature, a signed or cleartext-signed
/// message, armored or not, and one cut short all work.
///
/// On success `*out_issuers` is a NUL-terminated string, empty when nothing
/// names a signer; free it with `gfr_crypto_free_string`.
///
/// # Safety
/// `out_issuers` must be non-null; `in_data` must point to at least `in_len`
/// bytes, and may be null only when `in_len` is 0.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_crypto_get_signature_issuers(
    in_data: *const u8,
    in_len: usize,
    out_issuers: *mut *mut c_char,
) -> GfrStatus {
    clear_last_error();
    let result = std::panic::catch_unwind(|| -> Result<(), GfrStatus> {
        if out_issuers.is_null() || (in_data.is_null() && in_len != 0) {
            return Err(GfrStatus::ErrorInvalidInput);
        }
        let data = if in_len == 0 {
            &[][..]
        } else {
            unsafe { std::slice::from_raw_parts(in_data, in_len) }
        };
        let joined = sniff_signers(data).join("\n");
        let out = CString::new(joined).map_err(|_| GfrStatus::ErrorInternal)?;
        unsafe { *out_issuers = out.into_raw() };
        Ok(())
    });

    match result {
        Ok(Ok(_)) => GfrStatus::Success,
        Ok(Err(e)) => e,
        Err(_) => GfrStatus::ErrorPanic,
    }
}

/// Sniff the recipient key IDs from an encrypted data buffer without decrypting.
///
/// On success `*out_recipients` points to a heap-allocated array of
/// `*out_count` `GfrRecipientResultC` structs. Free the array and its
/// strings with `gfr_crypto_free_recipients(*out_recipients, *out_count)`.
///
/// Returns `ErrorInvalidData` if no recipients are found.
///
/// # Safety
/// `in_data`, `out_recipients`, and `out_count` must be non-null;
/// `in_data` must point to at least `in_len` bytes.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_crypto_get_recipients(
    in_data: *const u8,
    in_len: usize,
    out_recipients: *mut *mut GfrRecipientResultC, // Changed to return structured array
    out_count: *mut usize,                         // Added to return array length
) -> GfrStatus {
    clear_last_error();
    let result = std::panic::catch_unwind(|| -> Result<(), GfrStatus> {
        if in_data.is_null() || out_recipients.is_null() || out_count.is_null() {
            return Err(GfrStatus::ErrorInvalidInput);
        }

        let data_slice = unsafe { std::slice::from_raw_parts(in_data, in_len) };

        // 2. Call sniff_recipients directly to get the structured list
        // Note: sniff_recipients does not return a Result, it returns Vec directly
        let recipients = sniff_recipients(data_slice);

        if recipients.is_empty() {
            return Err(GfrStatus::ErrorInvalidData);
        }

        // 3. Map to C structures
        let mut c_recipients = Vec::with_capacity(recipients.len());
        for rec in recipients {
            c_recipients.push(GfrRecipientResultC {
                key_id: std::ffi::CString::new(rec.key_id)
                    .unwrap_or_default()
                    .into_raw(),
                pub_algo: std::ffi::CString::new(rec.pub_algo)
                    .unwrap_or_default()
                    .into_raw(),
                status: rec.status, // Usually defaults to NoKey at this stage
            });
        }

        // 4. Leak the array to C
        let mut boxed_recs = c_recipients.into_boxed_slice();
        unsafe {
            *out_recipients = boxed_recs.as_mut_ptr();
            *out_count = boxed_recs.len();
        }
        std::mem::forget(boxed_recs);

        Ok(())
    });

    match result {
        Ok(Ok(_)) => GfrStatus::Success,
        Ok(Err(e)) => e,
        Err(_) => GfrStatus::ErrorPanic,
    }
}

/// Merge key blocks and export them as asked: secret or public, armored or as
/// plain packets, whole or minimal (third-party certifications left out).
///
/// `keys_ptr` is an array of `keys_len` armored key block C strings. On
/// success `*out_data` / `*out_len` hold the exported bytes; free them with
/// `gfr_crypto_free_buffer`.
///
/// # Safety
/// `keys_ptr` must point to a valid array of `keys_len` non-null C strings;
/// `out_data` and `out_len` must be non-null.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn gfr_export_merged_keys_as(
    keys_ptr: *const *const c_char,
    keys_len: usize,
    secret: bool,
    armored: bool,
    minimal: bool,
    out_data: *mut *mut u8,
    out_len: *mut usize,
) -> GfrStatus {
    clear_last_error();
    if out_data.is_null() || out_len.is_null() {
        return GfrStatus::ErrorInvalidInput;
    }
    unsafe {
        *out_data = std::ptr::null_mut();
        *out_len = 0;
    }
    // Parsing caller-supplied key blocks runs through rPGP, which can panic on
    // malformed packets. Guarded in `catch_unwind` so a panic never unwinds
    // across the `extern "C"` boundary, which is undefined behavior.
    let result = catch_unwind(|| -> Result<zeroize::Zeroizing<Vec<u8>>, GfrStatus> {
        let rust_strs = unsafe { c_str_array(keys_ptr, keys_len) }?;
        export_merged_keys(&rust_strs, secret, armored, minimal)
    });
    unsafe { hand_out_bytes(result, out_data, out_len) }
}

/// Read an array of `len` C strings, each UTF-8 and non-null.
///
/// # Safety
/// `ptr` must be null or point to `len` pointers that are each null or a valid
/// C string, all living as long as `'a`.
pub(crate) unsafe fn c_str_array<'a>(
    ptr: *const *const c_char,
    len: usize,
) -> Result<Vec<&'a str>, GfrStatus> {
    if ptr.is_null() {
        return Err(GfrStatus::ErrorInvalidInput);
    }
    unsafe { slice::from_raw_parts(ptr, len) }
        .iter()
        .map(|&p| {
            if p.is_null() {
                return Err(GfrStatus::ErrorInvalidInput);
            }
            unsafe { CStr::from_ptr(p) }
                .to_str()
                .map_err(|_| GfrStatus::ErrorInvalidInput)
        })
        .collect()
}

/// Hand the exported bytes of a `catch_unwind`-wrapped export to the caller,
/// to be freed with `gfr_crypto_free_buffer`.
///
/// # Safety
/// `out_data` and `out_len` must be non-null and writable.
unsafe fn hand_out_bytes(
    result: std::thread::Result<Result<zeroize::Zeroizing<Vec<u8>>, GfrStatus>>,
    out_data: *mut *mut u8,
    out_len: *mut usize,
) -> GfrStatus {
    match result {
        Ok(Ok(bytes)) => {
            // An exact-size copy, as gfr_crypto_free_buffer takes it back
            // (capacity == length); `bytes` wipes itself when it goes, where
            // shrinking it in place would have freed an unwiped allocation.
            let boxed: Box<[u8]> = Box::from(bytes.as_slice());
            let len = boxed.len();
            unsafe {
                *out_len = len;
                *out_data = Box::into_raw(boxed) as *mut u8;
            }
            GfrStatus::Success
        }
        Ok(Err(e)) => e,
        Err(_) => GfrStatus::ErrorPanic,
    }
}

/// Export only the secret subkeys `subkey_fprs` of `key_block`, with the
/// primary's secret replaced by a GnuPG "gnu-dummy" stub: what
/// `gpg --export-secret-subkeys FPR!...` writes. See
/// [`crate::key::export_secret_subkeys`].
///
/// `subkey_fprs_ptr` is an array of `subkey_fprs_len` full subkey fingerprint
/// C strings. On success `*out_data` / `*out_len` hold the exported bytes,
/// armored or as plain packets; free them with `gfr_crypto_free_buffer`.
///
/// # Safety
/// `key_block` must be a valid C string; `subkey_fprs_ptr` must point to
/// `subkey_fprs_len` non-null C strings; `out_data` and `out_len` must be
/// non-null.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn gfr_export_secret_subkeys(
    key_block: *const c_char,
    subkey_fprs_ptr: *const *const c_char,
    subkey_fprs_len: usize,
    armored: bool,
    out_data: *mut *mut u8,
    out_len: *mut usize,
) -> GfrStatus {
    clear_last_error();
    if out_data.is_null() || out_len.is_null() {
        return GfrStatus::ErrorInvalidInput;
    }
    unsafe {
        *out_data = std::ptr::null_mut();
        *out_len = 0;
    }
    // Parsing a caller-supplied key block runs through rPGP, which can panic
    // on malformed packets; see gfr_export_merged_keys_as().
    let result = catch_unwind(|| -> Result<zeroize::Zeroizing<Vec<u8>>, GfrStatus> {
        if key_block.is_null() {
            return Err(GfrStatus::ErrorInvalidInput);
        }
        let block = unsafe { CStr::from_ptr(key_block) }
            .to_str()
            .map_err(|_| GfrStatus::ErrorInvalidInput)?;
        let fprs = unsafe { c_str_array(subkey_fprs_ptr, subkey_fprs_len) }?;
        export_secret_subkeys(block, &fprs, armored)
    });
    unsafe { hand_out_bytes(result, out_data, out_len) }
}

/// Change the passphrase protecting `secret_key_block`.
///
/// `target_fpr` selects the scope. A null or empty `target_fpr` re-protects the
/// whole key — primary and every subkey — under one new passphrase, matching what
/// `gpg --passwd` does. Otherwise only the key at `target_fpr` is re-protected,
/// which may be the primary or any subkey.
///
/// The current passphrase and the new passphrase are both fetched via
/// `fetch_pwd_cb`. On success `*out_secret_block` is set to a
/// heap-allocated updated armored secret key block. Free with `gfr_crypto_free_string`.
///
/// # Safety
/// `secret_key_block` and `out_secret_block` must be non-null. `target_fpr` may be
/// null to request a whole-key change.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_crypto_modify_key_password(
    channel: i32,
    secret_key_block: GfrBuffer,
    target_fpr: *const c_char,
    fetch_pwd_cb: GfrPasswordFetchCb,
    out_secret_block: *mut *mut c_char,
) -> GfrStatus {
    clear_last_error();

    if !out_secret_block.is_null() {
        unsafe {
            *out_secret_block = std::ptr::null_mut();
        }
    }

    let result = catch_unwind(|| -> Result<(), GfrStatus> {
        if out_secret_block.is_null() {
            return Err(GfrStatus::ErrorInvalidInput);
        }

        let block_str = unsafe { secret_key_block.as_str() }?;

        let fpr_str = if target_fpr.is_null() {
            None
        } else {
            let s = unsafe { CStr::from_ptr(target_fpr) }
                .to_str()
                .map_err(|_| GfrStatus::ErrorInvalidInput)?;
            if s.is_empty() { None } else { Some(s) }
        };

        let generated =
            modify_key_password_internal(channel, block_str, fpr_str, Some(fetch_pwd_cb))?;

        let c_secret =
            CString::new(generated.secret.as_bytes()).map_err(|_| GfrStatus::ErrorInternal)?;

        unsafe {
            *out_secret_block = c_secret.into_raw();
        }

        Ok(())
    });

    match result {
        Ok(Ok(())) => GfrStatus::Success,
        Ok(Err(e)) => e,
        Err(_) => GfrStatus::ErrorPanic,
    }
}

/// Remove the subkey identified by `target_subkey_fpr` from `secret_key_block`.
///
/// On success `*out_secret_block` is set to a heap-allocated updated armored
/// secret key block. Free with `gfr_crypto_free_string`.
///
/// # Safety
/// `secret_key_block`, `target_subkey_fpr`, and `out_secret_block` must be non-null.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_crypto_delete_subkey(
    secret_key_block: GfrBuffer,
    target_subkey_fpr: *const c_char,
    out_secret_block: *mut *mut c_char,
) -> GfrStatus {
    clear_last_error();

    if !out_secret_block.is_null() {
        unsafe {
            *out_secret_block = std::ptr::null_mut();
        }
    }

    let result = catch_unwind(|| -> Result<(), GfrStatus> {
        if target_subkey_fpr.is_null() || out_secret_block.is_null() {
            return Err(GfrStatus::ErrorInvalidInput);
        }

        let block_str = unsafe { secret_key_block.as_str() }?;

        let fpr_str = unsafe { CStr::from_ptr(target_subkey_fpr) }
            .to_str()
            .map_err(|_| GfrStatus::ErrorInvalidInput)?;

        let result = delete_subkey_internal(block_str, fpr_str)?;

        let secret_cstr =
            CString::new(result.secret.as_bytes()).map_err(|_| GfrStatus::ErrorInternal)?;

        unsafe {
            *out_secret_block = secret_cstr.into_raw();
        }

        Ok(())
    });

    match result {
        Ok(Ok(())) => GfrStatus::Success,
        Ok(Err(e)) => e,
        Err(_) => GfrStatus::ErrorPanic,
    }
}

/// Extract the ECDH KDF parameters of the (sub)key `target_fpr` from
/// `public_key_block`, as the hexified octet-string `03 01 <hash> <cipher>`.
///
/// Needed to build the gpg-agent `KEYTOCARD ... <ecdh>` command when moving an
/// ECDH encryption subkey onto a smart card. On success `*out_hex` is set to a
/// heap-allocated C string. Free with `gfr_crypto_free_string`.
///
/// # Safety
/// `target_fpr` and `out_hex` must be non-null.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_crypto_get_ecdh_kdf_params(
    public_key_block: GfrBuffer,
    target_fpr: *const c_char,
    out_hex: *mut *mut c_char,
) -> GfrStatus {
    clear_last_error();

    if !out_hex.is_null() {
        unsafe {
            *out_hex = std::ptr::null_mut();
        }
    }

    let result = catch_unwind(|| -> Result<(), GfrStatus> {
        if target_fpr.is_null() || out_hex.is_null() {
            return Err(GfrStatus::ErrorInvalidInput);
        }

        let block_str = unsafe { public_key_block.as_str() }?;

        let fpr_str = unsafe { CStr::from_ptr(target_fpr) }
            .to_str()
            .map_err(|_| GfrStatus::ErrorInvalidInput)?;

        let hex = get_ecdh_kdf_params_internal(block_str, fpr_str)?;

        let hex_cstr = CString::new(hex.as_bytes()).map_err(|_| GfrStatus::ErrorInternal)?;

        unsafe {
            *out_hex = hex_cstr.into_raw();
        }

        Ok(())
    });

    match result {
        Ok(Ok(())) => GfrStatus::Success,
        Ok(Err(e)) => e,
        Err(_) => GfrStatus::ErrorPanic,
    }
}

/// Revoke the subkey at `target_subkey_fpr` within `secret_key_block`.
///
/// `reason_code` and `reason_text` (may be null) describe the revocation.
/// The passphrase is fetched via `fetch_pwd_cb`. On success
/// `*out_secret_block` is set to a heap-allocated updated armored secret key block.
///
/// # Safety
/// `secret_key_block`, `target_subkey_fpr`, and `out_secret_block` must be non-null.
/// `reason_text` may be null.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_crypto_revoke_subkey(
    channel: i32,
    secret_key_block: GfrBuffer,
    target_subkey_fpr: *const c_char,
    reason_code: GfrRevocationCode,
    reason_text: *const c_char,
    fetch_pwd_cb: GfrPasswordFetchCb,
    out_secret_block: *mut *mut c_char,
) -> GfrStatus {
    clear_last_error();

    if !out_secret_block.is_null() {
        unsafe {
            *out_secret_block = std::ptr::null_mut();
        }
    }

    let result = catch_unwind(|| -> Result<(), GfrStatus> {
        if target_subkey_fpr.is_null() || out_secret_block.is_null() {
            return Err(GfrStatus::ErrorInvalidInput);
        }

        let block_str = unsafe { secret_key_block.as_str() }?;

        let subkey_fpr_str = unsafe { CStr::from_ptr(target_subkey_fpr) }
            .to_str()
            .map_err(|_| GfrStatus::ErrorInvalidInput)?;

        let reason_text = if reason_text.is_null() {
            None
        } else {
            Some(
                unsafe { CStr::from_ptr(reason_text) }
                    .to_str()
                    .map_err(|_| GfrStatus::ErrorInvalidInput)?,
            )
        };

        let result = revoke_subkey_internal(
            channel,
            block_str,
            subkey_fpr_str,
            reason_code,
            reason_text,
            Some(fetch_pwd_cb),
        )?;

        let secret_cstr =
            CString::new(result.secret.as_bytes()).map_err(|_| GfrStatus::ErrorInternal)?;

        unsafe {
            *out_secret_block = secret_cstr.into_raw();
        }

        Ok(())
    });

    match result {
        Ok(Ok(())) => GfrStatus::Success,
        Ok(Err(e)) => e,
        Err(_) => GfrStatus::ErrorPanic,
    }
}

/// Change the expiration of a primary key or a single subkey in `secret_key_block`.
///
/// `target_fpr` selects the scope: null, empty, or the primary key fingerprint
/// targets the primary key; any other fingerprint targets that subkey.
/// `expiration_epoch_secs` is an absolute Unix time in seconds, or `0` for
/// "never expires". The passphrase is fetched via `fetch_pwd_cb`. On success
/// `*out_secret_block` is set to a heap-allocated updated armored secret key
/// block. Free with `gfr_crypto_free_string`.
///
/// # Safety
/// `secret_key_block` and `out_secret_block` must be non-null. `target_fpr` may
/// be null to target the primary key.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_crypto_update_key_expiration(
    channel: i32,
    secret_key_block: GfrBuffer,
    target_fpr: *const c_char,
    expiration_epoch_secs: u64,
    fetch_pwd_cb: GfrPasswordFetchCb,
    out_secret_block: *mut *mut c_char,
) -> GfrStatus {
    clear_last_error();

    if !out_secret_block.is_null() {
        unsafe {
            *out_secret_block = std::ptr::null_mut();
        }
    }

    let result = catch_unwind(|| -> Result<(), GfrStatus> {
        if out_secret_block.is_null() {
            return Err(GfrStatus::ErrorInvalidInput);
        }

        let block_str = unsafe { secret_key_block.as_str() }?;

        let fpr_str = if target_fpr.is_null() {
            None
        } else {
            let s = unsafe { CStr::from_ptr(target_fpr) }
                .to_str()
                .map_err(|_| GfrStatus::ErrorInvalidInput)?;
            if s.is_empty() { None } else { Some(s) }
        };

        let result = update_key_expiration_internal(
            channel,
            block_str,
            fpr_str,
            expiration_epoch_secs,
            Some(fetch_pwd_cb),
        )?;

        let secret_cstr =
            CString::new(result.secret.as_bytes()).map_err(|_| GfrStatus::ErrorInternal)?;

        unsafe {
            *out_secret_block = secret_cstr.into_raw();
        }

        Ok(())
    });

    match result {
        Ok(Ok(())) => GfrStatus::Success,
        Ok(Err(e)) => e,
        Err(_) => GfrStatus::ErrorPanic,
    }
}

/// Certify User IDs of the key in `target_block` with the primary key of each
/// of the `signer_count` secret key blocks at `signer_blocks`.
///
/// `uid` names one User ID by its exact bytes; null or empty certifies every
/// valid one. `expires_epoch` is the absolute expiry of the certifications in
/// Unix seconds, or `0` for none. Each certifier's passphrase is fetched via
/// `fetch_pwd_cb`. On success `*out_block` is set to the updated armored key
/// block, secret when `target_block` was a secret key, else public. Free with
/// `gfr_crypto_free_string`.
///
/// # Safety
/// `target_block`, every buffer of `signer_blocks` and `out_block` must be
/// valid; `signer_blocks` must point to `signer_count` buffers. `uid` may be
/// null.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_crypto_certify_user_ids(
    channel: i32,
    target_block: GfrBuffer,
    signer_blocks: *const GfrBuffer,
    signer_count: usize,
    uid: *const c_char,
    expires_epoch: u64,
    fetch_pwd_cb: GfrPasswordFetchCb,
    out_block: *mut *mut c_char,
) -> GfrStatus {
    clear_last_error();

    if !out_block.is_null() {
        unsafe {
            *out_block = std::ptr::null_mut();
        }
    }

    let result = catch_unwind(|| -> Result<(), GfrStatus> {
        if out_block.is_null() || (signer_blocks.is_null() && signer_count != 0) {
            return Err(GfrStatus::ErrorInvalidInput);
        }

        let target = unsafe { target_block.as_str() }?;
        let signers: &[GfrBuffer] = if signer_count == 0 {
            &[]
        } else {
            unsafe { slice::from_raw_parts(signer_blocks, signer_count) }
        };
        let signer_strs = signers
            .iter()
            .map(|block| unsafe { block.as_str() })
            .collect::<Result<Vec<&str>, GfrStatus>>()?;

        let uid_str = if uid.is_null() {
            None
        } else {
            let s = unsafe { CStr::from_ptr(uid) }
                .to_str()
                .map_err(|_| GfrStatus::ErrorInvalidInput)?;
            if s.is_empty() { None } else { Some(s) }
        };

        let block = certify_user_ids_internal(
            channel,
            target,
            &signer_strs,
            uid_str,
            expires_epoch,
            pgp::types::Timestamp::now().as_secs(),
            Some(fetch_pwd_cb),
        )?;

        let cstr = CString::new(block.as_bytes()).map_err(|_| GfrStatus::ErrorInternal)?;
        unsafe {
            *out_block = cstr.into_raw();
        }
        Ok(())
    });

    match result {
        Ok(Ok(())) => GfrStatus::Success,
        Ok(Err(e)) => e,
        Err(_) => GfrStatus::ErrorPanic,
    }
}

/// List the third-party certifications on each User ID of the key in
/// `key_block`, as JSON:
/// `[{"uid": "...", "certifications": [{"issuer_fpr", "issuer_key_id",
/// "pubkey_algo", "created", "expires", "exportable", "revoked", "expired",
/// "status": "good" | "bad" | "no_key"}]}]`.
///
/// Issuers' certificates are fetched with `fetch_pubkey_cb`, given an issuer
/// fingerprint or key ID and `user_data`. On success `*out_json` is set to the
/// JSON text. Free with `gfr_crypto_free_string`.
///
/// # Safety
/// `key_block` and `out_json` must be valid; `user_data` is passed through.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_crypto_list_certifications(
    key_block: GfrBuffer,
    fetch_pubkey_cb: GfrPublicKeyFetchCb,
    user_data: *mut c_void,
    out_json: *mut *mut c_char,
) -> GfrStatus {
    clear_last_error();

    if !out_json.is_null() {
        unsafe {
            *out_json = std::ptr::null_mut();
        }
    }

    let result = catch_unwind(|| -> Result<(), GfrStatus> {
        if out_json.is_null() {
            return Err(GfrStatus::ErrorInvalidInput);
        }
        let block = unsafe { key_block.as_key_input() }?;

        let lookup = |id: &str| -> Vec<pgp::composed::SignedPublicKey> {
            use pgp::composed::Deserializable;
            let Ok(c_id) = CString::new(id) else {
                return Vec::new();
            };
            let raw = fetch_pubkey_cb(c_id.as_ptr(), user_data);
            if raw.is_null() {
                return Vec::new();
            }
            let certs = unsafe { CStr::from_ptr(raw) }
                .to_str()
                .ok()
                .and_then(|text| pgp::composed::SignedPublicKey::from_string_many(text).ok())
                .map(|(many, _)| many.flatten().collect())
                .unwrap_or_default();
            unsafe {
                crate::host::gfc_secure_free_cstr(raw);
            }
            certs
        };

        let listed =
            list_certifications_internal(&block, pgp::types::Timestamp::now().as_secs(), lookup)?;
        let json = serde_json::to_string(&listed).map_err(|_| GfrStatus::ErrorInternal)?;
        let cstr = CString::new(json).map_err(|_| GfrStatus::ErrorInternal)?;
        unsafe {
            *out_json = cstr.into_raw();
        }
        Ok(())
    });

    match result {
        Ok(Ok(())) => GfrStatus::Success,
        Ok(Err(e)) => e,
        Err(_) => GfrStatus::ErrorPanic,
    }
}

/// Generate a revocation certificate for the primary key in `secret_key_block`.
///
/// `reason_code` and `reason_text` (may be null) describe the revocation reason.
/// The passphrase is fetched via `fetch_pwd_cb`. On success
/// `*out_cert_block` is set to a heap-allocated armored revocation certificate.
/// Free with `gfr_crypto_free_string`.
///
/// # Safety
/// `secret_key_block` and `out_cert_block` must be non-null.
/// `reason_text` may be null.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_crypto_generate_key_rev_cert(
    channel: i32,
    secret_key_block: GfrBuffer,
    reason_code: GfrRevocationCode,
    reason_text: *const c_char,
    fetch_pwd_cb: GfrPasswordFetchCb,
    out_cert_block: *mut *mut c_char,
) -> GfrStatus {
    clear_last_error();

    if !out_cert_block.is_null() {
        unsafe {
            *out_cert_block = std::ptr::null_mut();
        }
    }

    let result = catch_unwind(|| -> Result<(), GfrStatus> {
        if out_cert_block.is_null() {
            return Err(GfrStatus::ErrorInvalidInput);
        }

        let block_str = unsafe { secret_key_block.as_str() }?;

        let reason_text = if reason_text.is_null() {
            None
        } else {
            Some(
                unsafe { CStr::from_ptr(reason_text) }
                    .to_str()
                    .map_err(|_| GfrStatus::ErrorInvalidInput)?,
            )
        };

        let cert = generate_key_rev_cert_internal(
            channel,
            block_str,
            reason_code,
            reason_text,
            Some(fetch_pwd_cb),
        )?;

        let cert_cstr = CString::new(cert).map_err(|_| GfrStatus::ErrorInternal)?;

        unsafe {
            *out_cert_block = cert_cstr.into_raw();
        }

        Ok(())
    });

    match result {
        Ok(Ok(())) => GfrStatus::Success,
        Ok(Err(e)) => e,
        Err(_) => GfrStatus::ErrorPanic,
    }
}

/// Merge `incoming_block` into `base_block`, returning updated public and secret blocks.
///
/// Useful for importing certification signatures or subkeys from an external source.
/// On success `*out_public_block` is always populated; `*out_secret_block` is
/// populated only if a secret key is present. Free with `gfr_crypto_free_string`.
/// `*out_check_limit_reached` (if not null) says whether the signature check
/// limit was reached, so that self-claimed signatures past it were not stored.
///
/// # Safety
/// Both block out-params must be non-null; `out_check_limit_reached` may be null.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_crypto_merge_key_blocks(
    base_block: GfrBuffer,
    incoming_block: GfrBuffer,
    out_secret_block: *mut *mut c_char,
    out_public_block: *mut *mut c_char,
    out_check_limit_reached: *mut bool,
) -> GfrStatus {
    clear_last_error();
    write_check_limit(out_check_limit_reached, false);

    if !out_secret_block.is_null() {
        unsafe {
            *out_secret_block = std::ptr::null_mut();
        }
    }

    if !out_public_block.is_null() {
        unsafe {
            *out_public_block = std::ptr::null_mut();
        }
    }

    let result = catch_unwind(|| -> Result<(), GfrStatus> {
        if out_secret_block.is_null() || out_public_block.is_null() {
            return Err(GfrStatus::ErrorInvalidInput);
        }

        let base_str = unsafe { base_block.as_str() }?;

        let incoming_str = unsafe { incoming_block.as_str() }?;

        let merged = merge_key_block_report(base_str, incoming_str)?;
        write_key_blocks(merged.keys, out_secret_block, out_public_block)?;
        write_check_limit(out_check_limit_reached, merged.check_limit_reached);
        Ok(())
    });

    match result {
        Ok(Ok(())) => GfrStatus::Success,
        Ok(Err(e)) => e,
        Err(_) => GfrStatus::ErrorPanic,
    }
}

/// Write `reached` through `out`, unless it is null.
fn write_check_limit(out: *mut bool, reached: bool) {
    if !out.is_null() {
        unsafe {
            *out = reached;
        }
    }
}

/// Hand `keys` out through the two non-null out-params: the public block
/// always, the secret block only if there is one.
fn write_key_blocks(
    keys: crate::keygen::GeneratedKeys,
    out_secret_block: *mut *mut c_char,
    out_public_block: *mut *mut c_char,
) -> Result<(), GfrStatus> {
    let public_cstr = CString::new(keys.public).map_err(|_| GfrStatus::ErrorInternal)?;
    let secret_cstr = if keys.secret.is_empty() {
        None
    } else {
        Some(CString::new(keys.secret.as_bytes()).map_err(|_| GfrStatus::ErrorInternal)?)
    };

    unsafe {
        *out_public_block = public_cstr.into_raw();
        if let Some(secret_cstr) = secret_cstr {
            *out_secret_block = secret_cstr.into_raw();
        }
    }
    Ok(())
}

/// Canonicalize a certificate about to be stored for the first time, as
/// `sq` does on import: self-signatures that do not verify, User IDs, User
/// Attributes and subkeys the key holder never bound, and third-party
/// signatures past the per-component limit are left out.
///
/// On success `*out_public_block` is always populated; `*out_secret_block` is
/// populated only if a secret key is present. Free with `gfr_crypto_free_string`.
/// `*out_check_limit_reached` (if not null) is as for
/// `gfr_crypto_merge_key_blocks`.
///
/// # Safety
/// Both block out-params must be non-null; `out_check_limit_reached` may be null.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_crypto_canonicalize_key_block(
    key_block: GfrBuffer,
    out_secret_block: *mut *mut c_char,
    out_public_block: *mut *mut c_char,
    out_check_limit_reached: *mut bool,
) -> GfrStatus {
    clear_last_error();
    write_check_limit(out_check_limit_reached, false);

    for out in [out_secret_block, out_public_block] {
        if !out.is_null() {
            unsafe {
                *out = std::ptr::null_mut();
            }
        }
    }

    let result = catch_unwind(|| -> Result<(), GfrStatus> {
        if out_secret_block.is_null() || out_public_block.is_null() {
            return Err(GfrStatus::ErrorInvalidInput);
        }
        let block = unsafe { key_block.as_str() }?;
        let canonical = canonicalize_key_block_report(block)?;
        write_key_blocks(canonical.keys, out_secret_block, out_public_block)?;
        write_check_limit(out_check_limit_reached, canonical.check_limit_reached);
        Ok(())
    });

    match result {
        Ok(Ok(())) => GfrStatus::Success,
        Ok(Err(e)) => e,
        Err(_) => GfrStatus::ErrorPanic,
    }
}

/// Keep only the certificates in `key_block` whose primary key was asked for.
///
/// `key_block` is armored text or binary packets.
///
/// `wanted` holds full fingerprints or 16-hex-digit key IDs, one per line. On
/// success `*out_public_block` is the kept certificates, armored, or null when
/// none matched, and `*out_dropped` the number left out. Free the block with
/// `gfr_crypto_free_string`.
///
/// # Safety
/// Both output pointers must be non-null.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_crypto_filter_public_keys(
    key_block: GfrBuffer,
    wanted: GfrBuffer,
    out_public_block: *mut *mut c_char,
    out_dropped: *mut usize,
) -> GfrStatus {
    clear_last_error();
    if out_public_block.is_null() || out_dropped.is_null() {
        return GfrStatus::ErrorInvalidInput;
    }
    unsafe {
        *out_public_block = std::ptr::null_mut();
        *out_dropped = 0;
    }

    let result = catch_unwind(|| -> Result<(), GfrStatus> {
        // Armored or binary, as an import takes either.
        let block = unsafe { key_block.as_slice() }.ok_or(GfrStatus::ErrorInvalidInput)?;
        let wanted = unsafe { wanted.as_str() }?;
        let wanted: Vec<&str> = wanted.lines().filter(|l| !l.trim().is_empty()).collect();

        let filtered = crate::key::filter_public_keys_internal(block, &wanted)?;
        unsafe { *out_dropped = filtered.dropped };
        if !filtered.armored.is_empty() {
            let cstr = CString::new(filtered.armored).map_err(|_| GfrStatus::ErrorInternal)?;
            unsafe { *out_public_block = cstr.into_raw() };
        }
        Ok(())
    });

    match result {
        Ok(Ok(())) => GfrStatus::Success,
        Ok(Err(e)) => e,
        Err(_) => GfrStatus::ErrorPanic,
    }
}

/// Apply a revocation certificate to a key block.
///
/// Merges `rev_cert_block` into `base_key_block`. On success both output
/// pointers are populated with updated armored key blocks (secret may remain
/// null if no secret key is present). Free with `gfr_crypto_free_string`.
///
/// # Safety
/// All four pointer arguments must be non-null.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_crypto_import_rev_cert(
    base_key_block: GfrBuffer,
    rev_cert_block: GfrBuffer,
    out_secret_block: *mut *mut c_char,
    out_public_block: *mut *mut c_char,
) -> GfrStatus {
    clear_last_error();

    if !out_secret_block.is_null() {
        unsafe {
            *out_secret_block = std::ptr::null_mut();
        }
    }

    if !out_public_block.is_null() {
        unsafe {
            *out_public_block = std::ptr::null_mut();
        }
    }

    let result = catch_unwind(|| -> Result<(), GfrStatus> {
        if out_secret_block.is_null() || out_public_block.is_null() {
            return Err(GfrStatus::ErrorInvalidInput);
        }

        let base_str = unsafe { base_key_block.as_str() }?;

        let cert_str = unsafe { rev_cert_block.as_key_input() }?;

        let merged = import_rev_cert_internal(base_str, &cert_str)?;

        if !merged.secret.is_empty() {
            let secret_cstr =
                CString::new(merged.secret.as_bytes()).map_err(|_| GfrStatus::ErrorInternal)?;
            unsafe {
                *out_secret_block = secret_cstr.into_raw();
            }
        }

        let public_cstr = CString::new(merged.public).map_err(|_| GfrStatus::ErrorInternal)?;
        unsafe {
            *out_public_block = public_cstr.into_raw();
        }

        Ok(())
    });

    match result {
        Ok(Ok(())) => GfrStatus::Success,
        Ok(Err(e)) => e,
        Err(_) => GfrStatus::ErrorPanic,
    }
}

/// Extract the fingerprint of the key targeted by a revocation certificate.
///
/// On success `*out_fpr` is set to a heap-allocated fingerprint string.
/// Free with `gfr_crypto_free_string`.
///
/// # Safety
/// `rev_cert_block` and `out_fpr` must be non-null.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_crypto_extract_rev_cert_target_fpr(
    rev_cert_block: GfrBuffer,
    out_fpr: *mut *mut c_char,
) -> GfrStatus {
    clear_last_error();

    if !out_fpr.is_null() {
        unsafe {
            *out_fpr = std::ptr::null_mut();
        }
    }

    let result = catch_unwind(|| -> Result<(), GfrStatus> {
        if out_fpr.is_null() {
            return Err(GfrStatus::ErrorInvalidInput);
        }

        let cert_str = unsafe { rev_cert_block.as_key_input() }?;

        let fpr = extract_rev_cert_target_fpr_internal(&cert_str)?;

        let fpr_cstr = CString::new(fpr).map_err(|_| GfrStatus::ErrorInternal)?;
        unsafe {
            *out_fpr = fpr_cstr.into_raw();
        }

        Ok(())
    });

    match result {
        Ok(Ok(())) => GfrStatus::Success,
        Ok(Err(e)) => e,
        Err(_) => GfrStatus::ErrorPanic,
    }
}

#[cfg(test)]
mod ffi_key_tests {
    //! The 13 key-block FFI entry points.
    //!
    //! Rules every test here follows, because the alternative is undefined
    //! behaviour rather than a failing assertion:
    //!   * no pointer is ever fabricated -- every non-null one comes from a
    //!     live Rust allocation;
    //!   * C strings are bound to a local, never built inline as a temporary
    //!     whose backing storage dies before the call;
    //!   * out-params are zeroed `MaybeUninit` and only read on `Success`;
    //!   * everything allocated is released with its matching
    //!     `gfr_crypto_free_*`.

    use super::*;
    use crate::testutil::{corpus, keys};
    use std::ffi::CString;

    fn buf(s: &str) -> GfrBuffer {
        GfrBuffer {
            data: s.as_ptr(),
            len: s.len(),
        }
    }

    /// Consume an out-param C string and free it.
    fn take(ptr: *mut c_char) -> String {
        assert!(!ptr.is_null());
        let s = unsafe { CStr::from_ptr(ptr) }
            .to_string_lossy()
            .into_owned();
        crate::ffi::mem::gfr_crypto_free_string(ptr);
        s
    }

    // -- extract_metadata -----------------------------------------------------

    #[test]
    fn extract_metadata_rejects_null_out_params() {
        let key = &keys::V4_SIGN;
        let mut count = 0usize;
        assert_eq!(
            gfr_crypto_extract_metadata(
                buf(&key.public_armored),
                std::ptr::null_mut(),
                &mut count,
                std::ptr::null_mut()
            ),
            GfrStatus::ErrorInvalidInput
        );
        let mut list = std::ptr::null_mut();
        assert_eq!(
            gfr_crypto_extract_metadata(
                buf(&key.public_armored),
                &mut list,
                std::ptr::null_mut(),
                std::ptr::null_mut()
            ),
            GfrStatus::ErrorInvalidInput
        );
    }

    #[test]
    fn extract_metadata_rejects_an_empty_buffer() {
        let mut list = std::ptr::null_mut();
        let mut count = 0usize;
        assert_eq!(
            gfr_crypto_extract_metadata(
                GfrBuffer::empty(),
                &mut list,
                &mut count,
                std::ptr::null_mut()
            ),
            GfrStatus::ErrorInvalidInput
        );
    }

    #[test]
    fn extract_metadata_rejects_invalid_utf8() {
        // `GfrBuffer::as_str` is the gate; a key block is text by definition.
        let bytes = [0xC3u8, 0x28, 0x00, 0xFF];
        let b = GfrBuffer {
            data: bytes.as_ptr(),
            len: bytes.len(),
        };
        let mut list = std::ptr::null_mut();
        let mut count = 0usize;
        assert_eq!(
            gfr_crypto_extract_metadata(b, &mut list, &mut count, std::ptr::null_mut()),
            GfrStatus::ErrorInvalidInput
        );
    }

    #[test]
    fn extract_metadata_round_trips_a_real_key() {
        let key = &keys::V4_SIGN;
        let mut list = std::ptr::null_mut();
        let mut count = 0usize;
        assert_eq!(
            gfr_crypto_extract_metadata(
                buf(&key.secret_armored),
                &mut list,
                &mut count,
                std::ptr::null_mut()
            ),
            GfrStatus::Success
        );
        assert_eq!(count, 1);
        let meta = unsafe { &*list };
        let fpr = unsafe { CStr::from_ptr(meta.fpr) }
            .to_string_lossy()
            .into_owned();
        assert_eq!(fpr.to_uppercase(), key.primary_fpr);
        assert_eq!(meta.subkey_count, 2);
        unsafe { crate::ffi::mem::gfr_free_metadata_array(list, count) };
    }

    #[test]
    fn extract_metadata_of_garbage_fails_without_leaking_an_array() {
        let mut list = std::ptr::null_mut();
        let mut count = 0usize;
        let status = gfr_crypto_extract_metadata(
            buf("not a key block"),
            &mut list,
            &mut count,
            std::ptr::null_mut(),
        );
        assert_ne!(status, GfrStatus::Success);
        assert!(list.is_null(), "no array may be handed back on failure");
    }

    #[test]
    fn extract_metadata_counts_the_keys_it_cannot_read() {
        // A v5 primary key packet (GnuPG's LibrePGP keys) between two keys:
        // they are read, it is counted, and alone it fails with its count.
        use crate::testutil::packets::packet;
        let binary = |armored: &str| crate::crypto::dearmor_all(armored.as_bytes()).into_owned();
        let v5 = [
            packet(6, &[5, 0x60, 0, 0, 0, 22, 0, 0, 0, 3, 1, 2, 3]),
            packet(13, b"v5 <v5@example.test>"),
        ]
        .concat();
        struct Raw<'a>(&'a [u8]);
        impl pgp::ser::Serialize for Raw<'_> {
            fn to_writer<W: std::io::Write>(&self, writer: &mut W) -> pgp::errors::Result<()> {
                writer.write_all(self.0)?;
                Ok(())
            }
            fn write_len(&self) -> usize {
                self.0.len()
            }
        }
        let armor = |bytes: &[u8]| {
            let mut out = Vec::new();
            pgp::armor::write(
                &Raw(bytes),
                pgp::armor::BlockType::PublicKey,
                &mut out,
                None,
                true,
            )
            .unwrap();
            String::from_utf8(out).unwrap()
        };
        let mixed = armor(
            &[
                binary(&keys::V4_SIGN.public_armored),
                v5.clone(),
                binary(&keys::V6_SIGN.public_armored),
            ]
            .concat(),
        );
        let mut list = std::ptr::null_mut();
        let mut count = 0usize;
        let mut skipped = 9usize;
        assert_eq!(
            gfr_crypto_extract_metadata(buf(&mixed), &mut list, &mut count, &mut skipped),
            GfrStatus::Success
        );
        assert_eq!((count, skipped), (2, 1));
        unsafe { crate::ffi::mem::gfr_free_metadata_array(list, count) };

        let mut list = std::ptr::null_mut();
        assert_eq!(
            gfr_crypto_extract_metadata(buf(&armor(&v5)), &mut list, &mut count, &mut skipped),
            GfrStatus::ErrorInvalidInput
        );
        assert!(list.is_null());
        assert_eq!(skipped, 1);

        let mut list = std::ptr::null_mut();
        assert_eq!(
            gfr_crypto_extract_metadata(
                buf(&keys::V4_SIGN.secret_armored),
                &mut list,
                &mut count,
                &mut skipped
            ),
            GfrStatus::Success
        );
        assert_eq!(skipped, 0, "a secret key is read once, not missed once");
        unsafe { crate::ffi::mem::gfr_free_metadata_array(list, count) };
    }

    // -- extract_public_key ----------------------------------------------------

    #[test]
    fn extract_public_key_rejects_a_null_out_param() {
        assert_eq!(
            gfr_crypto_extract_public_key(buf(&keys::V4_SIGN.secret_armored), std::ptr::null_mut()),
            GfrStatus::ErrorInvalidInput
        );
    }

    #[test]
    fn extract_public_key_strips_the_secret_material() {
        let mut out = std::ptr::null_mut();
        assert_eq!(
            gfr_crypto_extract_public_key(buf(&keys::V4_SIGN.secret_armored), &mut out),
            GfrStatus::Success
        );
        let block = take(out);
        assert!(block.contains("BEGIN PGP PUBLIC KEY BLOCK"));
        assert!(!block.contains("PRIVATE KEY BLOCK"));
    }

    #[test]
    fn extract_public_key_rejects_an_empty_buffer() {
        let mut out = std::ptr::null_mut();
        assert_eq!(
            gfr_crypto_extract_public_key(GfrBuffer::empty(), &mut out),
            GfrStatus::ErrorInvalidInput
        );
    }

    // -- get_recipients ---------------------------------------------------------

    #[test]
    fn get_recipients_rejects_null_arguments() {
        let mut list = std::ptr::null_mut();
        let mut count = 0usize;
        assert_eq!(
            gfr_crypto_get_recipients(std::ptr::null(), 0, &mut list, &mut count),
            GfrStatus::ErrorInvalidInput
        );
        assert_eq!(
            gfr_crypto_get_recipients(
                corpus::ENC_MULTI_RECIPIENT.as_ptr(),
                corpus::ENC_MULTI_RECIPIENT.len(),
                std::ptr::null_mut(),
                &mut count
            ),
            GfrStatus::ErrorInvalidInput
        );
    }

    #[test]
    fn get_recipients_lists_them_and_frees_cleanly() {
        let data = corpus::ENC_MULTI_RECIPIENT;
        let mut list = std::ptr::null_mut();
        let mut count = 0usize;
        assert_eq!(
            gfr_crypto_get_recipients(data.as_ptr(), data.len(), &mut list, &mut count),
            GfrStatus::Success
        );
        assert!(count >= 3, "the vector is encrypted to three certificates");
        crate::ffi::mem::gfr_crypto_free_recipients(list, count);
    }

    #[test]
    fn get_recipients_of_garbage_does_not_crash() {
        let data = corpus::GARBAGE;
        let mut list = std::ptr::null_mut();
        let mut count = 0usize;
        let status = gfr_crypto_get_recipients(data.as_ptr(), data.len(), &mut list, &mut count);
        if status == GfrStatus::Success {
            crate::ffi::mem::gfr_crypto_free_recipients(list, count);
        }
    }

    // -- get_signature_issuers -------------------------------------------------

    #[test]
    fn get_signature_issuers_rejects_a_null_out_pointer() {
        assert_eq!(
            gfr_crypto_get_signature_issuers(std::ptr::null(), 0, std::ptr::null_mut()),
            GfrStatus::ErrorInvalidInput
        );
        let mut out = std::ptr::null_mut();
        assert_eq!(
            gfr_crypto_get_signature_issuers(std::ptr::null(), 4, &mut out),
            GfrStatus::ErrorInvalidInput
        );
    }

    #[test]
    fn get_signature_issuers_names_them_one_per_line() {
        let data = corpus::SIG_GOOD_DETACHED;
        let mut out = std::ptr::null_mut();
        assert_eq!(
            gfr_crypto_get_signature_issuers(data.as_ptr(), data.len(), &mut out),
            GfrStatus::Success
        );
        let text = unsafe { CStr::from_ptr(out) }.to_str().unwrap().to_owned();
        crate::ffi::mem::gfr_crypto_free_string(out);
        assert!(!text.is_empty());
        assert!(text.lines().all(|l| l.chars().all(|c| c.is_ascii_hexdigit())));
    }

    #[test]
    fn get_signature_issuers_of_garbage_is_an_empty_string() {
        let data = corpus::GARBAGE;
        let mut out = std::ptr::null_mut();
        assert_eq!(
            gfr_crypto_get_signature_issuers(data.as_ptr(), data.len(), &mut out),
            GfrStatus::Success
        );
        assert_eq!(unsafe { CStr::from_ptr(out) }.to_bytes(), b"");
        crate::ffi::mem::gfr_crypto_free_string(out);
    }

    // -- export_merged_keys_as ---------------------------------------------------

    /// Run gfr_export_merged_keys_as() for public, armored, whole keys.
    fn export_public(ptrs: &[*const c_char]) -> (GfrStatus, Vec<u8>) {
        let mut data = std::ptr::null_mut();
        let mut len = 0usize;
        let status = unsafe {
            gfr_export_merged_keys_as(
                ptrs.as_ptr(),
                ptrs.len(),
                false,
                true,
                false,
                &mut data,
                &mut len,
            )
        };
        if data.is_null() {
            return (status, Vec::new());
        }
        let bytes = unsafe { slice::from_raw_parts(data, len) }.to_vec();
        crate::ffi::mem::gfr_crypto_free_buffer(data, len);
        (status, bytes)
    }

    #[test]
    fn export_merged_keys_as_rejects_null_arguments() {
        let mut data = std::ptr::null_mut();
        let mut len = 0usize;
        assert_eq!(
            unsafe {
                gfr_export_merged_keys_as(
                    std::ptr::null(),
                    0,
                    false,
                    true,
                    false,
                    &mut data,
                    &mut len,
                )
            },
            GfrStatus::ErrorInvalidInput
        );
        let blocks = [CString::new("x").expect("no NUL")];
        let ptrs: Vec<*const c_char> = blocks.iter().map(|c| c.as_ptr()).collect();
        assert_eq!(
            unsafe {
                gfr_export_merged_keys_as(
                    ptrs.as_ptr(),
                    1,
                    false,
                    true,
                    false,
                    std::ptr::null_mut(),
                    &mut len,
                )
            },
            GfrStatus::ErrorInvalidInput
        );
    }

    #[test]
    fn export_merged_keys_as_combines_two_certificates() {
        let a = CString::new(keys::V4_SIGN.public_armored.as_str()).expect("no NUL");
        let b = CString::new(keys::V6_SIGN.public_armored.as_str()).expect("no NUL");
        let (status, merged) = export_public(&[a.as_ptr(), b.as_ptr()]);
        assert_eq!(status, GfrStatus::Success);
        let merged = String::from_utf8(merged).expect("armored text");
        assert_eq!(
            crate::key::extract_metadata_many_internal(&merged)
                .expect("metadata")
                .len(),
            2
        );
    }

    #[test]
    fn export_merged_keys_as_with_a_null_element_is_rejected() {
        let a = CString::new(keys::V4_SIGN.public_armored.as_str()).expect("no NUL");
        let (status, _) = export_public(&[a.as_ptr(), std::ptr::null()]);
        assert_ne!(status, GfrStatus::Success);
    }

    // -- delete_subkey / revoke_subkey ---------------------------------------------

    #[test]
    fn delete_subkey_rejects_null_arguments() {
        let fpr = CString::new("AABB").expect("no NUL");
        assert_eq!(
            gfr_crypto_delete_subkey(
                buf(&keys::V4_SIGN.secret_armored),
                std::ptr::null(),
                &mut std::ptr::null_mut()
            ),
            GfrStatus::ErrorInvalidInput
        );
        assert_eq!(
            gfr_crypto_delete_subkey(
                buf(&keys::V4_SIGN.secret_armored),
                fpr.as_ptr(),
                std::ptr::null_mut()
            ),
            GfrStatus::ErrorInvalidInput
        );
    }

    #[test]
    fn delete_subkey_removes_the_named_subkey() {
        let key = &keys::V4_SIGN;
        let fpr = CString::new(key.enc_subkey_fpr()).expect("no NUL");
        let mut out = std::ptr::null_mut();
        assert_eq!(
            gfr_crypto_delete_subkey(buf(&key.secret_armored), fpr.as_ptr(), &mut out),
            GfrStatus::Success
        );
        let block = take(out);
        let meta = crate::key::extract_metadata_many_internal(&block).expect("meta");
        assert_eq!(meta[0].subkeys.len(), 1);
    }

    #[test]
    fn delete_subkey_with_an_unknown_fingerprint_fails_and_nulls_the_out_param() {
        let fpr = CString::new("0000000000000000").expect("no NUL");
        let mut out = std::ptr::null_mut();
        let status =
            gfr_crypto_delete_subkey(buf(&keys::V4_SIGN.secret_armored), fpr.as_ptr(), &mut out);
        assert_ne!(status, GfrStatus::Success);
        assert!(out.is_null(), "a failure must not hand back a block");
    }

    // -- ecdh kdf params -------------------------------------------------------------

    #[test]
    fn get_ecdh_kdf_params_rejects_null_arguments() {
        let fpr = CString::new("AABB").expect("no NUL");
        assert_eq!(
            gfr_crypto_get_ecdh_kdf_params(
                buf(&keys::V4_SIGN.public_armored),
                fpr.as_ptr(),
                std::ptr::null_mut()
            ),
            GfrStatus::ErrorInvalidInput
        );
    }

    #[test]
    fn get_ecdh_kdf_params_returns_four_hex_octets() {
        let key = &keys::V4_SIGN;
        let fpr = CString::new(key.enc_subkey_fpr()).expect("no NUL");
        let mut out = std::ptr::null_mut();
        assert_eq!(
            gfr_crypto_get_ecdh_kdf_params(buf(&key.public_armored), fpr.as_ptr(), &mut out),
            GfrStatus::Success
        );
        let hex = take(out);
        assert_eq!(hex.len(), 8);
        assert!(hex.starts_with("0301"));
    }

    // -- revocation certificates -------------------------------------------------------

    #[test]
    fn generate_and_extract_a_revocation_certificate_round_trip() {
        let key = &keys::V4_SIGN;
        let mut cert_out = std::ptr::null_mut();
        assert_eq!(
            gfr_crypto_generate_key_rev_cert(
                0,
                buf(&key.secret_armored),
                GfrRevocationCode::Superseded,
                std::ptr::null(),
                crate::testutil::cb::pwd_correct,
                &mut cert_out,
            ),
            GfrStatus::Success
        );
        let cert = take(cert_out);

        let mut fpr_out = std::ptr::null_mut();
        assert_eq!(
            gfr_crypto_extract_rev_cert_target_fpr(buf(&cert), &mut fpr_out),
            GfrStatus::Success
        );
        assert_eq!(take(fpr_out).to_uppercase(), key.primary_fpr);
    }

    #[test]
    fn extract_rev_cert_target_fpr_rejects_a_non_revocation_block() {
        let mut out = std::ptr::null_mut();
        let status =
            gfr_crypto_extract_rev_cert_target_fpr(buf(&keys::V4_SIGN.public_armored), &mut out);
        assert_ne!(status, GfrStatus::Success);
        assert!(out.is_null());
    }

    #[test]
    fn extract_rev_cert_target_fpr_rejects_an_empty_buffer() {
        let mut out = std::ptr::null_mut();
        assert_eq!(
            gfr_crypto_extract_rev_cert_target_fpr(GfrBuffer::empty(), &mut out),
            GfrStatus::ErrorInvalidInput
        );
    }

    #[test]
    fn import_rev_cert_rejects_a_foreign_certificate() {
        // A revocation that does not verify under the base primary must never
        // be stored, however convincingly it names one.
        let foreign = crate::key::generate_key_rev_cert_internal(
            0,
            &keys::V6_SIGN.secret_armored,
            GfrRevocationCode::Compromised,
            None,
            None,
        )
        .expect("rev cert");

        let mut sec_out = std::ptr::null_mut();
        let mut pub_out = std::ptr::null_mut();
        let status = gfr_crypto_import_rev_cert(
            buf(&keys::V4_SIGN.secret_armored),
            buf(&foreign),
            &mut sec_out,
            &mut pub_out,
        );
        assert_ne!(status, GfrStatus::Success);
    }

    // -- merge_key_blocks -------------------------------------------------------------

    #[test]
    fn merge_key_blocks_rejects_null_out_params() {
        assert_eq!(
            gfr_crypto_merge_key_blocks(
                buf(&keys::V4_SIGN.secret_armored),
                buf(&keys::V4_SIGN.public_armored),
                std::ptr::null_mut(),
                std::ptr::null_mut(),
                std::ptr::null_mut(),
            ),
            GfrStatus::ErrorInvalidInput
        );
    }

    #[test]
    fn merge_key_blocks_keeps_the_secret_half() {
        let key = &keys::V4_SIGN;
        let mut sec_out = std::ptr::null_mut();
        let mut pub_out = std::ptr::null_mut();
        assert_eq!(
            gfr_crypto_merge_key_blocks(
                buf(&key.secret_armored),
                buf(&key.public_armored),
                &mut sec_out,
                &mut pub_out,
                std::ptr::null_mut(),
            ),
            GfrStatus::Success
        );
        let secret = take(sec_out);
        let public = take(pub_out);
        assert!(secret.contains("PRIVATE KEY BLOCK"));
        assert!(public.contains("PUBLIC KEY BLOCK"));
    }

    #[test]
    fn canonicalize_key_block_rejects_null_out_params() {
        assert_eq!(
            gfr_crypto_canonicalize_key_block(
                buf(&keys::V4_SIGN.public_armored),
                std::ptr::null_mut(),
                std::ptr::null_mut(),
                std::ptr::null_mut(),
            ),
            GfrStatus::ErrorInvalidInput
        );
    }

    #[test]
    fn canonicalize_key_block_keeps_a_genuine_key_whole() {
        let key = &keys::V4_SIGN;
        let mut sec_out = std::ptr::null_mut();
        let mut pub_out = std::ptr::null_mut();
        assert_eq!(
            gfr_crypto_canonicalize_key_block(
                buf(&key.secret_armored),
                &mut sec_out,
                &mut pub_out,
                std::ptr::null_mut(),
            ),
            GfrStatus::Success
        );
        assert!(take(sec_out).contains("PRIVATE KEY BLOCK"));
        let parse = |block: &str| {
            use pgp::composed::Deserializable;
            pgp::composed::SignedPublicKey::from_string(block)
                .expect("parses")
                .0
        };
        assert_eq!(parse(&take(pub_out)), parse(&key.public_armored));
    }

    #[test]
    fn canonicalize_key_block_accepts_a_certificate_without_user_ids() {
        // As keys.openpgp.org serves a certificate with unverified addresses.
        use pgp::composed::{Deserializable, SignedPublicKey};
        let mut bare = SignedPublicKey::from(keys::V4_SIGN.secret.clone());
        bare.details.users.clear();
        let block = bare.to_armored_string(Default::default()).unwrap();
        let mut sec_out = std::ptr::null_mut();
        let mut pub_out = std::ptr::null_mut();
        assert_eq!(
            gfr_crypto_canonicalize_key_block(
                buf(&block),
                &mut sec_out,
                &mut pub_out,
                std::ptr::null_mut(),
            ),
            GfrStatus::Success
        );
        assert!(sec_out.is_null());
        let (out, _) = SignedPublicKey::from_string(&take(pub_out)).expect("parses");
        assert!(out.details.users.is_empty());
        assert_eq!(out.public_subkeys.len(), bare.public_subkeys.len());
    }

    #[test]
    fn canonicalize_and_merge_report_the_check_limit() {
        // More self-claimed signatures than the check limit: the FFI says so.
        use pgp::composed::{Deserializable, SignedPublicKey};
        use pgp::packet::Signature;
        let mut flooded = SignedPublicKey::from(keys::V4_SIGN.secret.clone());
        let model = flooded.details.users[0].signatures[0].clone();
        for i in 0..5000u32 {
            let junk = Signature::from_config(
                model.config().unwrap().clone(),
                [(i >> 8) as u8 ^ 0x5a, i as u8],
                model.signature().unwrap().clone(),
            )
            .unwrap();
            flooded.details.users[0].signatures.push(junk);
        }
        let flooded = flooded.to_armored_string(Default::default()).unwrap();
        let clean = &keys::V4_SIGN.public_armored;

        let mut sec_out = std::ptr::null_mut();
        let mut pub_out = std::ptr::null_mut();
        let mut reached = false;
        assert_eq!(
            gfr_crypto_canonicalize_key_block(
                buf(&flooded),
                &mut sec_out,
                &mut pub_out,
                &mut reached
            ),
            GfrStatus::Success
        );
        take(pub_out);
        assert!(reached);
        assert!(SignedPublicKey::from_string(clean).is_ok());

        let mut pub_out = std::ptr::null_mut();
        assert_eq!(
            gfr_crypto_merge_key_blocks(
                buf(clean),
                buf(&flooded),
                &mut sec_out,
                &mut pub_out,
                &mut reached
            ),
            GfrStatus::Success
        );
        take(pub_out);
        assert!(reached);

        let mut pub_out = std::ptr::null_mut();
        assert_eq!(
            gfr_crypto_merge_key_blocks(
                buf(clean),
                buf(clean),
                &mut sec_out,
                &mut pub_out,
                &mut reached
            ),
            GfrStatus::Success
        );
        take(pub_out);
        assert!(!reached, "a clean copy does not reach it");
    }

    // -- modify_key_password -----------------------------------------------------------

    #[test]
    fn modify_key_password_rejects_a_null_out_param() {
        assert_eq!(
            gfr_crypto_modify_key_password(
                0,
                buf(&keys::V4_SIGN.secret_armored),
                std::ptr::null(),
                crate::testutil::cb::pwd_correct,
                std::ptr::null_mut(),
            ),
            GfrStatus::ErrorInvalidInput
        );
    }

    #[test]
    fn modify_key_password_rejects_an_empty_buffer() {
        let mut out = std::ptr::null_mut();
        assert_eq!(
            gfr_crypto_modify_key_password(
                0,
                GfrBuffer::empty(),
                std::ptr::null(),
                crate::testutil::cb::pwd_correct,
                &mut out,
            ),
            GfrStatus::ErrorInvalidInput
        );
    }

    // -- a sweep across every entry point -----------------------------------------------

    #[test]
    fn every_key_entry_point_rejects_an_empty_buffer_without_panicking() {
        // The systematic null/empty sweep: none of these may succeed, and
        // none may unwind across the FFI boundary.
        let fpr = CString::new("AABB").expect("no NUL");
        let mut out_c: *mut c_char = std::ptr::null_mut();
        let mut out_c2: *mut c_char = std::ptr::null_mut();

        let statuses = [
            gfr_crypto_extract_public_key(GfrBuffer::empty(), &mut out_c),
            gfr_crypto_delete_subkey(GfrBuffer::empty(), fpr.as_ptr(), &mut out_c),
            gfr_crypto_get_ecdh_kdf_params(GfrBuffer::empty(), fpr.as_ptr(), &mut out_c),
            gfr_crypto_extract_rev_cert_target_fpr(GfrBuffer::empty(), &mut out_c),
            gfr_crypto_merge_key_blocks(
                GfrBuffer::empty(),
                GfrBuffer::empty(),
                &mut out_c,
                &mut out_c2,
                std::ptr::null_mut(),
            ),
            gfr_crypto_modify_key_password(
                0,
                GfrBuffer::empty(),
                std::ptr::null(),
                crate::testutil::cb::pwd_correct,
                &mut out_c,
            ),
        ];
        for status in statuses {
            assert_ne!(status, GfrStatus::Success);
        }
    }

    #[test]
    fn key_entry_points_never_panic_on_adversarial_blocks() {
        let fpr = CString::new("AABB").expect("no NUL");
        for block in [
            "junk",
            corpus::TRUNCATED_ARMOR,
            corpus::CORRUPT_CRC,
            corpus::SIG_GOOD_CLEARTEXT,
        ] {
            let outcome = std::panic::catch_unwind(|| {
                let mut out: *mut c_char = std::ptr::null_mut();
                let mut list = std::ptr::null_mut();
                let mut count = 0usize;
                let _ = gfr_crypto_extract_metadata(
                    buf(block),
                    &mut list,
                    &mut count,
                    std::ptr::null_mut(),
                );
                if !list.is_null() {
                    unsafe { crate::ffi::mem::gfr_free_metadata_array(list, count) };
                }
                let _ = gfr_crypto_extract_public_key(buf(block), &mut out);
                if !out.is_null() {
                    crate::ffi::mem::gfr_crypto_free_string(out);
                    out = std::ptr::null_mut();
                }
                let _ = gfr_crypto_delete_subkey(buf(block), fpr.as_ptr(), &mut out);
                if !out.is_null() {
                    crate::ffi::mem::gfr_crypto_free_string(out);
                    out = std::ptr::null_mut();
                }
                let _ = gfr_crypto_extract_rev_cert_target_fpr(buf(block), &mut out);
                if !out.is_null() {
                    crate::ffi::mem::gfr_crypto_free_string(out);
                }
            });
            assert!(outcome.is_ok(), "panicked on an adversarial block");
        }
    }
}
