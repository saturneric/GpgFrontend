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

use super::*;

/// Verify a detached signature against a data stream.
///
/// `data_stream` must implement `Seek` because the verifier rewinds it before
/// testing each fetched public key — rPGP's signature API is not resumable.
/// The signature is tried against both the primary key and every subkey to
/// work around rpgp's strict identity matching.
pub fn verify_detached_stream_internal<R>(
    channel: i32,
    mut data_stream: R,
    sig_data: &[u8],
    fetch_pubkey_cb: Option<GfrPublicKeyFetchCb>,
    user_data: *mut std::ffi::c_void,
) -> Result<VerifyStreamResultInternal, GfrStatus>
where
    R: Read + Seek + Send + Sync,
{
    if sig_data.is_empty() {
        set_last_error("no signature given");
        return Err(GfrStatus::ErrorInvalidInput);
    }

    // 1. Parse every detached signature packet. A detached blob may legitimately
    //    carry several signature packets (multiple signers over the same data);
    //    attribution is per packet, exactly as on the in-memory detached path.
    let sig_packets = super::detached_signature_packets(sig_data)?;

    // 2. Build one result entry per packet (issuer fpr/key-id + metadata) so the
    //    signer certs can be fetched before any hashing.
    let mut signatures: Vec<SignatureResultInternal> = sig_packets
        .iter()
        .map(|sig| sig_entry_from_packet(sig, GfrSignMode::Detached))
        .collect();

    // 3. Dynamically fetch the signer certs via the C callback.
    let certs = fetch_certs_for_signatures(&signatures, fetch_pubkey_cb, user_data);
    log::debug!(
        "Fetched and parsed {} public keys for detached stream verification",
        certs.len()
    );

    if crate::cancel::is_cancelled(channel) {
        return Err(GfrStatus::ErrorCanceled);
    }

    // 4. Attribute each packet per index through the shared driver. Hashing the
    //    seekable stream is the long-running part;
    //    `signature_verdict_stream` rewinds before every attempt
    //    and hashes through a `CancellableReader` that aborts mid-hash once the
    //    user cancels. `verify` only reports success/failure, so afterwards we
    //    consult the cancel flag directly and surface `ErrorCanceled` rather than
    //    a spurious "not verified" result.
    let mut is_verified = false;
    let io_failed = std::cell::Cell::new(false);
    attribute_entries(
        &mut signatures,
        &certs,
        &mut is_verified,
        |i, cert, t, now| {
            signature_verdict_stream(
                cert,
                &sig_packets[i],
                &mut data_stream,
                channel,
                t,
                now,
                &io_failed,
            )
        },
    );
    mark_uncheckable(
        &mut signatures,
        sig_packets.iter().map(signature_is_checkable),
    );

    if crate::cancel::is_cancelled(channel) {
        return Err(GfrStatus::ErrorCanceled);
    }
    if io_failed.get() {
        return Err(crate::crypto::stream_read_failure(channel));
    }

    Ok(VerifyStreamResultInternal {
        is_verified,
        signatures,
    })
}

/// Verify an inline-signed message read from `input`, writing its content to
/// `output` as it streams by.
///
/// The message is read once, in bounded memory: rPGP hashes the content as it
/// passes, and the signatures that trail it are checked at its end. `output`
/// therefore sees the content before the verdict, and the caller discards it
/// unless this returns `Ok` (a staged file, or as much of it as
/// [`super::decrypt::through_held_stage`] holds back). `input_len` sizes the guard
/// against compression bombs, as it does for a staged decryption. Armored and
/// binary input are told apart by the first byte that is not whitespace.
///
/// Attribution is that of [`verify_internal`]'s inline mode. Signatures are
/// checked only when `fetch_pubkey_cb` is `Some`.
pub fn verify_inline_stream_internal<R, W>(
    channel: i32,
    input: R,
    input_len: u64,
    output: W,
    fetch_pubkey_cb: Option<GfrPublicKeyFetchCb>,
    user_data: *mut std::ffi::c_void,
) -> Result<VerifyStreamResultInternal, GfrStatus>
where
    R: Read + Send + Sync,
    W: Write,
{
    let mut input = BufReader::new(crate::cancel::CancellableReader::new(channel, input));
    let armored = starts_with_armor(&mut input)
        .record_err_with(|| crate::cancel::status_or_canceled(channel, GfrStatus::ErrorIo))?;
    let parsed = if armored {
        // RFC 9580 §6: whitespace inside the base64 is ignored.
        let normalized = BufReader::new(crate::utils::ArmorWhitespaceReader::new(input));
        Message::from_armor(normalized).map(|(msg, _)| msg)
    } else {
        Message::from_reader(input).map(|(msg, _)| msg)
    };
    let message = parsed.map_err(|e| {
        if crate::cancel::is_cancelled(channel) {
            return GfrStatus::ErrorCanceled;
        }
        status_of_err(e)
    })?;
    if matches!(message, Message::Encrypted { .. }) {
        set_last_error("an encrypted message is not a signed message; decrypt it instead");
        return Err(GfrStatus::ErrorUnsupportedFeature);
    }

    let content = super::decrypt::read_message_content(
        channel,
        message,
        output,
        super::decrypt::staged_decompression_cap(input_len),
        fetch_pubkey_cb,
        user_data,
        super::decrypt::ContentText {
            output: "verified",
            // The signed content must reach a Literal Data packet: a signed
            // (or bare) encrypted message would otherwise be read out as its
            // ciphertext and presented as the signed data (RFC 9580 §10.3).
            not_literal: "the message carries no literal data (an encrypted message is not \
                          signed content)",
        },
        status_of_err,
        |err| {
            if err.raw_os_error().is_some() {
                return status_of_err(err);
            }
            set_last_error(&format!(
                "the signed message is truncated or malformed: {err}"
            ));
            GfrStatus::ErrorInvalidData
        },
    )?;
    unsigned_is_no_verified_content(&content.signatures)?;

    Ok(VerifyStreamResultInternal {
        is_verified: content.is_verified,
        signatures: content.signatures,
    })
}

/// A message without a single signature has no signed content to give
/// back: its literal data is unsigned text, and a caller that writes out
/// "the verified content" must not be handed it (an unsigned literal in a
/// compressed packet before the real one-pass signed message would
/// otherwise pass as that message's content).
fn unsigned_is_no_verified_content(
    signatures: &[SignatureResultInternal],
) -> Result<(), GfrStatus> {
    if signatures.is_empty() {
        set_last_error("the message carries no signature");
        return Err(GfrStatus::ErrorNoData);
    }
    Ok(())
}

/// [`verify_inline_stream_internal`] into a writer that cannot take anything
/// back, such as a pipe: content up to
/// [`super::decrypt::STAGE_MEMORY_LIMIT`] is held in memory and reaches
/// `output` only once the whole message has been read and its signatures
/// checked, so a damaged message of that size puts nothing into it. A larger
/// one streams. What gfpipe does, with its own limit on the output; kept for
/// the tests of it.
#[cfg(test)]
pub fn verify_inline_stream_staged_internal<R, W>(
    channel: i32,
    input: R,
    input_len: u64,
    output: W,
    fetch_pubkey_cb: Option<GfrPublicKeyFetchCb>,
    user_data: *mut std::ffi::c_void,
) -> Result<VerifyStreamResultInternal, GfrStatus>
where
    R: Read + Send + Sync,
    W: Write,
{
    super::decrypt::through_held_stage(output, "verified", |stage| {
        verify_inline_stream_internal(channel, input, input_len, stage, fetch_pubkey_cb, user_data)
    })
    .result
}

/// Whether `input` starts, after any whitespace, with ASCII armor rather than
/// a binary packet, whose first byte always has its top bit set (RFC 9580
/// §4.2). The whitespace is consumed; nothing else is.
fn starts_with_armor<R: std::io::BufRead>(input: &mut R) -> std::io::Result<bool> {
    loop {
        let available = input.fill_buf()?;
        if available.is_empty() {
            return Ok(false);
        }
        let len = available.len();
        let first = available
            .iter()
            .position(|b| !b.is_ascii_whitespace())
            .map(|at| (at, available[at]));
        match first {
            Some((at, byte)) => {
                input.consume(at);
                return Ok(byte == b'-');
            }
            None => input.consume(len),
        }
    }
}

/// Verify a signed in-memory buffer and return the extracted plaintext.
///
/// `sig_data` is only inspected in `Detached` mode; pass `&[]` for inline and
/// clear-text modes. Verification is skipped (but not an error) when
/// `fetch_pubkey_cb` is `None`.
pub fn verify_internal(
    data: &[u8],
    sig_data: &[u8],
    mode: GfrSignMode,
    fetch_pubkey_cb: Option<GfrPublicKeyFetchCb>,
    user_data: *mut std::ffi::c_void,
) -> Result<VerifyResultInternal, GfrStatus> {
    match mode {
        // ---------------------------------------------------------
        // MODE 0: INLINE SIGNATURE
        // ---------------------------------------------------------
        GfrSignMode::Inline => {
            // RFC 9580 §6: whitespace inside the base64 is ignored.
            let normalized = crate::utils::normalized_armor(data);
            let data: &[u8] = &normalized;
            let mut msg = Message::from_armor(Cursor::new(data))
                .map(|(m, _)| m)
                .or_else(|_| Message::from_bytes(data))
                .into_gfr()?;

            // One-pass signatures live in trailing packets, so the signature
            // count and per-index hashes only become available AFTER the message
            // body has been read to the end (rPGP: "the message must have been
            // read to the end before calling verify"). Drain the body first —
            // decompressing a compressed wrapper if present, with a size cap so a
            // compression bomb cannot exhaust memory (RFC 9580 §13.14, the same
            // guard the decrypt path applies) — then count and verify. Reading
            // num_signatures() before this yields 0 and silently downgrades every
            // genuine inline signature to BadSignature.
            if matches!(msg, Message::Encrypted { .. }) {
                set_last_error("an encrypted message is not a signed message; decrypt it instead");
                return Err(GfrStatus::ErrorUnsupportedFeature);
            }
            let (peeled, was_compressed) = peel_compression(msg, status_of_err)?;
            msg = peeled;
            // The signed content must reach a Literal Data packet: a signed
            // (or bare) encrypted message would otherwise be read out as its
            // ciphertext and presented as the signed data (RFC 9580 §10.3).
            if msg.literal_data_header().into_gfr()?.is_none() {
                set_last_error(
                    "the message carries no literal data (an encrypted message is not signed content)",
                );
                return Err(GfrStatus::ErrorUnsupportedFeature);
            }
            let clear_data = if was_compressed {
                read_to_end_capped(&mut msg, in_memory_decompression_cap(data.len() as u64))?
            } else {
                msg.as_data_vec().into_gfr()?
            };

            // Build one entry per actual signature packet from the (possibly
            // decompressed) message. Deriving these from the parsed message rather
            // than sniffing the raw outer bytes is essential for a
            // compression-wrapped inline signature, whose signature packets are
            // invisible until the body is decompressed; it also lets
            // sig_entry_from_packet apply the issuer Key ID fallback (B1).
            let mut signatures = signature_entries_from_message(&msg);
            let certs = fetch_certs_for_signatures(&signatures, fetch_pubkey_cb, user_data);
            let mut is_verified = false;

            // verify() only checks signature at index 0; attribute each index to
            // the exact issuer that made it (per-index attribution).
            attribute_entries(
                &mut signatures,
                &certs,
                &mut is_verified,
                |i, cert, t, now| message_index_verdict(&msg, i, cert, t, now),
            );
            settle_message_entries(&mut signatures, &msg);
            unsigned_is_no_verified_content(&signatures)?;

            Ok(VerifyResultInternal {
                data: clear_data,
                is_verified,
                signatures,
            })
        }

        // ---------------------------------------------------------
        // MODE 1: CLEARTEXT SIGNATURE
        // ---------------------------------------------------------
        GfrSignMode::ClearText => {
            let text_str = std::str::from_utf8(data).record_err(GfrStatus::ErrorInvalidInput)?;
            // The host selects this mode on whitespace-trimmed input, so blank
            // lines before the BEGIN line are not message content; rPGP would
            // refuse them as leading data.
            let text_str = text_str.trim_start();
            // RFC 9580 §6: whitespace inside the signature block's base64 is
            // ignored; the signed body itself is left verbatim.
            let text_str = &*crate::utils::strip_armor_whitespace(text_str);
            let (msg, _) = CleartextSignedMessage::from_string(text_str).into_gfr()?;

            // Build one entry per signature packet and verify each packet
            // individually, so a genuine signature is never mis-attributed to a
            // sibling packet that names the same certificate but does not itself
            // verify (per-index attribution, the analogue of the inline path). The
            // per-cert form stamped every issuer-matching entry `Valid` as soon as
            // any one verified.
            let signed_text = msg.signed_text();
            let sig_packets = msg.signatures();
            let mut signatures: Vec<SignatureResultInternal> = sig_packets
                .iter()
                .map(|sig| sig_entry_from_packet(sig, mode))
                .collect();

            let certs = fetch_certs_for_signatures(&signatures, fetch_pubkey_cb, user_data);
            let mut is_verified = false;

            attribute_entries(
                &mut signatures,
                &certs,
                &mut is_verified,
                |i, cert, t, now| {
                    signature_verdict(cert, &sig_packets[i], signed_text.as_bytes(), t, now)
                },
            );
            mark_uncheckable(
                &mut signatures,
                sig_packets.iter().map(signature_is_checkable),
            );
            drop_unknown_versions(&mut signatures, sig_packets.iter().map(is_known_version));

            // What was signed, not the re-armored message (RFC 9580 §7.1).
            let clear_data = signed_text.into_bytes();
            Ok(VerifyResultInternal {
                data: clear_data,
                is_verified,
                signatures,
            })
        }

        // ---------------------------------------------------------
        // MODE 2: DETACHED SIGNATURE
        // ---------------------------------------------------------
        GfrSignMode::Detached => {
            if sig_data.is_empty() {
                set_last_error("no signature given");
                return Err(GfrStatus::ErrorInvalidInput);
            }

            // A detached blob may carry several signature packets (multiple
            // signers). Parse them all and verify each independently — the same
            // per-index attribution as the cleartext path.
            let sig_packets = super::detached_signature_packets(sig_data)?;

            let mut signatures: Vec<SignatureResultInternal> = sig_packets
                .iter()
                .map(|sig| sig_entry_from_packet(sig, mode))
                .collect();

            let certs = fetch_certs_for_signatures(&signatures, fetch_pubkey_cb, user_data);
            let mut is_verified = false;

            attribute_entries(
                &mut signatures,
                &certs,
                &mut is_verified,
                |i, cert, t, now| signature_verdict(cert, &sig_packets[i], data, t, now),
            );
            mark_uncheckable(
                &mut signatures,
                sig_packets.iter().map(signature_is_checkable),
            );

            Ok(VerifyResultInternal {
                data: Vec::new(),
                is_verified,
                signatures,
            })
        }
    }
}

