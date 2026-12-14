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

use crate::err::clear_last_error;
use crate::types::{
    GfrBuffer, GfrPasswordFetchCb, GfrPublicKeyFetchCb, GfrSignMode, GfrSignResultC,
    GfrSignatureResultC, GfrStatus, GfrVerifyResultC,
};
use std::path::Path;
use std::{
    ffi::{CStr, CString, c_char},
    panic::catch_unwind,
};

/// Sign an in-memory buffer with the given secret keys.
///
/// `mode` selects inline, clear-text, or detached signature format.
/// On success `out_result` contains the signed data and per-signature results.
/// Free with `gfr_crypto_free_sign_result`.
///
/// # Safety
/// `name`, `secret_keys`, and `out_result` must be non-null; `in_data` must
/// point to at least `in_len` bytes, and may be null only when `in_len` is 0.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_crypto_sign_data(
    channel: i32,
    name: *const c_char,
    in_data: *const u8,
    in_len: usize,
    secret_keys: *const GfrBuffer,
    signers_count: usize,
    fetch_pwd_cb: GfrPasswordFetchCb,
    mode: GfrSignMode,
    ascii: bool,
    out_result: *mut GfrSignResultC,
) -> GfrStatus {
    clear_last_error();
    super::reset_out_result(out_result);
    let result = catch_unwind(|| -> Result<(), GfrStatus> {
        if name.is_null() || secret_keys.is_null() || out_result.is_null() {
            return Err(GfrStatus::ErrorInvalidInput);
        }

        // Refused if not UTF-8, as the other entry points refuse it: read as
        // "" it was silently dropped.
        let name_str = unsafe { CStr::from_ptr(name) }
            .to_str()
            .map_err(|_| GfrStatus::ErrorInvalidInput)?;
        let data_slice = unsafe { super::data_arg(in_data, in_len) }?;

        let skey_blocks = unsafe { super::key_blocks_arg(secret_keys, signers_count) }?;

        // Perform the multi-signature and get the structured report
        let internal_result = crate::crypto::sign_internal(
            channel,
            name_str,
            data_slice,
            &skey_blocks,
            Some(fetch_pwd_cb),
            mode,
            ascii,
        )?;

        // 1. Process the output payload (data)
        // Boxed slice guarantees `capacity == len` for the allocation handed to
        // C; `gfr_crypto_free_buffer` reconstructs the Vec with `capacity == len`.
        let mut data_boxed = crate::ffi::mem::into_wiped_boxed_slice(internal_result.data);
        let data_ptr = data_boxed.as_mut_ptr();
        let data_len = data_boxed.len();
        std::mem::forget(data_boxed); // Leak payload to C

        // 2. Process the signatures array
        let mut c_signatures = Vec::with_capacity(internal_result.signatures.len());
        for sig in internal_result.signatures {
            c_signatures.push(GfrSignatureResultC {
                sig_type: mode,
                issuer_fpr: CString::new(sig.fpr).unwrap_or_default().into_raw(),
                status: sig.status,
                created_at: sig.created_at,
                pub_algo: CString::new(sig.pub_algo).unwrap_or_default().into_raw(),
                hash_algo: CString::new(sig.hash_algo).unwrap_or_default().into_raw(),
            });
        }

        let mut boxed_sigs = c_signatures.into_boxed_slice();
        let sigs_ptr = boxed_sigs.as_mut_ptr();
        let sigs_count = boxed_sigs.len();
        std::mem::forget(boxed_sigs); // Leak array to C

        // 3. Populate the output struct safely
        unsafe {
            (*out_result).data = data_ptr;
            (*out_result).data_len = data_len;
            (*out_result).meta.signatures = sigs_ptr;
            (*out_result).meta.signature_count = sigs_count;
        }

        Ok(())
    });

    match result {
        Ok(Ok(_)) => GfrStatus::Success,
        Ok(Err(e)) => e,
        Err(_) => GfrStatus::ErrorPanic,
    }
}

