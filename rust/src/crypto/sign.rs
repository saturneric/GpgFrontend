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

use crate::utils::{armor_opts_for, is_v4_era, password_from_zeroizing_bytes};

use pgp::{
    packet::{SignatureConfig, SignatureType, Subpacket, SubpacketData},
    types::{KeyDetails, KeyVersion, SigningKey, Timestamp},
};

use super::cleartext;
use super::*;

/// Sign a stream or buffer with one or more secret keys.
///
/// The three modes have different buffering requirements:
/// - **Inline** — true streaming; the builder consumes the input reader directly
///   and can sign multiple keys in a single pass.
/// - **ClearText** — streaming a line at a time; every key's hasher is fed the
///   trimmed CRLF form of each line while its dash-escaped form is written.
/// - **Detached** — true streaming; every key's hasher is fed in one pass and
///   their signature packets are concatenated.
///
/// `name` only names the operation in the log: rPGP writes an empty file name
/// into an Inline message's literal packet whatever it is given, as RFC 9580
/// §5.9 recommends.
///
/// A clear-text signature goes through an anonymous file
/// ([`ClearTextStage::TempFile`]): a refusal leaves `output_stream` as it was.
/// The engine's own callers use [`sign_stream_text_internal`], which says
/// where the output goes.
#[cfg(test)]
#[allow(clippy::too_many_arguments)]
pub fn sign_stream_internal<R, W>(
    channel: i32,
    name: &str,
    input_stream: R,
    output_stream: W,
    secret_key_blocks: &[&str],
    fetch_cb: Option<GfrPasswordFetchCb>,
    mode: GfrSignMode,
    ascii_armor: bool,
) -> Result<SignStreamResultInternal, GfrStatus>
where
    R: Read + Send + Sync,
    W: Write + Send + Sync,
{
    sign_stream_text_internal(
        channel,
        name,
        input_stream,
        output_stream,
        secret_key_blocks,
        fetch_cb,
        mode,
        ascii_armor,
        false,
        ClearTextStage::TempFile,
    )
}

/// Where a clear-text signature is written until the message is complete.
/// Its text is refused (not UTF-8) only when a line of it is reached, after
/// the armor header and the lines before it went out.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum ClearTextStage {
    /// An anonymous file in the OS temporary directory, copied to the output
    /// once the message is complete, so a refusal leaves the output as it
    /// was: for a pipe or a terminal, which cannot take bytes back.
    TempFile,
    /// The output itself, which the caller discards when signing fails: a
    /// stage beside the destination file, or a buffer. A second copy would
    /// only write the message twice, the first time to a temporary directory
    /// that may be in RAM or small.
    Output,
}

/// [`sign_stream_internal`], with `text` asking for text signatures (0x01,
/// RFC 9580 §5.2.1.2) in Detached mode: made over the input with its line
/// ends as CRLF, they hold over the text whatever its line ends become (as
/// gpg's `--textmode`). Clear-text signatures are always text signatures;
/// Inline ones stay binary. `stage` says where a clear-text signature is
/// written until it is complete.
#[allow(clippy::too_many_arguments)]
pub fn sign_stream_text_internal<R, W>(
    channel: i32,
    name: &str,
    input_stream: R,
    output_stream: W,
    secret_key_blocks: &[&str],
    fetch_cb: Option<GfrPasswordFetchCb>,
    mode: GfrSignMode,
    ascii_armor: bool,
    text: bool,
    stage: ClearTextStage,
) -> Result<SignStreamResultInternal, GfrStatus>
where
    R: Read + Send + Sync,
    W: Write + Send + Sync,
{
    let text = text && mode == GfrSignMode::Detached;
    if secret_key_blocks.is_empty() {
        return Err(GfrStatus::ErrorInvalidInput);
    }

    // 1. Parse Keys and Extract Exact Targets
    let parsed_keys = parse_secret_signers(secret_key_blocks)?;

    // Wrap the source so a user cancel request aborts the streaming read,
    // whether the mode hands the reader to rPGP (Inline) or drains it to a
    // buffer (ClearText / Detached). A failed read or write is an I/O error,
    // as the verifiers report one.
    let failures = StreamFailures::default();
    let mut input_stream = IoFailureTrap {
        inner: crate::cancel::CancellableReader::new(channel, input_stream),
        failed: &failures.read,
    };
    let mut output_stream = IoFailureTrap {
        inner: output_stream,
        failed: &failures.write,
    };

    log::info!(
        "Parsed {} secret key blocks for signing operation '{}'",
        parsed_keys.len(),
        name
    );

    let mut rng = rand::rng();
    let mut created_signatures = Vec::new();

    // Helper closure to record successful signatures, with the creation time
    // each one carries.
    let mut record_sig = |fpr: String, pub_algo: String, created_at: u32| {
        created_signatures.push(SignatureResultInternal {
            fpr,
            status: GfrSignatureStatus::Valid,
            created_at,
            expires_at: 0,
            pub_algo,
            hash_algo: "SHA512".to_string(), // rpgp uses SHA512 by default in our builder
            sig_type: mode,
            sig_class: u8::from(mode == GfrSignMode::ClearText || text),
            sig_digest: Vec::new(),
            other_issuers: Vec::new(),
        });
    };

    let fetch_pwd_for_key = signer_password_fetcher(channel, fetch_cb, "Signing");

    // 2. Route the operation based on the selected mode
    match mode {
        // ---------------------------------------------------------
        // MODE 0: INLINE SIGNATURE (True Streaming)
        // ---------------------------------------------------------
        GfrSignMode::Inline => {
            // Hand over the stream directly to the builder for chunked processing
            let filename_bytes = name.as_bytes().to_vec();
            let mut builder = MessageBuilder::from_reader(filename_bytes, input_stream);
            let signatures = add_builder_signers(&mut builder, &parsed_keys, &fetch_pwd_for_key)?;

            // Execute the pipeline: read from input, sign chunks, write to output.
            // RFC 9580 §6.1: a CRC24 footer only when every signer is v4.
            let v4_only = parsed_keys
                .iter()
                .all(|(skey, _)| is_v4_era(skey.primary_key.version()));
            let result = if ascii_armor {
                builder.to_armored_writer(&mut rng, armor_opts_for(v4_only), &mut output_stream)
            } else {
                builder.to_writer(&mut rng, &mut output_stream)
            };

            result.map_err(|e| failures.status(channel, &e, GfrStatus::ErrorInternal))?;
            output_stream
                .flush()
                .map_err(|e| failures.status(channel, &e, GfrStatus::ErrorInternal))?;

            Ok(SignStreamResultInternal { signatures })
        }

        // ---------------------------------------------------------
        // MODE 1: CLEARTEXT SIGNATURE (Streaming, a line at a time)
        // ---------------------------------------------------------
        GfrSignMode::ClearText => {
            if parsed_keys.is_empty() {
                return Err(GfrStatus::ErrorInvalidInput);
            }
            let mut pending = prepare_signers(
                &parsed_keys,
                SignatureType::Text,
                &mut rng,
                &fetch_pwd_for_key,
            )?;
            // Only the output can fail a write: a hasher takes everything.
            let write_failed = |e: std::io::Error| {
                if crate::cancel::is_cancelled(channel) {
                    return GfrStatus::ErrorCanceled;
                }
                set_last_error(&format!("cannot write the output: {e}"));
                GfrStatus::ErrorIo
            };

            // The armor header. All signatures are SHA-512; RFC 9580
            // §6.2.2.3 wants the `Hash:` header only for a v4 signature.
            let all_v6 = pending.iter().all(|p| {
                let version = match p.key {
                    SelectedKey::Primary(k) => k.version(),
                    SelectedKey::Sub(k) => k.version(),
                };
                version == KeyVersion::V6
            });
            // The text is refused (not UTF-8) only when a line of it is
            // reached, after the armor header and the lines before it went
            // out (see `ClearTextStage`).
            let mut spool = match stage {
                ClearTextStage::TempFile => Some(tempfile::tempfile().map_err(|e| {
                    set_last_error(&format!(
                        "cannot create a temporary file for the signed text: {e}"
                    ));
                    GfrStatus::ErrorIo
                })?),
                ClearTextStage::Output => None,
            };
            let sink: &mut dyn Write = match spool.as_mut() {
                Some(file) => file,
                None => &mut output_stream,
            };
            let mut output = std::io::BufWriter::new(sink);
            output
                .write_all(if all_v6 {
                    b"-----BEGIN PGP SIGNED MESSAGE-----\n\n" as &[u8]
                } else {
                    b"-----BEGIN PGP SIGNED MESSAGE-----\nHash: SHA512\n\n"
                })
                .map_err(write_failed)?;

            // The text, a line at a time: its signed form to every hasher,
            // its dash-escaped form to the output.
            let mut input = BufReader::new(input_stream);
            let mut line = Vec::new();
            loop {
                let more = cleartext::next_line(&mut input, &mut line, cleartext::MAX_LINE)
                    .map_err(|e| {
                        // A line too long to be text, or the input could not
                        // be read.
                        if e.kind() == std::io::ErrorKind::InvalidData
                            && !failures.read.load(std::sync::atomic::Ordering::Relaxed)
                        {
                            set_last_error(&e.to_string());
                            return crate::cancel::status_or_canceled(
                                channel,
                                GfrStatus::ErrorInvalidInput,
                            );
                        }
                        failures.status(channel, &e, GfrStatus::ErrorInvalidInput)
                    })?;
                if !more {
                    break;
                }
                let text = std::str::from_utf8(&line).record_err(GfrStatus::ErrorInvalidInput)?;
                let text = trim_trailing_whitespace(text);
                let written = if text.starts_with('-') || text.starts_with("From ") {
                    format!("- {text}")
                } else {
                    text
                };
                // The hashers take the line as written, read back the way a
                // verifier reads it, so what is signed cannot drift from what
                // is verified (a text signature hashes line ends as CRLF).
                let signed = cleartext::signed_form(&written);
                let ending: &[u8] = if written.ends_with('\n') {
                    b"\r\n"
                } else {
                    b""
                };
                for signer in &mut pending {
                    signer
                        .hasher
                        .write_all(signed.as_bytes())
                        .and_then(|_| signer.hasher.write_all(ending))
                        .map_err(write_failed)?;
                }
                output.write_all(written.as_bytes()).map_err(write_failed)?;
            }
            output.write_all(b"\n").map_err(write_failed)?;

            // The signatures, now that every hasher has seen the text.
            let sigs = finish_signers(pending, &mut record_sig)?;
            // RFC 9580 §6.1: a CRC24 footer only when every signature is v4.
            let opts = armor_opts_for(
                sigs.iter()
                    .all(|sig| sig.signature.version() == pgp::packet::SignatureVersion::V4),
            );
            pgp::armor::write(
                &sigs,
                pgp::armor::BlockType::Signature,
                &mut output,
                opts.headers,
                opts.include_checksum,
            )
            .map_err(|_| crate::cancel::status_or_canceled(channel, GfrStatus::ErrorArmorFailed))?;
            output.flush().map_err(write_failed)?;
            drop(output);
            if let Some(mut spool) = spool {
                spool
                    .seek(std::io::SeekFrom::Start(0))
                    .and_then(|_| std::io::copy(&mut spool, &mut output_stream))
                    .map_err(write_failed)?;
            }
            output_stream.flush().map_err(write_failed)?;

            Ok(SignStreamResultInternal {
                signatures: created_signatures,
            })
        }

        // ---------------------------------------------------------
        // MODE 2: DETACHED SIGNATURE (Streaming)
        // ---------------------------------------------------------
        GfrSignMode::Detached => {
            if parsed_keys.is_empty() {
                return Err(GfrStatus::ErrorInvalidInput);
            }

            // Every signer's key is chosen, its passphrase asked for and its
            // hasher made before the input is read, so one pass over the
            // input feeds them all, however many there are.
            let typ = if text {
                SignatureType::Text
            } else {
                SignatureType::Binary
            };
            let mut pending = prepare_signers(&parsed_keys, typ, &mut rng, &fetch_pwd_for_key)?;
            // A text signature's hasher (rPGP's `SignatureConfig::into_hasher`)
            // hashes every line end as CRLF itself.
            let mut hashers = HasherFanOut(pending.iter_mut().map(|p| &mut p.hasher).collect());
            // A hasher takes everything: only the input can fail.
            std::io::copy(&mut input_stream, &mut hashers)
                .map_err(|e| failures.status(channel, &e, GfrStatus::ErrorInternal))?;
            let all_sigs = finish_signers(pending, &mut record_sig)?;

            // One detached signature is "one or more Signature packets" (RFC
            // 9580 §10.4): armored, all of them go into a single block.
            let all_out = if ascii_armor {
                // RFC 9580 §6.1: a CRC24 footer only when every signature
                // is v4, never for v6 signatures.
                let opts = armor_opts_for(
                    all_sigs
                        .iter()
                        .all(|sig| sig.signature.version() == pgp::packet::SignatureVersion::V4),
                );
                let mut armored = Vec::new();
                pgp::armor::write(
                    &all_sigs,
                    pgp::armor::BlockType::Signature,
                    &mut armored,
                    opts.headers,
                    opts.include_checksum,
                )
                .record_err(GfrStatus::ErrorArmorFailed)?;
                armored
            } else {
                all_sigs.to_bytes().record_err(GfrStatus::ErrorInternal)?
            };

            output_stream
                .write_all(&all_out)
                .and_then(|_| output_stream.flush())
                .map_err(|e| failures.status(channel, &e, GfrStatus::ErrorInternal))?;

            Ok(SignStreamResultInternal {
                signatures: created_signatures,
            })
        }
    }
}