#[cfg(test)]
mod verify_tests {
    //! Signature verification across all three modes.
    //!
    //! This module is the regression lock for the seven consume-side interop
    //! findings (B1-B7) and the four verify gaps found by the RFC 9580
    //! known-answer suite. Each of those has a named test below so a
    //! reappearance fails loudly rather than silently accepting a bad
    //! signature.
    //!
    //! For this engine a signature is valid **only** when the policy gate
    //! leaves it `Valid`. A cryptographically sound signature that fails the
    //! §9.5 weak-hash gate, the §5.2.3.18 expiry gate, or is issued by a
    //! revoked or expired key is deliberately *not* valid.

    use super::*;
    use crate::testutil::{assert as ta, cb, corpus, keys, packets, rfc9580};

    fn verify_detached(data: &[u8], sig: &[u8], cert: Option<&str>) -> VerifyResultInternal {
        match cert {
            Some(block) => cb::set_pubkey_answer(block),
            None => cb::clear_pubkey_answer(),
        }
        verify_internal(
            data,
            sig,
            GfrSignMode::Detached,
            Some(cb::pubkey_fetch),
            std::ptr::null_mut(),
        )
        .expect("verify returns a result")
    }

    /// Verify in any mode. Note the argument split differs by mode: Detached
    /// takes the signed data in `data` and the signature in `sig_data`, while
    /// Inline and ClearText carry the whole self-contained message in `data`
    /// and ignore `sig_data`.
    fn verify_mode(
        data: &[u8],
        sig: &[u8],
        mode: GfrSignMode,
        cert: Option<&str>,
    ) -> Result<VerifyResultInternal, GfrStatus> {
        match cert {
            Some(block) => cb::set_pubkey_answer(block),
            None => cb::clear_pubkey_answer(),
        }
        let (data, sig) = match mode {
            GfrSignMode::Detached => (data, sig),
            // The message is self-contained; it belongs in `data`.
            _ => (sig, &[][..]),
        };
        let result = verify_internal(
            data,
            sig,
            mode,
            Some(cb::pubkey_fetch),
            std::ptr::null_mut(),
        );
        crate::testutil::verify_stream::agrees(data, mode, &result);
        result
    }

    // -- the happy paths ----------------------------------------------------

    #[test]
    fn a_good_detached_signature_is_valid() {
        let res = verify_detached(
            corpus::PAYLOAD,
            corpus::SIG_GOOD_DETACHED,
            Some(corpus::AUX_GOOD),
        );
        assert!(res.is_verified);
        ta::exactly_one_valid(&res.signatures);
    }

    #[test]
    fn a_good_v6_detached_signature_is_valid() {
        // §5.2.3 v6 signatures are salted and use 4-octet subpacket counts.
        let v6_cert = crate::key::extract_public_key_internal(corpus::AUX_V6_SECRET)
            .expect("public half of the v6 key");
        let res = verify_detached(corpus::PAYLOAD, corpus::SIG_V6_DETACHED, Some(&v6_cert));
        assert!(res.is_verified);
        ta::exactly_one_valid(&res.signatures);
    }

    #[test]
    fn a_good_cleartext_signature_is_valid() {
        // §7: the Cleartext Signature Framework.
        let res = verify_mode(
            &[],
            corpus::SIG_GOOD_CLEARTEXT.as_bytes(),
            GfrSignMode::ClearText,
            Some(corpus::AUX_GOOD),
        )
        .expect("verify");
        assert!(res.is_verified);
        ta::exactly_one_valid(&res.signatures);
    }

    #[test]
    fn a_cleartext_signature_yields_the_signed_text() {
        let res = verify_mode(
            &[],
            corpus::SIG_GOOD_CLEARTEXT.as_bytes(),
            GfrSignMode::ClearText,
            Some(corpus::AUX_GOOD),
        )
        .expect("verify");
        // The signed text itself (RFC 9580 §7.1: dash-unescaped, trailing
        // whitespace removed, CRLF line endings), not the re-armored message.
        let text = String::from_utf8(res.data).expect("text");
        assert!(!text.contains("-----BEGIN PGP"), "{text}");
        assert_eq!(
            text.replace("\r\n", "\n").trim_end(),
            String::from_utf8_lossy(corpus::PAYLOAD).trim_end()
        );
    }

    #[test]
    fn a_good_inline_signature_is_valid() {
        // Gap 2: one-pass signatures live in trailing packets, so the body
        // must be drained before counting them. Before the fix this reported
        // zero signatures and downgraded every genuine one to BadSignature.
        let v6_cert = crate::key::extract_public_key_internal(corpus::AUX_V6_SECRET)
            .expect("public half of the v6 key");
        let res = verify_mode(
            &[],
            corpus::SIG_GOOD_INLINE_V6,
            GfrSignMode::Inline,
            Some(&v6_cert),
        )
        .expect("verify");
        assert!(res.is_verified, "an inline v6 signature must verify");
    }

    #[test]
    fn an_inline_signature_yields_the_signed_payload() {
        let v6_cert = crate::key::extract_public_key_internal(corpus::AUX_V6_SECRET)
            .expect("public half of the v6 key");
        let res = verify_mode(
            &[],
            corpus::SIG_GOOD_INLINE_V6,
            GfrSignMode::Inline,
            Some(&v6_cert),
        )
        .expect("verify");
        assert_eq!(res.data, corpus::PAYLOAD);
    }

    // -- the four verify gaps ------------------------------------------------

    #[test]
    fn gap3_a_signature_made_while_the_key_was_live_stays_valid_after_it_expires() {
        // §5.2.3.13 / product decision (key-validity.md): key expiry is judged
        // at the signature's creation time. The vector was made 2020-03-01 by a
        // key that expired 2020-06-01, so it verifies, as GnuPG and Sequoia
        // report it. The creation time is the signer's to choose, though, so
        // that the key has expired since is reported too, as GnuPG's EXPKEYSIG.
        // A signature made *after* expiry is the negative case,
        // `a_signature_made_after_the_key_expired_is_key_expired`.
        let res = verify_detached(
            corpus::PAYLOAD,
            corpus::SIG_EXPIRED,
            Some(corpus::AUX_EXPIRED),
        );
        assert!(res.is_verified);
        ta::only_status(&res.signatures, GfrSignatureStatus::KeyExpiredSince);
    }

    #[test]
    fn gap4_a_signature_from_a_revoked_key_is_not_valid() {
        // §5.2.1.11: "A revoked key is not to be used."
        let res = verify_detached(
            corpus::PAYLOAD,
            corpus::SIG_REVOKEDKEY,
            Some(corpus::AUX_REVOKED),
        );
        assert!(!res.is_verified);
        ta::only_status(&res.signatures, GfrSignatureStatus::KeyRevoked);
    }

    #[test]
    fn a_sha1_signature_is_never_valid() {
        // §9.5: "Implementations MUST NOT validate any recent signature that
        // depends on MD5, SHA-1, or RIPEMD-160."
        let res = verify_detached(
            corpus::PAYLOAD,
            corpus::SIG_SHA1_DETACHED,
            Some(corpus::AUX_SHA1),
        );
        assert!(!res.is_verified);
        // Refused for its hash, which is what the user is told.
        ta::only_status(&res.signatures, GfrSignatureStatus::WeakHash);
    }

    #[test]
    fn a_sha1_signature_is_still_attributed_to_its_issuer() {
        // Rejecting it must not mean losing track of who made it; the UI still
        // wants to say "signed by X, using a weak hash".
        let res = verify_detached(
            corpus::PAYLOAD,
            corpus::SIG_SHA1_DETACHED,
            Some(corpus::AUX_SHA1),
        );
        assert!(!res.signatures.is_empty());
        assert!(!res.signatures[0].fpr.is_empty());
    }

    // -- negatives ------------------------------------------------------------

    #[test]
    fn a_mutated_signature_is_not_valid() {
        let res = verify_detached(
            corpus::PAYLOAD,
            corpus::SIG_BAD_MUTATED,
            Some(corpus::AUX_GOOD),
        );
        assert!(!res.is_verified);
        ta::only_status(&res.signatures, GfrSignatureStatus::BadSignature);
    }

    #[test]
    fn a_good_signature_over_the_wrong_data_is_not_valid() {
        let res = verify_detached(
            b"different payload entirely",
            corpus::SIG_GOOD_DETACHED,
            Some(corpus::AUX_GOOD),
        );
        assert!(!res.is_verified);
        ta::only_status(&res.signatures, GfrSignatureStatus::BadSignature);
    }

    #[test]
    fn an_unknown_issuer_stays_no_key_rather_than_bad_signature() {
        // The distinction a user actually cares about: "I don't have the key"
        // must never be presented as "this signature is forged".
        let res = verify_detached(corpus::PAYLOAD, corpus::SIG_GOOD_DETACHED, None);
        assert!(!res.is_verified);
        assert_eq!(res.signatures[0].status, GfrSignatureStatus::NoKey);
    }

    #[test]
    fn the_wrong_certificate_leaves_the_signature_unattributed() {
        let res = verify_detached(
            corpus::PAYLOAD,
            corpus::SIG_GOOD_DETACHED,
            Some(corpus::KEY2_PUBLIC),
        );
        assert!(!res.is_verified);
        assert_eq!(res.signatures[0].status, GfrSignatureStatus::NoKey);
    }

    #[test]
    fn a_garbage_certificate_from_the_callback_is_survivable() {
        cb::clear_pubkey_answer();
        let res = verify_internal(
            corpus::PAYLOAD,
            corpus::SIG_GOOD_DETACHED,
            GfrSignMode::Detached,
            Some(cb::pubkey_garbage),
            std::ptr::null_mut(),
        )
        .expect("verify still returns");
        assert!(!res.is_verified);
    }

    #[test]
    fn verifying_without_a_public_key_callback_is_not_an_error() {
        // Sniffing "who signed this?" without a keyring is a legitimate query.
        let res = verify_internal(
            corpus::PAYLOAD,
            corpus::SIG_GOOD_DETACHED,
            GfrSignMode::Detached,
            None,
            std::ptr::null_mut(),
        )
        .expect("verify returns a result");
        assert!(!res.is_verified);
        assert_eq!(res.signatures.len(), 1, "the issuer is still reported");
    }

    #[test]
    fn an_empty_signature_buffer_is_an_error() {
        assert!(verify_mode(corpus::PAYLOAD, &[], GfrSignMode::Detached, None).is_err());
    }

    #[test]
    fn garbage_as_a_signature_is_an_error_or_yields_nothing() {
        match verify_mode(
            corpus::PAYLOAD,
            corpus::GARBAGE,
            GfrSignMode::Detached,
            None,
        ) {
            Ok(res) => assert!(res.signatures.is_empty() && !res.is_verified),
            Err(status) => assert!((status as i32) < 0),
        }
    }