/// Sign a file with the given secret keys, writing the signed output to `out_file_path`.
///
/// `out_result.data` is null; only signature metadata is populated.
/// Free with `gfr_crypto_free_sign_result`.
///
/// # Safety
/// `in_file_path`, `out_file_path`, `secret_keys`, and `out_result` must be non-null.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_crypto_sign_file(
    channel: i32,
    in_file_path: *const c_char,
    out_file_path: *const c_char,
    secret_keys: *const GfrBuffer,
    signers_count: usize,
    fetch_pwd_cb: GfrPasswordFetchCb,
    mode: GfrSignMode,
    ascii: bool,
    out_result: *mut GfrSignResultC,
) -> GfrStatus {
    clear_last_error();
    super::reset_out_result(out_result);
    let result = catch_unwind(|| -> Result<(), GfrStatus> {
        // 1. Check null pointers
        if in_file_path.is_null()
            || out_file_path.is_null()
            || secret_keys.is_null()
            || out_result.is_null()
        {
            return Err(GfrStatus::ErrorInvalidInput);
        }

        // 2. Convert C strings to Rust string slices
        let in_path_str = unsafe { CStr::from_ptr(in_file_path) }
            .to_str()
            .map_err(|_| GfrStatus::ErrorInvalidInput)?;

        let out_path_str = unsafe { CStr::from_ptr(out_file_path) }
            .to_str()
            .map_err(|_| GfrStatus::ErrorInvalidInput)?;

        // 3. The input's file name, for the log only (rPGP writes an empty
        //    literal file name)
        let filename_hint = Path::new(in_path_str)
            .file_name()
            .unwrap_or_default()
            .to_string_lossy();

        // 4. Safely extract secret keys
        let skey_blocks = unsafe { super::key_blocks_arg(secret_keys, signers_count) }?;

        // 5. Open input and output files
        let in_file = crate::crypto::open_input_file(in_path_str)?;
        let mut stage = crate::crypto::stage_output_file(out_path_str)?;

        // 6. Perform the streaming signature, into the stage, which is
        //    deleted unless the signature is complete.
        let stream_result = crate::crypto::sign_stream_text_internal(
            channel,
            &filename_hint,
            in_file,
            stage.file_mut(),
            &skey_blocks,
            Some(fetch_pwd_cb),
            mode,
            ascii,
            false,
            crate::crypto::ClearTextStage::Output,
        )?;
        crate::crypto::commit_output(stage)?;

        // 7. Process the signatures array
        let mut c_signatures = Vec::with_capacity(stream_result.signatures.len());
        for sig in stream_result.signatures {
            c_signatures.push(GfrSignatureResultC {
                sig_type: mode,
                issuer_fpr: CString::new(sig.fpr).unwrap_or_default().into_raw(),
                status: sig.status,
                created_at: sig.created_at,
                pub_algo: CString::new(sig.pub_algo).unwrap_or_default().into_raw(),
                hash_algo: CString::new(sig.hash_algo).unwrap_or_default().into_raw(),
            });
        }

        let mut boxed_sigs = c_signatures.into_boxed_slice();
        let sigs_ptr = boxed_sigs.as_mut_ptr();
        let sigs_count = boxed_sigs.len();
        std::mem::forget(boxed_sigs); // Leak array to C

        // 8. Populate the output struct safely
        // Note: For files, we only need to pass back the metadata.
        unsafe {
            (*out_result).data = std::ptr::null_mut(); // No in-memory data for file signing
            (*out_result).data_len = 0;
            (*out_result).meta.signatures = sigs_ptr;
            (*out_result).meta.signature_count = sigs_count;
        }

        Ok(())
    });

    match result {
        Ok(Ok(_)) => GfrStatus::Success,
        Ok(Err(e)) => e,
        Err(_) => GfrStatus::ErrorPanic,
    }
}

/// Verify the signature(s) on an in-memory data buffer.
///
/// For detached mode `sig_data`/`sig_len` must point to the separate signature.
/// Public keys are fetched on demand via `fetch_pubkey_cb`.
/// On success `out_result` contains the verified payload and per-signature status.
/// Free with `gfr_crypto_free_verify_result`.
///
/// # Safety
/// `out_result` must be non-null. `in_data` may be null only when `in_len` is
/// 0. `sig_data` may be null for inline/clear-text modes.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_crypto_verify_data(
    in_data: *const u8,
    in_len: usize,
    sig_data: *const u8,
    sig_len: usize,
    fetch_pubkey_cb: crate::types::GfrPublicKeyFetchCb,
    user_data: *mut std::ffi::c_void,
    mode: GfrSignMode,
    out_result: *mut GfrVerifyResultC,
) -> GfrStatus {
    clear_last_error();
    super::reset_out_result(out_result);
    let result = catch_unwind(|| -> Result<(), GfrStatus> {
        // Check for null pointers
        if out_result.is_null() {
            return Err(GfrStatus::ErrorInvalidInput);
        }

        // Convert raw pointers to Rust slices safely
        let data_slice = unsafe { super::data_arg(in_data, in_len) }?;
        let sig_slice = if !sig_data.is_null() && sig_len > 0 {
            unsafe { std::slice::from_raw_parts(sig_data, sig_len) }
        } else {
            &[]
        };

        // Call the updated internal function with callbacks instead of a static array
        let internal_result = crate::crypto::verify_internal(
            data_slice,
            sig_slice,
            mode,
            Some(fetch_pubkey_cb),
            user_data,
        )?;

        // 1. Process the extracted payload (data)
        // Boxed slice guarantees `capacity == len` for the allocation handed to
        // C; `gfr_crypto_free_buffer` reconstructs the Vec with `capacity == len`.
        let mut data_boxed = crate::ffi::mem::into_wiped_boxed_slice(internal_result.data);
        let data_ptr = data_boxed.as_mut_ptr();
        let data_len = data_boxed.len();
        std::mem::forget(data_boxed); // Leak payload to C

        // 2. Process the signatures array
        let mut c_signatures = Vec::with_capacity(internal_result.signatures.len());
        for sig in internal_result.signatures {
            let c_fpr = std::ffi::CString::new(sig.fpr)
                .unwrap_or_default()
                .into_raw();
            let c_pub_algo = std::ffi::CString::new(sig.pub_algo)
                .unwrap_or_default()
                .into_raw();
            let c_hash_algo = std::ffi::CString::new(sig.hash_algo)
                .unwrap_or_default()
                .into_raw();

            c_signatures.push(GfrSignatureResultC {
                sig_type: sig.sig_type,
                issuer_fpr: c_fpr,
                status: sig.status,
                created_at: sig.created_at,
                pub_algo: c_pub_algo,
                hash_algo: c_hash_algo,
            });
        }

        let mut boxed_sigs = c_signatures.into_boxed_slice();
        let sigs_ptr = boxed_sigs.as_mut_ptr();
        let sigs_count = boxed_sigs.len();
        std::mem::forget(boxed_sigs); // Leak array to C

        // 3. Populate the output struct safely
        unsafe {
            (*out_result).data = data_ptr;
            (*out_result).data_len = data_len;
            (*out_result).meta.signatures = sigs_ptr;
            (*out_result).meta.signature_count = sigs_count;
            (*out_result).meta.is_verified = internal_result.is_verified;
        }

        Ok(())
    });

    match result {
        Ok(Ok(_)) => GfrStatus::Success,
        Ok(Err(e)) => e,
        Err(_) => GfrStatus::ErrorPanic,
    }
}