/// A signature being made: the key chosen for it, and the hasher its data
/// is fed to.
struct PendingSignature<'a> {
    key: SelectedKey<'a>,
    hasher: pgp::packet::SignatureHasher,
    /// The creation time hashed into the signature.
    created: u32,
    pwd: Password,
    fpr: String,
    algo_str: String,
}

/// Writes what it is given to every hasher.
struct HasherFanOut<'a>(Vec<&'a mut pgp::packet::SignatureHasher>);

impl Write for HasherFanOut<'_> {
    fn write(&mut self, buf: &[u8]) -> std::io::Result<usize> {
        for hasher in &mut self.0 {
            hasher.write_all(buf)?;
        }
        Ok(buf.len())
    }

    fn flush(&mut self) -> std::io::Result<()> {
        Ok(())
    }
}

/// A passphrase fetcher for signing keys: a locked key's passphrase is asked
/// for (or taken from the cache) under `info`, which is shown in the prompt
/// and is part of the cache key; an unlocked key needs none.
pub(super) fn signer_password_fetcher(
    channel: i32,
    fetch_cb: Option<GfrPasswordFetchCb>,
    info: &'static str,
) -> impl Fn(bool, &str) -> Result<Password, GfrStatus> {
    move |is_encrypted, fpr| {
        if is_encrypted {
            let pwd_bytes = fetch_password_with_cache(
                Some(&PASSWORD_CACHE),
                PasswordCachePolicy::Default,
                channel,
                PassphraseStateInternal {
                    fpr: fpr.to_string(),
                    info: info.to_string(),
                    retry: false,
                    ask_for_new: false,
                    should_confirm: false,
                },
                fetch_cb,
            )?;
            Ok(password_from_zeroizing_bytes(pwd_bytes))
        } else {
            debug!("Target secret key is unlocked. Bypassing password callback for signing.");
            Ok(Password::empty())
        }
    }
}

/// Add a SHA-512 signer to an Inline `builder` for every key in
/// `parsed_keys`, each passphrase checked first, and return one record per
/// signature. rPGP signs while the message is written; each signature carries
/// the creation time its record reports, taken once its key is unlocked (the
/// subpackets rPGP gives a signature by default, with that time).
pub(super) fn add_builder_signers<'a, R: Read>(
    builder: &mut MessageBuilder<'a, R>,
    parsed_keys: &'a [ParsedSigner],
    fetch_pwd: &dyn Fn(bool, &str) -> Result<Password, GfrStatus>,
) -> Result<Vec<SignatureResultInternal>, GfrStatus> {
    let mut signatures = Vec::with_capacity(parsed_keys.len());
    for (skey, target) in parsed_keys {
        with_signing_key(skey, target.as_deref(), |selected_key| {
            let fpr = selected_key.fpr();
            let algo_str = algo_to_string_simple(selected_key.algorithm());
            let pwd = fetch_pwd(selected_key.is_encrypted(), &fpr)?;
            selected_key.check_passphrase(&pwd)?;

            let created = Timestamp::now();
            let subpackets = match selected_key {
                SelectedKey::Primary(k) => builder_subpackets(k, created),
                SelectedKey::Sub(k) => builder_subpackets(k, created),
            }?;
            match selected_key {
                SelectedKey::Primary(k) => {
                    builder.sign_with_subpackets(k, pwd, HashAlgorithm::Sha512, subpackets)
                }
                SelectedKey::Sub(k) => {
                    builder.sign_with_subpackets(k, pwd, HashAlgorithm::Sha512, subpackets)
                }
            };
            signatures.push(SignatureResultInternal {
                fpr,
                status: GfrSignatureStatus::Valid,
                created_at: created.as_secs(),
                expires_at: 0,
                pub_algo: algo_str,
                hash_algo: "SHA512".to_string(),
                sig_type: GfrSignMode::Inline,
                sig_class: 0,
                sig_digest: Vec::new(),
                other_issuers: Vec::new(),
            });
            Ok(())
        })?;
    }

    if signatures.is_empty() {
        return Err(GfrStatus::ErrorInvalidInput);
    }
    Ok(signatures)
}

/// The subpackets rPGP gives an Inline signature by `key` by default (issuer
/// fingerprint and creation time hashed, for a v4 key its key ID unhashed),
/// with the creation time `created`.
fn builder_subpackets(
    key: &impl SigningKey,
    created: Timestamp,
) -> Result<pgp::composed::SubpacketConfig, GfrStatus> {
    let internal = |e: pgp::errors::Error| {
        set_last_error(&format!("cannot prepare a signature: {e}"));
        GfrStatus::ErrorInternal
    };
    let hashed = vec![
        Subpacket::regular(SubpacketData::IssuerFingerprint(key.fingerprint()))
            .map_err(internal)?,
        Subpacket::regular(SubpacketData::SignatureCreationTime(created)).map_err(internal)?,
    ];
    let mut unhashed = Vec::new();
    if key.version() <= KeyVersion::V4 {
        unhashed.push(
            Subpacket::regular(SubpacketData::IssuerKeyId(key.legacy_key_id()))
                .map_err(internal)?,
        );
    }
    Ok(pgp::composed::SubpacketConfig::UserDefined { hashed, unhashed })
}

/// Choose each signer's key, ask for its passphrase and make its hasher, all
/// before any data is read, so one pass over the data feeds every signer.
fn prepare_signers<'a, R: rand::CryptoRng + ?Sized>(
    parsed_keys: &'a [ParsedSigner],
    typ: SignatureType,
    rng: &mut R,
    fetch_pwd: &dyn Fn(bool, &str) -> Result<Password, GfrStatus>,
) -> Result<Vec<PendingSignature<'a>>, GfrStatus> {
    let mut pending = Vec::with_capacity(parsed_keys.len());
    for (skey, target) in parsed_keys {
        pending.push(with_signing_key(skey, target.as_deref(), |key| {
            let fpr = key.fpr();
            let algo_str = algo_to_string_simple(key.algorithm());
            let pwd = fetch_pwd(key.is_encrypted(), &fpr)?;
            key.check_passphrase(&pwd)?;
            let (hasher, created) = match key {
                SelectedKey::Primary(k) => signature_hasher(&mut *rng, k, typ),
                SelectedKey::Sub(k) => signature_hasher(&mut *rng, k, typ),
            }?;
            Ok(PendingSignature {
                key,
                hasher,
                created,
                pwd,
                fpr,
                algo_str,
            })
        })?);
    }
    Ok(pending)
}

