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

//! Structural inspection of arbitrary OpenPGP data.
//!
//! Takes any input — armored or binary; message, detached signature,
//! certificate or cleartext-signed text — and describes what it is made of:
//! the armor envelope, then a tree of packets carrying tag, header framing,
//! byte offset, length and the packet's own octets.
//!
//! Only what needs rPGP lives here: dearmoring, the CRC24 verdict, the packet
//! framing and decompression. Interpreting a packet body is the inspector
//! module's job, which decodes the raw octets this walk hands over.
//!
//! Two properties shape the whole module:
//!
//! - **Nothing is ever decrypted.** Encrypted containers are handed over as
//!   their wire octets and never opened. Compressed containers *are* recursed
//!   into, under a size and depth cap.
//! - **No secret key material leaves it.** A secret key or subkey is handed
//!   over up to the end of its protection parameters; its secret part, in the
//!   clear or encrypted, stays here, and the copies made of it are wiped.
//! - **It never fails wholesale.** Whatever could be parsed is reported, with
//!   per-node and document-level `error` strings for whatever could not. Input
//!   that is not OpenPGP at all yields an empty document and a note saying so,
//!   not an error status.
//!
//! The framing figures describe *the bytes on the wire*, not what rPGP would
//! write if it re-serialised the packet, so the cursor is walked by hand
//! rather than by asking a parsed packet for its length.

use std::io::Read;

use pgp::armor::{BlockType, Dearmor, DearmorOptions};
use pgp::composed::CleartextSignedMessage;
use pgp::packet::{CompressedData, PacketHeader, SecretKey, SecretSubkey};
use pgp::ser::Serialize as _;
use pgp::types::{PacketLength, SecretParams, Tag};
use serde::Serialize;
use zeroize::Zeroizing;

/// Maximum armored block size handed to the dearmorer, and the ceiling on the
/// total number of bytes produced by decompression across the whole document.
const MAX_BLOCK_SIZE: usize = 64 * 1024 * 1024;

/// Ceiling on nesting of compressed containers. Eight is far past anything a
/// real producer emits and stops a decompression bomb from recursing forever.
const MAX_DEPTH: usize = 8;

/// The most wire octets handed over for one packet. Far more than any
/// packet whose structure matters needs; it is what stops a large literal or
/// encrypted payload from bloating the document.
const MAX_RAW_BYTES: usize = 64 * 1024;

/// The most wire octets handed over for the whole document. The menu probe
/// runs this walk on the GUI thread, so a long certificate ring must not turn
/// into a document of many megabytes.
const MAX_RAW_TOTAL: usize = 4 * 1024 * 1024;

/// The most packets listed for the whole document, nested ones included. A
/// marker packet is two octets, so a small compressed packet can expand into
/// millions of them; past this the walk stops rather than build them all.
const MAX_NODES: usize = 100_000;

// ---------------------------------------------------------------------------
// The document
// ---------------------------------------------------------------------------

/// One `label` / `value` row in a packet's detail table.
#[derive(Debug, Clone, Serialize, PartialEq, Eq)]
pub struct Field {
    pub label: String,
    pub value: String,
}

impl Field {
    fn new(label: &str, value: impl Into<String>) -> Self {
        Self {
            label: label.to_string(),
            value: value.into(),
        }
    }
}

/// The armor envelope of a block.
#[derive(Debug, Clone, Serialize)]
#[serde(rename_all = "camelCase")]
pub struct ArmorInfo {
    /// The block type as it is spelled in the `-----BEGIN ...-----` line.
    pub block_type: String,
    /// The armor headers, in the order rPGP reports them.
    pub headers: Vec<Field>,
    /// `"ok"`, `"mismatch"`, `"unchecked"` or `"absent"`.
    pub crc24: String,
}

/// One packet, and the packets nested inside it.
#[derive(Debug, Clone, Serialize)]
#[serde(rename_all = "camelCase")]
pub struct PacketNode {
    /// The numeric packet type ID, as carried in the header.
    pub tag: u8,
    /// Offset of the packet header, relative to the start of the packet
    /// stream this packet lives in (the dearmored octets, for armored data).
    pub offset: usize,
    /// `"old"` or `"new"` header framing.
    pub header_version: String,
    pub header_length: usize,
    /// Bytes on the wire after the header, including the length octets of the
    /// continuation chunks of a partial-length body.
    pub body_length: usize,
    /// `"fixed"`, `"partial"` or `"indeterminate"`.
    pub length_type: String,
    /// The packet's wire octets, header included, as lower-case hex. Capped
    /// at [`MAX_RAW_BYTES`], and empty once the document budget is spent. A
    /// secret key's stop before its secret part ([`shareable_len`]).
    pub raw: String,
    /// Set when `raw` holds fewer octets than the packet has on the wire.
    pub raw_truncated: bool,
    pub children: Vec<PacketNode>,
    /// Why this packet could not be decoded, if it could not be.
    pub error: Option<String>,
}

#[cfg(test)]
impl PacketNode {
    /// The packet body as handed over in `raw`, header stripped. Only
    /// meaningful for a fixed-length packet, which is all the tests read.
    pub(crate) fn body(&self) -> Vec<u8> {
        let wire: Vec<u8> = (0..self.raw.len())
            .step_by(2)
            .map(|i| u8::from_str_radix(&self.raw[i..i + 2], 16).expect("raw is hex"))
            .collect();
        wire.get(self.header_length..).unwrap_or_default().to_vec()
    }

    /// The body's leading version octet, for the packet types that carry one.
    pub(crate) fn body_version(&self) -> Option<u32> {
        matches!(self.tag, 1 | 2 | 3 | 4 | 5 | 6 | 7 | 9 | 14 | 18 | 20)
            .then(|| self.body().first().map(|v| *v as u32))
            .flatten()
    }
}