/// Verify the signature(s) on a file.
///
/// For detached mode `sig_file_path` must point to the signature file.
/// For inline and clear-text modes `out_file_path` (may be null) receives the
/// signed content (a clear-text message's signed text has CRLF line endings),
/// written only once the whole message has been read; with null it is read
/// and discarded, never held in memory. The file is read as a stream, so it
/// may be of any size. Public keys are fetched via `fetch_pubkey_cb`.
/// Free with `gfr_crypto_free_verify_result`.
///
/// # Safety
/// `in_file_path` and `out_result` must be non-null. `sig_file_path` and
/// `out_file_path` may be null depending on `mode`.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_crypto_verify_file(
    channel: i32,
    in_file_path: *const c_char,
    sig_file_path: *const c_char, // Used for Detached mode (.sig file)
    out_file_path: *const c_char, // Optional: Extracted plaintext output for Inline mode
    fetch_pubkey_cb: GfrPublicKeyFetchCb,
    user_data: *mut std::ffi::c_void,
    mode: GfrSignMode,
    out_result: *mut GfrVerifyResultC,
) -> GfrStatus {
    clear_last_error();
    super::reset_out_result(out_result);
    let result = catch_unwind(|| -> Result<(), GfrStatus> {
        if in_file_path.is_null() || out_result.is_null() {
            return Err(GfrStatus::ErrorInvalidInput);
        }

        // A path that is not UTF-8 is refused: read as "" it named no file,
        // and an output path lost that way discarded the signed content.
        let path_arg = |path: *const c_char| -> Result<&str, GfrStatus> {
            if path.is_null() {
                return Ok("");
            }
            unsafe { std::ffi::CStr::from_ptr(path) }
                .to_str()
                .map_err(|_| GfrStatus::ErrorInvalidInput)
        };
        let in_path_str = path_arg(in_file_path)?;
        let sig_path_str = path_arg(sig_file_path)?;
        let out_path_str = path_arg(out_file_path)?;

        let stream_result = match mode {
            // ---------------------------------------------------------
            // Detached: Use stream implementation for large payloads
            // ---------------------------------------------------------
            GfrSignMode::Detached => {
                if sig_path_str.is_empty() {
                    return Err(GfrStatus::ErrorInvalidInput);
                }

                let in_file = crate::crypto::open_input_file(in_path_str)?;
                let sig_data = crate::crypto::read_input_file(sig_path_str)?;

                crate::crypto::verify_detached_stream_internal(
                    channel,
                    in_file,
                    &sig_data,
                    Some(fetch_pubkey_cb),
                    user_data,
                )?
            }

            // ---------------------------------------------------------
            // Inline: read once as a stream, the content staged beside the
            // output and kept only when the whole message has been read
            // ---------------------------------------------------------
            GfrSignMode::Inline => {
                let in_file = crate::crypto::open_input_file(in_path_str)?;
                let in_len = in_file.metadata().map(|m| m.len()).unwrap_or(0);
                if out_path_str.is_empty() {
                    crate::crypto::verify_inline_stream_internal(
                        channel,
                        in_file,
                        in_len,
                        std::io::sink(),
                        Some(fetch_pubkey_cb),
                        user_data,
                    )?
                } else {
                    let mut stage = crate::crypto::stage_output_file(out_path_str)?;
                    let result = crate::crypto::verify_inline_stream_internal(
                        channel,
                        in_file,
                        in_len,
                        stage.file_mut(),
                        Some(fetch_pubkey_cb),
                        user_data,
                    )?;
                    crate::crypto::commit_output(stage)?;
                    result
                }
            }

            // ---------------------------------------------------------
            // ClearText: read a line at a time, the signed text spooled
            // beside the output and written only once it is verified
            // ---------------------------------------------------------
            GfrSignMode::ClearText => {
                let in_file = crate::crypto::open_input_file(in_path_str)?;
                if out_path_str.is_empty() {
                    crate::crypto::verify_cleartext_stream_internal(
                        channel,
                        in_file,
                        std::io::sink(),
                        None,
                        Some(fetch_pubkey_cb),
                        user_data,
                    )?
                } else {
                    let mut stage = crate::crypto::stage_output_file(out_path_str)?;
                    let spool_dir = Path::new(out_path_str)
                        .parent()
                        .filter(|dir| !dir.as_os_str().is_empty());
                    let result = crate::crypto::verify_cleartext_stream_internal(
                        channel,
                        in_file,
                        stage.file_mut(),
                        spool_dir,
                        Some(fetch_pubkey_cb),
                        user_data,
                    )?;
                    crate::crypto::commit_output(stage)?;
                    result
                }
            }
        };
        let is_verified = stream_result.is_verified;
        let c_signatures = stream_result.signatures;

        // Convert signatures array for C
        let mut c_sigs_c = Vec::with_capacity(c_signatures.len());
        for sig in c_signatures {
            c_sigs_c.push(GfrSignatureResultC {
                sig_type: sig.sig_type,
                issuer_fpr: std::ffi::CString::new(sig.fpr)
                    .unwrap_or_default()
                    .into_raw(),
                status: sig.status,
                created_at: sig.created_at,
                pub_algo: std::ffi::CString::new(sig.pub_algo)
                    .unwrap_or_default()
                    .into_raw(),
                hash_algo: std::ffi::CString::new(sig.hash_algo)
                    .unwrap_or_default()
                    .into_raw(),
            });
        }

        let mut boxed_sigs = c_sigs_c.into_boxed_slice();
        let sigs_ptr = boxed_sigs.as_mut_ptr();
        let sigs_count = boxed_sigs.len();
        std::mem::forget(boxed_sigs);

        unsafe {
            // A file's content goes to `out_file_path`, never back in memory.
            (*out_result).data = std::ptr::null_mut();
            (*out_result).data_len = 0;
            (*out_result).meta.signatures = sigs_ptr;
            (*out_result).meta.signature_count = sigs_count;
            (*out_result).meta.is_verified = is_verified;
        }

        Ok(())
    });

    match result {
        Ok(Ok(_)) => GfrStatus::Success,
        Ok(Err(e)) => e,
        Err(_) => GfrStatus::ErrorPanic,
    }
}