    #[test]
    fn verifying_never_panics_on_adversarial_input() {
        for vector in [
            corpus::GARBAGE,
            corpus::EMPTY,
            corpus::ENC_SED_TAG9,
            corpus::PKESK_NO_SEIPD,
            corpus::TRUNCATED_ARMOR.as_bytes(),
        ] {
            for mode in [
                GfrSignMode::Detached,
                GfrSignMode::Inline,
                GfrSignMode::ClearText,
            ] {
                let outcome = std::panic::catch_unwind(|| {
                    verify_internal(corpus::PAYLOAD, vector, mode, None, std::ptr::null_mut())
                        .is_ok()
                });
                assert!(outcome.is_ok(), "panicked on {mode:?}");
            }
            let streamed = std::panic::catch_unwind(|| {
                let inline = verify_inline_stream_internal(
                    0,
                    Cursor::new(vector),
                    vector.len() as u64,
                    std::io::sink(),
                    None,
                    std::ptr::null_mut(),
                );
                let cleartext = crate::crypto::verify_cleartext_stream_internal(
                    0,
                    Cursor::new(vector),
                    std::io::sink(),
                    None,
                    None,
                    std::ptr::null_mut(),
                );
                (inline.is_ok(), cleartext.is_ok())
            });
            assert!(streamed.is_ok(), "a stream verifier panicked");
        }
    }

    #[test]
    fn every_truncation_of_a_signature_fails_cleanly() {
        let full = corpus::SIG_GOOD_DETACHED;
        for n in (1..full.len()).step_by(23) {
            let outcome = std::panic::catch_unwind(|| {
                verify_internal(
                    corpus::PAYLOAD,
                    &full[..n],
                    GfrSignMode::Detached,
                    None,
                    std::ptr::null_mut(),
                )
                .is_ok()
            });
            assert!(outcome.is_ok(), "panicked on a {n}-byte prefix");
        }
    }

    // -- B1-B7 regression locks ----------------------------------------------

    #[test]
    fn b2_a_weak_companion_signature_is_surfaced_not_deduped() {
        // Two signatures from one issuer that differ only in hash algorithm.
        // De-duplicating by issuer would drop the weak one and hide it from
        // the §9.5 gate; both must be reported and gated individually.
        let res = verify_detached(
            corpus::PAYLOAD,
            corpus::SIG_STRONG_WEAK_SAME_KEY,
            Some(corpus::AUX_GOOD),
        );
        assert_eq!(res.signatures.len(), 2, "both packets must be surfaced");
        assert!(
            res.signatures
                .iter()
                .any(|s| sig_hash_algo_is_weak(&s.hash_algo)),
            "the weak one must not be silently discarded"
        );
    }

    #[test]
    fn b2_only_the_strong_signature_of_the_pair_can_be_valid() {
        // The pair is made by the aux-sha1 key: with any other certificate
        // both would be NoKey and this test would pass vacuously.
        let res = verify_detached(
            corpus::PAYLOAD,
            corpus::SIG_STRONG_WEAK_SAME_KEY,
            Some(corpus::AUX_SHA1),
        );
        assert_eq!(res.signatures.len(), 2, "both packets must be surfaced");
        assert!(res.is_verified, "the strong signature verifies");
        for sig in &res.signatures {
            let want = if sig_hash_algo_is_weak(&sig.hash_algo) {
                // §9.5: never validate a SHA-1 signature.
                GfrSignatureStatus::WeakHash
            } else {
                GfrSignatureStatus::Valid
            };
            assert_eq!(sig.status, want, "{}", sig.hash_algo);
        }
    }

    #[test]
    fn b4_two_signers_on_a_cleartext_message_are_attributed_per_index() {
        // Before the fix, attribution was per *certificate*: one genuine
        // signature made every sibling packet naming that cert look Valid.
        let res = verify_mode(
            &[],
            corpus::SIG_TWO_SIGNER_CLEARTEXT.as_bytes(),
            GfrSignMode::ClearText,
            Some(corpus::AUX_GOOD),
        )
        .expect("verify");
        // Only the signature made by the supplied cert may be valid; the
        // other signer's certificate was not supplied.
        assert_eq!(
            res.signatures.iter().map(|s| s.status).collect::<Vec<_>>(),
            vec![GfrSignatureStatus::Valid, GfrSignatureStatus::NoKey],
            "both signers must be listed, each with its own verdict"
        );
        assert!(res.is_verified);
    }

    #[test]
    fn b4_two_packets_naming_one_issuer_do_not_share_a_verdict() {
        // `sig_two_same_issuer_one_valid.sig` holds a genuine signature and a
        // forged sibling naming the same certificate.
        let res = verify_detached(
            corpus::PAYLOAD,
            corpus::SIG_TWO_SAME_ISSUER_ONE_VALID,
            Some(corpus::AUX_GOOD),
        );
        assert_eq!(res.signatures.len(), 2);
        ta::exactly_one_valid(&res.signatures);
    }

    #[test]
    fn b5_a_compressed_inline_signature_verifies() {
        // The inline path must decompress before sniffing: sniffing the outer
        // compressed bytes finds no signature packets at all.
        let res = verify_mode(
            &[],
            corpus::SIG_INLINE_COMPRESSED,
            GfrSignMode::Inline,
            // The vector is made by the aux-sha1 key (over SHA-256), not by
            // aux-good: with the wrong certificate it can only be NoKey.
            Some(corpus::AUX_SHA1),
        );
        let res = res.expect("a compressed inline message verifies");
        assert!(
            res.is_verified,
            "the wrapped signature must be discovered after decompressing"
        );
        ta::only_status(&res.signatures, GfrSignatureStatus::Valid);
    }

    #[test]
    fn b7_a_forged_revocation_does_not_invalidate_a_good_signature() {
        // The tampered certificate carries a fabricated primary-key
        // revocation. Honouring it would let anyone silently invalidate
        // someone else's signatures.
        let res = verify_detached(
            corpus::PAYLOAD,
            corpus::SIG_GOOD_DETACHED,
            Some(corpus::AUX_FORGED_REVOCATION),
        );
        assert!(
            res.is_verified,
            "a forged revocation must not suppress a genuine signature"
        );
    }

    // -- RFC 9580 Appendix A --------------------------------------------------

    #[test]
    fn appendix_a2_detached_signature_is_reported() {
        // A.1/A.2 use Ed25519Legacy (§5.2.3.3, deprecated). The engine must
        // still parse and attribute it, whatever the final verdict.
        let res = verify_mode(
            rfc9580::A2_PLAINTEXT,
            rfc9580::A2_V4_ED25519LEGACY_SIG.as_bytes(),
            GfrSignMode::Detached,
            Some(rfc9580::A1_V4_ED25519LEGACY_CERT),
        )
        .expect("verify returns a result");
        assert_eq!(res.signatures.len(), 1);
    }

    #[test]
    fn appendix_a6_cleartext_message_verifies_end_to_end() {
        let res = verify_mode(
            &[],
            rfc9580::A6_CLEARTEXT.as_bytes(),
            GfrSignMode::ClearText,
            Some(rfc9580::A3_V6_CERT),
        )
        .expect("verify");
        assert!(
            res.is_verified,
            "the RFC's own cleartext sample must verify"
        );
        ta::exactly_one_valid(&res.signatures);
    }

    #[test]
    fn appendix_a7_inline_signed_message_verifies_end_to_end() {
        // Same message and signature as A.6, inline instead of cleartext.
        let res = verify_mode(
            &[],
            rfc9580::A7_INLINE_SIGNED.as_bytes(),
            GfrSignMode::Inline,
            Some(rfc9580::A3_V6_CERT),
        )
        .expect("verify");
        assert!(res.is_verified, "the RFC's own inline sample must verify");
    }

    #[test]
    fn appendix_a7_yields_the_documented_plaintext() {
        let res = verify_mode(
            &[],
            rfc9580::A7_INLINE_SIGNED.as_bytes(),
            GfrSignMode::Inline,
            Some(rfc9580::A3_V6_CERT),
        )
        .expect("verify");
        let text = String::from_utf8_lossy(&res.data);
        assert!(text.contains("grocery store"), "{text:?}");
        assert!(text.contains("noodles"), "{text:?}");
    }

    #[test]
    fn appendix_a6_reports_a_v6_signature() {
        // §10.3.2.2: a v6 key produces v6 signatures.
        let sigs = crate::crypto::parse_all_signature_packets(rfc9580::A6_CLEARTEXT.as_bytes());
        let sigs = if sigs.is_empty() {
            // The cleartext framework wraps the signature in armor.
            let (msg, _) =
                pgp::composed::CleartextSignedMessage::from_string(rfc9580::A6_CLEARTEXT)
                    .expect("parse A.6");
            msg.signatures().to_vec()
        } else {
            sigs
        };
        assert!(
            sigs.iter()
                .all(|s| s.version() == pgp::packet::SignatureVersion::V6)
        );
    }

    // -- round-trips against our own signer ------------------------------------

    #[test]
    fn a_detached_signature_we_produce_verifies() {
        let key = &keys::V4_SIGN;
        let signed = crate::crypto::sign_internal(
            0,
            "",
            corpus::PAYLOAD,
            &[&key.secret_armored],
            None,
            GfrSignMode::Detached,
            true,
        )
        .expect("sign");

        let res = verify_detached(corpus::PAYLOAD, &signed.data, Some(&key.public_armored));
        assert!(res.is_verified);
        ta::exactly_one_valid(&res.signatures);
    }

    #[test]
    fn a_cleartext_signature_we_produce_verifies() {
        let key = &keys::V4_SIGN;
        let signed = crate::crypto::sign_internal(
            0,
            "",
            b"a line of text\n",
            &[&key.secret_armored],
            None,
            GfrSignMode::ClearText,
            true,
        )
        .expect("sign");

        let res = verify_mode(
            &[],
            &signed.data,
            GfrSignMode::ClearText,
            Some(&key.public_armored),
        )
        .expect("verify");
        assert!(res.is_verified);
    }

    #[test]
    fn a_v6_signature_we_produce_verifies_in_every_mode() {
        // RFC 9580 §5.2.3: a v6 salt length MUST match the hash algorithm
        // (Table 23). Ed25519's default hash is SHA2-256 (16-octet salt); the
        // SHA2-512 signature GF emits needs 32.
        let key = &keys::V6_SIGN;
        for mode in [
            GfrSignMode::ClearText,
            GfrSignMode::Inline,
            GfrSignMode::Detached,
        ] {
            let signed = crate::crypto::sign_internal(
                0,
                "",
                b"a line of text\n",
                &[&key.secret_armored],
                None,
                mode,
                true,
            )
            .expect("sign");

            let res = verify_mode(
                if mode == GfrSignMode::Detached {
                    b"a line of text\n"
                } else {
                    &[]
                },
                &signed.data,
                mode,
                Some(&key.public_armored),
            )
            .expect("verify");
            assert!(res.is_verified, "{mode:?} v6 signature does not verify");
        }
    }

    #[test]
    fn a_cleartext_signature_over_trailing_whitespace_verifies() {
        // RFC 9580 §7.1: trailing whitespace is removed before signing *and*
        // verifying, so a signer that hashes it makes an unverifiable signature.
        let key = &keys::V4_SIGN;
        let signed = crate::crypto::sign_internal(
            0,
            "",
            b"trailing spaces   \ntrailing tab\t\nplain\n",
            &[&key.secret_armored],
            None,
            GfrSignMode::ClearText,
            true,
        )
        .expect("sign");

        let res = verify_mode(
            &[],
            &signed.data,
            GfrSignMode::ClearText,
            Some(&key.public_armored),
        )
        .expect("verify");
        assert!(res.is_verified);
    }

    #[test]
    fn inline_verification_never_returns_ciphertext_as_the_signed_data() {
        // RFC 9580 §10.3: a signed message may wrap any OpenPGP Message,
        // including an encrypted one. Inline verification only peels
        // compression; returning an encrypted body as "the signed data" would
        // present ciphertext as content.
        let key = &keys::V4_SIGN;
        let encrypted =
            crate::crypto::encrypt_internal(0, "", b"payload", &[&key.public_armored], false)
                .unwrap()
                .data;
        let sig = crate::crypto::sign_internal(
            0,
            "",
            &encrypted,
            &[&key.secret_armored],
            None,
            GfrSignMode::Detached,
            false,
        )
        .unwrap()
        .data;
        let mut signed_encrypted = sig;
        signed_encrypted.extend_from_slice(&encrypted);
        // rPGP already refuses both layouts while reading the message; GF's
        // own literal-data check backs that up. Either way no layout may
        // yield data.
        for (layout, input) in [("bare", encrypted), ("signed", signed_encrypted)] {
            let res = verify_mode(&input, &[], GfrSignMode::Inline, Some(&key.public_armored));
            assert!(res.is_err(), "{layout}: {:?}", res.map(|r| r.data.len()));
        }
    }

    #[test]
    fn a_cleartext_line_starting_with_from_is_dash_escaped() {
        // RFC 9580 §7.2: "the line SHOULD be dash-escaped" when it starts
        // with "From ", so a mail transport that rewrites it to ">From"
        // cannot break the signature. Dash-escaping does not change the
        // signed text.
        let key = &keys::V4_SIGN;
        let signed = crate::crypto::sign_internal(
            0,
            "",
            b"From the top\nnot From here\n",
            &[&key.secret_armored],
            None,
            GfrSignMode::ClearText,
            true,
        )
        .unwrap();
        let text = String::from_utf8(signed.data.clone()).unwrap();
        assert!(text.contains("\n- From the top\n"), "{text}");
        assert!(
            text.contains("\nnot From here\n"),
            "only line starts are escaped"
        );
        let res = verify_mode(
            &[],
            &signed.data,
            GfrSignMode::ClearText,
            Some(&key.public_armored),
        )
        .unwrap();
        ta::only_status(&res.signatures, GfrSignatureStatus::Valid);
        // The signed text comes back canonicalized (CRLF), unescaped.
        assert_eq!(res.data, b"From the top\r\nnot From here\r\n");
    }