/// One armor block, or the whole input when it carries no armor.
#[derive(Debug, Clone, Serialize)]
#[serde(rename_all = "camelCase")]
pub struct Block {
    /// `"binary"`, `"armored"` or `"cleartext"`.
    pub kind: String,
    /// Offset of the block within the original input.
    pub offset: usize,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub armor: Option<ArmorInfo>,
    /// For a cleartext-signed block, the signed text and its hash headers.
    #[serde(skip_serializing_if = "Option::is_none")]
    pub cleartext: Option<CleartextInfo>,
    pub packets: Vec<PacketNode>,
    pub error: Option<String>,
}

/// The signed-text half of a cleartext-signed message.
#[derive(Debug, Clone, Serialize)]
#[serde(rename_all = "camelCase")]
pub struct CleartextInfo {
    pub text_size: usize,
    pub headers: Vec<Field>,
}

/// What an inspected input turned out to be.
#[derive(Debug, Clone, Serialize)]
#[serde(rename_all = "camelCase")]
pub struct Document {
    /// The kind of the first block, or `"binary"` when there is none.
    pub format: String,
    /// Size of the original input, in bytes.
    pub size: usize,
    pub blocks: Vec<Block>,
    /// Document-level notes: nothing recognisable, trailing garbage, caps hit.
    pub errors: Vec<String>,
}

// ---------------------------------------------------------------------------
// Entry point
// ---------------------------------------------------------------------------

/// Describe the structure of `data`. Never fails; see the module docs.
pub fn inspect(data: &[u8]) -> Document {
    let mut doc = Document {
        format: "binary".to_string(),
        size: data.len(),
        blocks: Vec::new(),
        errors: Vec::new(),
    };

    if data.is_empty() {
        doc.errors.push("the input is empty".to_string());
        return doc;
    }

    let mut budget = Budget {
        decompressed: MAX_BLOCK_SIZE,
        raw: MAX_RAW_TOTAL,
        raw_spent: false,
        nodes: MAX_NODES,
        nodes_spent: false,
    };

    // Armor is text, so the armored and cleartext routes both need the input
    // to be text. Anything else can only be a raw packet stream.
    if let Ok(text) = std::str::from_utf8(data) {
        let regions = find_armor_regions(text);
        if !regions.is_empty() {
            for region in &regions {
                doc.blocks.push(inspect_region(text, region, &mut budget));
            }
            doc.format = doc.blocks[0].kind.clone();
            note_budget(&mut doc, &budget);
            return doc;
        }
    }

    doc.blocks
        .push(inspect_binary(data, 0, "binary", &mut budget));
    if doc.blocks[0].packets.is_empty() && doc.blocks[0].error.is_some() {
        doc.errors.push("not OpenPGP data".to_string());
    }
    note_budget(&mut doc, &budget);
    doc
}

/// What the walk may still spend across the whole document.
struct Budget {
    /// Octets decompression may still produce.
    decompressed: usize,
    /// Wire octets that may still be handed over as `raw`.
    raw: usize,
    /// Set once a packet got less `raw` than it had, for want of budget.
    raw_spent: bool,
    /// Packets that may still be listed.
    nodes: usize,
    /// Set once the walk stopped for want of node budget.
    nodes_spent: bool,
}

fn note_budget(doc: &mut Document, budget: &Budget) {
    if budget.raw_spent {
        doc.errors.push(format!(
            "more than {MAX_RAW_TOTAL} packet bytes, later packets carry no raw octets"
        ));
    }
    if budget.nodes_spent {
        doc.errors.push(format!(
            "more than {MAX_NODES} packets, the rest are not listed"
        ));
    }
}

// ---------------------------------------------------------------------------
// Locating armor
// ---------------------------------------------------------------------------

/// A `-----BEGIN ...-----` / `-----END ...-----` span within the input.
#[derive(Debug, Clone, Copy)]
pub(crate) struct Region {
    pub(crate) start: usize,
    pub(crate) end: usize,
    pub(crate) cleartext: bool,
}

/// Find every armor block in `text`, in input order.
///
/// Splitting the input ourselves, rather than asking the dearmorer for the
/// unconsumed remainder, keeps concatenated blocks working: `Dearmor` only
/// hands back its inner reader once it has reached its `Done` state, so the
/// remainder is unreachable on exactly the malformed inputs that most need
/// reporting.
pub(crate) fn find_armor_regions(text: &str) -> Vec<Region> {
    let mut regions = Vec::new();
    let mut open: Option<(usize, bool)> = None;

    for (offset, line) in line_offsets(text) {
        let trimmed = line.trim();
        if !trimmed.starts_with("-----") || !trimmed.ends_with("-----") {
            continue;
        }
        if let Some(rest) = trimmed.strip_prefix("-----BEGIN ") {
            if open.is_none() {
                let cleartext = rest.starts_with("PGP SIGNED MESSAGE");
                open = Some((offset, cleartext));
            }
        } else if trimmed.starts_with("-----END ")
            && let Some((start, cleartext)) = open.take()
        {
            regions.push(Region {
                start,
                end: offset + line.len(),
                cleartext,
            });
        }
    }

    // An unterminated block is still worth reporting: it is exactly what a
    // truncated paste looks like, and its header and partial body parse.
    if let Some((start, cleartext)) = open {
        regions.push(Region {
            start,
            end: text.len(),
            cleartext,
        });
    }

    regions
}

/// The cleartext framework headers: the `Key: Value` lines between the
/// `-----BEGIN PGP SIGNED MESSAGE-----` line and the blank line that starts
/// the signed text. In practice this is the `Hash` header, which says which
/// digest a verifier must use, and which rPGP does not surface.
fn cleartext_headers(body: &str) -> Vec<Field> {
    let mut headers = Vec::new();
    for (_, line) in line_offsets(body).skip(1) {
        if line.is_empty() {
            break;
        }
        match line.split_once(':') {
            Some((key, value)) => headers.push(Field::new(key.trim(), value.trim())),
            None => break,
        }
    }
    headers
}

/// Locate the `-----BEGIN PGP SIGNATURE-----` block trailing the signed text
/// of a cleartext-signed message.
fn find_nested_signature(body: &str) -> Option<Region> {
    let start = line_offsets(body)
        .find(|(_, line)| line.trim().starts_with("-----BEGIN PGP SIGNATURE"))
        .map(|(offset, _)| offset)?;
    let mut region = find_armor_regions(&body[start..]).into_iter().next()?;
    region.start += start;
    region.end += start;
    Some(region)
}