/// Make the signatures whose hashers have seen all the data, recording each.
fn finish_signers(
    pending: Vec<PendingSignature<'_>>,
    record_sig: &mut dyn FnMut(String, String, u32),
) -> Result<Vec<DetachedSignature>, GfrStatus> {
    let mut sigs = Vec::with_capacity(pending.len());
    for signer in pending {
        let PendingSignature {
            key,
            hasher,
            created,
            pwd,
            fpr,
            algo_str,
        } = signer;
        let signature = match key {
            SelectedKey::Primary(k) => hasher.sign(k, &pwd),
            SelectedKey::Sub(k) => hasher.sign(k, &pwd),
        }
        .map_err(|e| {
            // The passphrase was checked already (`check_passphrase`): not a
            // passphrase problem, so it is not reported as one.
            set_last_error(&format!("signing failed for key {}: {}", fpr, e));
            GfrStatus::ErrorInternal
        })?;
        record_sig(fpr, algo_str, created);
        sigs.push(DetachedSignature::new(signature));
    }
    Ok(sigs)
}

/// A hasher for a SHA-512 signature of type `typ` by `key`, with the
/// subpackets rPGP's own signers give one: issuer fingerprint and creation
/// time hashed (in the order rPGP's detached and clear-text signers use), and
/// for a v4 key its key ID unhashed. Also the creation time it hashes.
fn signature_hasher<R: rand::CryptoRng + ?Sized>(
    rng: &mut R,
    key: &impl SigningKey,
    typ: SignatureType,
) -> Result<(pgp::packet::SignatureHasher, u32), GfrStatus> {
    let internal = |e: pgp::errors::Error| {
        set_last_error(&format!("cannot prepare a signature: {e}"));
        GfrStatus::ErrorInternal
    };
    let now = Timestamp::now();
    let created =
        Subpacket::regular(SubpacketData::SignatureCreationTime(now)).map_err(internal)?;
    let mut config = sha512_signature_config(rng, key, typ).map_err(internal)?;
    crate::utils::push_issuer(&mut config, key)?;
    if typ == SignatureType::Text {
        config.hashed_subpackets.insert(0, created);
    } else {
        config.hashed_subpackets.push(created);
    }
    Ok((config.into_hasher().map_err(internal)?, now.as_secs()))
}

/// A SHA-512 signature config for `key`. The hash is chosen before the config
/// is built because a v6 salt is sized for it (RFC 9580 §5.2.3, Table 23):
/// overriding `hash_alg` afterwards would keep the salt of the key's default
/// hash and produce a malformed signature.
fn sha512_signature_config<R: rand::CryptoRng + ?Sized>(
    rng: &mut R,
    key: &impl SigningKey,
    typ: SignatureType,
) -> pgp::errors::Result<SignatureConfig> {
    match key.version() {
        KeyVersion::V6 => SignatureConfig::v6(rng, typ, key.algorithm(), HashAlgorithm::Sha512),
        _ => Ok(SignatureConfig::v4(
            typ,
            key.algorithm(),
            HashAlgorithm::Sha512,
        )),
    }
}

#[cfg(test)]
/// Drop the `Hash:` armor headers of a cleartext signed message. rPGP always
/// writes them, but RFC 9580 §6.2.2.3 says they "SHOULD NOT be emitted
/// unless ... the cleartext signed message contains a version 4 signature
/// made using a SHA2-based digest" (for legacy verifiers). The stream signer
/// writes the header itself; this is the reference its tests compare with.
fn strip_cleartext_hash_headers(armored: &str) -> String {
    let mut lines = armored.split_inclusive('\n');
    let mut out = String::with_capacity(armored.len());
    if let Some(begin) = lines.next() {
        out.push_str(begin);
    }
    let mut in_headers = true;
    for line in lines {
        if in_headers {
            if line.trim_end_matches(['\r', '\n']).is_empty() {
                in_headers = false;
            } else if line.starts_with("Hash: ") {
                continue;
            }
        }
        out.push_str(line);
    }
    out
}

#[cfg(test)]
/// Dash-escape the cleartext lines that start with "From " (RFC 9580 §7.2:
/// "the line SHOULD be dash-escaped"), which rPGP leaves alone: a mail
/// transport may rewrite them to ">From " and break the signature. The
/// escape is removed before hashing, so the signed text is unchanged. The
/// stream signer escapes as it writes; this is the reference its tests
/// compare with.
fn dash_escape_from_lines(armored: &str) -> String {
    let mut out = String::with_capacity(armored.len());
    // 0: BEGIN line and headers, 1: cleartext body, 2: the signature block.
    let mut part = 0;
    for line in armored.split_inclusive('\n') {
        match part {
            0 if line.trim_end_matches(['\r', '\n']).is_empty() => part = 1,
            1 if line.starts_with("-----BEGIN PGP SIGNATURE-----") => part = 2,
            1 if line.starts_with("From ") => out.push_str("- "),
            _ => {}
        }
        out.push_str(line);
    }
    out
}

/// Strip spaces and tabs from the end of every line (RFC 9580 §7.1). A
/// verifier hashes the trimmed text, but rPGP's signer hashes it verbatim, so
/// untrimmed input would yield a signature nobody can verify.
///
/// A carriage return ending the unterminated last line goes too: the armor
/// writer follows the text with a line break, so a reader sees that CR as
/// part of a CRLF line ending, not as text, while the signer would hash it.
fn trim_trailing_whitespace(text: &str) -> String {
    text.split_inclusive('\n')
        .map(|line| {
            if !line.ends_with('\n') {
                return line.trim_end_matches([' ', '\t', '\r']).to_string();
            }
            let body = line.trim_end_matches(['\r', '\n']);
            let end = &line[body.len()..];
            format!("{}{}", body.trim_end_matches([' ', '\t']), end)
        })
        .collect()
}

/// Sign an in-memory buffer with one or more secret keys.
pub fn sign_internal(
    channel: i32,
    name: &str,
    data: &[u8],
    secret_key_blocks: &[&str],
    fetch_cb: Option<GfrPasswordFetchCb>,
    mode: GfrSignMode,
    ascii_armor: bool,
) -> Result<SignResultInternal, GfrStatus> {
    let mut output_data = Vec::new();
    let input_cursor = Cursor::new(data);

    // The buffer is dropped when signing fails.
    let stream_result = sign_stream_text_internal(
        channel,
        name,
        input_cursor,
        &mut output_data,
        secret_key_blocks,
        fetch_cb,
        mode,
        ascii_armor,
        false,
        ClearTextStage::Output,
    )?;

    Ok(SignResultInternal {
        data: output_data,
        signatures: stream_result.signatures,
    })
}

#[cfg(test)]
mod sign_tests {
    //! Signature production in all three modes (§5.4 inline, §7 cleartext,
    //! §10.4 detached), signer selection, and the produce-side policy the
    //! engine is responsible for: strong hashes (§9.5), matching signature
    //! versions (§10.3.2.2), and CRC24-free armor (§6.1).

    use super::*;
    use crate::testutil::{corpus, keys};

    fn sign(data: &[u8], key_block: &str, mode: GfrSignMode, armor: bool) -> SignResultInternal {
        sign_internal(0, "", data, &[key_block], None, mode, armor).expect("sign")
    }

    fn try_sign(
        data: &[u8],
        key_block: &str,
        mode: GfrSignMode,
    ) -> Result<SignResultInternal, GfrStatus> {
        sign_internal(0, "", data, &[key_block], None, mode, true)
    }

    // -- output shape per mode ------------------------------------------------

    #[test]
    fn a_detached_signature_does_not_contain_the_payload() {
        // §10.4: "detached signatures are simply one or more Signature packets
        // stored separately from the data."
        let out = sign(
            b"the payload",
            &keys::V4_SIGN.secret_armored,
            GfrSignMode::Detached,
            true,
        );
        let text = String::from_utf8_lossy(&out.data);
        assert!(text.contains("BEGIN PGP SIGNATURE"));
        assert!(!text.contains("the payload"));
    }

    #[test]
    fn a_cleartext_signature_contains_the_readable_payload() {
        // §7: the whole point of the framework is that the text stays legible.
        let out = sign(
            b"human readable line\n",
            &keys::V4_SIGN.secret_armored,
            GfrSignMode::ClearText,
            true,
        );
        let text = String::from_utf8_lossy(&out.data);
        assert!(text.contains("BEGIN PGP SIGNED MESSAGE"));
        assert!(text.contains("human readable line"));
        assert!(text.contains("BEGIN PGP SIGNATURE"));
    }

    #[test]
    fn an_inline_signature_is_a_pgp_message() {
        let out = sign(
            b"payload",
            &keys::V4_SIGN.secret_armored,
            GfrSignMode::Inline,
            true,
        );
        let text = String::from_utf8_lossy(&out.data);
        assert!(text.contains("BEGIN PGP MESSAGE"));
    }

    #[test]
    fn unarmored_output_is_binary() {
        let out = sign(
            b"payload",
            &keys::V4_SIGN.secret_armored,
            GfrSignMode::Detached,
            false,
        );
        let text = String::from_utf8_lossy(&out.data);
        assert!(!text.contains("BEGIN PGP"), "armor must be off");
        assert!(!out.data.is_empty());
    }