    #[test]
    fn whitespace_before_a_cleartext_message_is_not_a_reason_to_reject_it() {
        // The host chooses cleartext verification after trimming leading
        // whitespace (MessageCryptoOperation.cpp), so the engine must accept
        // what it was handed: blank lines pasted above the BEGIN line are
        // not message content. Leading *text* stays refused (R-ARM-005).
        let key = &keys::V4_SIGN;
        let signed = crate::crypto::sign_internal(
            0,
            "",
            b"pasted with blank lines above\n",
            &[&key.secret_armored],
            None,
            GfrSignMode::ClearText,
            true,
        )
        .unwrap()
        .data;
        let mut padded = b"\n  \r\n\t\n".to_vec();
        padded.extend_from_slice(&signed);
        let res = verify_mode(
            &[],
            &padded,
            GfrSignMode::ClearText,
            Some(&key.public_armored),
        )
        .expect("leading whitespace is accepted");
        ta::only_status(&res.signatures, GfrSignatureStatus::Valid);
        let mut prefixed = b"look:\n".to_vec();
        prefixed.extend_from_slice(&signed);
        assert!(
            verify_mode(
                &[],
                &prefixed,
                GfrSignMode::ClearText,
                Some(&key.public_armored)
            )
            .is_err(),
            "leading text stays refused"
        );
    }

    #[test]
    fn every_cleartext_we_sign_verifies_whatever_its_line_endings() {
        // RFC 9580 §7.1, §5.2.1.2: the signed text is canonicalized (CRLF,
        // trailing whitespace removed) the same way on both sides, so any
        // valid UTF-8 input GF accepts for cleartext signing must yield a
        // signature that verifies, for v4 and v6 signers alike.
        let inputs: [&[u8]; 10] = [
            b"ends in a bare CR\r",
            b"bare CR\rin the middle\n",
            b"mixed\r\nline\nendings\r\n",
            b"no final newline",
            b"trailing tab on the last line\t",
            b"empty last line\n\n",
            b"\n\nleading blank lines\n",
            b"From the start of a line\n",
            b"- dash lines\n-x\n--\n",
            b"",
        ];
        for key in [&*keys::V4_SIGN, &*keys::V6_SIGN] {
            for input in inputs {
                let signed = crate::crypto::sign_internal(
                    0,
                    "",
                    input,
                    &[&key.secret_armored],
                    None,
                    GfrSignMode::ClearText,
                    true,
                );
                let Ok(signed) = signed else {
                    // An empty text is refused outright; that is not a
                    // malformed signature.
                    assert!(input.is_empty(), "{input:?}: {:?}", signed.err());
                    continue;
                };
                let res = verify_mode(
                    &[],
                    &signed.data,
                    GfrSignMode::ClearText,
                    Some(&key.public_armored),
                )
                .unwrap_or_else(|e| panic!("{input:?}: verify failed with {e:?}"));
                assert!(
                    res.is_verified,
                    "{input:?} ({:?}) does not verify",
                    key.secret.primary_key.version()
                );
            }
        }
    }

    #[test]
    fn an_inline_signature_we_produce_verifies() {
        let key = &keys::V4_SIGN;
        let signed = crate::crypto::sign_internal(
            0,
            "",
            corpus::PAYLOAD,
            &[&key.secret_armored],
            None,
            GfrSignMode::Inline,
            true,
        )
        .expect("sign");

        let res = verify_mode(
            &[],
            &signed.data,
            GfrSignMode::Inline,
            Some(&key.public_armored),
        )
        .expect("verify");
        assert!(res.is_verified);
        assert_eq!(res.data, corpus::PAYLOAD);
    }

    #[test]
    fn a_v6_detached_signature_we_produce_verifies() {
        let key = &keys::V6_SIGN;
        let signed = crate::crypto::sign_internal(
            0,
            "",
            corpus::PAYLOAD,
            &[&key.secret_armored],
            None,
            GfrSignMode::Detached,
            true,
        )
        .expect("sign");

        let res = verify_detached(corpus::PAYLOAD, &signed.data, Some(&key.public_armored));
        assert!(res.is_verified);
    }

    #[test]
    fn a_signature_we_produce_does_not_verify_over_altered_data() {
        let key = &keys::V4_SIGN;
        let signed = crate::crypto::sign_internal(
            0,
            "",
            b"original message",
            &[&key.secret_armored],
            None,
            GfrSignMode::Detached,
            true,
        )
        .expect("sign");

        let res = verify_detached(b"tampered message", &signed.data, Some(&key.public_armored));
        assert!(!res.is_verified);
        ta::only_status(&res.signatures, GfrSignatureStatus::BadSignature);
    }

    #[test]
    fn a_signature_from_a_revoked_subkey_is_not_valid() {
        // §5.2.1.12 / gap 4: a subkey of a revoked component is unusable.
        let key = &keys::V4_SIGN;
        let signed = crate::crypto::sign_internal(
            0,
            "",
            corpus::PAYLOAD,
            &[&key.secret_armored],
            None,
            GfrSignMode::Detached,
            true,
        )
        .expect("sign");

        // Verify against the copy of the certificate whose primary is revoked.
        let res = verify_detached(
            corpus::PAYLOAD,
            &signed.data,
            Some(&keys::V4_REVOKED_PRIMARY.public_armored),
        );
        assert!(
            !res.is_verified,
            "a subkey of a revoked primary must not verify (§5.2.1.11)"
        );
        ta::only_status(&res.signatures, GfrSignatureStatus::KeyRevoked);
    }

    #[test]
    fn an_empty_payload_can_be_signed_and_verified() {
        let key = &keys::V4_SIGN;
        let signed = crate::crypto::sign_internal(
            0,
            "",
            b"",
            &[&key.secret_armored],
            None,
            GfrSignMode::Detached,
            true,
        )
        .expect("an empty payload can be signed");
        let res = verify_detached(b"", &signed.data, Some(&key.public_armored));
        assert!(res.is_verified);
        ta::only_status(&res.signatures, GfrSignatureStatus::Valid);
    }

    #[test]
    fn a_large_payload_round_trips() {
        let key = &keys::V4_SIGN;
        let payload = vec![0x5Au8; 256 * 1024];
        let signed = crate::crypto::sign_internal(
            0,
            "",
            &payload,
            &[&key.secret_armored],
            None,
            GfrSignMode::Detached,
            true,
        )
        .expect("sign");
        let res = verify_detached(&payload, &signed.data, Some(&key.public_armored));
        assert!(res.is_verified);
    }

    #[test]
    fn a_binary_payload_with_nul_bytes_round_trips() {
        let key = &keys::V4_SIGN;
        let payload: Vec<u8> = (0..=255u8).cycle().take(4096).collect();
        let signed = crate::crypto::sign_internal(
            0,
            "",
            &payload,
            &[&key.secret_armored],
            None,
            GfrSignMode::Detached,
            true,
        )
        .expect("sign");
        let res = verify_detached(&payload, &signed.data, Some(&key.public_armored));
        assert!(res.is_verified);
    }

    #[test]
    fn a_signature_reports_a_strong_hash_algorithm() {
        // §9.5: the engine must not *produce* a weak-hash signature either.
        let key = &keys::V4_SIGN;
        let signed = crate::crypto::sign_internal(
            0,
            "",
            corpus::PAYLOAD,
            &[&key.secret_armored],
            None,
            GfrSignMode::Detached,
            true,
        )
        .expect("sign");
        for sig in &signed.signatures {
            assert!(
                !sig_hash_algo_is_weak(&sig.hash_algo),
                "produced a {} signature",
                sig.hash_algo
            );
        }
    }

    // -- compressed inline signatures (RFC 9580 §10.3, §13.14) -----------------

    const INLINE_DATA: &[u8] = b"compressed and signed\n";

    /// An uncompressed inline-signed message (OPS, Literal, Signature).
    fn inline_signed() -> Vec<u8> {
        crate::crypto::sign_internal(
            0,
            "",
            INLINE_DATA,
            &[&keys::V4_SIGN.secret_armored],
            None,
            GfrSignMode::Inline,
            false,
        )
        .expect("sign")
        .data
    }

    fn verify_inline(message: &[u8]) -> Result<VerifyResultInternal, GfrStatus> {
        verify_mode(
            &[],
            message,
            GfrSignMode::Inline,
            Some(&keys::V4_SIGN.public_armored),
        )
    }

    #[test]
    fn a_doubly_compressed_inline_signature_verifies() {
        // The grammar is recursive: a Compressed Message may hold another.
        let message = packets::nested_compressed(2, &inline_signed());
        let res = verify_inline(&message).expect("verify");
        assert!(res.is_verified);
        assert_eq!(res.data, INLINE_DATA);
    }

    #[test]
    #[ignore = "DEFERRED: rPGP 0.21 loses the trailing Signature packet once the \
                compressed body of a one-pass-signed message is decompressed \
                (\"missing signature packet\"); upstream. GF now refuses such input \
                instead of returning the raw compressed body as plaintext."]
    fn deferred_an_inline_signature_over_a_compressed_body_verifies() {
        // One-Pass Signed Message := OPS, OpenPGP Message, Signature, where
        // the OpenPGP Message may itself be compressed.
        let signed = inline_signed();
        let mut parts: Vec<Vec<u8>> = Vec::new();
        for packet in pgp::packet::PacketParser::new(std::io::Cursor::new(&signed)) {
            let packet = packet.expect("our own output parses");
            parts.push(pgp::ser::Serialize::to_bytes(&packet).expect("serializes"));
        }
        assert_eq!(parts.len(), 3, "OPS, Literal, Signature");
        let mut message = parts[0].clone();
        message.extend(packets::compressed_zlib(&parts[1]));
        message.extend(&parts[2]);

        let res = verify_inline(&message).expect("verify");
        assert!(res.is_verified);
        assert_eq!(res.data, INLINE_DATA);
    }

    #[test]
    fn a_compressed_signed_body_is_never_returned_as_plaintext() {
        // Until the deferred case above verifies, such a message must fail
        // rather than hand back the raw compressed bytes as the signed data.
        let signed = inline_signed();
        let mut parts: Vec<Vec<u8>> = Vec::new();
        for packet in pgp::packet::PacketParser::new(std::io::Cursor::new(&signed)) {
            parts.push(pgp::ser::Serialize::to_bytes(&packet.expect("parses")).expect("bytes"));
        }
        let mut message = parts[0].clone();
        message.extend(packets::compressed_zlib(&parts[1]));
        message.extend(&parts[2]);

        match verify_inline(&message) {
            Err(status) => assert_eq!(status, GfrStatus::ErrorInvalidData),
            Ok(res) => {
                assert!(res.is_verified);
                assert_eq!(
                    res.data, INLINE_DATA,
                    "the body must come back decompressed"
                );
            }
        }
    }

    #[test]
    fn too_many_compression_layers_are_refused() {
        // §13.14: "SHOULD limit the number of layers of compression".
        let message = packets::nested_compressed(20, &inline_signed());
        assert_eq!(
            verify_inline(&message).err(),
            Some(GfrStatus::ErrorInvalidData)
        );
    }

    // -- subkey authorization (RFC 9580 §5.2.1.8, §5.2.3.10, §10.1.5) ---------
    //
    // Each case signs with a subkey whose signature is *mathematically* valid
    // (checked directly with rPGP) but which the certificate does not
    // authorize to sign. Cryptographic validity and certificate authorization
    // are separate layers: such a signature is never `Valid`.

    use pgp::composed::SignedPublicKey;
    use pgp::packet::{
        KeyFlags, Signature, SignatureConfig, SignatureType, Subpacket, SubpacketData,
    };
    use pgp::types::{Password, Timestamp};

    const AUTHZ_DATA: &[u8] = b"authorization matters\n";

    /// Detached-sign `AUTHZ_DATA` with `fixture`'s first signing subkey and
    /// check it verifies mathematically under that subkey.
    fn sign_with_subkey(fixture: &keys::Fixture) -> (Vec<u8>, Signature) {
        let pinned = format!("{}!\n{}", fixture.sign_subkey_fpr(), fixture.secret_armored);
        let signed = crate::crypto::sign_internal(
            0,
            "",
            AUTHZ_DATA,
            &[&pinned],
            None,
            GfrSignMode::Detached,
            false,
        )
        .expect("sign");
        let sig = crate::crypto::parse_all_signature_packets(&signed.data)
            .pop()
            .expect("one signature");
        let subkey = fixture
            .secret
            .secret_subkeys
            .iter()
            .find(|s| s.key.fingerprint().to_string().to_uppercase() == fixture.sign_subkey_fpr())
            .expect("signing subkey");
        assert!(
            sig.verify(subkey.key.public_key(), AUTHZ_DATA).is_ok(),
            "precondition: the signature is mathematically valid"
        );
        (signed.data, sig)
    }