#[cfg(test)]
mod ffi_sign_tests {
    //! The sign/verify FFI entry points.

    use super::*;
    use crate::testutil::{cb, corpus, keys};
    use std::ffi::CString;
    use std::mem::MaybeUninit;

    fn kbuf(s: &str) -> GfrBuffer {
        GfrBuffer {
            data: s.as_ptr(),
            len: s.len(),
        }
    }

    // -- sign_data ------------------------------------------------------------

    #[test]
    fn sign_data_rejects_null_arguments() {
        let name = CString::new("").expect("no NUL");
        let key = &keys::V4_SIGN;
        let keys_arr = [kbuf(&key.secret_armored)];
        let payload = b"x";
        let mut out = MaybeUninit::<GfrSignResultC>::zeroed();

        assert_eq!(
            gfr_crypto_sign_data(
                0,
                std::ptr::null(),
                payload.as_ptr(),
                payload.len(),
                keys_arr.as_ptr(),
                1,
                cb::pwd_correct,
                GfrSignMode::Detached,
                true,
                out.as_mut_ptr(),
            ),
            GfrStatus::ErrorInvalidInput
        );
        assert_eq!(
            gfr_crypto_sign_data(
                0,
                name.as_ptr(),
                std::ptr::null(),
                1,
                keys_arr.as_ptr(),
                1,
                cb::pwd_correct,
                GfrSignMode::Detached,
                true,
                out.as_mut_ptr(),
            ),
            GfrStatus::ErrorInvalidInput
        );
        assert_eq!(
            gfr_crypto_sign_data(
                0,
                name.as_ptr(),
                payload.as_ptr(),
                payload.len(),
                std::ptr::null(),
                0,
                cb::pwd_correct,
                GfrSignMode::Detached,
                true,
                out.as_mut_ptr(),
            ),
            GfrStatus::ErrorInvalidInput
        );
        assert_eq!(
            gfr_crypto_sign_data(
                0,
                name.as_ptr(),
                payload.as_ptr(),
                payload.len(),
                keys_arr.as_ptr(),
                1,
                cb::pwd_correct,
                GfrSignMode::Detached,
                true,
                std::ptr::null_mut(),
            ),
            GfrStatus::ErrorInvalidInput
        );
    }

    #[test]
    fn sign_data_round_trips_through_its_free() {
        let name = CString::new("").expect("no NUL");
        let key = &keys::V4_SIGN;
        let keys_arr = [kbuf(&key.secret_armored)];
        let payload = b"ffi signing payload";
        let mut out = MaybeUninit::<GfrSignResultC>::zeroed();

        assert_eq!(
            gfr_crypto_sign_data(
                0,
                name.as_ptr(),
                payload.as_ptr(),
                payload.len(),
                keys_arr.as_ptr(),
                keys_arr.len(),
                cb::pwd_correct,
                GfrSignMode::Detached,
                true,
                out.as_mut_ptr(),
            ),
            GfrStatus::Success
        );
        let mut result = unsafe { out.assume_init() };
        assert!(!result.data.is_null());
        assert!(result.data_len > 0);
        assert_eq!(result.meta.signature_count, 1);
        crate::ffi::mem::gfr_crypto_free_sign_result(&mut result);
    }

    #[test]
    fn sign_data_reports_the_issuer_and_a_strong_hash() {
        let name = CString::new("").expect("no NUL");
        let key = &keys::V4_SIGN;
        let keys_arr = [kbuf(&key.secret_armored)];
        let payload = b"x";
        let mut out = MaybeUninit::<GfrSignResultC>::zeroed();

        assert_eq!(
            gfr_crypto_sign_data(
                0,
                name.as_ptr(),
                payload.as_ptr(),
                payload.len(),
                keys_arr.as_ptr(),
                1,
                cb::pwd_correct,
                GfrSignMode::Detached,
                false,
                out.as_mut_ptr(),
            ),
            GfrStatus::Success
        );
        let mut result = unsafe { out.assume_init() };
        let sig = unsafe { &*result.meta.signatures };
        let hash = unsafe { CStr::from_ptr(sig.hash_algo) }
            .to_string_lossy()
            .into_owned();
        assert!(!crate::crypto::sig_hash_algo_is_weak(&hash), "{hash}");
        assert!(!sig.issuer_fpr.is_null());
        crate::ffi::mem::gfr_crypto_free_sign_result(&mut result);
    }

    #[test]
    fn sign_data_with_a_public_key_block_fails() {
        let name = CString::new("").expect("no NUL");
        let keys_arr = [kbuf(&keys::V4_SIGN.public_armored)];
        let payload = b"x";
        let mut out = MaybeUninit::<GfrSignResultC>::zeroed();
        assert_ne!(
            gfr_crypto_sign_data(
                0,
                name.as_ptr(),
                payload.as_ptr(),
                payload.len(),
                keys_arr.as_ptr(),
                1,
                cb::pwd_correct,
                GfrSignMode::Detached,
                true,
                out.as_mut_ptr(),
            ),
            GfrStatus::Success
        );
    }