    #[test]
    fn armored_v4_output_carries_a_crc24_footer() {
        // RFC 9580 §6.1 interoperability exception: v4-only armor carries the
        // CRC24 footer (GnuPG 2.4); v6 armor never does (utils::crc24_policy_tests).
        for mode in [
            GfrSignMode::Detached,
            GfrSignMode::Inline,
            GfrSignMode::ClearText,
        ] {
            let out = sign(b"payload", &keys::V4_SIGN.secret_armored, mode, true);
            crate::testutil::assert::armor_has_crc24(&String::from_utf8_lossy(&out.data));
        }
    }

    #[test]
    fn a_v6_signature_carries_no_crc24_footer() {
        // The case §6.1 states as a MUST NOT.
        let out = sign(
            b"payload",
            &keys::V6_SIGN.secret_armored,
            GfrSignMode::Detached,
            true,
        );
        crate::testutil::assert::armor_has_no_crc24(&String::from_utf8_lossy(&out.data));
    }

    // -- reported signature metadata ------------------------------------------

    #[test]
    fn signing_reports_one_signature_per_key() {
        let out = sign(
            b"payload",
            &keys::V4_SIGN.secret_armored,
            GfrSignMode::Detached,
            true,
        );
        assert_eq!(out.signatures.len(), 1);
    }

    #[test]
    fn the_reported_issuer_is_the_signing_subkey() {
        // §10.1.5: good practice is a dedicated signing subkey, and that is
        // what the engine selects, so that is what must be reported.
        let out = sign(
            b"payload",
            &keys::V4_SIGN.secret_armored,
            GfrSignMode::Detached,
            true,
        );
        assert!(
            out.signatures[0]
                .fpr
                .eq_ignore_ascii_case(keys::V4_SIGN.sign_subkey_fpr())
        );
    }

    #[test]
    fn the_reported_mode_matches_the_request() {
        for mode in [
            GfrSignMode::Detached,
            GfrSignMode::Inline,
            GfrSignMode::ClearText,
        ] {
            let out = sign(b"payload", &keys::V4_SIGN.secret_armored, mode, true);
            assert_eq!(out.signatures[0].sig_type, mode);
        }
    }

    #[test]
    fn a_produced_signature_uses_a_strong_hash() {
        // §9.5: MD5, SHA-1 and RIPEMD-160 MUST NOT be used for new signatures.
        for mode in [
            GfrSignMode::Detached,
            GfrSignMode::Inline,
            GfrSignMode::ClearText,
        ] {
            let out = sign(b"payload", &keys::V4_SIGN.secret_armored, mode, true);
            assert!(
                !sig_hash_algo_is_weak(&out.signatures[0].hash_algo),
                "{mode:?} produced a {} signature",
                out.signatures[0].hash_algo
            );
        }
    }

    #[test]
    fn a_produced_signature_records_a_creation_time() {
        // §5.2.3.11: "This subpacket MUST be present in the hashed area."
        let out = sign(
            b"payload",
            &keys::V4_SIGN.secret_armored,
            GfrSignMode::Detached,
            true,
        );
        assert!(out.signatures[0].created_at > 1_600_000_000);
    }

    #[test]
    fn a_produced_signature_does_not_expire_by_default() {
        // §5.2.3.18: absent subpacket means it never expires.
        let out = sign(
            b"payload",
            &keys::V4_SIGN.secret_armored,
            GfrSignMode::Detached,
            true,
        );
        assert_eq!(out.signatures[0].expires_at, 0);
    }

    #[test]
    fn a_produced_signature_names_its_public_key_algorithm() {
        let out = sign(
            b"payload",
            &keys::V4_SIGN.secret_armored,
            GfrSignMode::Detached,
            true,
        );
        assert!(!out.signatures[0].pub_algo.is_empty());
    }

    // -- §10.3.2.2 version correspondence --------------------------------------

    #[test]
    fn a_v4_key_produces_a_v4_signature_packet() {
        let out = sign(
            b"payload",
            &keys::V4_SIGN.secret_armored,
            GfrSignMode::Detached,
            false,
        );
        let sigs = crate::crypto::parse_all_signature_packets(&out.data);
        assert_eq!(sigs.len(), 1);
        assert_eq!(sigs[0].version(), pgp::packet::SignatureVersion::V4);
    }

    #[test]
    fn a_v6_key_produces_a_v6_signature_packet() {
        // "When a version 6 key produces a Signature packet, it MUST produce a
        // version 6 Signature packet."
        let out = sign(
            b"payload",
            &keys::V6_SIGN.secret_armored,
            GfrSignMode::Detached,
            false,
        );
        let sigs = crate::crypto::parse_all_signature_packets(&out.data);
        assert_eq!(sigs.len(), 1);
        assert_eq!(sigs[0].version(), pgp::packet::SignatureVersion::V6);
    }

    #[test]
    fn a_v6_signature_carries_an_issuer_fingerprint_not_a_key_id() {
        // §5.2.3.12: "If the version of that key is greater than 4, this
        // subpacket MUST NOT be included" -- use Issuer Fingerprint instead.
        let out = sign(
            b"payload",
            &keys::V6_SIGN.secret_armored,
            GfrSignMode::Detached,
            false,
        );
        let sigs = crate::crypto::parse_all_signature_packets(&out.data);
        assert!(
            !sigs[0].issuer_fingerprint().is_empty(),
            "a v6 signature must carry an Issuer Fingerprint subpacket"
        );
    }

    #[test]
    fn a_signature_carries_an_issuer_fingerprint_on_v4_too() {
        // §5.2.3.35: "This subpacket SHOULD be included in all signatures."
        let out = sign(
            b"payload",
            &keys::V4_SIGN.secret_armored,
            GfrSignMode::Detached,
            false,
        );
        let sigs = crate::crypto::parse_all_signature_packets(&out.data);
        assert!(!sigs[0].issuer_fingerprint().is_empty());
    }

    // -- signer selection -------------------------------------------------------

    #[test]
    fn a_pinned_signer_is_used() {
        // The `fpr!` prefix protocol on the key block pins which component
        // signs.
        let key = &keys::V4_SIGN;
        let pinned = format!("{}!\n{}", key.primary_fpr, key.secret_armored);
        let out = sign_internal(
            0,
            "",
            b"payload",
            &[&pinned],
            None,
            GfrSignMode::Detached,
            true,
        )
        .expect("sign");
        assert!(out.signatures[0].fpr.eq_ignore_ascii_case(&key.primary_fpr));
    }

    #[test]
    fn a_pinned_unknown_signer_fails_rather_than_falling_back() {
        // Silently signing with a different key than the user pinned would
        // defeat the purpose of pinning.
        let pinned = format!("0000000000000000!\n{}", keys::V4_SIGN.secret_armored);
        assert_eq!(
            sign_internal(
                0,
                "",
                b"payload",
                &[&pinned],
                None,
                GfrSignMode::Detached,
                true
            )
            .err(),
            Some(GfrStatus::ErrorInvalidInput)
        );
    }

    #[test]
    fn a_primary_only_key_signs_with_its_primary() {
        let key = &keys::V4_PRIMARY_ONLY;
        let out = sign(b"payload", &key.secret_armored, GfrSignMode::Detached, true);
        assert!(out.signatures[0].fpr.eq_ignore_ascii_case(&key.primary_fpr));
    }

    #[test]
    fn two_signers_produce_two_signatures() {
        // §5.4: several one-pass signatures may bracket one message.
        let out = sign_internal(
            0,
            "",
            b"payload",
            &[&keys::V4_SIGN.secret_armored, &keys::V6_SIGN.secret_armored],
            None,
            GfrSignMode::Detached,
            false,
        )
        .expect("sign");
        assert_eq!(out.signatures.len(), 2);
        let packets = crate::crypto::parse_all_signature_packets(&out.data);
        assert_eq!(packets.len(), 2);
    }

    #[test]
    fn an_armored_two_signer_detached_signature_is_one_block_with_both_packets() {
        // RFC 9580 §10.4: a detached signature is "one or more Signature
        // packets"; armored, that is one block carrying all of them.
        let out = sign_internal(
            0,
            "",
            b"payload",
            &[&keys::V4_SIGN.secret_armored, &keys::V6_SIGN.secret_armored],
            None,
            GfrSignMode::Detached,
            true,
        )
        .expect("sign");
        let text = String::from_utf8(out.data.clone()).expect("armor is text");
        assert_eq!(text.matches("-----BEGIN PGP SIGNATURE-----").count(), 1);
        assert_eq!(
            crate::crypto::parse_all_signature_packets(&out.data).len(),
            2
        );
    }

    fn cleartext_headers(signed: &[u8]) -> Vec<String> {
        let text = String::from_utf8(signed.to_vec()).expect("cleartext is text");
        text.lines()
            .skip(1)
            .take_while(|line| !line.is_empty())
            .map(str::to_string)
            .collect()
    }

    #[test]
    fn a_v6_cleartext_signature_carries_no_hash_header() {
        // RFC 9580 §6.2.2.3: Hash headers "SHOULD NOT be emitted unless ...
        // the cleartext signed message contains a version 4 signature made
        // using a SHA2-based digest".
        let out = sign_internal(
            0,
            "",
            b"text\n",
            &[&keys::V6_SIGN.secret_armored],
            None,
            GfrSignMode::ClearText,
            true,
        )
        .expect("sign");
        assert!(
            cleartext_headers(&out.data).is_empty(),
            "{:?}",
            cleartext_headers(&out.data)
        );
    }

    #[test]
    fn a_v4_cleartext_signature_keeps_its_hash_header() {
        // The legacy-verifier exception of §6.2.2.3.
        let out = sign_internal(
            0,
            "",
            b"text\n",
            &[&keys::V4_SIGN.secret_armored],
            None,
            GfrSignMode::ClearText,
            true,
        )
        .expect("sign");
        assert_eq!(
            cleartext_headers(&out.data),
            vec!["Hash: SHA512".to_string()]
        );
    }