    /// `fixture`'s public certificate with its signing subkey's bindings
    /// replaced by one fresh 0x18 carrying `flags`, with or without the
    /// embedded 0x19 back-signature.
    fn rebound_cert(fixture: &keys::Fixture, flags: KeyFlags, backsig: bool) -> String {
        let mut sk = fixture.secret.clone();
        let pw = Password::empty();
        let primary = sk.primary_key.clone();
        let sub = sk
            .secret_subkeys
            .iter_mut()
            .find(|s| s.key.fingerprint().to_string().to_uppercase() == fixture.sign_subkey_fpr())
            .expect("signing subkey");

        let mut hashed = vec![
            Subpacket::regular(SubpacketData::SignatureCreationTime(Timestamp::now())).unwrap(),
            Subpacket::regular(SubpacketData::IssuerFingerprint(primary.fingerprint())).unwrap(),
            Subpacket::regular(SubpacketData::KeyFlags(flags)).unwrap(),
        ];
        if backsig {
            let mut cfg =
                SignatureConfig::from_key(&mut rand::rng(), &sub.key, SignatureType::KeyBinding)
                    .unwrap();
            cfg.hashed_subpackets = vec![
                Subpacket::regular(SubpacketData::SignatureCreationTime(Timestamp::now())).unwrap(),
                Subpacket::regular(SubpacketData::IssuerFingerprint(sub.key.fingerprint()))
                    .unwrap(),
            ];
            let back = cfg
                .sign_primary_key_binding(&sub.key, sub.key.public_key(), &pw, primary.public_key())
                .unwrap();
            hashed.push(
                Subpacket::regular(SubpacketData::EmbeddedSignature(Box::new(back))).unwrap(),
            );
        }
        let mut cfg =
            SignatureConfig::from_key(&mut rand::rng(), &primary, SignatureType::SubkeyBinding)
                .unwrap();
        cfg.hashed_subpackets = hashed;
        let binding = cfg
            .sign_subkey_binding(&primary, primary.public_key(), &pw, sub.key.public_key())
            .unwrap();
        sub.signatures = vec![binding];

        SignedPublicKey::from(sk)
            .to_armored_string(crate::utils::armor_opts())
            .unwrap()
    }

    fn sign_flags() -> KeyFlags {
        let mut f = KeyFlags::default();
        f.set_sign(true);
        f
    }

    /// A detached signature by `fixture`'s primary key over `AUTHZ_DATA`,
    /// claiming creation time `created`.
    fn primary_detached_at(fixture: &keys::Fixture, created: u32) -> Vec<u8> {
        let primary = &fixture.secret.primary_key;
        let mut cfg =
            SignatureConfig::from_key(&mut rand::rng(), primary, SignatureType::Binary).unwrap();
        cfg.hashed_subpackets = vec![
            Subpacket::regular(SubpacketData::SignatureCreationTime(Timestamp::from_secs(
                created,
            )))
            .unwrap(),
            Subpacket::regular(SubpacketData::IssuerFingerprint(primary.fingerprint())).unwrap(),
        ];
        let sig = cfg.sign(primary, &Password::empty(), AUTHZ_DATA).unwrap();
        pgp::ser::Serialize::to_bytes(&pgp::packet::Packet::from(sig)).unwrap()
    }

    /// `fixture`'s public certificate with a primary-key revocation of
    /// `reason`, created at `created`.
    fn revoked_cert(
        fixture: &keys::Fixture,
        reason: pgp::packet::RevocationCode,
        created: u32,
    ) -> String {
        let primary = &fixture.secret.primary_key;
        let mut cfg =
            SignatureConfig::from_key(&mut rand::rng(), primary, SignatureType::KeyRevocation)
                .unwrap();
        cfg.hashed_subpackets = vec![
            Subpacket::regular(SubpacketData::SignatureCreationTime(Timestamp::from_secs(
                created,
            )))
            .unwrap(),
            Subpacket::regular(SubpacketData::IssuerFingerprint(primary.fingerprint())).unwrap(),
            Subpacket::regular(SubpacketData::RevocationReason(reason, "test".into())).unwrap(),
        ];
        let rev = cfg
            .sign_key(primary, &Password::empty(), primary.public_key())
            .unwrap();
        let mut cert = SignedPublicKey::from(fixture.secret.clone());
        cert.details.revocation_signatures.push(rev);
        cert.to_armored_string(crate::utils::armor_opts()).unwrap()
    }

    fn now_secs() -> u32 {
        Timestamp::now().as_secs()
    }

    /// The bytes a v4 User ID certification hashes before its trailer
    /// (RFC 9580 §5.2.4): the framed primary key, then the framed User ID.
    fn v4_certification_input(fixture: &keys::Fixture) -> (Vec<u8>, Signature) {
        let primary = fixture.secret.primary_key.public_key();
        let body = pgp::ser::Serialize::to_bytes(primary).unwrap();
        let user = &fixture.secret.details.users[0];
        let uid = user.id.id();
        let mut data = vec![0x99];
        data.extend_from_slice(&(body.len() as u16).to_be_bytes());
        data.extend_from_slice(&body);
        data.push(0xB4);
        data.extend_from_slice(&(uid.len() as u32).to_be_bytes());
        data.extend_from_slice(uid);
        (data, user.signatures[0].clone())
    }

    #[test]
    fn every_armor_block_of_a_detached_signature_file_is_verified() {
        // INV-ALL: a signature file may hold several armor blocks
        // (concatenated .asc files, or GF's own multi-signer output before
        // F-L19). Each block's signatures are reported, not only the first.
        let fixture = &keys::V4_SIGN;
        let one = |data: &[u8]| {
            crate::crypto::sign_internal(
                0,
                "",
                data,
                &[&fixture.secret_armored],
                None,
                GfrSignMode::Detached,
                true,
            )
            .expect("sign")
            .data
        };
        let mut file = one(AUTHZ_DATA);
        file.extend_from_slice(b"\n");
        file.extend_from_slice(&one(AUTHZ_DATA));
        let res = verify_detached(AUTHZ_DATA, &file, Some(&fixture.public_armored));
        assert_eq!(res.signatures.len(), 2, "both blocks are read");
        assert!(
            res.signatures
                .iter()
                .all(|s| s.status == GfrSignatureStatus::Valid)
        );
    }

    #[test]
    fn a_signature_with_a_critical_notation_it_does_not_understand_is_in_error() {
        // RFC 9580 §5.2.3.7: a critical subpacket the evaluator does not
        // understand means it "SHOULD consider the signature to be in
        // error"; §5.2.3.24: for notations "the criticality applies to that
        // specific notation". GF understands no notation, so any critical one
        // puts the signature in error. A non-critical one changes nothing.
        let fixture = &keys::V4_SIGN;
        let primary = &fixture.secret.primary_key;
        let sign_with = |critical: bool| {
            let mut cfg =
                SignatureConfig::from_key(&mut rand::rng(), primary, SignatureType::Binary)
                    .unwrap();
            let notation = SubpacketData::Notation(pgp::packet::Notation {
                readable: true,
                name: "must-understand@example.test".into(),
                value: "1".into(),
            });
            cfg.hashed_subpackets = vec![
                Subpacket::regular(SubpacketData::SignatureCreationTime(Timestamp::now())).unwrap(),
                Subpacket::regular(SubpacketData::IssuerFingerprint(primary.fingerprint()))
                    .unwrap(),
                if critical {
                    Subpacket::critical(notation).unwrap()
                } else {
                    Subpacket::regular(notation).unwrap()
                },
            ];
            let sig = cfg.sign(primary, &Password::empty(), AUTHZ_DATA).unwrap();
            pgp::ser::Serialize::to_bytes(&pgp::packet::Packet::from(sig)).unwrap()
        };
        let plain = verify_detached(AUTHZ_DATA, &sign_with(false), Some(&fixture.public_armored));
        ta::only_status(&plain.signatures, GfrSignatureStatus::Valid);
        let critical = verify_detached(AUTHZ_DATA, &sign_with(true), Some(&fixture.public_armored));
        assert!(!critical.is_verified);
        ta::only_status(&critical.signatures, GfrSignatureStatus::BadSignature);

        // Round four: the same holds for every other subpacket GF parses but
        // does not act on for a document signature.
        for (what, data) in [
            (
                "experimental 101",
                SubpacketData::Experimental(101, vec![1u8].into()),
            ),
            (
                "policy URI",
                SubpacketData::PolicyURI("https://example.test/p".into()),
            ),
            (
                "regular expression",
                SubpacketData::RegularExpression("<[^>]+>".into()),
            ),
            ("trust signature", SubpacketData::TrustSignature(1, 120)),
        ] {
            let mut cfg =
                SignatureConfig::from_key(&mut rand::rng(), primary, SignatureType::Binary)
                    .unwrap();
            cfg.hashed_subpackets = vec![
                Subpacket::regular(SubpacketData::SignatureCreationTime(Timestamp::now())).unwrap(),
                Subpacket::regular(SubpacketData::IssuerFingerprint(primary.fingerprint()))
                    .unwrap(),
                Subpacket::critical(data).unwrap(),
            ];
            let sig = cfg.sign(primary, &Password::empty(), AUTHZ_DATA).unwrap();
            let bytes = pgp::ser::Serialize::to_bytes(&pgp::packet::Packet::from(sig)).unwrap();
            let res = verify_detached(AUTHZ_DATA, &bytes, Some(&fixture.public_armored));
            assert!(!res.is_verified, "critical {what}");
        }
    }

    #[test]
    fn a_damaged_armor_block_does_not_hide_the_next_one() {
        // INV-ALL: of several armor blocks, one that does not decode must not
        // contribute partial bytes that swallow the valid block after it.
        let fixture = &keys::V4_SIGN;
        let sign = || {
            crate::crypto::sign_internal(
                0,
                "",
                AUTHZ_DATA,
                &[&fixture.secret_armored],
                None,
                GfrSignMode::Detached,
                true,
            )
            .unwrap()
            .data
        };
        let damaged = String::from_utf8(sign()).unwrap();
        let lines: Vec<&str> = damaged.lines().collect();
        let body = lines
            .iter()
            .position(|l| l.is_empty())
            .expect("a blank line before the base64")
            + 1;
        // Drop the second base64 line: the block still has BEGIN and END
        // lines but no longer decodes to whole packets.
        let mut cut: Vec<&str> = lines.clone();
        cut.remove(body + 1);
        let mut file = cut.join("\n").into_bytes();
        file.extend_from_slice(b"\n");
        file.extend_from_slice(&sign());
        let res = verify_detached(AUTHZ_DATA, &file, Some(&fixture.public_armored));
        assert!(res.is_verified, "the intact block's signature is lost");
        assert!(
            res.signatures
                .iter()
                .any(|s| s.status == GfrSignatureStatus::Valid)
        );
    }

    #[test]
    fn a_certification_replayed_as_a_document_signature_is_never_valid() {
        // RFC 9580 §5.2.1: a document signature is type 0x00 or 0x01. A
        // genuine certification (0x13) presented as a detached signature over
        // the exact bytes it hashes must not make the keyholder appear to
        // have signed them. (rPGP refuses to hash data for certification
        // types; this pins that GF reports it as bad, not as Valid.)
        let fixture = &keys::V4_SIGN;
        let (data, cert_sig) = v4_certification_input(fixture);
        assert_eq!(cert_sig.typ(), Some(SignatureType::CertPositive));
        let user = &fixture.secret.details.users[0];
        assert!(
            cert_sig
                .verify_certification(
                    fixture.secret.primary_key.public_key(),
                    pgp::types::Tag::UserId,
                    &user.id
                )
                .is_ok(),
            "precondition: a genuine certification"
        );
        let packet = pgp::ser::Serialize::to_bytes(&pgp::packet::Packet::from(cert_sig)).unwrap();
        let res = verify_detached(&data, &packet, Some(&fixture.public_armored));
        assert!(!res.is_verified);
        assert_eq!(res.signatures.len(), 1);
        assert_eq!(res.signatures[0].status, GfrSignatureStatus::BadSignature);
    }

    /// A genuine v4 signature of type `typ` by `fixture`'s primary key, made
    /// over just one octet of the document, the way rPGP before 0.21.1
    /// hashed Standalone (0x02) and Timestamp (0x40) signatures.
    fn non_document_signature(fixture: &keys::Fixture, typ: SignatureType, first: u8) -> Signature {
        use pgp::types::{KeyDetails, SigningKey};
        let primary = &fixture.secret.primary_key;
        let mut cfg = SignatureConfig::v4(typ, primary.algorithm(), primary.hash_alg());
        cfg.hashed_subpackets = vec![
            Subpacket::regular(SubpacketData::SignatureCreationTime(Timestamp::now())).unwrap(),
            Subpacket::regular(SubpacketData::IssuerFingerprint(primary.fingerprint())).unwrap(),
        ];
        let mut hasher = cfg.hash_alg.new_hasher().unwrap();
        hasher.update(&[first]);
        let len = cfg.hash_signature_data(&mut hasher).unwrap();
        hasher.update(&cfg.trailer(len).unwrap());
        let digest = hasher.finalize();
        let bytes = SigningKey::sign(primary, &Password::empty(), cfg.hash_alg, &digest).unwrap();
        Signature::from_config(cfg, [digest[0], digest[1]], bytes).unwrap()
    }