    // -- verify_data -----------------------------------------------------------

    #[test]
    fn verify_data_rejects_null_arguments() {
        let mut out = MaybeUninit::<GfrVerifyResultC>::zeroed();
        assert_eq!(
            gfr_crypto_verify_data(
                std::ptr::null(),
                1,
                corpus::SIG_GOOD_DETACHED.as_ptr(),
                corpus::SIG_GOOD_DETACHED.len(),
                cb::pubkey_none,
                std::ptr::null_mut(),
                GfrSignMode::Detached,
                out.as_mut_ptr(),
            ),
            GfrStatus::ErrorInvalidInput
        );
        assert_eq!(
            gfr_crypto_verify_data(
                corpus::PAYLOAD.as_ptr(),
                corpus::PAYLOAD.len(),
                corpus::SIG_GOOD_DETACHED.as_ptr(),
                corpus::SIG_GOOD_DETACHED.len(),
                cb::pubkey_none,
                std::ptr::null_mut(),
                GfrSignMode::Detached,
                std::ptr::null_mut(),
            ),
            GfrStatus::ErrorInvalidInput
        );
    }

    #[test]
    fn a_null_pointer_with_length_0_signs_and_verifies_an_empty_text() {
        // An empty `GFBuffer` hands out null: its zero bytes are signed and
        // verified, as GnuPG signs them.
        let name = CString::new("").expect("no NUL");
        let key = &keys::V4_SIGN;
        let keys_arr = [kbuf(&key.secret_armored)];
        let mut out = MaybeUninit::<GfrSignResultC>::zeroed();
        assert_eq!(
            gfr_crypto_sign_data(
                0,
                name.as_ptr(),
                std::ptr::null(),
                0,
                keys_arr.as_ptr(),
                keys_arr.len(),
                cb::pwd_correct,
                GfrSignMode::Detached,
                true,
                out.as_mut_ptr(),
            ),
            GfrStatus::Success
        );
        let mut signed = unsafe { out.assume_init() };
        let sig = unsafe { std::slice::from_raw_parts(signed.data, signed.data_len) }.to_vec();
        crate::ffi::mem::gfr_crypto_free_sign_result(&mut signed);

        cb::set_pubkey_answer(&key.public_armored);
        let mut out = MaybeUninit::<GfrVerifyResultC>::zeroed();
        assert_eq!(
            gfr_crypto_verify_data(
                std::ptr::null(),
                0,
                sig.as_ptr(),
                sig.len(),
                cb::pubkey_fetch,
                std::ptr::null_mut(),
                GfrSignMode::Detached,
                out.as_mut_ptr(),
            ),
            GfrStatus::Success
        );
        let mut result = unsafe { out.assume_init() };
        assert_eq!(result.meta.signature_count, 1);
        let status = unsafe { &*result.meta.signatures }.status;
        crate::ffi::mem::gfr_crypto_free_verify_result(&mut result);
        assert_eq!(status, crate::types::GfrSignatureStatus::Valid);
    }

    #[test]
    fn verify_data_reports_a_valid_signature() {
        cb::set_pubkey_answer(corpus::AUX_GOOD);
        let mut out = MaybeUninit::<GfrVerifyResultC>::zeroed();
        assert_eq!(
            gfr_crypto_verify_data(
                corpus::PAYLOAD.as_ptr(),
                corpus::PAYLOAD.len(),
                corpus::SIG_GOOD_DETACHED.as_ptr(),
                corpus::SIG_GOOD_DETACHED.len(),
                cb::pubkey_fetch,
                std::ptr::null_mut(),
                GfrSignMode::Detached,
                out.as_mut_ptr(),
            ),
            GfrStatus::Success
        );
        let mut result = unsafe { out.assume_init() };
        assert_eq!(result.meta.signature_count, 1);
        let sig = unsafe { &*result.meta.signatures };
        assert_eq!(sig.status, crate::types::GfrSignatureStatus::Valid);
        crate::ffi::mem::gfr_crypto_free_verify_result(&mut result);
    }

    #[test]
    fn verify_data_reports_an_unknown_issuer_as_no_key() {
        // Never `BadSignature`: the user has no key, not a forgery.
        cb::clear_pubkey_answer();
        let mut out = MaybeUninit::<GfrVerifyResultC>::zeroed();
        assert_eq!(
            gfr_crypto_verify_data(
                corpus::PAYLOAD.as_ptr(),
                corpus::PAYLOAD.len(),
                corpus::SIG_GOOD_DETACHED.as_ptr(),
                corpus::SIG_GOOD_DETACHED.len(),
                cb::pubkey_none,
                std::ptr::null_mut(),
                GfrSignMode::Detached,
                out.as_mut_ptr(),
            ),
            GfrStatus::Success
        );
        let mut result = unsafe { out.assume_init() };
        let sig = unsafe { &*result.meta.signatures };
        assert_eq!(sig.status, crate::types::GfrSignatureStatus::NoKey);
        crate::ffi::mem::gfr_crypto_free_verify_result(&mut result);
    }

    #[test]
    fn verify_data_never_panics_on_adversarial_input() {
        for vector in [corpus::GARBAGE, corpus::EMPTY, corpus::ENC_SED_TAG9] {
            let outcome = std::panic::catch_unwind(|| {
                let mut out = MaybeUninit::<GfrVerifyResultC>::zeroed();
                let status = gfr_crypto_verify_data(
                    corpus::PAYLOAD.as_ptr(),
                    corpus::PAYLOAD.len(),
                    vector.as_ptr(),
                    vector.len(),
                    cb::pubkey_none,
                    std::ptr::null_mut(),
                    GfrSignMode::Detached,
                    out.as_mut_ptr(),
                );
                if status == GfrStatus::Success {
                    let mut r = unsafe { out.assume_init() };
                    crate::ffi::mem::gfr_crypto_free_verify_result(&mut r);
                }
            });
            assert!(outcome.is_ok());
        }
    }