    #[test]
    fn two_signers_are_reported_with_distinct_issuers() {
        let out = sign_internal(
            0,
            "",
            b"payload",
            &[&keys::V4_SIGN.secret_armored, &keys::V6_SIGN.secret_armored],
            None,
            GfrSignMode::Detached,
            false,
        )
        .expect("sign");
        assert_ne!(out.signatures[0].fpr, out.signatures[1].fpr);
    }

    // -- payload handling ---------------------------------------------------------

    #[test]
    fn a_binary_payload_with_nul_bytes_signs() {
        let payload: Vec<u8> = (0..=255u8).cycle().take(4096).collect();
        let out = sign(
            &payload,
            &keys::V4_SIGN.secret_armored,
            GfrSignMode::Detached,
            true,
        );
        assert_eq!(out.signatures.len(), 1);
    }

    #[test]
    fn a_large_payload_signs() {
        let payload = vec![0x33u8; 512 * 1024];
        let out = sign(
            &payload,
            &keys::V4_SIGN.secret_armored,
            GfrSignMode::Detached,
            true,
        );
        assert_eq!(out.signatures.len(), 1);
    }

    #[test]
    fn a_utf8_payload_signs_in_cleartext_mode() {
        let out = sign(
            "naïve café 日本語\n".as_bytes(),
            &keys::V4_SIGN.secret_armored,
            GfrSignMode::ClearText,
            true,
        );
        let text = String::from_utf8_lossy(&out.data);
        assert!(text.contains("naïve café"));
    }

    #[test]
    fn cleartext_dash_escaping_is_applied() {
        // §7.2: "MUST dash-escape any line commencing in a dash", otherwise
        // the parser would mistake it for an armor header.
        let out = sign(
            b"-----BEGIN SOMETHING-----\nbody\n",
            &keys::V4_SIGN.secret_armored,
            GfrSignMode::ClearText,
            true,
        );
        let text = String::from_utf8_lossy(&out.data);
        assert!(
            text.contains("- -----BEGIN SOMETHING-----"),
            "a leading dash must be escaped:\n{text}"
        );
    }

    // -- failure modes --------------------------------------------------------------

    #[test]
    fn signing_with_a_public_key_block_fails() {
        assert!(
            try_sign(
                b"payload",
                &keys::V4_SIGN.public_armored,
                GfrSignMode::Detached
            )
            .is_err()
        );
    }

    #[test]
    fn signing_with_garbage_fails() {
        assert!(try_sign(b"payload", "not a key", GfrSignMode::Detached).is_err());
    }

    #[test]
    fn signing_with_no_keys_fails() {
        assert!(sign_internal(0, "", b"payload", &[], None, GfrSignMode::Detached, true).is_err());
    }

    #[test]
    fn signing_with_a_locked_key_and_no_callback_fails() {
        // The key needs unlocking and there is no way to ask for a passphrase.
        let mut primary = crate::testutil::keys::cfg(
            crate::types::GfrKeyAlgo::ED25519,
            true,
            false,
            crate::types::GfrOpenPGPKeyVersion::V4,
        );
        primary.has_passphrase = true;
        let locked = crate::keygen::create_key_internal(
            0,
            "Locked <locked@example.test>",
            primary,
            &[],
            Some(crate::testutil::cb::pwd_correct),
        )
        .expect("create");
        assert!(try_sign(b"payload", &locked.secret, GfrSignMode::Detached).is_err());
    }

    #[test]
    fn signing_with_a_locked_key_succeeds_given_the_passphrase() {
        let mut primary = crate::testutil::keys::cfg(
            crate::types::GfrKeyAlgo::ED25519,
            true,
            false,
            crate::types::GfrOpenPGPKeyVersion::V4,
        );
        primary.has_passphrase = true;
        let locked = crate::keygen::create_key_internal(
            0,
            "Locked <locked@example.test>",
            primary,
            &[],
            Some(crate::testutil::cb::pwd_correct),
        )
        .expect("create");

        let out = sign_internal(
            0,
            "",
            b"payload",
            &[&locked.secret],
            Some(crate::testutil::cb::pwd_correct),
            GfrSignMode::Detached,
            true,
        )
        .expect("sign with a passphrase");
        assert_eq!(out.signatures.len(), 1);
    }

    #[test]
    fn a_cancelled_passphrase_prompt_aborts_signing() {
        let mut primary = crate::testutil::keys::cfg(
            crate::types::GfrKeyAlgo::ED25519,
            true,
            false,
            crate::types::GfrOpenPGPKeyVersion::V4,
        );
        primary.has_passphrase = true;
        let locked = crate::keygen::create_key_internal(
            0,
            "Locked <locked@example.test>",
            primary,
            &[],
            Some(crate::testutil::cb::pwd_correct),
        )
        .expect("create");

        match sign_internal(
            0,
            "",
            b"payload",
            &[&locked.secret],
            Some(crate::testutil::cb::pwd_cancelled),
            GfrSignMode::Detached,
            true,
        ) {
            Err(status) => assert_eq!(status, GfrStatus::ErrorCanceled),
            Ok(_) => panic!("a cancelled prompt must not produce a signature"),
        }
    }

    #[test]
    fn signing_never_panics_on_a_malformed_key_block() {
        for block in [
            "",
            "junk",
            corpus::TRUNCATED_ARMOR,
            corpus::CORRUPT_CRC,
            &String::from_utf8_lossy(corpus::GARBAGE),
        ] {
            for mode in [
                GfrSignMode::Detached,
                GfrSignMode::Inline,
                GfrSignMode::ClearText,
            ] {
                let outcome =
                    std::panic::catch_unwind(|| try_sign(b"payload", block, mode).is_ok());
                assert!(outcome.is_ok(), "panicked on {mode:?}");
            }
        }
    }

    #[test]
    fn cancellation_aborts_a_signing_stream() {
        // Cooperative cancellation, checked per chunk by CancellableReader.
        const CH: i32 = 0x0C_90;
        crate::cancel::set_cancelled(CH, true);
        let res = sign_internal(
            CH,
            "",
            &vec![0u8; 1024 * 1024],
            &[&keys::V4_SIGN.secret_armored],
            None,
            GfrSignMode::Detached,
            true,
        );
        crate::cancel::set_cancelled(CH, false);
        assert_eq!(
            res.err(),
            Some(GfrStatus::ErrorCanceled),
            "a cancelled signing operation must abort"
        );
    }

    #[test]
    fn several_detached_signers_each_sign_the_whole_input() {
        // One pass over a stream that cannot be rewound feeds every signer.
        let signers = [&*keys::V4_SIGN, &*keys::V4_NISTP256, &*keys::V6_SIGN];
        let blocks: Vec<&str> = signers.iter().map(|k| k.secret_armored.as_str()).collect();
        let data = crate::testutil::seipd::bytes(3 * 1024 * 1024 + 17, 9);
        let mut sig = Vec::new();
        let res = sign_stream_internal(
            0,
            "",
            crate::testutil::seipd::Payload::new(data.len() as u64, 9),
            &mut sig,
            &blocks,
            None,
            GfrSignMode::Detached,
            false,
        )
        .expect("sign");
        assert_eq!(res.signatures.len(), signers.len());
        for (i, key) in signers.iter().enumerate() {
            crate::testutil::cb::set_pubkey_answer(&key.public_armored);
            let verified = crate::crypto::verify_internal(
                &data,
                &sig,
                GfrSignMode::Detached,
                Some(crate::testutil::cb::pubkey_fetch),
                std::ptr::null_mut(),
            )
            .expect("verify");
            assert_eq!(verified.signatures.len(), signers.len());
            assert_eq!(
                verified.signatures[i].status,
                GfrSignatureStatus::Valid,
                "signer {i}"
            );
        }
    }

    #[test]
    fn a_cancelled_read_stops_several_detached_signers() {
        const CH: i32 = 0x0C_93;
        crate::cancel::set_cancelled(CH, true);
        let res = sign_internal(
            CH,
            "",
            &vec![0u8; 1024 * 1024],
            &[&keys::V4_SIGN.secret_armored, &keys::V6_SIGN.secret_armored],
            None,
            GfrSignMode::Detached,
            true,
        );
        crate::cancel::set_cancelled(CH, false);
        assert_eq!(res.err(), Some(GfrStatus::ErrorCanceled));
    }

    /// Several detached signers over a file past 1 GiB, in bounded memory:
    /// the input is no longer held for them.
    #[test]
    #[ignore = "large-file tier: run with scripts/run_tests.sh --large-file-only"]
    fn large_file_several_detached_signers_sign_in_bounded_memory() {
        use crate::testutil::{memory::PeakRss, seipd};
        const LEN: u64 = (1 << 30) + (1 << 20);
        const SEED: u64 = 0x1A26_E002;
        let dir = seipd::workdir();
        let data_path = dir.path().join("data.bin");
        std::io::copy(
            &mut seipd::Payload::new(LEN, SEED),
            &mut std::io::BufWriter::new(File::create(&data_path).unwrap()),
        )
        .unwrap();

        let blocks = [
            keys::V4_SIGN.secret_armored.as_str(),
            keys::V6_SIGN.secret_armored.as_str(),
        ];
        let mut sig = Vec::new();
        let peak = PeakRss::start();
        sign_stream_internal(
            0,
            "",
            File::open(&data_path).unwrap(),
            &mut sig,
            &blocks,
            None,
            GfrSignMode::Detached,
            true,
        )
        .expect("sign the large file");
        peak.assert_below(256 << 20, LEN);

        for key in [&*keys::V4_SIGN, &*keys::V6_SIGN] {
            crate::testutil::cb::set_pubkey_answer(&key.public_armored);
            let res = crate::crypto::verify_detached_stream_internal(
                0,
                File::open(&data_path).unwrap(),
                &sig,
                Some(crate::testutil::cb::pubkey_fetch),
                std::ptr::null_mut(),
            )
            .expect("verify");
            assert!(res.is_verified);
        }
    }