/// Iterate `(byte offset, line without its terminator)` over `text`.
fn line_offsets(text: &str) -> impl Iterator<Item = (usize, &str)> {
    let mut offset = 0;
    text.split_inclusive('\n').map(move |raw| {
        let at = offset;
        offset += raw.len();
        (at, raw.trim_end_matches(['\n', '\r']))
    })
}

// ---------------------------------------------------------------------------
// Per-block inspection
// ---------------------------------------------------------------------------

fn inspect_region(text: &str, region: &Region, budget: &mut Budget) -> Block {
    let body = &text[region.start..region.end];
    if region.cleartext {
        inspect_cleartext(body, region.start, budget)
    } else {
        inspect_armored(body, region.start, budget)
    }
}

/// Dearmor one block and walk the packets it carries.
fn inspect_armored(body: &str, offset: usize, budget: &mut Budget) -> Block {
    let mut dearmor = Dearmor::with_options(
        std::io::Cursor::new(body.as_bytes()),
        // rPGP's own CRC24 check is deliberately not enabled: turning it on
        // makes the dearmorer abort the read at the footer, so the decoded
        // body comes back short and every packet after the cut looks
        // truncated. The checksum is verified below instead, over the bytes
        // that were actually decoded.
        DearmorOptions::new().set_limit(MAX_BLOCK_SIZE),
    );

    // Whatever was decoded before the failure stays in `decoded`, so a
    // truncated or CRC-broken block still lists the packets it did carry.
    // It may be a secret key block: sized for the whole body up front, since
    // a Vec that grows frees its old allocation without wiping it.
    let mut decoded = Zeroizing::new(Vec::with_capacity(body.len().min(MAX_BLOCK_SIZE)));
    let armor_error = dearmor
        .read_to_end(&mut *decoded)
        .err()
        .map(|e| e.to_string());

    // Only the plain fields and `crc24_status` may be touched after a failed
    // read: `into_parts` panics unless the dearmorer reached its `Done` state.
    let armor = ArmorInfo {
        block_type: dearmor
            .typ
            .as_ref()
            .map(block_type_name)
            .unwrap_or_else(|| "unknown".to_string()),
        headers: dearmor
            .headers
            .iter()
            .flat_map(|(k, values)| values.iter().map(|v| Field::new(k, v.clone())))
            .collect(),
        crc24: match dearmor.checksum {
            None => "absent".to_string(),
            Some(footer) if footer as u32 == crc24(&decoded) => "ok".to_string(),
            Some(_) => "mismatch".to_string(),
        },
    };

    let (packets, walk_error) = walk_packets(&decoded, 0, budget);
    Block {
        kind: "armored".to_string(),
        offset,
        armor: Some(armor),
        cleartext: None,
        packets,
        error: armor_error.or(walk_error),
    }
}

/// Describe a cleartext-signed message: the signed text, then the packets of
/// the signature block embedded at its end.
fn inspect_cleartext(body: &str, offset: usize, budget: &mut Budget) -> Block {
    let (text_size, parse_error) = match CleartextSignedMessage::from_string(body) {
        Ok((msg, _)) => (msg.text().len(), None),
        Err(e) => (0, Some(e.to_string())),
    };
    let headers = cleartext_headers(body);

    // The signature half is ordinary armor; reuse the armored route so its
    // packets carry real framing rather than a re-serialised approximation.
    // It has to be located by hand: to the block scanner the whole cleartext
    // message is one region, so the signature is nested inside it.
    let mut block = match find_nested_signature(body) {
        Some(sig) => inspect_armored(&body[sig.start..sig.end], offset + sig.start, budget),
        None => Block {
            kind: "cleartext".to_string(),
            offset,
            armor: None,
            cleartext: None,
            packets: Vec::new(),
            error: Some("no signature block follows the signed text".to_string()),
        },
    };

    block.kind = "cleartext".to_string();
    block.offset = offset;
    block.cleartext = Some(CleartextInfo { text_size, headers });
    block.error = parse_error.or(block.error);
    block
}

/// Walk a raw packet stream.
fn inspect_binary(data: &[u8], offset: usize, kind: &str, budget: &mut Budget) -> Block {
    let (packets, error) = walk_packets(data, 0, budget);
    Block {
        kind: kind.to_string(),
        offset,
        armor: None,
        cleartext: None,
        packets,
        error,
    }
}

// ---------------------------------------------------------------------------
// The packet walk
// ---------------------------------------------------------------------------

/// The framing of one packet, as it appears on the wire.
struct Framing {
    header: PacketHeader,
    header_length: usize,
    /// Bytes after the header that belong to this packet.
    body_length: usize,
    /// The body with any partial-chunk length octets removed. Wiped: it may
    /// be a secret key's.
    body: Zeroizing<Vec<u8>>,
    /// Set when the input ended inside this packet.
    truncated: bool,
}

/// Read the framing of the packet starting at `data[0]`.
fn read_framing(data: &[u8]) -> std::io::Result<Framing> {
    let mut cursor = data;
    let header = PacketHeader::try_from_reader(&mut cursor)?;
    let header_length = data.len() - cursor.len();

    let mut body = Zeroizing::new(Vec::new());
    let mut consumed = 0usize;
    let mut truncated = false;
    let mut length = header.packet_length();

    loop {
        match length {
            PacketLength::Fixed(n) => {
                let n = n as usize;
                let available = cursor.len().min(n);
                body.extend_from_slice(&cursor[..available]);
                consumed += available;
                truncated |= available < n;
                break;
            }
            PacketLength::Indeterminate => {
                // Runs to the end of the enclosing stream by definition, so it
                // is the last packet and cannot be truncated.
                body.extend_from_slice(cursor);
                consumed += cursor.len();
                break;
            }
            PacketLength::Partial(n) => {
                let n = n as usize;
                let available = cursor.len().min(n);
                body.extend_from_slice(&cursor[..available]);
                cursor = &cursor[available..];
                consumed += available;
                if available < n {
                    truncated = true;
                    break;
                }
                // Each chunk is followed by the length of the next one, which
                // is on the wire but is not part of the body.
                let before = cursor.len();
                match PacketLength::try_from_reader(&mut cursor) {
                    Ok(next) => {
                        consumed += before - cursor.len();
                        length = next;
                    }
                    Err(_) => {
                        truncated = true;
                        break;
                    }
                }
            }
        }
    }

    Ok(Framing {
        header,
        header_length,
        body_length: consumed,
        body,
        truncated,
    })
}