    #[test]
    fn only_binary_and_text_signatures_can_vouch_for_a_document() {
        // RFC 9580 §5.2.1: 0x00 and 0x01 are the signatures "of a document".
        // A standalone (0x02) or timestamp (0x40) signature does not cover
        // the document at all. Before 0.21.1, rPGP's `Signature::verify`
        // hashed only the first octet of the data for them: one such
        // signature would "verify" every file that starts with the same
        // byte. rPGP now rejects them too; GF's own gate stays regardless.
        let fixture = &keys::V4_SIGN;
        let document = b"Pay the bearer 1000 EUR\n";
        for typ in [SignatureType::Standalone, SignatureType::Timestamp] {
            let sig = non_document_signature(fixture, typ, document[0]);
            assert!(
                sig.verify(fixture.secret.primary_key.public_key(), &document[..])
                    .is_err(),
                "rPGP rejects the {typ:?} signature over the document"
            );
            let packet = pgp::ser::Serialize::to_bytes(&pgp::packet::Packet::from(sig)).unwrap();
            let res = verify_detached(document, &packet, Some(&fixture.public_armored));
            assert!(!res.is_verified, "{typ:?}");
            assert_eq!(
                res.signatures[0].status,
                GfrSignatureStatus::BadSignature,
                "{typ:?}"
            );

            // The streaming path for large files applies the same gate.
            cb::set_pubkey_answer(&fixture.public_armored);
            let streamed = crate::crypto::verify_detached_stream_internal(
                0,
                std::io::Cursor::new(document.to_vec()),
                &packet,
                Some(cb::pubkey_fetch),
                std::ptr::null_mut(),
            )
            .expect("stream verify returns a result");
            assert!(!streamed.is_verified, "{typ:?} (stream)");
            assert_eq!(
                streamed.signatures[0].status,
                GfrSignatureStatus::BadSignature,
                "{typ:?} (stream)"
            );
        }
    }

    #[test]
    fn a_pq_signature_over_a_digest_under_256_bits_is_never_valid() {
        // RFC 9980 §5.3.1, §6.2.1: "A verifying implementation MUST reject any
        // ... signature that uses a hash algorithm with a smaller digest size"
        // than 256 bits. rPGP enforces this in every `verify*` entry point
        // (delegated); this pins that GF passes the rejection through. rPGP
        // also refuses to *make* such a signature, so it is assembled here
        // the way `SignatureHasher::sign` would, minus that check.
        use crate::types::{GfrKeyAlgo, GfrOpenPGPKeyVersion};
        use pgp::crypto::hash::HashAlgorithm;
        use pgp::types::{KeyDetails, SigningKey};

        let key = keys::generate(
            "PQ Signer <pq-sign@example.test>",
            &keys::cfg(
                GfrKeyAlgo::MLDSA65ED25519,
                true,
                false,
                GfrOpenPGPKeyVersion::V6,
            ),
            &[],
        );
        let cert = SignedPublicKey::from(key.clone())
            .to_armored_string(crate::utils::armor_opts())
            .unwrap();
        let primary = &key.primary_key;
        // SHA2-224 and SHA2-256 both take a 16-octet v6 salt (RFC 9580 Table 23).
        for (hash, valid) in [
            (HashAlgorithm::Sha224, false),
            (HashAlgorithm::Sha256, true),
        ] {
            let salt = vec![0x5a; 16];
            let mut cfg = SignatureConfig::v6_with_salt(
                SignatureType::Binary,
                primary.algorithm(),
                hash,
                salt.clone(),
            );
            cfg.hashed_subpackets = vec![
                Subpacket::regular(SubpacketData::SignatureCreationTime(Timestamp::now())).unwrap(),
                Subpacket::regular(SubpacketData::IssuerFingerprint(primary.fingerprint()))
                    .unwrap(),
            ];
            let mut hasher = hash.new_hasher().unwrap();
            hasher.update(&salt);
            hasher.update(AUTHZ_DATA);
            let len = cfg.hash_signature_data(&mut hasher).unwrap();
            hasher.update(&cfg.trailer(len).unwrap());
            let digest = hasher.finalize();
            let bytes = SigningKey::sign(primary, &Password::empty(), hash, &digest).unwrap();
            let sig = Signature::from_config(cfg, [digest[0], digest[1]], bytes).unwrap();

            let packet = pgp::ser::Serialize::to_bytes(&pgp::packet::Packet::from(sig)).unwrap();
            let res = verify_detached(AUTHZ_DATA, &packet, Some(&cert));
            assert_eq!(res.is_verified, valid, "{hash:?}");
            if !valid {
                ta::only_status(&res.signatures, GfrSignatureStatus::BadSignature);
            }
        }
    }

    #[test]
    fn an_ecdsa_signature_over_a_hash_shorter_than_its_curve_is_never_valid() {
        // RFC 9580 §5.2.3.2: an ECDSA signature's hash is at least as large
        // as the curve's field. rPGP checks this itself since 0.23 (before, it
        // compared octets with bits and never refused); GF's gate
        // (`ecdsa_hash_too_short`) refuses it too, so a P-384 signature over
        // SHA2-256 stays invalid either way. Assembled here the way
        // `SignatureHasher::sign` would.
        use crate::types::{GfrKeyAlgo, GfrOpenPGPKeyVersion};
        use pgp::crypto::hash::HashAlgorithm;
        use pgp::types::{KeyDetails, SigningKey};

        let key = keys::generate(
            "P384 Signer <p384-sign@example.test>",
            &keys::cfg(GfrKeyAlgo::NISTP384, true, false, GfrOpenPGPKeyVersion::V4),
            &[],
        );
        let cert = SignedPublicKey::from(key.clone())
            .to_armored_string(crate::utils::armor_opts())
            .unwrap();
        let primary = &key.primary_key;
        for (hash, valid) in [
            (HashAlgorithm::Sha256, false),
            (HashAlgorithm::Sha384, true),
            (HashAlgorithm::Sha512, true),
        ] {
            let mut cfg = SignatureConfig::v4(SignatureType::Binary, primary.algorithm(), hash);
            cfg.hashed_subpackets = vec![
                Subpacket::regular(SubpacketData::SignatureCreationTime(Timestamp::now())).unwrap(),
                Subpacket::regular(SubpacketData::IssuerFingerprint(primary.fingerprint()))
                    .unwrap(),
            ];
            let mut hasher = hash.new_hasher().unwrap();
            hasher.update(AUTHZ_DATA);
            let len = cfg.hash_signature_data(&mut hasher).unwrap();
            hasher.update(&cfg.trailer(len).unwrap());
            let digest = hasher.finalize();
            // rPGP refuses to sign a digest shorter than the curve. ECDSA
            // reads a short digest as the number it spells (zeros in front),
            // so the same digest padded to SHA2-384's size is signed instead.
            let mut padded = vec![0u8; 48usize.saturating_sub(digest.len())];
            padded.extend_from_slice(&digest);
            let bytes = SigningKey::sign(
                primary,
                &Password::empty(),
                if hash == HashAlgorithm::Sha256 {
                    HashAlgorithm::Sha384
                } else {
                    hash
                },
                &padded,
            )
            .unwrap();
            let sig = Signature::from_config(cfg, [digest[0], digest[1]], bytes).unwrap();
            assert_eq!(
                sig.verify(primary.public_key(), AUTHZ_DATA).is_ok(),
                valid,
                "{hash:?}: rPGP's own verdict"
            );

            let packet = pgp::ser::Serialize::to_bytes(&pgp::packet::Packet::from(sig)).unwrap();
            let res = verify_detached(AUTHZ_DATA, &packet, Some(&cert));
            assert_eq!(res.is_verified, valid, "{hash:?}");
            if !valid {
                ta::only_status(&res.signatures, GfrSignatureStatus::BadSignature);
            }

            // The streaming path for large files applies the same gate.
            cb::set_pubkey_answer(&cert);
            let streamed = crate::crypto::verify_detached_stream_internal(
                0,
                std::io::Cursor::new(AUTHZ_DATA.to_vec()),
                &packet,
                Some(cb::pubkey_fetch),
                std::ptr::null_mut(),
            )
            .expect("stream verify returns a result");
            assert_eq!(streamed.is_verified, valid, "{hash:?} (stream)");
        }
    }

    #[test]
    fn a_signature_enclosing_a_signed_message_is_neither_good_nor_bad() {
        // RFC 9580 §5.4: a one-pass signature whose nested octet is 1, with
        // another one-pass signature after it, encloses a signed message (as
        // Sequoia notarizes one). RFC 9580 does not say what it is computed
        // over, so GF checks it neither as good nor as bad
        // (`encloses_signed_message`); the signature it encloses still counts.
        let fixture = &keys::V4_SIGN;
        let signers = [fixture.secret_armored.as_str(); 2];
        let signed = crate::crypto::sign_internal(
            0,
            "",
            AUTHZ_DATA,
            &signers,
            None,
            GfrSignMode::Inline,
            false,
        )
        .expect("sign")
        .data;
        let statuses = |message: &[u8]| {
            let res = verify_mode(
                &[],
                message,
                GfrSignMode::Inline,
                Some(&fixture.public_armored),
            )
            .expect("verify");
            assert_eq!(res.data, AUTHZ_DATA);
            res.signatures.iter().map(|s| s.status).collect::<Vec<_>>()
        };
        assert_eq!(
            statuses(&signed),
            [GfrSignatureStatus::Valid, GfrSignatureStatus::Valid],
            "precondition: two one-pass signatures over the same data"
        );

        // The first packet is the first one-pass signature: a new-format
        // header (tag 4) and a 13-octet v3 body ending in the nested octet.
        assert_eq!(&signed[..2], &[0xc4, 13]);
        assert_eq!(signed[14], 0, "another one-pass signature follows");
        let mut notarizing = signed.clone();
        notarizing[14] = 1;
        assert_eq!(
            statuses(&notarizing),
            [GfrSignatureStatus::UnknownError, GfrSignatureStatus::Valid]
        );
    }

    /// The creation time of `fixture`'s primary key.
    fn created_of(fixture: &keys::Fixture) -> u32 {
        fixture.secret.primary_key.created_at().as_secs()
    }

    // The revocation and expiry tests below date everything in the past, on a
    // key created a day ago: a signature dated in the future is refused on
    // its own (see `a_signature_from_the_future_is_refused`).

    #[test]
    fn a_signature_made_after_the_key_expired_is_key_expired() {
        // V4_DAY_OLD_EXPIRED expired an hour after its creation, a day ago.
        let fixture = &keys::V4_DAY_OLD_EXPIRED;
        let sig = primary_detached_at(fixture, created_of(fixture) + 7200);
        let res = verify_detached(AUTHZ_DATA, &sig, Some(&fixture.public_armored));
        assert!(!res.is_verified);
        assert_eq!(res.signatures[0].status, GfrSignatureStatus::KeyExpired);
    }

    #[test]
    fn a_signature_made_before_the_key_expired_is_valid_but_flagged() {
        let fixture = &keys::V4_DAY_OLD_EXPIRED;
        let sig = primary_detached_at(fixture, created_of(fixture) + 1800);
        let res = verify_detached(AUTHZ_DATA, &sig, Some(&fixture.public_armored));
        assert!(res.is_verified);
        assert_eq!(
            res.signatures[0].status,
            GfrSignatureStatus::KeyExpiredSince
        );
    }

    #[test]
    fn a_signature_made_before_a_superseded_revocation_stays_valid() {
        // §5.2.3.31: "if it was merely superseded or retired, old signatures
        // are still valid."
        let fixture = &keys::V4_DAY_OLD;
        let created = created_of(fixture);
        let cert = revoked_cert(
            fixture,
            pgp::packet::RevocationCode::KeySuperseded,
            created + 3600,
        );
        let sig = primary_detached_at(fixture, created + 1800);
        let res = verify_detached(AUTHZ_DATA, &sig, Some(&cert));
        assert!(res.is_verified);
        // Revoked since, which is reported as GnuPG reports REVKEYSIG.
        assert_eq!(
            res.signatures[0].status,
            GfrSignatureStatus::KeyRevokedSince
        );
    }

    #[test]
    fn a_signature_made_after_a_retired_revocation_is_key_revoked() {
        let fixture = &keys::V4_DAY_OLD;
        let created = created_of(fixture);
        let cert = revoked_cert(
            fixture,
            pgp::packet::RevocationCode::KeyRetired,
            created + 3600,
        );
        let sig = primary_detached_at(fixture, created + 7200);
        let res = verify_detached(AUTHZ_DATA, &sig, Some(&cert));
        assert!(!res.is_verified);
        assert_eq!(res.signatures[0].status, GfrSignatureStatus::KeyRevoked);
    }