    #[test]
    fn a_signature_we_produce_verifies_back_through_the_ffi() {
        // The full boundary round trip: sign through the FFI, verify through
        // the FFI, free both results.
        let name = CString::new("").expect("no NUL");
        let key = &keys::V4_SIGN;
        let keys_arr = [kbuf(&key.secret_armored)];
        let payload = b"boundary round trip";
        let mut sign_out = MaybeUninit::<GfrSignResultC>::zeroed();

        assert_eq!(
            gfr_crypto_sign_data(
                0,
                name.as_ptr(),
                payload.as_ptr(),
                payload.len(),
                keys_arr.as_ptr(),
                1,
                cb::pwd_correct,
                GfrSignMode::Detached,
                false,
                sign_out.as_mut_ptr(),
            ),
            GfrStatus::Success
        );
        let mut signed = unsafe { sign_out.assume_init() };

        cb::set_pubkey_answer(&key.public_armored);
        let mut verify_out = MaybeUninit::<GfrVerifyResultC>::zeroed();
        assert_eq!(
            gfr_crypto_verify_data(
                payload.as_ptr(),
                payload.len(),
                signed.data,
                signed.data_len,
                cb::pubkey_fetch,
                std::ptr::null_mut(),
                GfrSignMode::Detached,
                verify_out.as_mut_ptr(),
            ),
            GfrStatus::Success
        );
        let mut verified = unsafe { verify_out.assume_init() };
        let sig = unsafe { &*verified.meta.signatures };
        assert_eq!(sig.status, crate::types::GfrSignatureStatus::Valid);

        crate::ffi::mem::gfr_crypto_free_verify_result(&mut verified);
        crate::ffi::mem::gfr_crypto_free_sign_result(&mut signed);
    }

    // -- file variants ----------------------------------------------------------------

    #[test]
    fn sign_file_rejects_null_paths() {
        let keys_arr = [kbuf(&keys::V4_SIGN.secret_armored)];
        let mut out = MaybeUninit::<GfrSignResultC>::zeroed();
        assert_eq!(
            gfr_crypto_sign_file(
                0,
                std::ptr::null(),
                std::ptr::null(),
                keys_arr.as_ptr(),
                1,
                cb::pwd_correct,
                GfrSignMode::Detached,
                true,
                out.as_mut_ptr(),
            ),
            GfrStatus::ErrorInvalidInput
        );
    }

    #[test]
    fn a_failed_file_signature_leaves_an_existing_output_untouched() {
        // Path parity with decryption: outputs are staged and committed only
        // on success (round four).
        let dir = tempfile::tempdir().expect("tempdir");
        let in_path = dir.path().join("payload.bin");
        let out_path = dir.path().join("payload.sig");
        std::fs::write(&in_path, b"file payload").unwrap();
        std::fs::write(&out_path, b"keep me").unwrap();
        let in_c = CString::new(in_path.to_string_lossy().as_ref()).expect("no NUL");
        let out_c = CString::new(out_path.to_string_lossy().as_ref()).expect("no NUL");
        // An RSA-1024 key may not sign (RFC 9580 §12.4).
        let keys_arr = [kbuf(&keys::V4_RSA1024.secret_armored)];
        let mut out = MaybeUninit::<GfrSignResultC>::zeroed();
        let status = gfr_crypto_sign_file(
            0,
            in_c.as_ptr(),
            out_c.as_ptr(),
            keys_arr.as_ptr(),
            1,
            cb::pwd_correct,
            GfrSignMode::Detached,
            true,
            out.as_mut_ptr(),
        );
        assert_eq!(status, GfrStatus::ErrorUnusableKey);
        assert_eq!(std::fs::read(&out_path).unwrap(), b"keep me");
        let mut result = unsafe { out.assume_init() };
        crate::ffi::mem::gfr_crypto_free_sign_result(&mut result);
    }

    #[test]
    fn a_clear_signed_file_text_that_is_not_utf8_leaves_no_output() {
        // The text goes straight into the output's stage, which is deleted
        // when the text is refused; it was copied to the OS temporary
        // directory first.
        let dir = tempfile::tempdir().expect("tempdir");
        let in_path = dir.path().join("text.txt");
        let out_path = dir.path().join("text.txt.asc");
        std::fs::write(&in_path, b"first line\n\xff\xfe second\n").unwrap();
        std::fs::write(&out_path, b"keep me").unwrap();
        let in_c = CString::new(in_path.to_string_lossy().as_ref()).expect("no NUL");
        let out_c = CString::new(out_path.to_string_lossy().as_ref()).expect("no NUL");
        let keys_arr = [kbuf(&keys::V4_SIGN.secret_armored)];
        let sign = |out: &mut MaybeUninit<GfrSignResultC>| {
            gfr_crypto_sign_file(
                0,
                in_c.as_ptr(),
                out_c.as_ptr(),
                keys_arr.as_ptr(),
                1,
                cb::pwd_correct,
                GfrSignMode::ClearText,
                true,
                out.as_mut_ptr(),
            )
        };
        let mut out = MaybeUninit::<GfrSignResultC>::zeroed();
        assert_eq!(sign(&mut out), GfrStatus::ErrorInvalidInput);
        assert_eq!(std::fs::read(&out_path).unwrap(), b"keep me");
        let names: Vec<_> = std::fs::read_dir(dir.path()).unwrap().collect();
        assert_eq!(names.len(), 2, "no stage left behind");
        let mut result = unsafe { out.assume_init() };
        crate::ffi::mem::gfr_crypto_free_sign_result(&mut result);

        std::fs::write(&in_path, "first line\nzweite Zeile: \u{fc}\n").unwrap();
        let mut out = MaybeUninit::<GfrSignResultC>::zeroed();
        assert_eq!(sign(&mut out), GfrStatus::Success);
        let text = std::fs::read_to_string(&out_path).unwrap();
        assert!(text.starts_with("-----BEGIN PGP SIGNED MESSAGE-----\n"));
        assert!(text.contains("zweite Zeile: \u{fc}\n"));
        assert!(text.trim_end().ends_with("-----END PGP SIGNATURE-----"));
        let mut result = unsafe { out.assume_init() };
        crate::ffi::mem::gfr_crypto_free_sign_result(&mut result);
    }