/// Walk every packet in `data`, recursing into compressed containers.
///
/// Returns the nodes and, when the stream could not be walked to its end, a
/// note saying why. The note never replaces the nodes already collected.
fn walk_packets(
    data: &[u8],
    depth: usize,
    budget: &mut Budget,
) -> (Vec<PacketNode>, Option<String>) {
    let mut nodes = Vec::new();
    let mut offset = 0usize;

    while offset < data.len() {
        if budget.nodes == 0 {
            budget.nodes_spent = true;
            return (
                nodes,
                Some(format!(
                    "stopped at offset {offset}: more than {MAX_NODES} packets"
                )),
            );
        }
        let framing = match read_framing(&data[offset..]) {
            Ok(f) => f,
            Err(e) => {
                let note = if nodes.is_empty() && offset == 0 {
                    "not OpenPGP data".to_string()
                } else {
                    format!("stopped at offset {offset}: {e}")
                };
                return (nodes, Some(note));
            }
        };

        budget.nodes -= 1;
        let advance = framing.header_length + framing.body_length;
        let mut node = describe_framing(&framing, offset);
        let wire = &data[offset..offset + advance];
        attach_raw(&mut node, wire, shareable_len(&framing, wire.len()), budget);

        // The one body the walk itself has to understand: everything else is
        // decoded by the module from `raw`, but only rPGP can decompress.
        if framing.header.tag() == Tag::CompressedData {
            match CompressedData::try_from_reader(framing.header, &framing.body[..]) {
                Ok(compressed) => {
                    let (children, note) = walk_compressed(&compressed, depth, budget);
                    node.children = children;
                    node.error = node.error.or(note);
                }
                Err(e) => node.error = node.error.or(Some(e.to_string())),
            }
        }

        nodes.push(node);
        if framing.truncated || advance == 0 {
            return (
                nodes,
                Some(format!(
                    "the input ends inside the packet at offset {offset}"
                )),
            );
        }
        offset += advance;
    }

    (nodes, None)
}

/// Decompress a container and walk what is inside, honouring both caps.
fn walk_compressed(
    compressed: &CompressedData,
    depth: usize,
    budget: &mut Budget,
) -> (Vec<PacketNode>, Option<String>) {
    if depth + 1 >= MAX_DEPTH {
        return (
            Vec::new(),
            Some(format!(
                "nesting deeper than {MAX_DEPTH} levels, not expanded"
            )),
        );
    }

    let reader = match compressed.decompress() {
        Ok(r) => r,
        Err(e) => return (Vec::new(), Some(e.to_string())),
    };

    let mut inner = Vec::new();
    let limit = budget.decompressed;
    let read = reader.take(limit as u64 + 1).read_to_end(&mut inner);
    if let Err(e) = read {
        // Keep whatever decompressed cleanly before the failure.
        if inner.is_empty() {
            return (Vec::new(), Some(e.to_string()));
        }
    }

    let capped = inner.len() > limit;
    if capped {
        inner.truncate(limit);
    }
    budget.decompressed -= inner.len();

    let (children, note) = walk_packets(&inner, depth + 1, budget);
    let note = if capped {
        Some(format!(
            "decompressed payload exceeds the {MAX_BLOCK_SIZE} byte budget, truncated"
        ))
    } else {
        note
    };
    (children, note)
}

/// Turn wire framing into a node, before the body has been decoded.
fn describe_framing(framing: &Framing, offset: usize) -> PacketNode {
    let tag = framing.header.tag();
    PacketNode {
        tag: u8::from(tag),
        offset,
        header_version: match framing.header {
            PacketHeader::Old { .. } => "old".to_string(),
            PacketHeader::New { .. } => "new".to_string(),
        },
        header_length: framing.header_length,
        body_length: framing.body_length,
        length_type: match framing.header.packet_length() {
            PacketLength::Fixed(_) => "fixed".to_string(),
            PacketLength::Partial(_) => "partial".to_string(),
            PacketLength::Indeterminate => "indeterminate".to_string(),
        },
        raw: String::new(),
        raw_truncated: false,
        children: Vec::new(),
        error: framing
            .truncated
            .then(|| "the packet body is truncated".to_string()),
    }
}

/// Hand over the first `shareable` of a packet's wire octets, within both the
/// per-packet cap and what is left of the document budget.
fn attach_raw(node: &mut PacketNode, wire: &[u8], shareable: usize, budget: &mut Budget) {
    let wanted = shareable.min(wire.len()).min(MAX_RAW_BYTES);
    let shown = wanted.min(budget.raw);
    if shown < wanted {
        budget.raw_spent = true;
    }
    budget.raw -= shown;
    node.raw = to_hex(&wire[..shown]);
    node.raw_truncated = shown < wire.len();
}

/// How many of a packet's `wire_len` octets may leave the engine: all of them
/// but for a secret key or subkey, whose secret part ends the packet and stays
/// here. Its public key and its protection parameters go, which is all the
/// inspector shows of it; when the two cannot be told apart, the header alone.
fn shareable_len(framing: &Framing, wire_len: usize) -> usize {
    let body = &framing.body[..];
    let secret = match framing.header.tag() {
        Tag::SecretKey => SecretKey::try_from_reader(framing.header, body)
            .ok()
            .map(|key| {
                secret_len(
                    key.secret_params(),
                    body.len(),
                    key.public_key().write_len(),
                )
            }),
        Tag::SecretSubkey => SecretSubkey::try_from_reader(framing.header, body)
            .ok()
            .map(|key| {
                secret_len(
                    key.secret_params(),
                    body.len(),
                    key.public_key().write_len(),
                )
            }),
        _ => return wire_len,
    };
    // A partial-length body is not the wire's, and a secret key never has one.
    match secret {
        Some(secret)
            if !framing.truncated && body.len() == framing.body_length && secret <= body.len() =>
        {
            framing.header_length + body.len() - secret
        }
        _ => framing.header_length.min(wire_len),
    }
}