    #[test]
    fn a_compromised_revocation_invalidates_even_older_signatures() {
        // §5.2.3.31: "If a key has been revoked because of a compromise, all
        // signatures created by that key are suspect."
        let fixture = &keys::V4_DAY_OLD;
        let created = created_of(fixture);
        let cert = revoked_cert(
            fixture,
            pgp::packet::RevocationCode::KeyCompromised,
            created + 3600,
        );
        let sig = primary_detached_at(fixture, created + 1800);
        let res = verify_detached(AUTHZ_DATA, &sig, Some(&cert));
        assert!(!res.is_verified);
        assert_eq!(res.signatures[0].status, GfrSignatureStatus::KeyRevoked);
    }

    #[test]
    fn a_revocation_without_a_reason_is_treated_as_hard() {
        let fixture = &keys::V4_DAY_OLD;
        let created = created_of(fixture);
        let cert = revoked_cert(
            fixture,
            pgp::packet::RevocationCode::NoReason,
            created + 3600,
        );
        let sig = primary_detached_at(fixture, created + 1800);
        let res = verify_detached(AUTHZ_DATA, &sig, Some(&cert));
        assert_eq!(res.signatures[0].status, GfrSignatureStatus::KeyRevoked);
    }

    #[test]
    fn a_signature_from_the_future_is_refused() {
        // Dated past the clock-skew allowance: refused, as GnuPG refuses it.
        let fixture = &keys::V4_SIGN;
        let ahead = crate::crypto::CLOCK_SKEW_TOLERANCE_SECS as u32 + 3600;
        let sig = primary_detached_at(fixture, now_secs() + ahead);
        let res = verify_detached(AUTHZ_DATA, &sig, Some(&fixture.public_armored));
        assert!(!res.is_verified);
        assert_eq!(res.signatures[0].status, GfrSignatureStatus::FromTheFuture);
    }

    #[test]
    fn a_signature_a_little_ahead_of_the_clock_is_valid() {
        // Within the allowance: a signer's clock may run a little fast.
        let fixture = &keys::V4_SIGN;
        let sig = primary_detached_at(fixture, now_secs() + 60);
        let res = verify_detached(AUTHZ_DATA, &sig, Some(&fixture.public_armored));
        assert!(res.is_verified);
        assert_eq!(res.signatures[0].status, GfrSignatureStatus::Valid);
    }

    #[test]
    fn a_future_signature_on_a_revoked_key_is_still_revoked() {
        // A date in the future must not outlive a revocation: the key's own
        // verdict comes first.
        let fixture = &keys::V4_DAY_OLD;
        let created = created_of(fixture);
        let cert = revoked_cert(
            fixture,
            pgp::packet::RevocationCode::KeyRetired,
            created + 3600,
        );
        let sig = primary_detached_at(fixture, now_secs() + 10 * keys::DAY);
        let res = verify_detached(AUTHZ_DATA, &sig, Some(&cert));
        assert!(!res.is_verified);
        assert_eq!(res.signatures[0].status, GfrSignatureStatus::KeyRevoked);
    }

    #[test]
    fn a_signature_claiming_to_predate_its_key_is_not_authorized() {
        let fixture = &keys::V4_SIGN;
        let created = fixture.secret.primary_key.created_at().as_secs();
        let sig = primary_detached_at(fixture, created - 1);
        let res = verify_detached(AUTHZ_DATA, &sig, Some(&fixture.public_armored));
        assert_eq!(
            res.signatures[0].status,
            GfrSignatureStatus::KeyNotAuthorized
        );
    }

    #[test]
    fn a_signature_from_an_rsa_key_under_2048_bits_is_not_authorized() {
        // RFC 9580 §12.4: "MUST NOT ... verify using RSA keys of a size less
        // than 2048 bits."
        let fixture = &keys::V4_RSA1024;
        let sig = primary_detached_at(fixture, now_secs());
        let res = verify_detached(AUTHZ_DATA, &sig, Some(&fixture.public_armored));
        assert!(!res.is_verified);
        assert_eq!(
            res.signatures[0].status,
            GfrSignatureStatus::KeyNotAuthorized
        );
    }

    #[test]
    fn a_signature_from_a_dsa_key_is_not_authorized() {
        // RFC 9580 §12.5: "An implementation MUST NOT sign or verify using
        // DSA keys."
        let fixture = &keys::V4_DSA2048;
        let sig = primary_detached_at(fixture, now_secs());
        let packet = crate::crypto::parse_all_signature_packets(&sig)
            .pop()
            .unwrap();
        assert!(
            packet
                .verify(fixture.secret.primary_key.public_key(), AUTHZ_DATA)
                .is_ok(),
            "precondition: the DSA signature is mathematically valid"
        );
        let res = verify_detached(AUTHZ_DATA, &sig, Some(&fixture.public_armored));
        assert!(!res.is_verified);
        ta::only_status(&res.signatures, GfrSignatureStatus::KeyNotAuthorized);
    }

    #[test]
    fn a_dsa_key_may_not_sign() {
        let res = crate::crypto::sign_internal(
            0,
            "",
            AUTHZ_DATA,
            &[&keys::V4_DSA2048.secret_armored],
            None,
            GfrSignMode::Detached,
            false,
        );
        assert_eq!(res.err(), Some(GfrStatus::ErrorUnusableKey));
    }

    #[test]
    fn an_rsa_key_under_2048_bits_may_not_sign() {
        let res = crate::crypto::sign_internal(
            0,
            "",
            AUTHZ_DATA,
            &[&keys::V4_RSA1024.secret_armored],
            None,
            GfrSignMode::Detached,
            false,
        );
        assert_eq!(res.err(), Some(GfrStatus::ErrorUnusableKey));
    }

    #[test]
    fn a_correctly_rebound_signing_subkey_still_verifies() {
        // Control for the helpers below: binding + sign flag + back-signature.
        let fixture = &keys::V4_SIGN;
        let (sig, _) = sign_with_subkey(fixture);
        let cert = rebound_cert(fixture, sign_flags(), true);
        let res = verify_detached(AUTHZ_DATA, &sig, Some(&cert));
        assert!(res.is_verified);
    }

    #[test]
    fn a_signing_subkey_without_a_back_signature_is_not_authorized() {
        let fixture = &keys::V4_SIGN;
        let (sig, _) = sign_with_subkey(fixture);
        let cert = rebound_cert(fixture, sign_flags(), false);
        let res = verify_detached(AUTHZ_DATA, &sig, Some(&cert));
        assert!(!res.is_verified);
        assert_eq!(
            res.signatures[0].status,
            GfrSignatureStatus::KeyNotAuthorized
        );
    }

    #[test]
    fn a_subkey_bound_without_the_sign_flag_is_not_authorized() {
        let fixture = &keys::V4_SIGN;
        let (sig, _) = sign_with_subkey(fixture);
        let mut flags = KeyFlags::default();
        flags.set_encrypt_comms(true);
        let cert = rebound_cert(fixture, flags, true);
        let res = verify_detached(AUTHZ_DATA, &sig, Some(&cert));
        assert!(!res.is_verified);
        assert_eq!(
            res.signatures[0].status,
            GfrSignatureStatus::KeyNotAuthorized
        );
    }

    #[test]
    fn a_foreign_subkey_grafted_onto_a_cert_is_not_authorized() {
        // An attacker appends their own signing subkey (with its original,
        // foreign binding) to a victim's certificate.
        let attacker = &keys::V4_SIGN;
        let (sig, _) = sign_with_subkey(attacker);

        let mut victim = SignedPublicKey::from_string(&keys::V4_PRIMARY_ONLY.public_armored)
            .unwrap()
            .0;
        let stolen = SignedPublicKey::from_string(&attacker.public_armored)
            .unwrap()
            .0
            .public_subkeys
            .into_iter()
            .find(|s| s.key.fingerprint().to_string().to_uppercase() == attacker.sign_subkey_fpr())
            .unwrap();
        victim.public_subkeys.push(stolen);
        let victim = victim
            .to_armored_string(crate::utils::armor_opts())
            .unwrap();

        let res = verify_detached(AUTHZ_DATA, &sig, Some(&victim));
        assert!(!res.is_verified);
        assert_eq!(
            res.signatures[0].status,
            GfrSignatureStatus::KeyNotAuthorized
        );
    }

    #[test]
    fn a_grafted_subkey_with_no_binding_at_all_is_not_valid() {
        // §10.1.1: every subkey MUST be followed by a binding signature. An
        // unbound one must never make a signature valid; which non-valid
        // status it gets is pinned by the deferred test below.
        let attacker = &keys::V4_SIGN;
        let (sig, _) = sign_with_subkey(attacker);

        let mut victim = SignedPublicKey::from_string(&keys::V4_PRIMARY_ONLY.public_armored)
            .unwrap()
            .0;
        let mut stolen = SignedPublicKey::from_string(&attacker.public_armored)
            .unwrap()
            .0
            .public_subkeys
            .into_iter()
            .find(|s| s.key.fingerprint().to_string().to_uppercase() == attacker.sign_subkey_fpr())
            .unwrap();
        stolen.signatures.clear();
        victim.public_subkeys.push(stolen);
        let victim = victim
            .to_armored_string(crate::utils::armor_opts())
            .unwrap();

        let res = verify_detached(AUTHZ_DATA, &sig, Some(&victim));
        assert!(!res.is_verified);
        ta::none_valid(&res.signatures);
        assert_eq!(res.signatures.len(), 1);
    }

    #[test]
    fn a_grafted_subkey_with_no_binding_at_all_is_not_part_of_the_certificate() {
        // A subkey with no signature at all is dropped by rPGP's parser, so
        // the signer is simply not in the victim's certificate: NoKey (an
        // unknown signer), never Valid. A subkey with a *foreign* binding
        // stays in the certificate and gets KeyNotAuthorized instead.
        let attacker = &keys::V4_SIGN;
        let (sig, _) = sign_with_subkey(attacker);

        let mut victim = SignedPublicKey::from_string(&keys::V4_PRIMARY_ONLY.public_armored)
            .unwrap()
            .0;
        let mut stolen = SignedPublicKey::from_string(&attacker.public_armored)
            .unwrap()
            .0
            .public_subkeys
            .into_iter()
            .find(|s| s.key.fingerprint().to_string().to_uppercase() == attacker.sign_subkey_fpr())
            .unwrap();
        stolen.signatures.clear();
        victim.public_subkeys.push(stolen);
        let victim = victim
            .to_armored_string(crate::utils::armor_opts())
            .unwrap();
        assert!(
            SignedPublicKey::from_string(&victim)
                .unwrap()
                .0
                .public_subkeys
                .is_empty(),
            "precondition: the unbound subkey does not survive parsing"
        );

        let res = verify_detached(AUTHZ_DATA, &sig, Some(&victim));
        assert!(!res.is_verified);
        ta::only_status(&res.signatures, GfrSignatureStatus::NoKey);
    }

    // -- documented gaps -------------------------------------------------------

    #[test]
    #[ignore = "DEFERRED: designated-revoker revocations (RFC 9580 §5.2.3.23) are not \
                honoured; only self-revocations are. This test encodes the desired \
                behaviour so it flips green when third-party revocation lands."]
    fn deferred_a_designated_revoker_revocation_is_honoured() {
        // Encodes the target behaviour so this flips green the day
        // third-party revocation lands. Run with:
        //   cargo test -- --ignored deferred_
        // Its body used to be a bare panic, so it could never pass.
        use pgp::types::{RevocationKey, RevocationKeyClass};
        let victim = &keys::V4_DAY_OLD;
        let revoker = &keys::V4_PRIMARY_ONLY.secret.primary_key;
        let created = victim.secret.primary_key.created_at().as_secs();
        let mut sk = victim.secret.clone();
        let primary = &sk.primary_key;

        // The victim names the revoker in its self-certification.
        let mut cfg =
            SignatureConfig::from_key(&mut rand::rng(), primary, SignatureType::CertPositive)
                .unwrap();
        let mut flags = KeyFlags::default();
        flags.set_sign(true);
        flags.set_certify(true);
        cfg.hashed_subpackets = vec![
            Subpacket::regular(SubpacketData::SignatureCreationTime(Timestamp::from_secs(
                created,
            )))
            .unwrap(),
            Subpacket::regular(SubpacketData::IssuerFingerprint(primary.fingerprint())).unwrap(),
            Subpacket::regular(SubpacketData::KeyFlags(flags)).unwrap(),
            Subpacket::regular(SubpacketData::RevocationKey(RevocationKey::new(
                RevocationKeyClass::Default,
                revoker.algorithm(),
                revoker.fingerprint().as_bytes(),
            )))
            .unwrap(),
        ];
        let uid_sig = cfg
            .sign_certification(
                primary,
                primary.public_key(),
                &Password::empty(),
                pgp::types::Tag::UserId,
                &sk.details.users[0].id,
            )
            .unwrap();
        sk.details.users[0].signatures = vec![uid_sig];

        // The revoker revokes the victim's key for a compromise.
        let mut cfg =
            SignatureConfig::from_key(&mut rand::rng(), revoker, SignatureType::KeyRevocation)
                .unwrap();
        cfg.hashed_subpackets = vec![
            Subpacket::regular(SubpacketData::SignatureCreationTime(Timestamp::from_secs(
                created + 3600,
            )))
            .unwrap(),
            Subpacket::regular(SubpacketData::IssuerFingerprint(revoker.fingerprint())).unwrap(),
            Subpacket::regular(SubpacketData::RevocationReason(
                pgp::packet::RevocationCode::KeyCompromised,
                "test".into(),
            ))
            .unwrap(),
        ];
        let revocation = cfg
            .sign_key(revoker, &Password::empty(), sk.primary_key.public_key())
            .unwrap();
        let mut cert = SignedPublicKey::from(sk.clone());
        cert.details.revocation_signatures.push(revocation);
        let cert = cert.to_armored_string(crate::utils::armor_opts()).unwrap();

        let fixture = keys::Fixture {
            secret: sk,
            secret_armored: String::new(),
            public_armored: cert.clone(),
            primary_fpr: victim.primary_fpr.clone(),
            sign_subkey_fprs: Vec::new(),
            enc_subkey_fprs: Vec::new(),
        };
        let sig = primary_detached_at(&fixture, created + 1800);
        let res = verify_detached(AUTHZ_DATA, &sig, Some(&cert));
        assert!(
            !res.is_verified,
            "the designated revoker's revocation counts"
        );
        assert_eq!(res.signatures[0].status, GfrSignatureStatus::KeyRevoked);
    }