    /// The clear-text framing rPGP's own writer gave a message, with GF's
    /// `From ` escaping and `Hash:` rule, around the signatures `signed`
    /// carries: what the clear-text signer wrote before it streamed.
    fn reference_framing(text: &str, signed: &str) -> String {
        let (parsed, _) = CleartextSignedMessage::from_string(signed).expect("parse");
        let sigs = parsed.signatures().to_vec();
        let v4_only = sigs
            .iter()
            .all(|sig| sig.version() == pgp::packet::SignatureVersion::V4);
        let all_v6 = sigs
            .iter()
            .all(|sig| sig.version() == pgp::packet::SignatureVersion::V6);
        let msg = CleartextSignedMessage::new_many(&trim_trailing_whitespace(text), |_| Ok(sigs))
            .expect("frame");
        let armored = dash_escape_from_lines(
            &msg.to_armored_string(armor_opts_for(v4_only))
                .expect("armor"),
        );
        if all_v6 {
            strip_cleartext_hash_headers(&armored)
        } else {
            armored
        }
    }

    #[test]
    fn the_streamed_cleartext_frames_text_as_the_buffered_writer_did() {
        let texts = [
            "",
            "plain\n",
            "no final line ending",
            "crlf\r\nlines\r\n",
            "- dash\n-----five\nFrom a mail line\nnot From here\n",
            "trailing \t \nspaces  ",
            "\n\n\n",
            "a lone\rcarriage\n",
            "ends with a carriage return\r",
            "two carriage returns\r\r\n",
            "unicode: \u{00e9}\u{4e2d}\u{1f600}\n",
        ];
        let signer_sets: [&[&keys::Fixture]; 3] = [
            &[&keys::V4_SIGN],
            &[&keys::V6_SIGN],
            &[&keys::V4_SIGN, &keys::V6_SIGN],
        ];
        for text in texts {
            for signers in signer_sets {
                let blocks: Vec<&str> = signers.iter().map(|k| k.secret_armored.as_str()).collect();
                let out = sign_internal(
                    0,
                    "",
                    text.as_bytes(),
                    &blocks,
                    None,
                    GfrSignMode::ClearText,
                    true,
                )
                .expect("sign")
                .data;
                let out = String::from_utf8(out).expect("UTF-8");
                assert_eq!(
                    out,
                    reference_framing(text, &out),
                    "{text:?}, {} signers",
                    signers.len()
                );
            }
        }
    }

    #[test]
    fn a_line_past_the_cleartext_limit_is_refused() {
        let mut text = vec![b'a'; cleartext::MAX_LINE + 1];
        text.push(b'\n');
        let res = sign_internal(
            0,
            "",
            &text,
            &[&keys::V4_SIGN.secret_armored],
            None,
            GfrSignMode::ClearText,
            true,
        );
        assert_eq!(res.err(), Some(GfrStatus::ErrorInvalidInput));
    }

    /// A clear-text signature over a text past 1 GiB, made and verified in
    /// bounded memory.
    #[test]
    #[ignore = "large-file tier: run with scripts/run_tests.sh --large-file-only"]
    fn large_file_cleartext_signs_and_verifies_in_bounded_memory() {
        use crate::testutil::{memory::PeakRss, seipd};
        const LINES: u64 = 16 << 20;
        let line = b"- a line of signed text, dash-escaped, trailing space \n";
        let len = LINES * line.len() as u64;
        let dir = seipd::workdir();
        let text_path = dir.path().join("text.txt");
        let signed_path = dir.path().join("text.txt.asc");
        {
            let mut text = std::io::BufWriter::new(File::create(&text_path).unwrap());
            for _ in 0..LINES {
                text.write_all(line).unwrap();
            }
        }

        let peak = PeakRss::start();
        sign_stream_internal(
            0,
            "",
            File::open(&text_path).unwrap(),
            std::io::BufWriter::new(File::create(&signed_path).unwrap()),
            &[&keys::V4_SIGN.secret_armored, &keys::V6_SIGN.secret_armored],
            None,
            GfrSignMode::ClearText,
            true,
        )
        .expect("sign the large text");
        peak.assert_below(256 << 20, len);

        for key in [&*keys::V4_SIGN, &*keys::V6_SIGN] {
            crate::testutil::cb::set_pubkey_answer(&key.public_armored);
            let peak = PeakRss::start();
            let res = crate::crypto::verify_cleartext_stream_internal(
                0,
                File::open(&signed_path).unwrap(),
                std::io::sink(),
                Some(dir.path()),
                Some(crate::testutil::cb::pubkey_fetch),
                std::ptr::null_mut(),
            )
            .expect("verify the large text");
            peak.assert_below(256 << 20, len);
            assert!(res.is_verified);
        }
    }
}

#[cfg(test)]
mod passphrase_parity_tests {
    //! Path parity (round four): every signing path reports a passphrase
    //! problem the same way, so the host can re-prompt, and none leaves a
    //! wrong passphrase in the cache.

    use super::*;
    use crate::testutil::{cb, corpus, keys};

    fn forget_key1_passphrase() {
        crate::cache::PASSWORD_CACHE
            .remove_by_fpr(&corpus::KEY1.primary_key.fingerprint().to_string());
        for sub in &corpus::KEY1.secret_subkeys {
            crate::cache::PASSWORD_CACHE.remove_by_fpr(&sub.key.fingerprint().to_string());
        }
    }

    /// Sign `PAYLOAD` with corpus KEY1 (passphrase-protected) on `path`.
    fn attempt(path: &str, pwd: GfrPasswordFetchCb) -> Result<(), GfrStatus> {
        let key = corpus::KEY1_SECRET;
        let payload = b"passphrase parity\n";
        match path {
            "inline" | "cleartext" | "detached" => {
                let mode = match path {
                    "inline" => GfrSignMode::Inline,
                    "cleartext" => GfrSignMode::ClearText,
                    _ => GfrSignMode::Detached,
                };
                sign_internal(0, "", payload, &[key], Some(pwd), mode, true).map(|_| ())
            }
            _ => crate::crypto::encrypt_and_sign_internal(
                0,
                "",
                payload,
                &[&keys::V4_SIGN.public_armored],
                &[key],
                Some(pwd),
                true,
            )
            .map(|_| ()),
        }
    }

    #[test]
    fn encrypt_and_sign_without_a_signer_is_refused() {
        // Path parity: signing refuses an empty signer list; "encrypt and
        // sign" must not quietly produce an unsigned message instead.
        let res = crate::crypto::encrypt_and_sign_internal(
            0,
            "",
            b"unsigned?",
            &[&keys::V4_SIGN.public_armored],
            &[],
            None,
            true,
        );
        assert_eq!(res.err(), Some(GfrStatus::ErrorInvalidInput));
    }

    #[test]
    fn every_signing_path_reports_passphrase_problems_alike() {
        for path in ["inline", "cleartext", "detached", "encrypt+sign"] {
            forget_key1_passphrase();
            assert_eq!(
                attempt(path, cb::pwd_wrong).err(),
                Some(GfrStatus::ErrorBadPassphrase),
                "{path}: wrong passphrase"
            );
            // The wrong passphrase must not have been kept: the right one,
            // asked for again, works.
            assert_eq!(attempt(path, cb::pwd_corpus), Ok(()), "{path}: retry");
            forget_key1_passphrase();
            assert_eq!(
                attempt(path, cb::pwd_cancelled).err(),
                Some(GfrStatus::ErrorCanceled),
                "{path}: cancel"
            );
        }
    }
}

#[cfg(test)]
mod sign_interop_tests {
    //! Signatures GF produces, consumed by GnuPG and Sequoia. Each case
    //! names the RFC 9580 rule the produced object follows; an interop pass
    //! alone does not prove conformance, the packet checks in `sign_tests` do.

    use super::*;
    use crate::testutil::{interop, keys};
    use crate::types::{GfrKeyAlgo, GfrOpenPGPKeyVersion};

    const TEXT: &[u8] = b"interop text   \nwith a trailing tab\t\n- dash line\n";

    fn sign(signers: &[&str], mode: GfrSignMode, data: &[u8]) -> Vec<u8> {
        sign_internal(0, "", data, signers, None, mode, true)
            .expect("sign")
            .data
    }

    #[test]
    fn sequoia_verifies_each_of_three_detached_signers_made_in_one_pass() {
        // §10.4: every signer's packet in one object, each over the same
        // data, which was read once for all three.
        let Some(sq) = interop::Sq::new() else {
            return;
        };
        let signers = [&*keys::V4_SIGN, &*keys::V4_NISTP256, &*keys::V6_SIGN];
        let blocks: Vec<&str> = signers.iter().map(|k| k.secret_armored.as_str()).collect();
        let sig = sign(&blocks, GfrSignMode::Detached, TEXT);
        for key in signers {
            let out = sq.verify(&key.public_armored, &sig, Some(TEXT));
            assert!(
                out.status.success(),
                "{}",
                String::from_utf8_lossy(&out.stderr)
            );
        }
    }