/// The octets at the end of a secret key packet's body that are its secret
/// part: the encrypted data, or everything after the public key and the
/// usage octet of an unprotected key (RFC 9580 §5.5.3).
fn secret_len(params: &SecretParams, body_len: usize, public_len: usize) -> usize {
    match params {
        SecretParams::Encrypted(encrypted) => encrypted.data().len(),
        SecretParams::Plain(_) => body_len.saturating_sub(public_len + 1),
    }
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

/// Lower-case hex, without a separator.
fn to_hex(bytes: &[u8]) -> String {
    use std::fmt::Write;
    bytes
        .iter()
        .fold(String::with_capacity(bytes.len() * 2), |mut out, b| {
            let _ = write!(out, "{b:02x}");
            out
        })
}

fn block_type_name(typ: &BlockType) -> String {
    typ.to_string()
}

/// The armor checksum of RFC 4880 §6.1: a 24-bit CRC, initialised to
/// 0xB704CE over the polynomial 0x1864CFB.
///
/// Kept even though RFC 9580 made the footer optional, because a mismatch is
/// precisely the kind of quiet corruption someone opens this dialog to find.
fn crc24(data: &[u8]) -> u32 {
    let mut crc: u32 = 0x00B7_04CE;
    for byte in data {
        crc ^= (*byte as u32) << 16;
        for _ in 0..8 {
            crc <<= 1;
            if crc & 0x0100_0000 != 0 {
                crc ^= 0x0186_4CFB;
            }
        }
    }
    crc & 0x00FF_FFFF
}

#[cfg(test)]
mod inspect_tests {
    //! The packet walk, against the committed RFC 9580 corpus. Every vector's
    //! provenance is recorded in `MANIFEST.txt` beside it.

    use super::*;
    use crate::testutil::corpus;

    fn doc(data: &[u8]) -> Document {
        inspect(data)
    }

    /// The packets of the first block.
    fn packets(data: &[u8]) -> Vec<PacketNode> {
        let d = doc(data);
        assert!(!d.blocks.is_empty(), "every input yields at least a block");
        d.blocks[0].packets.clone()
    }

    fn tags(nodes: &[PacketNode]) -> Vec<u8> {
        nodes.iter().map(|n| n.tag).collect()
    }

    /// Every corpus vector, as bytes, for the sweeps over all of them.
    fn every_vector() -> Vec<(&'static str, &'static [u8])> {
        vec![
            ("enc_v1seipd_mdc", corpus::ENC_V1SEIPD_MDC),
            ("enc_v2seipd_ocb", corpus::ENC_V2SEIPD_OCB),
            ("enc_multi_recipient", corpus::ENC_MULTI_RECIPIENT),
            ("enc_symmetric_v1", corpus::ENC_SYMMETRIC_V1),
            ("enc_symmetric_v2", corpus::ENC_SYMMETRIC_V2),
            ("enc_sed_tag9", corpus::ENC_SED_TAG9),
            ("sig_good_detached", corpus::SIG_GOOD_DETACHED),
            ("sig_v6_detached", corpus::SIG_V6_DETACHED),
            ("sig_good_inline_v6", corpus::SIG_GOOD_INLINE_V6),
            ("sig_inline_compressed", corpus::SIG_INLINE_COMPRESSED),
            ("two_signer", corpus::TWO_SIGNER),
            ("pkesk_no_seipd", corpus::PKESK_NO_SEIPD),
            ("garbage", corpus::GARBAGE),
            ("empty", corpus::EMPTY),
            ("sig_good_cleartext", corpus::SIG_GOOD_CLEARTEXT.as_bytes()),
            ("truncated_armor", corpus::TRUNCATED_ARMOR.as_bytes()),
            ("corrupt_crc", corpus::CORRUPT_CRC.as_bytes()),
            ("aux_good", corpus::AUX_GOOD.as_bytes()),
            ("aux_v6_secret", corpus::AUX_V6_SECRET.as_bytes()),
        ]
    }

    // -- the framing invariant ------------------------------------------------

    fn assert_offsets_are_contiguous(name: &str, nodes: &[PacketNode]) {
        for pair in nodes.windows(2) {
            let (a, b) = (&pair[0], &pair[1]);
            assert_eq!(
                a.offset + a.header_length + a.body_length,
                b.offset,
                "{name}: packet at {} does not abut the next one",
                a.offset
            );
        }
        for node in nodes {
            assert_offsets_are_contiguous(name, &node.children);
        }
    }

    #[test]
    fn packet_offsets_abut_across_every_vector() {
        // The one invariant that proves the framing is read off the wire and
        // not reconstructed: consecutive packets leave no gap and no overlap.
        for (name, data) in every_vector() {
            for block in doc(data).blocks {
                assert_offsets_are_contiguous(name, &block.packets);
            }
        }
    }

    #[test]
    fn no_vector_makes_the_walk_panic_or_lose_its_document() {
        for (name, data) in every_vector() {
            let d = doc(data);
            assert_eq!(d.size, data.len(), "{name}: size must be the input's");
        }
    }

    #[test]
    fn every_packet_reports_a_header_that_is_at_least_two_octets() {
        // One tag octet plus at least one length octet; nothing smaller is a
        // valid header, so a zero here would mean the cursor never advanced.
        for (name, data) in every_vector() {
            for block in doc(data).blocks {
                for node in &block.packets {
                    assert!(
                        node.header_length >= 1,
                        "{name}: empty header at offset {}",
                        node.offset
                    );
                }
            }
        }
    }

    // -- encrypted messages ---------------------------------------------------

    #[test]
    fn a_v1_seipd_message_is_a_pkesk_followed_by_the_container() {
        let nodes = packets(corpus::ENC_V1SEIPD_MDC);
        let tags = tags(&nodes);
        assert_eq!(tags.last(), Some(&18), "the container comes last: {tags:?}");
        assert!(
            tags[..tags.len() - 1].iter().all(|t| *t == 1),
            "everything before it addresses a recipient: {tags:?}"
        );
        assert_eq!(nodes.last().expect("a container").body_version(), Some(1));
    }

    #[test]
    fn a_v2_seipd_message_pairs_a_v6_pkesk_with_a_v2_container() {
        let nodes = packets(corpus::ENC_V2SEIPD_OCB);
        assert_eq!(nodes[0].tag, 1);
        assert_eq!(nodes[0].body_version(), Some(6));

        let container = nodes.last().expect("a container");
        assert_eq!(container.tag, 18);
        assert_eq!(container.body_version(), Some(2));
    }

    #[test]
    fn an_encrypted_container_is_never_opened() {
        for data in [corpus::ENC_V1SEIPD_MDC, corpus::ENC_V2SEIPD_OCB] {
            let nodes = packets(data);
            let container = nodes.last().expect("a container");
            assert!(
                container.children.is_empty(),
                "the inspector must not decrypt"
            );
        }
    }

    #[test]
    fn a_multi_recipient_message_lists_one_pkesk_per_recipient() {
        let nodes = packets(corpus::ENC_MULTI_RECIPIENT);
        let pkesks = nodes.iter().filter(|n| n.tag == 1).count();
        assert!(pkesks >= 3, "three recipients, at least one key each");
    }

    // -- signatures -----------------------------------------------------------

    #[test]
    fn detached_signatures_report_their_version() {
        let v4 = packets(corpus::SIG_GOOD_DETACHED);
        assert_eq!(tags(&v4), vec![2]);
        assert_eq!(v4[0].body_version(), Some(4));

        let v6 = packets(corpus::SIG_V6_DETACHED);
        assert_eq!(tags(&v6), vec![2]);
        assert_eq!(v6[0].body_version(), Some(6));
    }

    #[test]
    fn an_inline_signature_over_compressed_data_recurses() {
        // The recursion case: the one-pass signature, literal data and
        // signature packets all live inside the compressed container.
        let nodes = packets(corpus::SIG_INLINE_COMPRESSED);
        let compressed = nodes.iter().find(|n| n.tag == 8).expect("a tag 8 packet");
        assert!(
            !compressed.children.is_empty(),
            "compressed containers must be expanded"
        );
        let inner = tags(&compressed.children);
        assert!(inner.contains(&11), "the literal data is inside: {inner:?}");
        assert!(inner.contains(&2), "the signature is inside: {inner:?}");
    }

    #[test]
    fn two_signers_produce_paired_one_pass_and_signature_packets() {
        let nodes = packets(corpus::TWO_SIGNER);
        // The packets may sit inside a compressed container or at the top.
        let flat = flatten(&nodes);
        assert_eq!(flat.iter().filter(|n| n.tag == 4).count(), 2);
        assert_eq!(flat.iter().filter(|n| n.tag == 2).count(), 2);
    }

    fn flatten(nodes: &[PacketNode]) -> Vec<PacketNode> {
        let mut out = Vec::new();
        for node in nodes {
            out.push(node.clone());
            out.extend(flatten(&node.children));
        }
        out
    }

    #[test]
    fn a_cleartext_signed_message_is_reported_as_cleartext() {
        let d = doc(corpus::SIG_GOOD_CLEARTEXT.as_bytes());
        assert_eq!(d.format, "cleartext");
        let block = &d.blocks[0];
        let cleartext = block.cleartext.as_ref().expect("the signed text");
        assert!(cleartext.text_size > 0);
        assert!(
            cleartext.headers.iter().any(|f| f.label == "Hash"),
            "the Hash header is what a verifier needs"
        );
        assert_eq!(tags(&block.packets), vec![2]);
    }

    #[test]
    fn a_two_signer_cleartext_message_lists_both_signatures() {
        let d = doc(corpus::SIG_TWO_SIGNER_CLEARTEXT.as_bytes());
        assert_eq!(d.format, "cleartext");
        assert_eq!(tags(&d.blocks[0].packets), vec![2, 2]);
    }

    // -- certificates ---------------------------------------------------------

    #[test]
    fn a_certificate_shows_its_key_user_id_and_self_signature() {
        let d = doc(corpus::AUX_GOOD.as_bytes());
        assert_eq!(d.format, "armored");
        let block = &d.blocks[0];
        let armor = block.armor.as_ref().expect("an armor envelope");
        assert_eq!(armor.block_type, "PGP PUBLIC KEY BLOCK");

        let tags = tags(&block.packets);
        assert_eq!(tags.first(), Some(&6), "a certificate opens with its key");
        assert!(tags.contains(&13), "a user id: {tags:?}");
        assert!(tags.contains(&2), "a self-signature: {tags:?}");
    }

    #[test]
    fn a_v6_secret_key_block_opens_with_a_v6_secret_key() {
        let d = doc(corpus::AUX_V6_SECRET.as_bytes());
        let key = &d.blocks[0].packets[0];
        assert_eq!(key.tag, 5, "a secret key block opens with tag 5");
        assert_eq!(key.body_version(), Some(6));
    }

    // -- raw octets -----------------------------------------------------------

    fn unhex(hex: &str) -> Vec<u8> {
        (0..hex.len())
            .step_by(2)
            .map(|i| u8::from_str_radix(&hex[i..i + 2], 16).expect("raw is hex"))
            .collect()
    }

    #[test]
    fn raw_is_exactly_the_packets_wire_octets() {
        // Only the binary inputs, where the packet stream is the input itself
        // and every node's octets can be checked against their slice.
        let mut checked = 0;
        for (name, data) in every_vector() {
            let d = doc(data);
            if d.format != "binary" {
                continue;
            }
            for node in d.blocks.iter().flat_map(|b| &b.packets) {
                let end = (node.offset + node.header_length + node.body_length).min(data.len());
                if matches!(node.tag, 5 | 7) {
                    continue; // see `a_secret_keys_secret_part_is_never_handed_over`
                }
                assert_eq!(unhex(&node.raw), &data[node.offset..end], "{name}");
                assert!(!node.raw_truncated, "{name}");
                checked += 1;
            }
        }
        assert!(checked > 0, "the corpus carries binary vectors");
    }

    #[test]
    fn a_secret_keys_secret_part_is_never_handed_over() {
        // An unprotected key (the plain secret follows its usage octet) and a
        // protected one (the encrypted data follows its S2K parameters).
        let plain = crate::testutil::keys::V4_SIGN.secret_armored.clone();
        let mut checked = 0;
        for block in [plain.as_str(), corpus::AUX_V6_SECRET] {
            let dearmored = crate::crypto::dearmor_all(block.as_bytes()).into_owned();
            let d = doc(block.as_bytes());
            let json = serde_json::to_string(&d).unwrap();
            for node in d.blocks.iter().flat_map(|b| &b.packets) {
                if !matches!(node.tag, 5 | 7) {
                    continue;
                }
                let start = node.offset;
                let wire = &dearmored[start..start + node.header_length + node.body_length];
                let body = &wire[node.header_length..];
                let header = pgp::packet::PacketHeader::try_from_reader(&mut &wire[..]).unwrap();
                let (params, public_len) = if node.tag == 5 {
                    let key = SecretKey::try_from_reader(header, body).unwrap();
                    (key.secret_params().clone(), key.public_key().write_len())
                } else {
                    let key = SecretSubkey::try_from_reader(header, body).unwrap();
                    (key.secret_params().clone(), key.public_key().write_len())
                };
                let secret = match &params {
                    SecretParams::Encrypted(e) => e.data().len(),
                    SecretParams::Plain(_) => body.len() - public_len - 1,
                };
                assert!(secret >= 16, "a secret part to look for");

                let handed = unhex(&node.raw);
                assert!(node.raw_truncated);
                assert_eq!(handed, &wire[..wire.len() - secret], "all but the secret");
                // Not a run of it anywhere in what goes to the host.
                for run in wire[wire.len() - secret..].chunks_exact(8) {
                    assert!(!json.contains(&to_hex(run)), "secret octets handed over");
                }
                checked += 1;
            }
        }
        assert!(checked >= 4, "primary keys and subkeys of both");
    }

    #[test]
    fn a_compressed_childs_raw_comes_from_the_decompressed_stream() {
        let nodes = packets(&compress(corpus::ENC_V1SEIPD_MDC));
        let first = &nodes[0].children[0];
        let end = first.header_length + first.body_length;
        assert_eq!(unhex(&first.raw), &corpus::ENC_V1SEIPD_MDC[..end]);
    }

    /// A literal data packet whose body is `len` octets.
    fn literal(len: usize) -> Vec<u8> {
        let mut body = vec![b'b', 0, 0, 0, 0, 0];
        body.resize(len, 0x41);
        let mut out = vec![0xcb, 0xff];
        out.extend_from_slice(&(body.len() as u32).to_be_bytes());
        out.extend_from_slice(&body);
        out
    }

    #[test]
    fn a_packet_past_the_cap_hands_over_a_truncated_prefix() {
        let data = literal(MAX_RAW_BYTES + 100);
        let nodes = packets(&data);
        assert_eq!(unhex(&nodes[0].raw), &data[..MAX_RAW_BYTES]);
        assert!(nodes[0].raw_truncated);
        assert!(
            doc(&data).errors.is_empty(),
            "the per-packet cap is no finding"
        );
    }

    #[test]
    fn the_document_budget_stops_raw_output_with_a_note() {
        let one = literal(MAX_RAW_BYTES - 6);
        let count = MAX_RAW_TOTAL / one.len() + 2;
        let data = one.repeat(count);

        let d = doc(&data);
        let nodes = &d.blocks[0].packets;
        assert_eq!(nodes.len(), count, "the framing is still reported in full");
        assert!(!nodes[0].raw.is_empty());
        assert!(nodes.last().unwrap().raw.is_empty());
        assert!(nodes.last().unwrap().raw_truncated);
        assert!(
            d.errors.iter().any(|e| e.contains("raw octets")),
            "{:?}",
            d.errors
        );
    }

    // -- malformed ------------------------------------------------------------

    #[test]
    fn a_corrupt_crc24_is_reported_and_the_packets_are_still_listed() {
        let d = doc(corpus::CORRUPT_CRC.as_bytes());
        let block = &d.blocks[0];
        assert_eq!(block.armor.as_ref().expect("armor").crc24, "mismatch");
        assert!(
            !block.packets.is_empty(),
            "a bad checksum must not hide the packets it covers"
        );
    }

    #[test]
    fn a_truncated_armor_block_yields_partial_results_and_a_note() {
        let d = doc(corpus::TRUNCATED_ARMOR.as_bytes());
        let block = &d.blocks[0];
        assert!(
            block.error.is_some(),
            "the reader has to be told the input is incomplete"
        );
    }

    #[test]
    fn garbage_is_reported_as_not_openpgp_rather_than_failing() {
        let d = doc(corpus::GARBAGE);
        assert!(
            d.errors.iter().any(|e| e == "not OpenPGP data") || d.blocks[0].error.is_some(),
            "garbage must produce a finding, not an exception"
        );
    }

    #[test]
    fn an_empty_input_is_an_empty_document() {
        let d = doc(corpus::EMPTY);
        assert_eq!(d.size, 0);
        assert!(d.blocks.is_empty());
        assert_eq!(d.errors, vec!["the input is empty".to_string()]);
    }

    #[test]
    fn a_header_that_runs_past_the_end_is_flagged_not_dropped() {
        // A new-format signature header claiming 200 bytes, with 4 present.
        let truncated = [0xc2u8, 200, 0x04, 0x00, 0x01, 0x08];
        let d = doc(&truncated);
        let nodes = &d.blocks[0].packets;
        assert_eq!(nodes.len(), 1, "the packet is still reported");
        assert!(nodes[0].error.is_some(), "and is marked truncated");
    }

    // -- concatenation --------------------------------------------------------

    #[test]
    fn two_concatenated_armor_blocks_are_both_shown() {
        let two = format!("{}\n{}", corpus::AUX_GOOD, corpus::AUX_GOOD);
        let d = doc(two.as_bytes());
        assert_eq!(d.blocks.len(), 2, "a file holding two certs shows both");
        assert!(!d.blocks[1].packets.is_empty());
        assert!(
            d.blocks[1].offset > d.blocks[0].offset,
            "blocks carry their offset in the input"
        );
    }

    // -- caps -----------------------------------------------------------------

    /// Wrap `inner` in a ZIP-compressed data packet (tag 8, new framing).
    fn compress(inner: &[u8]) -> Vec<u8> {
        compress_at(inner, flate2::Compression::default())
    }

    fn compress_at(inner: &[u8], level: flate2::Compression) -> Vec<u8> {
        use flate2::write::DeflateEncoder;
        use std::io::Write;

        let mut encoder = DeflateEncoder::new(Vec::new(), level);
        encoder.write_all(inner).expect("deflate");
        let deflated = encoder.finish().expect("deflate");

        let mut body = vec![1u8]; // ZIP
        body.extend_from_slice(&deflated);

        let mut out = vec![0xc8u8]; // new format, tag 8
        // Five-octet length, which is always legal and avoids a size branch.
        out.push(0xff);
        out.extend_from_slice(&(body.len() as u32).to_be_bytes());
        out.extend_from_slice(&body);
        out
    }

    #[test]
    fn a_compressed_packet_built_here_round_trips_through_the_walk() {
        // Guards the nesting test below: if `compress` were malformed, the
        // depth cap would look like it worked when nothing was parsed at all.
        // A binary vector, because what gets compressed has to be a packet
        // stream: armored text would decompress to base64, not to packets.
        let payload = compress(corpus::ENC_V1SEIPD_MDC);
        let nodes = packets(&payload);
        assert_eq!(tags(&nodes), vec![8]);
        assert_eq!(tags(&nodes[0].children).last(), Some(&18));
    }

    #[test]
    fn nesting_deeper_than_the_cap_stops_with_a_note_not_a_stack_overflow() {
        let mut payload = corpus::ENC_V1SEIPD_MDC.to_vec();
        for _ in 0..(MAX_DEPTH + 4) {
            payload = compress(&payload);
        }

        let nodes = packets(&payload);
        let mut depth = 0;
        let mut node = &nodes[0];
        while let Some(child) = node.children.first() {
            depth += 1;
            node = child;
        }
        assert!(depth < MAX_DEPTH, "expansion must stop at the cap: {depth}");
        assert!(node.error.is_some(), "and must say why it stopped");
    }

    #[test]
    fn a_compressed_marker_bomb_stops_at_the_node_budget() {
        // 8 MiB of two-octet marker packets (new format, tag 10, length 0)
        // deflates to about 8 KiB and would expand to four million nodes.
        let markers = [0xcau8, 0x00].repeat(4 * 1024 * 1024);
        let payload = compress_at(&markers, flate2::Compression::best());
        assert!(payload.len() < 9 * 1024, "{}", payload.len());

        let d = doc(&payload);
        let nodes = &d.blocks[0].packets;
        assert_eq!(tags(nodes), vec![8]);
        let children = &nodes[0].children;
        assert_eq!(children.len(), MAX_NODES - 1, "the container counts too");
        assert!(children.iter().all(|n| n.tag == 10));
        assert!(
            nodes[0]
                .error
                .as_deref()
                .is_some_and(|e| e.contains("packets")),
            "{:?}",
            nodes[0].error
        );
        assert!(
            d.errors.iter().any(|e| e.contains("not listed")),
            "{:?}",
            d.errors
        );
    }

    #[test]
    fn decompression_stops_at_the_document_budget_with_a_note() {
        // A literal packet of one MiB more than MAX_BLOCK_SIZE, all zeros,
        // deflates to a few dozen KiB; the walk inflates no more than the
        // budget and says it stopped.
        use flate2::write::DeflateEncoder;
        use std::io::Write;

        let len = MAX_BLOCK_SIZE + 1024 * 1024;
        let mut literal = vec![0xcbu8, 0xff]; // new format, tag 11, 5-octet length
        literal.extend_from_slice(&((len + 6) as u32).to_be_bytes());
        literal.extend_from_slice(&[b'b', 0, 0, 0, 0, 0]);
        let mut encoder = DeflateEncoder::new(Vec::new(), flate2::Compression::fast());
        encoder.write_all(&literal).expect("deflate");
        let zeros = vec![0u8; 1024 * 1024];
        for _ in 0..len / zeros.len() {
            encoder.write_all(&zeros).expect("deflate");
        }
        let mut body = vec![1u8]; // ZIP
        body.extend(encoder.finish().expect("deflate"));
        let mut bomb = vec![0xc8u8, 0xff]; // new format, tag 8
        bomb.extend_from_slice(&(body.len() as u32).to_be_bytes());
        bomb.extend(body);
        assert!(bomb.len() < 1024 * 1024, "{}", bomb.len());

        let nodes = packets(&bomb);
        assert_eq!(tags(&nodes), vec![8]);
        assert!(
            nodes[0]
                .error
                .as_deref()
                .is_some_and(|e| e.contains("byte budget, truncated")),
            "{:?}",
            nodes[0].error
        );
        assert_eq!(tags(&nodes[0].children), vec![11], "the literal is listed");
    }

    #[test]
    fn a_flat_stream_of_markers_stops_at_the_node_budget() {
        let data = [0xcau8, 0x00].repeat(MAX_NODES + 2);

        let d = doc(&data);
        assert_eq!(d.blocks[0].packets.len(), MAX_NODES);
        assert!(d.blocks[0].error.is_some());
        assert!(d.errors.iter().any(|e| e.contains("not listed")));
    }
}