    /// Reads `data`, then fails: a file on a failing disk.
    struct FailingReader {
        data: std::io::Cursor<Vec<u8>>,
    }

    impl std::io::Read for FailingReader {
        fn read(&mut self, buf: &mut [u8]) -> std::io::Result<usize> {
            let n = self.data.read(buf)?;
            if n == 0 {
                return Err(std::io::Error::other("the disk failed"));
            }
            Ok(n)
        }
    }

    impl std::io::Seek for FailingReader {
        fn seek(&mut self, pos: std::io::SeekFrom) -> std::io::Result<u64> {
            self.data.seek(pos)
        }
    }

    #[test]
    fn a_read_failure_during_a_stream_verification_is_an_io_error() {
        // A signature over data that could not be read was reported as bad,
        // so a genuine signature read as forged.
        let fixture = &keys::V4_SIGN;
        let sig = primary_detached_at(fixture, now_secs());
        cb::set_pubkey_answer(&fixture.public_armored);
        let res = crate::crypto::verify_detached_stream_internal(
            0,
            FailingReader {
                data: std::io::Cursor::new(AUTHZ_DATA.to_vec()),
            },
            &sig,
            Some(cb::pubkey_fetch),
            std::ptr::null_mut(),
        );
        assert_eq!(res.err(), Some(GfrStatus::ErrorIo));

        // Read whole, the same signature verifies.
        let res = crate::crypto::verify_detached_stream_internal(
            0,
            std::io::Cursor::new(AUTHZ_DATA.to_vec()),
            &sig,
            Some(cb::pubkey_fetch),
            std::ptr::null_mut(),
        )
        .expect("verifies");
        assert!(res.is_verified);
    }

    /// Counts the bytes read through it.
    struct CountingReader {
        data: std::io::Cursor<Vec<u8>>,
        read: std::sync::Arc<std::sync::atomic::AtomicUsize>,
    }

    impl std::io::Read for CountingReader {
        fn read(&mut self, buf: &mut [u8]) -> std::io::Result<usize> {
            let n = self.data.read(buf)?;
            self.read.fetch_add(n, std::sync::atomic::Ordering::Relaxed);
            Ok(n)
        }
    }

    impl std::io::Seek for CountingReader {
        fn seek(&mut self, pos: std::io::SeekFrom) -> std::io::Result<u64> {
            self.data.seek(pos)
        }
    }

    #[test]
    fn a_good_signature_over_a_stream_hashes_it_once() {
        // Whether the key is still good now was asked by verifying the
        // signature again: every valid signature over a file read it twice.
        let fixture = &keys::V4_SIGN;
        let (by_subkey, _) = sign_with_subkey(fixture);
        for sig in [primary_detached_at(fixture, now_secs()), by_subkey] {
            cb::set_pubkey_answer(&fixture.public_armored);
            let read = std::sync::Arc::new(std::sync::atomic::AtomicUsize::new(0));
            let res = crate::crypto::verify_detached_stream_internal(
                0,
                CountingReader {
                    data: std::io::Cursor::new(AUTHZ_DATA.to_vec()),
                    read: read.clone(),
                },
                &sig,
                Some(cb::pubkey_fetch),
                std::ptr::null_mut(),
            )
            .expect("verifies");
            assert!(res.is_verified);
            assert_eq!(res.signatures[0].status, GfrSignatureStatus::Valid);
            assert_eq!(
                read.load(std::sync::atomic::Ordering::Relaxed),
                AUTHZ_DATA.len(),
                "read once"
            );
        }
    }
}

#[cfg(test)]
mod inline_stream_tests {
    //! The inline-signature stream verifier: content, staging, armor
    //! whitespace and cancellation. Its verdicts are checked against the
    //! in-memory verifier on every inline case of `verify_tests`.

    use super::*;
    use crate::testutil::{cb, keys};

    const CONTENT: &[u8] = b"streamed content\nover two lines\n";

    fn signed(armor: bool) -> Vec<u8> {
        crate::crypto::sign_internal(
            0,
            "",
            CONTENT,
            &[&keys::V4_SIGN.secret_armored],
            None,
            GfrSignMode::Inline,
            armor,
        )
        .expect("sign")
        .data
    }

    fn staged(message: &[u8]) -> (Result<VerifyStreamResultInternal, GfrStatus>, Vec<u8>) {
        cb::set_pubkey_answer(&keys::V4_SIGN.public_armored);
        let mut out = Vec::new();
        let res = verify_inline_stream_staged_internal(
            0,
            Cursor::new(message),
            message.len() as u64,
            &mut out,
            Some(cb::pubkey_fetch),
            std::ptr::null_mut(),
        );
        (res, out)
    }

    #[test]
    fn binary_and_armored_messages_give_their_content() {
        for armor in [false, true] {
            let (res, out) = staged(&signed(armor));
            let res = res.expect("verify");
            assert!(res.is_verified, "armor {armor}");
            assert_eq!(res.signatures.len(), 1);
            assert_eq!(res.signatures[0].status, GfrSignatureStatus::Valid);
            assert_eq!(out, CONTENT, "armor {armor}");
        }
    }

    #[test]
    fn indented_armor_and_leading_blank_lines_are_read() {
        // RFC 9580 §6: whitespace inside the base64 is ignored.
        let armored = String::from_utf8(signed(true)).unwrap();
        let mut in_body = false;
        let mut pasted = String::from("\n  \r\n");
        for line in armored.lines() {
            if in_body && !line.starts_with("-----") {
                pasted.push_str(&format!("   {line} \t\r\n"));
            } else {
                pasted.push_str(line);
                pasted.push_str("\r\n");
            }
            in_body |= line.is_empty();
        }
        let (res, out) = staged(pasted.as_bytes());
        assert!(res.expect("verify").is_verified);
        assert_eq!(out, CONTENT);
    }

    #[test]
    fn a_truncated_message_puts_nothing_into_the_output() {
        let message = signed(false);
        for cut in [message.len() / 2, message.len() - 3] {
            let (res, out) = staged(&message[..cut]);
            assert!(res.is_err(), "cut at {cut}");
            assert!(out.is_empty(), "cut at {cut}: {} bytes leaked", out.len());
        }
    }

    #[test]
    fn an_encrypted_message_is_refused() {
        let encrypted = crate::crypto::encrypt_internal(
            0,
            "",
            CONTENT,
            &[&keys::V4_SIGN.public_armored],
            false,
        )
        .unwrap()
        .data;
        let (res, out) = staged(&encrypted);
        assert_eq!(res.err(), Some(GfrStatus::ErrorUnsupportedFeature));
        assert!(out.is_empty());
    }

    #[test]
    fn cancellation_aborts_an_inline_verify_stream() {
        const CH: i32 = 0x0C_91;
        let message = crate::crypto::sign_internal(
            0,
            "",
            &vec![7u8; 1024 * 1024],
            &[&keys::V4_SIGN.secret_armored],
            None,
            GfrSignMode::Inline,
            false,
        )
        .unwrap()
        .data;
        cb::set_pubkey_answer(&keys::V4_SIGN.public_armored);
        crate::cancel::set_cancelled(CH, true);
        let mut out = Vec::new();
        let res = verify_inline_stream_staged_internal(
            CH,
            Cursor::new(&message),
            message.len() as u64,
            &mut out,
            Some(cb::pubkey_fetch),
            std::ptr::null_mut(),
        );
        crate::cancel::set_cancelled(CH, false);
        assert_eq!(res.err(), Some(GfrStatus::ErrorCanceled));
        assert!(out.is_empty());
    }

    /// An inline-signed file past the old 1 GiB in-memory limit verifies in
    /// bounded memory, its content written as it streams by.
    #[test]
    #[ignore = "large-file tier: run with scripts/run_tests.sh --large-file-only"]
    fn large_file_inline_signed_message_verifies_in_bounded_memory() {
        use crate::testutil::{memory::PeakRss, seipd};
        const LEN: u64 = (1 << 30) + (1 << 20);
        const SEED: u64 = 0x1A26_E001;
        let dir = seipd::workdir();
        let signed_path = dir.path().join("signed.gpg");
        let out_path = dir.path().join("content.bin");

        crate::crypto::sign_stream_internal(
            0,
            "",
            seipd::Payload::new(LEN, SEED),
            std::io::BufWriter::new(File::create(&signed_path).unwrap()),
            &[&keys::V4_SIGN.secret_armored],
            None,
            GfrSignMode::Inline,
            false,
        )
        .expect("sign the large file");

        cb::set_pubkey_answer(&keys::V4_SIGN.public_armored);
        let input = File::open(&signed_path).unwrap();
        let input_len = input.metadata().unwrap().len();
        let peak = PeakRss::start();
        let res = verify_inline_stream_internal(
            0,
            input,
            input_len,
            std::io::BufWriter::new(File::create(&out_path).unwrap()),
            Some(cb::pubkey_fetch),
            std::ptr::null_mut(),
        )
        .expect("verify the large file");
        peak.assert_below(256 << 20, input_len);
        assert!(res.is_verified);
        seipd::assert_file_is_payload(&out_path, LEN, SEED);
    }
}

#[cfg(test)]
mod unsigned_content_tests {
    //! A message without a signature has no verified content: neither
    //! verifier hands its literal data back as if it were signed.

    use super::*;
    use crate::testutil::{cb, keys, packets};

    fn signed() -> Vec<u8> {
        crate::crypto::sign_internal(
            0,
            "",
            b"signed text\n",
            &[&keys::V4_SIGN.secret_armored],
            None,
            GfrSignMode::Inline,
            false,
        )
        .expect("sign")
        .data
    }

    fn streamed(message: &[u8]) -> (Result<VerifyStreamResultInternal, GfrStatus>, Vec<u8>) {
        cb::set_pubkey_answer(&keys::V4_SIGN.public_armored);
        let mut out = Vec::new();
        let res = verify_inline_stream_staged_internal(
            0,
            Cursor::new(message),
            message.len() as u64,
            &mut out,
            Some(cb::pubkey_fetch),
            std::ptr::null_mut(),
        );
        (res, out)
    }

    fn in_memory(message: &[u8]) -> Result<VerifyResultInternal, GfrStatus> {
        cb::set_pubkey_answer(&keys::V4_SIGN.public_armored);
        verify_internal(
            message,
            &[],
            GfrSignMode::Inline,
            Some(cb::pubkey_fetch),
            std::ptr::null_mut(),
        )
    }

    #[test]
    fn literal_data_alone_is_no_signed_content() {
        let literal = packets::literal(b'b', b"", 0, b"unsigned text\n");
        for message in [
            literal.clone(),
            packets::compressed_zlib(&literal),
            packets::nested_compressed(2, &literal),
        ] {
            let (res, out) = streamed(&message);
            assert_eq!(res.err(), Some(GfrStatus::ErrorNoData));
            assert!(out.is_empty(), "unsigned text was handed out");
            assert_eq!(in_memory(&message).err(), Some(GfrStatus::ErrorNoData));
        }
    }

    #[test]
    fn unsigned_text_in_front_of_a_signed_message_is_not_its_content() {
        let mut message =
            packets::nested_compressed(2, &packets::literal(b'b', b"", 0, b"unsigned text\n"));
        message.extend(signed());
        let (res, out) = streamed(&message);
        assert!(res.is_err());
        assert!(
            !out.windows(8).any(|w| w == b"unsigned"),
            "unsigned text was handed out"
        );
        assert!(in_memory(&message).is_err());
    }

    #[test]
    fn a_signed_message_still_gives_its_content() {
        let (res, out) = streamed(&signed());
        assert!(res.expect("verifies").is_verified);
        assert_eq!(out, b"signed text\n");
    }
}