    #[test]
    fn sign_file_writes_a_signature_next_to_the_input() {
        let dir = tempfile::tempdir().expect("tempdir");
        let in_path = dir.path().join("payload.bin");
        let out_path = dir.path().join("payload.sig");
        std::fs::write(&in_path, b"file payload").expect("write");

        let in_c = CString::new(in_path.to_string_lossy().as_ref()).expect("no NUL");
        let out_c = CString::new(out_path.to_string_lossy().as_ref()).expect("no NUL");
        let keys_arr = [kbuf(&keys::V4_SIGN.secret_armored)];
        let mut out = MaybeUninit::<GfrSignResultC>::zeroed();

        assert_eq!(
            gfr_crypto_sign_file(
                0,
                in_c.as_ptr(),
                out_c.as_ptr(),
                keys_arr.as_ptr(),
                1,
                cb::pwd_correct,
                GfrSignMode::Detached,
                true,
                out.as_mut_ptr(),
            ),
            GfrStatus::Success
        );
        assert!(out_path.exists());
        let mut result = unsafe { out.assume_init() };
        crate::ffi::mem::gfr_crypto_free_sign_result(&mut result);
    }

    #[test]
    fn sign_file_with_a_missing_input_fails() {
        let in_c = CString::new("/nonexistent/definitely/not/here").expect("no NUL");
        let out_c = CString::new("/tmp/should-not-be-written.sig").expect("no NUL");
        let keys_arr = [kbuf(&keys::V4_SIGN.secret_armored)];
        let mut out = MaybeUninit::<GfrSignResultC>::zeroed();
        assert_eq!(
            gfr_crypto_sign_file(
                0,
                in_c.as_ptr(),
                out_c.as_ptr(),
                keys_arr.as_ptr(),
                1,
                cb::pwd_correct,
                GfrSignMode::Detached,
                true,
                out.as_mut_ptr(),
            ),
            GfrStatus::ErrorIo
        );
    }

    #[test]
    fn verifying_a_missing_file_or_signature_is_an_io_error() {
        let dir = tempfile::tempdir().expect("tempdir");
        let present = dir.path().join("payload.bin");
        std::fs::write(&present, b"payload").expect("write");
        let missing = dir.path().join("absent");
        let verify = |data: &std::path::Path, sig: &std::path::Path| {
            let data_c = CString::new(data.to_string_lossy().as_ref()).expect("no NUL");
            let sig_c = CString::new(sig.to_string_lossy().as_ref()).expect("no NUL");
            let mut out = MaybeUninit::<GfrVerifyResultC>::zeroed();
            let status = gfr_crypto_verify_file(
                0,
                data_c.as_ptr(),
                sig_c.as_ptr(),
                std::ptr::null(),
                cb::pubkey_none,
                std::ptr::null_mut(),
                GfrSignMode::Detached,
                out.as_mut_ptr(),
            );
            (status, crate::err::last_error())
        };
        let (status, detail) = verify(&missing, &present);
        assert_eq!(status, GfrStatus::ErrorIo);
        assert!(detail.contains("cannot open the input file"), "{detail}");
        let (status, detail) = verify(&present, &missing);
        assert_eq!(status, GfrStatus::ErrorIo);
        assert!(detail.contains("cannot open the input file"), "{detail}");
    }

    #[test]
    fn verify_file_rejects_null_paths() {
        let mut out = MaybeUninit::<GfrVerifyResultC>::zeroed();
        assert_eq!(
            gfr_crypto_verify_file(
                0,
                std::ptr::null(),
                std::ptr::null(),
                std::ptr::null(),
                cb::pubkey_none,
                std::ptr::null_mut(),
                GfrSignMode::Detached,
                out.as_mut_ptr(),
            ),
            GfrStatus::ErrorInvalidInput
        );
    }

    #[test]
    fn a_file_signature_verifies_back_through_the_ffi() {
        let dir = tempfile::tempdir().expect("tempdir");
        let in_path = dir.path().join("payload.bin");
        let sig_path = dir.path().join("payload.sig");
        std::fs::write(&in_path, b"file round trip").expect("write");

        let in_c = CString::new(in_path.to_string_lossy().as_ref()).expect("no NUL");
        let sig_c = CString::new(sig_path.to_string_lossy().as_ref()).expect("no NUL");
        let keys_arr = [kbuf(&keys::V4_SIGN.secret_armored)];
        let mut sign_out = MaybeUninit::<GfrSignResultC>::zeroed();

        assert_eq!(
            gfr_crypto_sign_file(
                0,
                in_c.as_ptr(),
                sig_c.as_ptr(),
                keys_arr.as_ptr(),
                1,
                cb::pwd_correct,
                GfrSignMode::Detached,
                true,
                sign_out.as_mut_ptr(),
            ),
            GfrStatus::Success
        );
        let mut signed = unsafe { sign_out.assume_init() };
        crate::ffi::mem::gfr_crypto_free_sign_result(&mut signed);

        cb::set_pubkey_answer(&keys::V4_SIGN.public_armored);
        let mut verify_out = MaybeUninit::<GfrVerifyResultC>::zeroed();
        assert_eq!(
            gfr_crypto_verify_file(
                0,
                in_c.as_ptr(),
                sig_c.as_ptr(),
                std::ptr::null(),
                cb::pubkey_fetch,
                std::ptr::null_mut(),
                GfrSignMode::Detached,
                verify_out.as_mut_ptr(),
            ),
            GfrStatus::Success
        );
        let mut verified = unsafe { verify_out.assume_init() };
        let sig = unsafe { &*verified.meta.signatures };
        assert_eq!(sig.status, crate::types::GfrSignatureStatus::Valid);
        crate::ffi::mem::gfr_crypto_free_verify_result(&mut verified);
    }