    #[test]
    fn gnupg_verifies_our_armored_two_signer_detached_signature() {
        // §10.4: one detached signature object, one armor block, both packets.
        let Some(gpg) = interop::Gnupg::new() else {
            return;
        };
        let second = keys::generate(
            "P256 Second <p256-second@example.test>",
            &keys::cfg(GfrKeyAlgo::NISTP256, true, false, GfrOpenPGPKeyVersion::V4),
            &[],
        );
        let second_secret = second
            .to_armored_string(crate::utils::armor_opts())
            .unwrap();
        let second_public = SignedPublicKey::from(second)
            .to_armored_string(crate::utils::armor_opts())
            .unwrap();
        gpg.import(&keys::V4_NISTP256.public_armored);
        gpg.import(&second_public);

        let sig = sign(
            &[&keys::V4_NISTP256.secret_armored, &second_secret],
            GfrSignMode::Detached,
            TEXT,
        );
        let out = gpg.verify(&sig, Some(TEXT));
        let stderr = String::from_utf8_lossy(&out.stderr);
        assert!(out.status.success(), "{stderr}");
        assert_eq!(stderr.matches("Good signature").count(), 2, "{stderr}");
    }

    #[test]
    fn gnupg_and_sequoia_verify_our_cleartext_with_a_dash_escaped_from_line() {
        // §7.2: a line starting with "From " is dash-escaped (round three);
        // the escape is not part of the signed text for either verifier.
        let (Some(gpg), Some(sq)) = (interop::Gnupg::new(), interop::Sq::new()) else {
            return;
        };
        let text = b"From the top\nnot From here\n";
        let signed = sign(
            &[&keys::V4_NISTP256.secret_armored],
            GfrSignMode::ClearText,
            text,
        );
        assert!(String::from_utf8_lossy(&signed).contains("\n- From the top\n"));
        gpg.import(&keys::V4_NISTP256.public_armored);
        let out = gpg.verify(&signed, None);
        assert!(
            out.status.success(),
            "{}",
            String::from_utf8_lossy(&out.stderr)
        );
        let out = sq.verify(&keys::V4_NISTP256.public_armored, &signed, None);
        assert!(
            out.status.success(),
            "{}",
            String::from_utf8_lossy(&out.stderr)
        );
    }

    #[test]
    fn sequoia_reads_our_v6_revocation_certificate_as_a_revoked_key() {
        // RFC 9580 §10.1.2: a v6 revocation certificate is the primary key
        // followed by its revocation signature (round three, R3-4).
        let Some(sq) = interop::Sq::new() else {
            return;
        };
        let rev = crate::key::generate_key_rev_cert_internal(
            0,
            &keys::V6_SIGN.secret_armored,
            crate::types::GfrRevocationCode::Retired,
            Some("interop"),
            None,
        )
        .expect("revocation certificate");
        let out = sq.inspect(rev.as_bytes());
        let text = format!(
            "{}{}",
            String::from_utf8_lossy(&out.stdout),
            String::from_utf8_lossy(&out.stderr)
        );
        assert!(out.status.success(), "{text}");
        assert!(text.to_lowercase().contains("revoked"), "{text}");
        assert!(
            text.to_uppercase().contains(&keys::V6_SIGN.primary_fpr),
            "{text}"
        );
    }

    #[test]
    fn gnupg_and_sequoia_verify_our_v4_cleartext_signature_over_trailing_whitespace() {
        // §7.1: trailing whitespace is not part of the signed text.
        let (Some(gpg), Some(sq)) = (interop::Gnupg::new(), interop::Sq::new()) else {
            return;
        };
        let signed = sign(
            &[&keys::V4_NISTP256.secret_armored],
            GfrSignMode::ClearText,
            TEXT,
        );
        gpg.import(&keys::V4_NISTP256.public_armored);
        let out = gpg.verify(&signed, None);
        assert!(
            out.status.success(),
            "{}",
            String::from_utf8_lossy(&out.stderr)
        );
        let out = sq.verify(&keys::V4_NISTP256.public_armored, &signed, None);
        assert!(
            out.status.success(),
            "{}",
            String::from_utf8_lossy(&out.stderr)
        );
    }

    #[test]
    fn sequoia_verifies_our_cleartext_with_whitespace_around_a_carriage_return() {
        // §7.1: a verifier drops the CRLF, then trailing spaces and tabs; the
        // signer must hash what it reads back from the written line.
        let Some(sq) = interop::Sq::new() else {
            return;
        };
        for text in [&b"abc\t\r \nx\n"[..], b"abc \r\t\nx\n"] {
            for key in [&*keys::V4_NISTP256, &*keys::V6_SIGN] {
                let signed = sign(&[&key.secret_armored], GfrSignMode::ClearText, text);
                let out = sq.verify(&key.public_armored, &signed, None);
                assert!(
                    out.status.success(),
                    "{:?}: {}",
                    String::from_utf8_lossy(text),
                    String::from_utf8_lossy(&out.stderr)
                );
            }
        }
    }

    #[test]
    fn sequoia_verifies_our_v6_cleartext_and_detached_signatures() {
        // §5.2.3: the v6 salt matches SHA2-512; §6.2.2.3: no Hash header.
        let Some(sq) = interop::Sq::new() else {
            return;
        };
        let cert = &keys::V6_SIGN.public_armored;
        let signed = sign(
            &[&keys::V6_SIGN.secret_armored],
            GfrSignMode::ClearText,
            TEXT,
        );
        let out = sq.verify(cert, &signed, None);
        assert!(
            out.status.success(),
            "{}",
            String::from_utf8_lossy(&out.stderr)
        );

        let sig = sign(
            &[&keys::V6_SIGN.secret_armored],
            GfrSignMode::Detached,
            TEXT,
        );
        let out = sq.verify(cert, &sig, Some(TEXT));
        assert!(
            out.status.success(),
            "{}",
            String::from_utf8_lossy(&out.stderr)
        );
    }
}

#[cfg(test)]
mod cleartext_refusal_tests {
    //! A clear-signed message is refused when its text is not UTF-8; the
    //! refusal must leave the caller's output as it was.

    use super::*;
    use crate::testutil::keys;

    fn clear_sign(text: &[u8]) -> (Result<SignStreamResultInternal, GfrStatus>, Vec<u8>) {
        let mut out = Vec::new();
        let res = sign_stream_internal(
            0,
            "",
            text,
            &mut out,
            &[&keys::V4_SIGN.secret_armored],
            None,
            GfrSignMode::ClearText,
            true,
        );
        (res, out)
    }

    #[test]
    fn text_that_is_not_utf8_leaves_no_output() {
        // The bad line comes after others that were already signed.
        let (res, out) = clear_sign(b"first line\nsecond line\n\xff\xfe third\n");
        assert_eq!(res.err(), Some(GfrStatus::ErrorInvalidInput));
        assert!(out.is_empty(), "{}", String::from_utf8_lossy(&out));
    }

    #[test]
    fn a_disposable_output_is_written_to_directly() {
        // No second copy for an output the caller drops on an error: the
        // refused text leaves what was written so far.
        let mut out = Vec::new();
        let res = sign_stream_text_internal(
            0,
            "",
            &b"first line\n\xff\xfe third\n"[..],
            &mut out,
            &[&keys::V4_SIGN.secret_armored],
            None,
            GfrSignMode::ClearText,
            true,
            false,
            ClearTextStage::Output,
        );
        assert_eq!(res.err(), Some(GfrStatus::ErrorInvalidInput));
        assert!(out.starts_with(b"-----BEGIN PGP SIGNED MESSAGE-----\n"));

        // Complete, it is what the staged signer writes.
        let text = "first line\nzweite Zeile: \u{fc}\n".as_bytes();
        let mut direct = Vec::new();
        sign_stream_text_internal(
            0,
            "",
            text,
            &mut direct,
            &[&keys::V4_SIGN.secret_armored],
            None,
            GfrSignMode::ClearText,
            true,
            false,
            ClearTextStage::Output,
        )
        .expect("signed");
        let (_, staged) = clear_sign(text);
        let body = |b: &[u8]| {
            let t = String::from_utf8(b.to_vec()).unwrap();
            t[..t.find("-----BEGIN PGP SIGNATURE-----").unwrap()].to_string()
        };
        assert_eq!(body(&direct), body(&staged));
        crate::testutil::cb::set_pubkey_answer(&keys::V4_SIGN.public_armored);
        let res = crate::crypto::verify_internal(
            &direct,
            &[],
            GfrSignMode::ClearText,
            Some(crate::testutil::cb::pubkey_fetch),
            std::ptr::null_mut(),
        )
        .expect("verified");
        assert!(res.is_verified);
    }

    #[test]
    fn utf8_text_is_clear_signed() {
        let (res, out) = clear_sign("first line\nzweite Zeile: \u{fc}\n".as_bytes());
        assert!(res.is_ok());
        let text = String::from_utf8(out).expect("cleartext is text");
        assert!(text.starts_with("-----BEGIN PGP SIGNED MESSAGE-----\n"));
        assert!(text.contains("zweite Zeile: \u{fc}\n"));
        assert!(text.trim_end().ends_with("-----END PGP SIGNATURE-----"));
    }
}

#[cfg(test)]
mod creation_time_tests {
    //! The creation time a signing result reports is the one its signature
    //! carries. It was read once before the passphrase prompts, while each
    //! signature is stamped after its key's prompt.

    use super::*;
    use crate::testutil::{cb, keys};

    /// Supplies the right passphrase after the user took a while to type it.
    extern "C" fn pwd_slow(
        channel: i32,
        state: crate::types::GfrPassphraseState,
        out_pwd: *mut *mut u8,
        out_status: *mut crate::types::GfrPasswordFetchStatus,
        user_data: *mut std::ffi::c_void,
    ) -> i32 {
        std::thread::sleep(std::time::Duration::from_millis(1100));
        cb::pwd_correct(channel, state, out_pwd, out_status, user_data)
    }

    fn locked_signer() -> String {
        let key = &keys::V4_NISTP256;
        let sk = key.protected(cb::CORRECT_PASSPHRASE);
        crate::cache::PASSWORD_CACHE.remove_by_fpr(&sk.primary_key.fingerprint().to_string());
        for sub in &sk.secret_subkeys {
            crate::cache::PASSWORD_CACHE.remove_by_fpr(&sub.key.fingerprint().to_string());
        }
        crate::utils::armored_secret_key(&sk).unwrap().to_string()
    }