    /// Verify the self-contained `message` in a file through the FFI, with the
    /// content going to `out` (or nowhere when it is `None`).
    fn verify_file_self_contained(
        message: &[u8],
        mode: GfrSignMode,
        out: Option<&Path>,
    ) -> (GfrStatus, GfrVerifyResultC) {
        let dir = tempfile::tempdir().expect("tempdir");
        let in_path = dir.path().join("signed.gpg");
        std::fs::write(&in_path, message).expect("write");
        let in_c = CString::new(in_path.to_string_lossy().as_ref()).expect("no NUL");
        let out_c = out.map(|p| CString::new(p.to_string_lossy().as_ref()).expect("no NUL"));
        cb::set_pubkey_answer(&keys::V4_SIGN.public_armored);
        let mut verify_out = MaybeUninit::<GfrVerifyResultC>::zeroed();
        let status = gfr_crypto_verify_file(
            0,
            in_c.as_ptr(),
            std::ptr::null(),
            out_c.as_ref().map_or(std::ptr::null(), |c| c.as_ptr()),
            cb::pubkey_fetch,
            std::ptr::null_mut(),
            mode,
            verify_out.as_mut_ptr(),
        );
        (status, unsafe { verify_out.assume_init() })
    }

    #[test]
    fn an_inline_signed_file_verifies_as_a_stream() {
        let content = b"inline file content\n";
        let message = crate::crypto::sign_internal(
            0,
            "",
            content,
            &[&keys::V4_SIGN.secret_armored],
            None,
            GfrSignMode::Inline,
            false,
        )
        .expect("sign")
        .data;
        let dir = tempfile::tempdir().expect("tempdir");
        let out_path = dir.path().join("content.txt");

        let (status, mut verified) =
            verify_file_self_contained(&message, GfrSignMode::Inline, Some(&out_path));
        assert_eq!(status, GfrStatus::Success);
        assert!(verified.meta.is_verified);
        assert!(verified.data.is_null(), "the content goes to the file");
        crate::ffi::mem::gfr_crypto_free_verify_result(&mut verified);
        assert_eq!(std::fs::read(&out_path).expect("content"), content);
        std::fs::remove_file(&out_path).expect("remove");

        // Without an output the content is read and dropped, not returned.
        let (status, mut verified) =
            verify_file_self_contained(&message, GfrSignMode::Inline, None);
        assert_eq!(status, GfrStatus::Success);
        assert!(verified.meta.is_verified);
        assert!(verified.data.is_null());
        crate::ffi::mem::gfr_crypto_free_verify_result(&mut verified);

        // A damaged message commits nothing.
        let (status, mut verified) = verify_file_self_contained(
            &message[..message.len() - 3],
            GfrSignMode::Inline,
            Some(&out_path),
        );
        assert_ne!(status, GfrStatus::Success);
        crate::ffi::mem::gfr_crypto_free_verify_result(&mut verified);
        assert_eq!(
            std::fs::read_dir(dir.path()).expect("list").count(),
            0,
            "nothing committed, no stage left"
        );
    }

    #[test]
    fn a_cleartext_signed_file_verifies_as_a_stream() {
        let message = crate::crypto::sign_internal(
            0,
            "",
            b"clear text\nin a file\n",
            &[&keys::V4_SIGN.secret_armored],
            None,
            GfrSignMode::ClearText,
            true,
        )
        .expect("sign")
        .data;
        let dir = tempfile::tempdir().expect("tempdir");
        let out_path = dir.path().join("text.txt");

        let (status, mut verified) =
            verify_file_self_contained(&message, GfrSignMode::ClearText, Some(&out_path));
        assert_eq!(status, GfrStatus::Success);
        assert!(verified.meta.is_verified);
        assert!(verified.data.is_null());
        crate::ffi::mem::gfr_crypto_free_verify_result(&mut verified);
        assert_eq!(
            std::fs::read(&out_path).expect("text"),
            b"clear text\r\nin a file\r\n"
        );
        std::fs::remove_file(&out_path).expect("remove");

        let (status, mut verified) =
            verify_file_self_contained(&message, GfrSignMode::ClearText, None);
        assert_eq!(status, GfrStatus::Success);
        assert!(verified.meta.is_verified);
        crate::ffi::mem::gfr_crypto_free_verify_result(&mut verified);

        let cut = message.len() - 30;
        let (status, mut verified) =
            verify_file_self_contained(&message[..cut], GfrSignMode::ClearText, Some(&out_path));
        assert_ne!(status, GfrStatus::Success);
        crate::ffi::mem::gfr_crypto_free_verify_result(&mut verified);
        assert_eq!(
            std::fs::read_dir(dir.path()).expect("list").count(),
            0,
            "nothing committed, no stage or spool left"
        );
    }
}