    fn verified_created_at(signed: &[u8], mode: GfrSignMode) -> u32 {
        cb::set_pubkey_answer(&keys::V4_NISTP256.public_armored);
        let res = crate::crypto::verify_internal(
            signed,
            &[],
            mode,
            Some(cb::pubkey_fetch),
            std::ptr::null_mut(),
        )
        .expect("verified");
        assert!(res.is_verified);
        res.signatures[0].created_at
    }

    #[test]
    fn a_signature_reports_the_creation_time_it_carries() {
        for mode in [
            GfrSignMode::Inline,
            GfrSignMode::ClearText,
            GfrSignMode::Detached,
        ] {
            let secret = locked_signer();
            let data = b"signed after a slow prompt\n";
            let res =
                sign_internal(0, "", data, &[&secret], Some(pwd_slow), mode, true).expect("signed");
            let carried = if mode == GfrSignMode::Detached {
                cb::set_pubkey_answer(&keys::V4_NISTP256.public_armored);
                let res = crate::crypto::verify_internal(
                    data,
                    &res.data,
                    mode,
                    Some(cb::pubkey_fetch),
                    std::ptr::null_mut(),
                )
                .expect("verified");
                assert!(res.is_verified);
                res.signatures[0].created_at
            } else {
                verified_created_at(&res.data, mode)
            };
            assert_eq!(res.signatures[0].created_at, carried, "{mode:?}");
        }
    }

    #[test]
    fn an_encrypted_signature_reports_the_creation_time_it_carries() {
        let secret = locked_signer();
        let res = crate::crypto::encrypt_and_sign_internal(
            0,
            "",
            b"signed and encrypted after a slow prompt\n",
            &[&keys::V4_SIGN.public_armored],
            &[&secret],
            Some(pwd_slow),
            false,
        )
        .expect("encrypted");
        cb::set_seckey_answer(&keys::V4_SIGN.secret_armored);
        cb::set_pubkey_answer(&keys::V4_NISTP256.public_armored);
        let opened = crate::crypto::decrypt_and_verify_internal(
            0,
            &res.data,
            Some(cb::seckey_fetch),
            None,
            Some(cb::pubkey_fetch),
            std::ptr::null_mut(),
        )
        .expect("decrypted");
        assert!(opened.is_verified);
        assert_eq!(
            res.signatures[0].created_at,
            opened.signatures[0].created_at
        );
    }
}

#[cfg(test)]
mod io_failure_tests {
    //! A signing or encryption whose input cannot be read, or whose output
    //! cannot be written, ends with an I/O error, as a verification does. It
    //! was an invalid input or an internal error depending on the mode.

    use super::*;
    use crate::testutil::{cb, keys};

    /// Reads a few bytes, then fails: a file on a failing disk.
    struct FailingReader(usize);

    impl Read for FailingReader {
        fn read(&mut self, buf: &mut [u8]) -> std::io::Result<usize> {
            if self.0 == 0 {
                return Err(std::io::Error::other("the disk failed"));
            }
            let n = self.0.min(buf.len()).min(16);
            buf[..n].fill(b'a');
            self.0 -= n;
            Ok(n)
        }
    }

    /// Takes nothing: a full disk.
    struct FullDisk;

    impl Write for FullDisk {
        fn write(&mut self, _: &[u8]) -> std::io::Result<usize> {
            Err(std::io::Error::from(std::io::ErrorKind::StorageFull))
        }
        fn flush(&mut self) -> std::io::Result<()> {
            Ok(())
        }
    }

    fn sign<R, W>(input: R, output: W, mode: GfrSignMode) -> Option<GfrStatus>
    where
        R: Read + Send + Sync,
        W: Write + Send + Sync,
    {
        sign_stream_text_internal(
            0,
            "",
            input,
            output,
            &[&keys::V4_SIGN.secret_armored],
            None,
            mode,
            true,
            false,
            ClearTextStage::TempFile,
        )
        .err()
    }

    #[test]
    fn a_failed_read_while_signing_is_an_io_error() {
        for mode in [
            GfrSignMode::Inline,
            GfrSignMode::ClearText,
            GfrSignMode::Detached,
        ] {
            crate::err::clear_last_error();
            let mut out = Vec::new();
            assert_eq!(
                sign(FailingReader(100), &mut out, mode),
                Some(GfrStatus::ErrorIo),
                "{mode:?}"
            );
            assert!(
                crate::err::last_error().contains("cannot read the input"),
                "{mode:?}: {}",
                crate::err::last_error()
            );
        }
    }

    #[test]
    fn a_failed_write_while_signing_is_an_io_error() {
        for mode in [
            GfrSignMode::Inline,
            GfrSignMode::ClearText,
            GfrSignMode::Detached,
        ] {
            assert_eq!(
                sign(&b"text\n"[..], FullDisk, mode),
                Some(GfrStatus::ErrorIo),
                "{mode:?}"
            );
        }
    }

    #[test]
    fn a_failed_read_or_write_while_encrypting_is_an_io_error() {
        let encrypt = |input: &mut (dyn Read + Send + Sync),
                       output: &mut (dyn Write + Send + Sync)| {
            crate::crypto::encrypt_stream_internal(
                0,
                "",
                input,
                output,
                &[&keys::V4_SIGN.public_armored],
                false,
            )
            .err()
        };
        assert_eq!(
            encrypt(&mut FailingReader(100), &mut Vec::new()),
            Some(GfrStatus::ErrorIo)
        );
        assert_eq!(
            encrypt(&mut &b"plaintext"[..], &mut FullDisk),
            Some(GfrStatus::ErrorIo)
        );
        let with_password = |input: &mut (dyn Read + Send + Sync),
                             output: &mut (dyn Write + Send + Sync)| {
            crate::crypto::encrypt_stream_with_password_internal(
                0,
                "",
                input,
                output,
                Some(cb::pwd_correct),
                false,
            )
            .err()
        };
        assert_eq!(
            with_password(&mut FailingReader(100), &mut Vec::new()),
            Some(GfrStatus::ErrorIo)
        );
        assert_eq!(
            with_password(&mut &b"plaintext"[..], &mut FullDisk),
            Some(GfrStatus::ErrorIo)
        );
    }
}

#[cfg(test)]
mod text_signature_tests {
    //! Text signatures (RFC 9580 §5.2.1.2, type 0x01), as gfpipe makes them
    //! for gpg's `--textmode`: every line end is hashed as CRLF, so the
    //! signature holds over the text whatever its line ends become. A binary
    //! signature (0x00) holds over the exact octets only.

    use super::*;
    use crate::testutil::{cb, keys};

    const LF: &[u8] = b"first line\nsecond line\n";
    const CRLF: &[u8] = b"first line\r\nsecond line\r\n";

    fn detached(data: &[u8], fixture: &keys::Fixture, text: bool) -> Vec<u8> {
        let mut out = Vec::new();
        sign_stream_text_internal(
            0,
            "",
            data,
            &mut out,
            &[&fixture.secret_armored],
            None,
            GfrSignMode::Detached,
            false,
            text,
            ClearTextStage::TempFile,
        )
        .expect("signed");
        out
    }

    fn verifies(data: &[u8], sig: &[u8], fixture: &keys::Fixture) -> bool {
        cb::set_pubkey_answer(&fixture.public_armored);
        crate::crypto::verify_internal(
            data,
            sig,
            GfrSignMode::Detached,
            Some(cb::pubkey_fetch),
            std::ptr::null_mut(),
        )
        .expect("verify returns a result")
        .is_verified
    }

    fn signature_type(sig: &[u8]) -> Option<SignatureType> {
        let sigs = crate::crypto::parse_all_signature_packets(sig);
        assert_eq!(sigs.len(), 1);
        sigs[0].typ()
    }

    #[test]
    fn a_text_signature_is_type_0x01_and_holds_over_either_line_end() {
        for fixture in [&*keys::V4_SIGN, &*keys::V6_SIGN] {
            for signed in [LF, CRLF] {
                let sig = detached(signed, fixture, true);
                assert_eq!(signature_type(&sig), Some(SignatureType::Text));
                assert!(verifies(LF, &sig, fixture), "over LF");
                assert!(verifies(CRLF, &sig, fixture), "over CRLF");
                assert!(!verifies(b"first line\nsecond line!\n", &sig, fixture));
            }
        }
    }

    #[test]
    fn a_binary_signature_holds_over_its_own_octets_only() {
        let sig = detached(LF, &keys::V4_SIGN, false);
        assert_eq!(signature_type(&sig), Some(SignatureType::Binary));
        assert!(verifies(LF, &sig, &keys::V4_SIGN));
        assert!(!verifies(CRLF, &sig, &keys::V4_SIGN));
    }

    #[test]
    fn only_a_detached_signature_becomes_a_text_signature() {
        // Inline signatures stay binary; clear-text ones are text anyway.
        for (mode, armor, want) in [
            (GfrSignMode::Inline, false, SignatureType::Binary),
            (GfrSignMode::ClearText, true, SignatureType::Text),
        ] {
            let mut out = Vec::new();
            sign_stream_text_internal(
                0,
                "",
                LF,
                &mut out,
                &[&keys::V4_SIGN.secret_armored],
                None,
                mode,
                armor,
                true,
                ClearTextStage::TempFile,
            )
            .expect("signed");
            if mode == GfrSignMode::ClearText {
                let at = out
                    .windows(29)
                    .position(|w| w == b"-----BEGIN PGP SIGNATURE-----")
                    .expect("a signature block");
                out.drain(..at);
            }
            assert_eq!(signature_type(&out), Some(want), "{mode:?}");
        }
    }
}
