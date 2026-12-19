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

//! Key package v3: round trips through every protection, the index tree and
//! what it says, reads of one block, and the ways a damaged, changed or
//! foreign file must fail.

use super::*;
use crate::testutil::keys::{V4_SIGN, V6_SIGN};
use crate::testutil::rfc9580::{A3_V6_CERT, A5_V6_SECRET_LOCKED};

const NOW: u64 = 1_700_000_000;

fn binary(armored: &str) -> Vec<u8> {
    crate::crypto::dearmor_all(armored.as_bytes()).into_owned()
}

fn signer_and_peer() -> Vec<Vec<u8>> {
    vec![
        binary(&V4_SIGN.secret_armored),
        binary(&V6_SIGN.public_armored),
    ]
}

fn write(keys: &[Vec<u8>], request: ProtectionRequest) -> Result<WrittenPackage, GfrStatus> {
    let refs: Vec<&[u8]> = keys.iter().map(Vec::as_slice).collect();
    write_package(&refs, request, NOW)
}

fn write_plain() -> WrittenPackage {
    write(&signer_and_peer(), ProtectionRequest::Plain).expect("write")
}

fn open_plain(written: &WrittenPackage) -> OpenPackage {
    let secret = written.secret.as_ref().expect("plain package has a secret");
    open_package(&written.package, Unlock::Secret(secret)).expect("open")
}

fn fpr_bytes(hex_fpr: &str) -> Vec<u8> {
    hex::decode(hex_fpr).unwrap()
}

#[test]
fn a_plain_package_round_trips_its_keys() {
    let written = write_plain();
    assert!(written.key_file.is_none());
    assert!(matches!(written.header.protection, Protection::Plain(_)));
    assert_eq!(written.header.key_count, 2);

    let pack = open_plain(&written);
    assert_eq!(pack.header, written.header);
    let keys = pack.keys().unwrap();
    assert_eq!(keys.len(), 2);

    let signer = &keys[0];
    assert_eq!(signer.fpr_hex(), V4_SIGN.primary_fpr);
    assert!(signer.has_secret());
    assert_eq!(signer.primary_user_id(), "V4 Fixture <v4@example.test>");
    assert_eq!(signer.subkeys.len(), 2);
    let secret = pack.secret_key(signer).unwrap().expect("a secret block");
    let key = SignedSecretKey::from_bytes(&secret[..]).expect("secret parses");
    assert_eq!(
        key.primary_key.fingerprint().as_bytes(),
        signer.fingerprint.as_slice()
    );

    let peer = &keys[1];
    assert_eq!(peer.fpr_hex(), V6_SIGN.primary_fpr);
    assert!(!peer.has_secret());
    assert!(pack.secret_key(peer).unwrap().is_none());
    SignedPublicKey::from_bytes(&peer.public_key[..]).expect("public parses");
}

#[test]
fn the_digest_is_the_sha256_of_the_binary_certificate() {
    let pack = open_plain(&write_plain());
    let (cert, _) = SignedPublicKey::from_string(&V6_SIGN.public_armored).unwrap();
    let mut bytes = Vec::new();
    cert.to_writer(&mut bytes).unwrap();
    assert_eq!(
        pack.keys().unwrap()[1].digest,
        Sha256::digest(&bytes).to_vec()
    );
}

#[test]
fn the_header_is_cbor() {
    let written = write_plain();
    let len = header_len(&written.package).unwrap();
    let raw = &written.package[MAGIC.len() + 4..MAGIC.len() + 4 + len];
    let value: ciborium::Value = ciborium::from_reader(raw).expect("standard CBOR");
    let map = value.as_map().expect("a CBOR map");
    let field = |name: &str| {
        map.iter()
            .find(|(k, _)| k.as_text() == Some(name))
            .map(|(_, v)| v.clone())
    };
    assert_eq!(
        field("key_count").and_then(|v| v.as_integer()),
        Some(2.into())
    );
    assert_eq!(
        field("package_id").and_then(|v| v.as_bytes().map(Vec::len)),
        Some(PACKAGE_ID_LEN)
    );
}

#[test]
fn a_pin_package_opens_only_with_its_pin_and_its_own_key_file() {
    let pin = || ProtectionRequest::Pin(Zeroizing::new(b"4711".to_vec()));
    let written = write(&signer_and_peer(), pin()).expect("write");
    assert!(written.secret.is_none());
    assert_eq!(written.header.protection, Protection::PinFile);
    let key_file = written
        .key_file
        .as_ref()
        .expect("a PIN package has a key file");
    assert!(key_file.starts_with(KEY_FILE_MAGIC));

    let pack = open_package(
        &written.package,
        Unlock::Pin {
            pin: b"4711",
            key_file,
        },
    )
    .expect("open");
    assert_eq!(pack.keys().unwrap().len(), 2);

    let wrong = open_package(
        &written.package,
        Unlock::Pin {
            pin: b"0000",
            key_file,
        },
    );
    assert_eq!(wrong.err(), Some(GfrStatus::ErrorWrongPassword));

    let other = write(&signer_and_peer(), pin()).expect("write");
    let foreign = open_package(
        &written.package,
        Unlock::Pin {
            pin: b"4711",
            key_file: other.key_file.as_ref().unwrap(),
        },
    );
    assert_eq!(foreign.err(), Some(GfrStatus::ErrorInvalidInput));
}

#[test]
fn the_wrong_kind_of_unlock_is_refused() {
    let written = write_plain();
    let as_pin = open_package(
        &written.package,
        Unlock::Pin {
            pin: b"x",
            key_file: b"x",
        },
    );
    assert_eq!(as_pin.err(), Some(GfrStatus::ErrorInvalidInput));
}

#[test]
fn another_secret_does_not_open_a_package() {
    let written = write_plain();
    let other = write_plain();
    let result = open_package(
        &written.package,
        Unlock::Secret(other.secret.as_ref().unwrap()),
    );
    assert_eq!(result.err(), Some(GfrStatus::ErrorWrongPassword));
}

/// The package with its header replaced by `header`, re-encoded.
fn with_header(package: &[u8], header: &Header) -> Vec<u8> {
    let old_end = MAGIC.len() + 4 + header_len(package).unwrap();
    let raw = to_cbor(header).unwrap();
    let mut bytes = MAGIC.to_vec();
    bytes.extend((raw.len() as u32).to_be_bytes());
    bytes.extend(raw);
    bytes.extend(&package[old_end..]);
    bytes
}

#[test]
fn a_changed_header_breaks_the_index() {
    let written = write_plain();
    let mut header = written.header.clone();
    header.generated_at += 1;
    let bytes = with_header(&written.package, &header);
    assert_eq!(read_header(&bytes).unwrap().generated_at, NOW + 1);

    let result = open_package(&bytes, Unlock::Secret(written.secret.as_ref().unwrap()));
    assert_eq!(result.err(), Some(GfrStatus::ErrorDataCorrupted));
}

#[test]
fn a_changed_or_truncated_block_fails_only_where_it_is_read() {
    let written = write_plain();
    let secret = written.secret.as_ref().unwrap();

    // The second key's block ends in its public part and an empty secret
    // length. Change the public part: the first key still reads, the second
    // does not.
    let mut flipped = written.package.clone();
    let at = flipped.len() - 5;
    flipped[at] ^= 1;
    let pack = open_package(&flipped, Unlock::Secret(secret)).expect("the index is intact");
    let first = pack.find(&V4_SIGN.primary_fpr).unwrap().expect("first key");
    assert!(pack.secret_key(&first.entry).unwrap().is_some());
    assert_eq!(
        pack.find(&V6_SIGN.primary_fpr).err(),
        Some(GfrStatus::ErrorDataCorrupted)
    );

    let cut = &written.package[..written.package.len() - 20];
    let pack = open_package(cut, Unlock::Secret(secret)).expect("the index is intact");
    assert_eq!(pack.keys().err(), Some(GfrStatus::ErrorDataCorrupted));

    let header_only = &written.package[..MAGIC.len() + 2];
    assert_eq!(
        read_header(header_only).err(),
        Some(GfrStatus::ErrorDataCorrupted)
    );
}

#[test]
fn parts_cannot_be_swapped() {
    // Two public keys, so the parts are their two metadata parts back to back.
    let keys = vec![
        binary(&V4_SIGN.public_armored),
        binary(&V6_SIGN.public_armored),
    ];
    let written = write(&keys, ProtectionRequest::Plain).unwrap();
    let pack = open_plain(&written);
    let parts_at = pack.parts_at as usize;
    let second = pack.primaries().unwrap()[1].parts.meta_at as usize;
    let mut bytes = written.package[..parts_at].to_vec();
    bytes.extend(&written.package[parts_at + second..]);
    bytes.extend(&written.package[parts_at..parts_at + second]);

    let swapped = open_package(&bytes, Unlock::Secret(written.secret.as_ref().unwrap())).unwrap();
    assert_eq!(
        swapped.find(&V4_SIGN.primary_fpr).err(),
        Some(GfrStatus::ErrorDataCorrupted)
    );
}

#[test]
fn other_files_are_not_packages() {
    assert!(!is_package(b"GFSEC2 a version 2 key package"));
    assert_eq!(read_header(b"").err(), Some(GfrStatus::ErrorInvalidData));
    assert_eq!(
        read_header(V4_SIGN.public_armored.as_bytes()).err(),
        Some(GfrStatus::ErrorInvalidData)
    );
}

#[test]
fn a_package_for_a_newer_reader_is_refused_before_unlocking() {
    let written = write_plain();
    let mut header = written.header.clone();
    header.min_reader = FORMAT_VERSION + 1;
    assert_eq!(
        read_header(&with_header(&written.package, &header)).err(),
        Some(GfrStatus::ErrorUnsupportedFeature)
    );
}

/// `value` as a CBOR map with `extra` set (added or replaced).
fn cbor_with(value: &impl Serialize, extra: &[(&str, ciborium::Value)]) -> Vec<u8> {
    let mut map = ciborium::Value::serialized(value)
        .unwrap()
        .into_map()
        .unwrap();
    for (name, v) in extra {
        map.retain(|(k, _)| k.as_text() != Some(name));
        map.push((ciborium::Value::Text((*name).into()), v.clone()));
    }
    let mut out = Vec::new();
    ciborium::into_writer(&ciborium::Value::Map(map), &mut out).unwrap();
    out
}

#[test]
fn a_header_from_a_newer_compatible_version_reads() {
    // A later writer added a field and said so in `version`, but older
    // readers can still read it: `min_reader` stays.
    let written = write_plain();
    let raw = cbor_with(
        &written.header,
        &[("version", 7.into()), ("future_field", "ignored".into())],
    );
    let header: Header = from_versioned_cbor(&raw, "the key package").expect("readable");
    assert_eq!(header.version, 7);
    assert_eq!(header.key_count, written.header.key_count);
}

#[test]
fn a_header_this_reader_is_too_old_for_is_refused_whatever_its_shape() {
    // A future protection this reader cannot even decode: the version check
    // comes first, so it says "newer", not "damaged".
    let raw = cbor_with(
        &std::collections::BTreeMap::from([("protection", "Quantum")]),
        &[("version", 9.into()), ("min_reader", 9.into())],
    );
    assert_eq!(
        from_versioned_cbor::<Header>(&raw, "the key package").err(),
        Some(GfrStatus::ErrorUnsupportedFeature)
    );
    assert!(crate::err::last_error().contains("newer version"));
}

#[test]
fn a_key_file_asking_for_more_work_than_any_writer_is_refused() {
    let pin = || ProtectionRequest::Pin(Zeroizing::new(b"4711".to_vec()));
    let written = write(&signer_and_peer(), pin()).unwrap();
    let raw = &written.key_file.as_ref().unwrap()[KEY_FILE_MAGIC.len()..];
    let file: KeyFile = from_cbor(raw, "the key file").unwrap();
    let costly = [
        KeyFile {
            m_kib: 1024 * 1024,
            ..file.clone()
        },
        KeyFile {
            t: 16,
            ..file.clone()
        },
        KeyFile {
            p: 16,
            ..file.clone()
        },
        KeyFile { p: 0, ..file },
    ];
    for hostile in costly {
        let mut bytes = KEY_FILE_MAGIC.to_vec();
        bytes.extend(to_cbor(&hostile).unwrap());
        // Refused before deriving anything: no wrong-PIN answer, which would
        // mean the work was done.
        let result = open_package(
            &written.package,
            Unlock::Pin {
                pin: b"4711",
                key_file: &bytes,
            },
        );
        assert_eq!(result.err(), Some(GfrStatus::ErrorDataCorrupted));
    }
}

#[test]
fn the_plain_key_is_written_without_its_buffer_growing() {
    let secret: Vec<u8> = (0u8..32).collect();
    let text = plain_key_text(&secret);
    assert_eq!(*text, format!("{PLAIN_KEY_PREFIX}{}", hex::encode(&secret)));
    assert_eq!(text.capacity(), text.len());
    assert_eq!(*parse_plain_key(&text).unwrap(), secret);
}

#[test]
fn a_key_file_from_a_newer_version_is_refused_as_such() {
    let pin = || ProtectionRequest::Pin(Zeroizing::new(b"4711".to_vec()));
    let written = write(&signer_and_peer(), pin()).unwrap();
    let raw = &written.key_file.as_ref().unwrap()[KEY_FILE_MAGIC.len()..];
    let file: KeyFile = from_cbor(raw, "the key file").unwrap();
    let mut newer = KEY_FILE_MAGIC.to_vec();
    newer.extend(cbor_with(
        &file,
        &[("min_reader", (FORMAT_VERSION + 1).into())],
    ));
    let result = open_package(
        &written.package,
        Unlock::Pin {
            pin: b"4711",
            key_file: &newer,
        },
    );
    assert_eq!(result.err(), Some(GfrStatus::ErrorUnsupportedFeature));
}

#[test]
fn metadata_with_unknown_fields_reads() {
    let pack = open_plain(&write_plain());
    let entry = pack.find(&V4_SIGN.primary_fpr).unwrap().unwrap().entry;
    let raw = cbor_with(&entry, &[("photo", ciborium::Value::Bytes(vec![1, 2, 3]))]);
    let read: KeyEntry = from_cbor(&raw, "a key").expect("unknown fields are ignored");
    assert_eq!(read.fingerprint, entry.fingerprint);
    assert_eq!(read.user_ids, entry.user_ids);
}

#[test]
fn wider_nodes_from_a_newer_writer_read() {
    // A later writer appended fields to every node and said how wide they
    // are; this reader steps over the part it does not know.
    let keys = signer_and_peer();
    let refs: Vec<&[u8]> = keys.iter().map(Vec::as_slice).collect();
    let written =
        write_package_with(&refs, ProtectionRequest::Plain, NOW, NODE_LEN + 32, 4, None).unwrap();
    assert_eq!(written.header.node_len as usize, NODE_LEN + 32);
    let pack = open_plain(&written);

    let found = pack.find("v4@example.test").unwrap().expect("found");
    assert!(pack.secret_key(&found.entry).unwrap().is_some());
    assert!(pack.find(V4_SIGN.sign_subkey_fpr()).unwrap().is_some());
    assert_eq!(pack.primaries().unwrap().len(), 2);
    assert_eq!(pack.keys().unwrap().len(), 2);
}

#[test]
fn a_header_without_node_len_has_the_original_nodes() {
    let written = write_plain();
    let mut map = ciborium::Value::serialized(&written.header)
        .unwrap()
        .into_map()
        .unwrap();
    map.retain(|(k, _)| k.as_text() != Some("node_len"));
    let mut raw = Vec::new();
    ciborium::into_writer(&ciborium::Value::Map(map), &mut raw).unwrap();
    let header: Header = from_versioned_cbor(&raw, "the key package").unwrap();
    assert_eq!(header.node_len as usize, NODE_LEN);
}

#[test]
fn nodes_narrower_than_this_reader_knows_are_damage() {
    let written = write_plain();
    let mut header = written.header.clone();
    header.node_len = (NODE_LEN - 1) as u32;
    assert_eq!(
        read_header(&with_header(&written.package, &header)).err(),
        Some(GfrStatus::ErrorDataCorrupted)
    );
}

/// [`signer_and_peer`] (14 nodes) sealed `page_nodes` nodes to an index page.
fn write_paged(page_nodes: u32) -> WrittenPackage {
    let keys = signer_and_peer();
    let refs: Vec<&[u8]> = keys.iter().map(Vec::as_slice).collect();
    write_package_with(
        &refs,
        ProtectionRequest::Plain,
        NOW,
        NODE_LEN,
        page_nodes,
        None,
    )
    .unwrap()
}

#[test]
fn every_page_size_reads_the_same_index() {
    for page_nodes in [1, 2, 4, 8, 16, 64] {
        let written = write_paged(page_nodes);
        assert_eq!(written.header.node_count, 14);
        assert_eq!(written.header.index_page_nodes, page_nodes);
        let pack = open_plain(&written);
        assert_eq!(pack.page_count(), 14usize.div_ceil(page_nodes as usize));
        assert_eq!(pack.keys().unwrap().len(), 2, "page_nodes={page_nodes}");
        for id in [
            V4_SIGN.primary_fpr.as_str(),
            &V4_SIGN.primary_fpr[24..],
            V4_SIGN.enc_subkey_fpr(),
            V6_SIGN.primary_fpr.as_str(),
            "v6@example.test",
        ] {
            assert!(
                pack.find(id).unwrap().is_some(),
                "page_nodes={page_nodes} {id}"
            );
        }
        assert!(pack.find("nobody@example.test").unwrap().is_none());
    }
}

#[test]
fn a_lookup_decrypts_only_the_pages_on_its_path() {
    // One node a page: a walk down a tree of 14 nodes (4 levels) reads the
    // first page when the package is unlocked and at most 3 more.
    let pack = open_plain(&write_paged(1));
    assert_eq!(pack.page_reads.get(), 1, "unlocking reads the first page");
    let found = pack
        .find_node(KIND_FPR, &fpr_bytes(&V6_SIGN.primary_fpr))
        .unwrap();
    assert!(found.is_some());
    assert!(
        pack.page_reads.get() <= 4,
        "{} pages",
        pack.page_reads.get()
    );
}

#[test]
fn a_reader_keeps_few_pages_and_always_the_first() {
    let pack = open_plain(&write_paged(1));
    pack.components().unwrap();
    assert_eq!(pack.pages.borrow().len(), 1, "a scan keeps no page");

    for i in 0..pack.header.node_count as usize {
        pack.node(i).unwrap();
        let pages = pack.pages.borrow();
        assert!(pages.len() <= CACHED_PAGES);
        assert_eq!(pages[0].0, 0, "the first page stays");
    }
    assert_eq!(pack.pages.borrow().len(), CACHED_PAGES);
}

#[test]
fn index_pages_cannot_be_changed_dropped_or_swapped() {
    let written = write_paged(2);
    let secret = written.secret.as_ref().unwrap();
    let pack = open_plain(&written);
    assert_eq!(pack.page_count(), 7, "seven full pages");
    let span = |number: usize| {
        let at = pack.index_at as usize + number * pack.sealed_page;
        at..at + pack.sealed_page
    };
    let scan = |bytes: &[u8]| {
        open_package(bytes, Unlock::Secret(secret)).and_then(|p| p.components().map(|_| ()))
    };
    assert!(scan(&written.package).is_ok());

    let mut flipped = written.package.clone();
    flipped[span(6).end - 1] ^= 1;
    assert_eq!(scan(&flipped).err(), Some(GfrStatus::ErrorDataCorrupted));

    let mut swapped = written.package.clone();
    swapped[span(1)].copy_from_slice(&written.package[span(2)]);
    swapped[span(2)].copy_from_slice(&written.package[span(1)]);
    assert_eq!(scan(&swapped).err(), Some(GfrStatus::ErrorDataCorrupted));

    let mut dropped = written.package[..span(3).start].to_vec();
    dropped.extend(&written.package[span(3).end..]);
    assert_eq!(scan(&dropped).err(), Some(GfrStatus::ErrorDataCorrupted));
}

#[test]
fn a_key_s_components_are_found_without_a_scan() {
    let pack = open_plain(&write_paged(1));
    let all = pack.components().unwrap();
    for primary in pack.primaries().unwrap() {
        let entry = pack.entry(&primary).unwrap();
        let before = pack.page_reads.get();
        let found = pack.key_components(&entry, &primary).unwrap();
        assert!(pack.page_reads.get() - before < pack.page_count());
        let scanned: Vec<_> = all
            .iter()
            .filter(|c| c.same_key(&primary))
            .copied()
            .collect();
        assert_eq!(found, scanned);
        assert_eq!(found.len(), 3);
    }
}

#[test]
fn an_index_page_size_that_is_no_power_of_two_is_damage() {
    let written = write_plain();
    for bad in [0, 3, 96, MAX_PAGE_NODES * 2] {
        let mut header = written.header.clone();
        header.index_page_nodes = bad;
        assert_eq!(
            read_header(&with_header(&written.package, &header)).err(),
            Some(GfrStatus::ErrorDataCorrupted),
            "index_page_nodes={bad}"
        );
    }
}

#[test]
fn keys_are_found_by_every_identifier() {
    let pack = open_plain(&write_plain());
    let fpr = &V4_SIGN.primary_fpr;
    let key_id = pack.keys().unwrap()[0].key_id_hex();

    for query in [
        fpr.clone(),
        fpr.to_lowercase(),
        format!("0x{fpr}"),
        key_id.clone(),
        "v4@example.test".into(),
        "V4 Fixture <V4@Example.Test>".into(),
        "v4 fixture".into(),
    ] {
        let found = pack
            .find(&query)
            .unwrap()
            .unwrap_or_else(|| panic!("{query} not found"));
        assert_eq!(&found.entry.fpr_hex(), fpr, "{query}");
        assert!(found.exact.is_none(), "{query}");
        assert!(!found.component.subkey(), "{query}");
    }

    let sub = V4_SIGN.sign_subkey_fpr();
    // As with gpg, a subkey's fingerprint names the key; only `!` pins it.
    let found = pack.find(sub).unwrap().expect("subkey fingerprint");
    assert_eq!(&found.entry.fpr_hex(), fpr);
    assert!(found.exact.is_none());
    assert!(found.component.subkey());
    assert!(found.component.can(CAP_SIGN));
    let pinned_sub = pack
        .find(&format!("{sub}!"))
        .unwrap()
        .expect("pinned subkey");
    assert_eq!(pinned_sub.exact.as_deref(), Some(sub));

    let pinned = pack
        .find(&format!("{fpr}!"))
        .unwrap()
        .expect("pinned primary");
    assert_eq!(pinned.exact.as_deref(), Some(fpr.as_str()));

    assert!(pack.find("nobody@example.test").unwrap().is_none());
    assert!(pack.find("0123456789ABCDEF").unwrap().is_none());
    assert!(pack.find("").unwrap().is_none());
}

#[test]
fn the_index_answers_without_reading_a_block() {
    let written = write_plain();
    let pack = open_plain(&written);

    // Cut every block away: what the index knows still reads.
    let parts_at = pack.parts_at as usize;
    let index_only = &written.package[..parts_at];
    let pack = open_package(index_only, Unlock::Secret(written.secret.as_ref().unwrap()))
        .expect("the index alone opens");

    let primaries = pack.primaries().unwrap();
    assert_eq!(primaries.len(), 2);
    assert!(primaries[0].has_secret && !primaries[1].has_secret);
    assert!(!primaries[0].protected);
    assert!(!primaries[0].revoked);
    assert!(primaries[0].created_at > 0);
    assert_eq!(
        primaries[1].algo, 27,
        "the V6 fixture is Ed25519 (RFC 9580 §9.1)"
    );

    let v4: Vec<_> = pack
        .components()
        .unwrap()
        .into_iter()
        .filter(|c| c.same_key(&primaries[0]))
        .collect();
    assert_eq!(v4.len(), 3, "the primary and two subkeys");
    assert_eq!(
        v4.iter().map(|c| c.index).collect::<Vec<_>>(),
        [0, 1, 2],
        "in the order of the key's subkeys"
    );
    assert!(v4.iter().any(|c| c.subkey() && c.can(CAP_SIGN)));
    assert!(v4.iter().any(|c| c.can(CAP_ENCRYPT)));
    assert!(v4[0].can(CAP_CERTIFY));

    assert_eq!(pack.keys().err(), Some(GfrStatus::ErrorDataCorrupted));
}

#[test]
fn a_locked_component_is_marked_in_the_index() {
    let keys = vec![binary(A5_V6_SECRET_LOCKED)];
    let written = write(&keys, ProtectionRequest::Plain).unwrap();
    let pack = open_plain(&written);
    assert!(
        pack.components()
            .unwrap()
            .iter()
            .all(|c| c.protected && c.has_secret)
    );
}

#[test]
fn a_secret_subkey_export_marks_only_its_subkey_secret() {
    // The primary goes in as a GnuPG stub, the encryption subkey not at all.
    let only_signing = crate::key::export_secret_subkeys(
        &V4_SIGN.secret_armored,
        &[V4_SIGN.sign_subkey_fpr()],
        false,
    )
    .expect("subkey export");
    let written = write(&[only_signing.to_vec()], ProtectionRequest::Plain).unwrap();
    let pack = open_plain(&written);

    let primary = pack.find(&V4_SIGN.primary_fpr).unwrap().unwrap().component;
    assert!(primary.has_secret && primary.secret_absent && !primary.secret_here());
    assert!(!primary.protected, "a stub has no passphrase to ask for");

    let signing = pack
        .find(V4_SIGN.sign_subkey_fpr())
        .unwrap()
        .unwrap()
        .component;
    assert!(signing.secret_here());

    let encryption = pack.find(V4_SIGN.enc_subkey_fpr()).unwrap();
    assert!(
        encryption.is_none_or(|f| !f.component.secret_here()),
        "a subkey left out of the export has no secret here"
    );
}

#[test]
fn a_full_secret_key_has_every_secret_here() {
    let pack = open_plain(&write_plain());
    let primaries = pack.primaries().unwrap();
    let components = pack.components().unwrap();
    let v4: Vec<_> = components
        .iter()
        .filter(|c| c.same_key(&primaries[0]))
        .collect();
    assert!(v4.iter().all(|c| c.secret_here()));
    // A public key has no secret anywhere, and says nothing about one.
    assert!(
        components
            .iter()
            .filter(|c| c.same_key(&primaries[1]))
            .all(|c| !c.has_secret && !c.secret_absent && !c.secret_here())
    );
}

/// A primary component whose key's metadata is at `meta_at`.
fn at_key(meta_at: u32) -> Component {
    Component {
        index: 0,
        has_secret: false,
        secret_absent: false,
        protected: false,
        revoked: false,
        caps: 0,
        created_at: 0,
        expires_at: 0,
        algo: 0,
        parts: Parts {
            meta_at,
            meta_len: 1,
            secret_at: 0,
            secret_len: 0,
        },
    }
}

#[test]
fn the_tree_is_balanced_and_finds_every_node() {
    for n in [1usize, 2, 3, 7, 8, 100, 255, 1000] {
        let nodes: Vec<NodeInput> = (0..n)
            .map(|i| NodeInput {
                kind: KIND_FPR,
                id: Sha256::digest((i as u64).to_be_bytes())[..20].to_vec(),
                component: at_key(i as u32),
            })
            .collect();
        let ids: Vec<Vec<u8>> = nodes.iter().map(|n| n.id.clone()).collect();
        let tree = build_tree(nodes, NODE_LEN);
        assert_eq!(tree.len(), n * NODE_LEN);

        // Every node is the search-tree split of its subtree.
        let key = |at: usize| {
            node_key(&tree[(at - 1) * NODE_LEN..at * NODE_LEN])
                .1
                .to_vec()
        };
        for at in 1..=n {
            for child in [2 * at, 2 * at + 1] {
                if child <= n {
                    assert_eq!(key(child) < key(at), child == 2 * at, "n={n} at={at}");
                }
            }
        }

        for (i, id) in ids.iter().enumerate() {
            let node =
                tree_find(&tree, NODE_LEN, KIND_FPR, id).unwrap_or_else(|| panic!("n={n} i={i}"));
            assert_eq!(Component::decode(&node).parts.meta_at, i as u32);
        }
        assert!(tree_find(&tree, NODE_LEN, KIND_FPR, &[0u8; 20]).is_none());
        assert!(tree_find(&tree, NODE_LEN, KIND_KEY_ID, &ids[0]).is_none());
    }
}

#[test]
fn a_walk_in_order_visits_every_node_sorted() {
    for n in [1usize, 2, 3, 7, 8, 100, 255] {
        let nodes: Vec<NodeInput> = (0..n)
            .map(|i| NodeInput {
                kind: KIND_FPR,
                id: Sha256::digest((i as u64).to_be_bytes())[..20].to_vec(),
                component: at_key(i as u32),
            })
            .collect();
        let tree = build_tree(nodes, NODE_LEN);
        let node = |i: usize| -> Result<Node, std::convert::Infallible> {
            Ok(tree[i * NODE_LEN..(i + 1) * NODE_LEN].try_into().unwrap())
        };
        let mut at = lower_bound(n, node, 0, &[]).unwrap();
        let mut seen = Vec::new();
        while at != 0 {
            seen.push(node_key(&node(at - 1).unwrap()).1.to_vec());
            at = next_in_order(at, n);
        }
        assert_eq!(seen.len(), n, "n={n}");
        assert!(seen.windows(2).all(|w| w[0] < w[1]), "n={n}");
    }
}

#[test]
fn an_address_names_every_key_that_has_it_in_package_order() {
    use crate::testutil::keys::{cfg, generate};
    use crate::types::{GfrKeyAlgo, GfrOpenPGPKeyVersion};

    let key = |uid: &str| {
        let v4 = GfrOpenPGPKeyVersion::V4;
        let secret = generate(uid, &cfg(GfrKeyAlgo::ED25519, true, false, v4), &[]);
        SignedPublicKey::from(secret).to_bytes().unwrap()
    };
    let keys = [
        key("Ann <shared@example.test>"),
        binary(&V4_SIGN.public_armored),
        key("Bob <Shared@Example.test>"),
    ];
    let refs: Vec<&[u8]> = keys.iter().map(Vec::as_slice).collect();
    let written =
        write_package_with(&refs, ProtectionRequest::Plain, NOW, NODE_LEN, 1, None).unwrap();
    let pack = open_plain(&written);

    for query in [
        "shared@example.test",
        "<SHARED@example.test>",
        "Someone <shared@example.test>",
    ] {
        let names: Vec<String> = pack
            .find_all(query)
            .unwrap()
            .iter()
            .map(|f| f.entry.primary_user_id().to_string())
            .collect();
        assert_eq!(
            names,
            ["Ann <shared@example.test>", "Bob <Shared@Example.test>"],
            "{query}"
        );
    }
    assert!(pack.find_all("nobody@example.test").unwrap().is_empty());
    assert!(pack.find_all("<shared>").unwrap().is_empty());
    assert_eq!(
        pack.find_all("@shared@").unwrap().len(),
        2,
        "part of an address"
    );
    assert_eq!(
        pack.find_all("=Bob <Shared@Example.test>").unwrap().len(),
        1
    );
}

#[test]
fn a_short_key_id_decrypts_only_the_keys_it_matches() {
    // The index holds every key ID: a short one used to decrypt every key's
    // metadata once for each of its components.
    let keys = [
        binary(&crate::testutil::keys::V4_NISTP256.public_armored),
        binary(&V4_SIGN.public_armored),
        binary(&V6_SIGN.public_armored),
    ];
    let refs: Vec<&[u8]> = keys.iter().map(Vec::as_slice).collect();
    let written =
        write_package_with(&refs, ProtectionRequest::Plain, NOW, NODE_LEN, 1, None).unwrap();
    let pack = open_plain(&written);

    let sub = V4_SIGN.sign_subkey_fpr();
    let short = &sub[sub.len() - 8..];
    let before = pack.part_reads.get();
    let found = pack.find_all(&format!("0x{short}!")).unwrap();
    assert_eq!(pack.part_reads.get() - before, 1, "one key decrypted, once");
    assert_eq!(found.len(), 1);
    assert_eq!(found[0].entry.fpr_hex(), V4_SIGN.primary_fpr);
    assert!(found[0].component.subkey());
    assert_eq!(found[0].exact.as_deref(), Some(sub));

    let primary = &V4_SIGN.primary_fpr[V4_SIGN.primary_fpr.len() - 8..];
    let found = pack.find_all(primary).unwrap();
    assert_eq!(found.len(), 1);
    assert!(!found[0].component.subkey());
    assert_eq!(found[0].exact, None);
    assert!(pack.find_all("00000000").unwrap().is_empty());
}

#[test]
fn a_shared_e_mail_address_finds_the_first_key() {
    let nodes: Vec<NodeInput> = (0..5u32)
        .map(|i| NodeInput {
            kind: KIND_EMAIL,
            id: email_id("same@example.test"),
            component: at_key(4 - i),
        })
        .collect();
    let tree = build_tree(nodes, NODE_LEN);
    let node = tree_find(&tree, NODE_LEN, KIND_EMAIL, &email_id("same@example.test")).unwrap();
    assert_eq!(Component::decode(&node).parts.meta_at, 0);
}

#[test]
fn a_file_is_read_in_place() {
    let written = write_plain();
    let dir = tempfile::tempdir().unwrap();
    let path = dir.path().join("default.gfpack");
    std::fs::write(&path, &written.package).unwrap();

    let sealed = SealedPackage::from_file(std::fs::File::open(&path).unwrap()).unwrap();
    assert_eq!(sealed.header(), &written.header);
    let pack = sealed
        .unlock(Unlock::Secret(written.secret.as_ref().unwrap()))
        .unwrap();
    let found = pack.find("v4@example.test").unwrap().unwrap();
    assert!(pack.secret_key(&found.entry).unwrap().is_some());
    assert_eq!(pack.keys().unwrap().len(), 2);

    std::fs::write(&path, b"GFKPK3\n").unwrap();
    assert!(SealedPackage::from_file(std::fs::File::open(&path).unwrap()).is_err());
    std::fs::write(&path, b"plain text").unwrap();
    assert_eq!(
        SealedPackage::from_file(std::fs::File::open(&path).unwrap()).err(),
        Some(GfrStatus::ErrorInvalidData)
    );
}

#[test]
fn a_file_is_mapped_and_reads_as_a_reader_does() {
    let written = write_paged(4);
    let secret = written.secret.as_ref().unwrap();
    let dir = tempfile::tempdir().unwrap();
    let path = dir.path().join("default.gfpack");
    std::fs::write(&path, &written.package).unwrap();

    let mapped = SealedPackage::from_file(std::fs::File::open(&path).unwrap()).unwrap();
    assert!(matches!(mapped.source, Source::Mapped(_)));
    let mapped = mapped.unlock(Unlock::Secret(secret)).unwrap();
    let read = SealedPackage::from_reader(Box::new(std::fs::File::open(&path).unwrap()))
        .unwrap()
        .unlock(Unlock::Secret(secret))
        .unwrap();
    assert!(matches!(read.source, Source::Reader(_)));

    assert_eq!(mapped.components().unwrap(), read.components().unwrap());
    for query in ["v4@example.test", V6_SIGN.primary_fpr.as_str(), "Fixture"] {
        let (a, b) = (
            mapped.find(query).unwrap().unwrap(),
            read.find(query).unwrap().unwrap(),
        );
        assert_eq!(a.component, b.component);
        assert_eq!(a.entry.public_key, b.entry.public_key);
        assert_eq!(
            mapped.secret_key(&a.entry).unwrap(),
            read.secret_key(&b.entry).unwrap()
        );
    }

    // A package cut short is refused where a read would pass its end.
    std::fs::write(&path, &written.package[..written.package.len() - 1]).unwrap();
    let cut = SealedPackage::from_file(std::fs::File::open(&path).unwrap())
        .unwrap()
        .unlock(Unlock::Secret(secret))
        .unwrap();
    assert_eq!(cut.keys().err(), Some(GfrStatus::ErrorDataCorrupted));
}

#[cfg(unix)]
#[test]
fn what_is_no_regular_file_is_read_as_it_comes() {
    let sealed = SealedPackage::from_file(std::fs::File::open("/dev/null").unwrap());
    assert_eq!(sealed.err(), Some(GfrStatus::ErrorInvalidData));
}

#[test]
fn unprotected_secrets_are_flagged() {
    let written = write_plain();
    assert!(written.header.secrets_unprotected);

    let public_only = write(&[binary(&V6_SIGN.public_armored)], ProtectionRequest::Plain).unwrap();
    assert!(!public_only.header.secrets_unprotected);

    let locked = write(&[binary(A5_V6_SECRET_LOCKED)], ProtectionRequest::Plain).unwrap();
    assert!(!locked.header.secrets_unprotected);
}

#[test]
fn a_key_without_user_ids_is_still_indexed_by_fingerprint() {
    let written = write(&[binary(A3_V6_CERT)], ProtectionRequest::Plain).unwrap();
    let pack = open_plain(&written);
    let keys = pack.keys().unwrap();
    assert_eq!(keys[0].primary_user_id(), "");
    assert!(pack.find(&keys[0].fpr_hex()).unwrap().is_some());
}

#[test]
fn bad_inputs_are_refused() {
    assert_eq!(
        write(&[], ProtectionRequest::Plain).err(),
        Some(GfrStatus::ErrorInvalidInput)
    );
    let twice = vec![
        binary(&V6_SIGN.public_armored),
        binary(&V6_SIGN.public_armored),
    ];
    assert_eq!(
        write(&twice, ProtectionRequest::Plain).err(),
        Some(GfrStatus::ErrorInvalidInput)
    );
    assert_eq!(
        write(
            &signer_and_peer(),
            ProtectionRequest::Pin(Zeroizing::new(Vec::new()))
        )
        .err(),
        Some(GfrStatus::ErrorInvalidInput)
    );
    for garbage in [
        b"not a key".to_vec(),
        V4_SIGN.public_armored.as_bytes().to_vec(),
    ] {
        assert_eq!(
            write(&[garbage], ProtectionRequest::Plain).err(),
            Some(GfrStatus::ErrorInvalidData)
        );
    }
}

#[test]
fn the_plain_key_text_round_trips() {
    let written = write_plain();
    let secret = written.secret.as_ref().unwrap();
    let text = plain_key_text(secret);
    assert!(text.starts_with(PLAIN_KEY_PREFIX));
    assert_eq!(text.len(), PLAIN_KEY_PREFIX.len() + 64);

    let parsed = parse_plain_key(&format!("  {}\n", text.as_str())).unwrap();
    assert_eq!(parsed.as_slice(), secret.as_slice());
    // The bare digits are accepted too.
    let digits = &text[PLAIN_KEY_PREFIX.len()..];
    assert_eq!(
        parse_plain_key(digits).unwrap().as_slice(),
        secret.as_slice()
    );

    assert_eq!(
        parse_plain_key("gfkp3:abcd").err(),
        Some(GfrStatus::ErrorInvalidInput)
    );
    assert_eq!(
        parse_plain_key("hello").err(),
        Some(GfrStatus::ErrorInvalidInput)
    );
}

/// `fixture` with every component locked by the test passphrase, binary.
/// Each test takes its own fixture: the passphrase cache is process-wide, and
/// a cached passphrase would answer for a test running in parallel.
fn protected(fixture: &crate::testutil::keys::Fixture) -> Vec<u8> {
    fixture
        .protected(crate::testutil::cb::CORRECT_PASSPHRASE)
        .to_bytes()
        .unwrap()
}

#[test]
fn a_protected_key_loses_its_passphrase_for_a_package() {
    let locked = protected(&V6_SIGN);
    let open = crate::key::remove_key_password_internal(
        0,
        &locked,
        Some(crate::testutil::cb::pwd_correct),
    )
    .expect("the test passphrase unlocks the key");
    crate::cache::PASSWORD_CACHE.remove_by_fpr(&V6_SIGN.primary_fpr);

    let key = SignedSecretKey::from_bytes(&open[..]).unwrap();
    assert!(!key.primary_key.secret_params().is_encrypted());
    assert!(
        key.secret_subkeys
            .iter()
            .all(|s| !s.key.secret_params().is_encrypted())
    );

    let locked_package = write(&[locked], ProtectionRequest::Plain).unwrap();
    assert!(!locked_package.header.secrets_unprotected);

    let open_package = write(&[open.to_vec()], ProtectionRequest::Plain).unwrap();
    assert!(open_package.header.secrets_unprotected);
}

#[test]
fn a_stub_stays_a_stub_when_the_passphrase_goes() {
    use crate::testutil::keys::{cfg, generate};
    use crate::types::{GfrKeyAlgo, GfrOpenPGPKeyVersion};
    use pgp::types::Password;
    // A key of its own: the passphrase cache is process-wide.
    let v4 = GfrOpenPGPKeyVersion::V4;
    let mut key = generate(
        "Stub Fixture <stub@example.test>",
        &cfg(GfrKeyAlgo::ED25519, true, false, v4),
        &[cfg(GfrKeyAlgo::ED25519, true, false, v4)],
    );
    let pw = Password::from(crate::testutil::cb::CORRECT_PASSPHRASE);
    let mut rng = rand::rng();
    key.primary_key.set_password(&mut rng, &pw).unwrap();
    key.secret_subkeys[0]
        .key
        .set_password(&mut rng, &pw)
        .unwrap();
    let armored = key
        .to_armored_string(crate::utils::key_armor_opts(key.primary_key.version()))
        .unwrap();
    let primary_fpr = key.primary_key.fingerprint().to_string().to_uppercase();
    let sub_fpr = key.secret_subkeys[0]
        .key
        .fingerprint()
        .to_string()
        .to_uppercase();
    let export = crate::key::export_secret_subkeys(&armored, &[&sub_fpr], false).unwrap();

    let open = crate::key::remove_key_password_internal(
        0,
        &export,
        Some(crate::testutil::cb::pwd_correct),
    )
    .expect("the stub is passed over, the subkey unlocked");
    crate::cache::PASSWORD_CACHE.remove_by_fpr(&primary_fpr);

    let open = SignedSecretKey::from_bytes(&open[..]).unwrap();
    assert!(crate::key::is_gnu_stub(open.primary_key.secret_params()));
    assert!(!open.secret_subkeys[0].key.secret_params().is_encrypted());
    let pack = open_plain(&write(&[open.to_bytes().unwrap()], ProtectionRequest::Plain).unwrap());
    assert!(pack.header.secrets_unprotected);
}

#[test]
fn a_wrong_passphrase_keeps_the_key_protected() {
    let locked = protected(&V4_SIGN);
    let result =
        crate::key::remove_key_password_internal(0, &locked, Some(crate::testutil::cb::pwd_wrong));
    assert_eq!(result.err(), Some(GfrStatus::ErrorBadPassphrase));
}

#[test]
fn an_unprotected_key_needs_no_passphrase() {
    let result =
        crate::key::remove_key_password_internal(0, &binary(&V4_SIGN.secret_armored), None)
            .expect("nothing to unlock");
    let key = SignedSecretKey::from_bytes(&result[..]).unwrap();
    assert_eq!(
        key.primary_key.fingerprint().as_bytes(),
        fpr_bytes(&V4_SIGN.primary_fpr).as_slice()
    );
}

/// An unprotected key from GnuPG whose secret is a 256-bit MPI with a zero
/// first octet; see `resource/lfs/test/gnupg_unprotected/MANIFEST.txt`.
const GNUPG_EDDSA_ZERO_OCTET: &str =
    include_str!("../../../resource/lfs/test/gnupg_unprotected/eddsa_zero_octet.sec.asc");
const GNUPG_EDDSA_ZERO_OCTET_FPR: &str = "8D87155D5279FDA428E725BF6E04B6CAA973A79D";

#[test]
fn an_unprotected_gnupg_key_with_a_zero_octet_is_read() {
    let meta = crate::key::extract_metadata_many_internal(GNUPG_EDDSA_ZERO_OCTET)
        .expect("listed, as an import lists it");
    assert_eq!(meta.len(), 1);
    assert_eq!(
        meta[0].fpr.to_uppercase(),
        GNUPG_EDDSA_ZERO_OCTET_FPR,
        "the key a package import would show"
    );

    let open = crate::key::remove_key_password_internal(0, &binary(GNUPG_EDDSA_ZERO_OCTET), None)
        .expect("nothing to unlock, and nothing refused");
    let key = SignedSecretKey::from_bytes(&open[..]).unwrap();
    assert_eq!(
        key.primary_key.fingerprint().as_bytes(),
        fpr_bytes(GNUPG_EDDSA_ZERO_OCTET_FPR).as_slice()
    );
    let pack = open_plain(&write(&[open.to_vec()], ProtectionRequest::Plain).unwrap());
    assert!(pack.header.secrets_unprotected);
}

/// The packages `scripts/bench_gfpipe.sh` measures gfpipe with: for each
/// count in `GF_BENCH_KEYS` (default `10,1000,10000`), `<count>/default.gfpack`
/// and its `default.gfkey` under `GF_BENCH_DIR`. Key 0 carries its secret and
/// signs; the rest are public, each with a signing and an encryption subkey
/// and the user ID `Bench User <i> <user<i>@bench.test>`.
#[test]
#[ignore = "bench fixture: run by scripts/bench_gfpipe.sh"]
fn deferred_write_bench_packages() {
    use crate::testutil::keys::{cfg, generate};
    use crate::types::{GfrKeyAlgo, GfrOpenPGPKeyVersion};

    let dir = std::path::PathBuf::from(std::env::var("GF_BENCH_DIR").expect("GF_BENCH_DIR"));
    let counts: Vec<usize> = std::env::var("GF_BENCH_KEYS")
        .unwrap_or_else(|_| "10,1000,10000".into())
        .split(',')
        .map(|n| n.trim().parse().expect("GF_BENCH_KEYS is a list of counts"))
        .collect();
    let max = counts.iter().copied().max().unwrap_or(0);

    let v4 = GfrOpenPGPKeyVersion::V4;
    let keys: Vec<Vec<u8>> = (0..max)
        .map(|i| {
            let secret = generate(
                &format!("Bench User {i} <user{i}@bench.test>"),
                &cfg(GfrKeyAlgo::ED25519, true, false, v4),
                &[
                    cfg(GfrKeyAlgo::ED25519, true, false, v4),
                    cfg(GfrKeyAlgo::ED25519, false, true, v4),
                ],
            );
            if i == 0 {
                secret.to_bytes().unwrap()
            } else {
                SignedPublicKey::from(secret).to_bytes().unwrap()
            }
        })
        .collect();

    for count in counts {
        let written = write(&keys[..count], ProtectionRequest::Plain).unwrap();
        let out = dir.join(count.to_string());
        std::fs::create_dir_all(&out).unwrap();
        std::fs::write(out.join("default.gfpack"), &written.package).unwrap();
        let secret = written.secret.as_ref().unwrap();
        std::fs::write(out.join("default.gfkey"), plain_key_text(secret).as_bytes()).unwrap();
        println!(
            "{count} keys: {} nodes, {} bytes",
            written.header.node_count,
            written.package.len()
        );
    }
}

// ---------------------------------------------------------- public only

fn public_keys() -> Vec<Vec<u8>> {
    vec![
        binary(&V4_SIGN.public_armored),
        binary(&V6_SIGN.public_armored),
    ]
}

fn write_public() -> WrittenPackage {
    write(&public_keys(), ProtectionRequest::PublicOnly).expect("write")
}

#[test]
fn a_public_only_package_opens_without_a_key() {
    let written = write_public();
    assert_eq!(written.header.protection, Protection::PublicOnly);
    assert!(written.key_file.is_none() && written.secret.is_none());
    assert!(!written.header.secrets_unprotected);
    assert_eq!(written.header.source_digest, None);

    let pack = open_package(&written.package, Unlock::NoKey).expect("open");
    assert!(pack.public_only());
    let keys = pack.keys().unwrap();
    assert_eq!(keys.len(), 2);
    assert!(keys.iter().all(|k| !k.has_secret()));
    assert!(pack.secret_key(&keys[0]).unwrap().is_none());
    let found = pack.find(&V6_SIGN.primary_fpr).unwrap().expect("found");
    assert_eq!(found.entry.fpr_hex(), V6_SIGN.primary_fpr);
}

#[test]
fn a_public_only_package_takes_no_secret_key() {
    assert_eq!(
        write(&signer_and_peer(), ProtectionRequest::PublicOnly).err(),
        Some(GfrStatus::ErrorInvalidInput)
    );
    assert!(crate::err::last_error().contains("only public keys"));
}

#[test]
fn only_a_public_only_package_needs_the_newer_reader() {
    // Readers of version 3 do not know the protection, so they must refuse
    // it as newer; PIN and plain packages stay readable for them.
    assert_eq!(write_public().header.min_reader, 4);
    assert_eq!(write_plain().header.min_reader, 3);
    let pin = ProtectionRequest::Pin(Zeroizing::new(b"4711".to_vec()));
    assert_eq!(write(&signer_and_peer(), pin).unwrap().header.min_reader, 3);
    assert_eq!(write_plain().header.version, FORMAT_VERSION);
}

#[test]
fn each_package_opens_only_its_own_way() {
    let public = write_public();
    assert_eq!(
        open_package(&public.package, Unlock::Secret(&[0; KEY_LEN])).err(),
        Some(GfrStatus::ErrorInvalidInput)
    );
    let plain = write_plain();
    assert_eq!(
        open_package(&plain.package, Unlock::NoKey).err(),
        Some(GfrStatus::ErrorInvalidInput)
    );
}

#[test]
fn a_changed_public_only_package_is_damage() {
    let written = write_public();
    let mut header = written.header.clone();
    header.generated_at += 1;
    let changed = with_header(&written.package, &header);
    assert_eq!(
        open_package(&changed, Unlock::NoKey).err(),
        Some(GfrStatus::ErrorDataCorrupted)
    );
}

#[test]
fn a_secret_in_a_public_only_package_is_damage() {
    // Anyone can derive the key and seal the index anew, so the reader, not
    // the seal, keeps a secret out: mark a node secret and seal it again.
    let written = write_public();
    let prefix_len = MAGIC.len() + 4 + header_len(&written.package).unwrap();
    let nodes = (written
        .header
        .node_count
        .min(written.header.index_page_nodes)) as usize;
    let sealed_len = nodes * NODE_LEN + TAG_LEN;
    let nonce = written.package[prefix_len..prefix_len + NONCE_LEN].to_vec();
    let at = prefix_len + NONCE_LEN;
    let key = public_data_key(&written.header.package_id).unwrap();
    let aad = page_aad(&written.package[..prefix_len], 0);
    let mut page = open(&key, &nonce, &written.package[at..at + sealed_len], &aad).unwrap();
    page[2] |= FLAG_SECRET;
    let resealed = seal(&key, &nonce, &page, &aad).unwrap();
    let mut forged = written.package.clone();
    forged[at..at + sealed_len].copy_from_slice(&resealed);

    assert_eq!(
        open_package(&forged, Unlock::NoKey).err(),
        Some(GfrStatus::ErrorDataCorrupted)
    );
    assert!(crate::err::last_error().contains("cannot hold a secret key"));
}

#[test]
fn a_key_file_becomes_a_public_only_package() {
    let armored = format!("{}\n{}", V4_SIGN.public_armored, V6_SIGN.public_armored);
    let binary_file: Vec<u8> = public_keys().concat();
    for file in [armored.as_bytes(), &binary_file[..]] {
        let made = public_package_from_key_file(file, NOW).expect("made");
        assert_eq!(made.secrets_left_out, 0);
        let header = &made.written.header;
        assert_eq!(header.protection, Protection::PublicOnly);
        assert_eq!(header.key_count, 2);
        assert_eq!(header.source_digest, Some(Sha256::digest(file).to_vec()));
        let pack = open_package(&made.written.package, Unlock::NoKey).unwrap();
        assert!(pack.find(&V4_SIGN.primary_fpr).unwrap().is_some());
        assert!(pack.find(&V6_SIGN.primary_fpr).unwrap().is_some());
    }
}

#[test]
fn a_key_file_gives_only_the_public_part_of_its_secret_keys() {
    let file = format!("{}\n{}", V4_SIGN.secret_armored, V6_SIGN.public_armored);
    let made = public_package_from_key_file(file.as_bytes(), NOW).expect("made");
    assert_eq!(made.secrets_left_out, 1);
    let pack = open_package(&made.written.package, Unlock::NoKey).unwrap();
    let signer = pack.find(&V4_SIGN.primary_fpr).unwrap().expect("found");
    assert!(!signer.entry.has_secret());
    assert_eq!(signer.entry.subkeys.len(), 2, "its subkeys stay");
    assert!(pack.secret_key(&signer.entry).unwrap().is_none());
}

/// `block`'s packets as a GnuPG keyring holds them: a Trust packet (tag 12)
/// after each one, with a Marker in front and Padding after each User ID.
fn as_in_a_keyring(block: &[u8]) -> Vec<u8> {
    use crate::testutil::packets::{marker_packet, packet, padding_packet};
    use pgp::packet::{Packet, PacketParser};
    use pgp::ser::Serialize;
    let mut out = marker_packet();
    for p in PacketParser::new(std::io::Cursor::new(block)).flatten() {
        let user_id = matches!(p, Packet::UserId(_));
        out.extend(p.to_bytes().expect("packet bytes"));
        out.extend(packet(12, &[0, 0]));
        if user_id {
            out.extend(padding_packet(4));
        }
    }
    out
}

#[test]
fn a_keyring_with_trust_packets_keeps_every_key_whole() {
    // rPGP would stop reading a key at its first Trust packet: the User IDs
    // and subkeys after it would be lost, or join no key at all.
    use pgp::packet::{Packet, PacketParser};
    let file = [
        as_in_a_keyring(&binary(&V4_SIGN.public_armored)),
        as_in_a_keyring(&binary(&V6_SIGN.public_armored)),
    ]
    .concat();
    for file in [file.clone(), armored(&file).into_bytes()] {
        let made = public_package_from_key_file(&file, NOW).expect("made");
        assert_eq!(made.unreadable_left_out, 0);
        assert_eq!(made.written.header.key_count, 2);
        let pack = open_package(&made.written.package, Unlock::NoKey).unwrap();
        for fixture in [&*V4_SIGN, &*V6_SIGN] {
            let found = pack.find(&fixture.primary_fpr).unwrap().expect("found");
            assert_eq!(found.entry.subkeys.len(), 2);
            assert_eq!(found.entry.user_ids.len(), 1);
            let kept = PacketParser::new(std::io::Cursor::new(&found.entry.public_key[..]))
                .flatten()
                .filter(|p| matches!(p, Packet::Trust(_) | Packet::Marker(_) | Packet::Padding(_)))
                .count();
            assert_eq!(kept, 0, "nothing but the key is stored");
        }
    }
}

/// `packets` in a public key block's armor, as they are.
fn armored(packets: &[u8]) -> String {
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
    let mut out = Vec::new();
    pgp::armor::write(
        &Raw(packets),
        pgp::armor::BlockType::PublicKey,
        &mut out,
        None,
        true,
    )
    .unwrap();
    String::from_utf8(out).unwrap()
}

/// A v5 primary key packet (GnuPG's LibrePGP keys), which rPGP refuses,
/// with an unbound User ID after it.
fn unreadable_v5_key() -> Vec<u8> {
    use crate::testutil::packets::packet;
    let mut v5 = vec![5u8, 0x60, 0, 0, 0, 22, 0, 0, 0, 3];
    v5.extend_from_slice(&[1, 2, 3]);
    let mut out = packet(TAG_PUBLIC_KEY, &v5);
    out.extend(packet(13, b"Alice <alice@example.test>"));
    out
}

#[test]
fn a_key_the_engine_cannot_read_is_counted_and_takes_nothing_from_its_neighbour() {
    // Its User ID joined the key before it: the address then named that key.
    use crate::testutil::keys::V4_PRIMARY_ONLY;
    let file = [
        binary(&V4_PRIMARY_ONLY.public_armored),
        unreadable_v5_key(),
        binary(&V6_SIGN.public_armored),
    ]
    .concat();
    for file in [file.clone(), armored(&file).into_bytes()] {
        let made = public_package_from_key_file(&file, NOW).expect("made");
        assert_eq!(made.unreadable_left_out, 1);
        assert_eq!(made.written.header.key_count, 2);
        let pack = open_package(&made.written.package, Unlock::NoKey).unwrap();
        assert!(pack.find("alice@example.test").unwrap().is_none());
        let bare = pack
            .find(&V4_PRIMARY_ONLY.primary_fpr)
            .unwrap()
            .expect("found");
        assert!(!bare.entry.public_key.windows(5).any(|w| w == b"Alice"));
        assert!(pack.find(&V6_SIGN.primary_fpr).unwrap().is_some());
    }

    let made = public_package_from_key_file(&binary(&V6_SIGN.public_armored), NOW).unwrap();
    assert_eq!(made.unreadable_left_out, 0);
}

#[test]
fn a_file_of_keys_the_engine_cannot_read_says_so() {
    assert_eq!(
        public_package_from_key_file(&unreadable_v5_key(), NOW).err(),
        Some(GfrStatus::ErrorInvalidData)
    );
    assert!(crate::err::last_error().contains("cannot read any key"));
}

#[test]
fn a_key_is_named_only_by_its_bound_user_ids_the_primary_first() {
    // gpg finds no key by a User ID its holder never bound or has revoked.
    use crate::testutil::cb;
    use crate::testutil::keys::V4_PRIMARY_ONLY;
    let block = crate::user_id::add_user_id_internal(
        0,
        &V4_PRIMARY_ONLY.secret_armored,
        "Second <second@example.test>",
        Some(cb::pwd_correct),
    )
    .expect("added");
    let block = crate::user_id::add_user_id_internal(
        0,
        &block,
        "Gone <gone@example.test>",
        Some(cb::pwd_correct),
    )
    .expect("added");
    let block = crate::user_id::set_primary_user_id_internal(
        0,
        &block,
        "Second <second@example.test>",
        Some(cb::pwd_correct),
    )
    .expect("primary set");
    let block = crate::user_id::revoke_user_id_internal(
        0,
        &block,
        "Gone <gone@example.test>",
        crate::types::GfrRevocationCode::UserIdInvalid,
        None,
        Some(cb::pwd_correct),
    )
    .expect("revoked");
    let mut file = binary(&block);
    // Anyone can append a User ID packet without a self-signature.
    file.extend(crate::testutil::packets::packet(
        13,
        b"Mallory <mallory@example.test>",
    ));

    let made = public_package_from_key_file(&file, NOW).expect("made");
    let pack = open_package(&made.written.package, Unlock::NoKey).unwrap();
    for gone in ["mallory@example.test", "gone@example.test", "Mallory"] {
        assert!(pack.find(gone).unwrap().is_none(), "{gone}");
        assert!(pack.find_all(gone).unwrap().is_empty(), "{gone}");
    }
    let found = pack
        .find("second@example.test")
        .unwrap()
        .expect("found by its bound address");
    assert_eq!(
        found.entry.user_ids,
        [
            "Second <second@example.test>",
            "Bare Fixture <bare@example.test>"
        ]
    );
    assert_eq!(
        found.entry.primary_user_id(),
        "Second <second@example.test>"
    );
}

#[test]
fn a_file_without_keys_is_no_key_file() {
    for file in [&b""[..], b"hello", b"GFSEC2 a version 2 package"] {
        assert_eq!(
            public_package_from_key_file(file, NOW).err(),
            Some(GfrStatus::ErrorInvalidData)
        );
    }
}

#[test]
fn the_package_crypto_gives_known_answers() {
    // Fixed inputs through every primitive a package is built from: the
    // Argon2id PIN wrap, the keyed BLAKE2b wraps, XChaCha20-Poly1305 and
    // SHA-256. A package written by one build must open in another, so a
    // crate update that changes any of these bytes is a format break.
    let salt = [0x5au8; 16];
    let pin = pin_wrap_key(b"123456", &salt, 64, 1, 1).unwrap();
    let secret = secret_wrap_key(&[0x11u8; KEY_LEN], &salt).unwrap();
    let public = public_data_key(b"package-id").unwrap();
    let nonce = [0x24u8; NONCE_LEN];
    let sealed = seal(&secret, &nonce, b"message", b"aad").unwrap();
    let digest = Sha256::digest(b"message");
    for (name, got, want) in [
        (
            "argon2id",
            hex::encode(*pin),
            "b2a1f6bc16ed0151ce3c9d2aa19886095ee18b1c73522246eafb0c0df89677e9",
        ),
        (
            "blake2b wrap",
            hex::encode(*secret),
            "7f13ef115d7a5a8e9164e03b1478405e753c60ffbe5218cbe81342c641827b66",
        ),
        (
            "blake2b public",
            hex::encode(*public),
            "4adc5d276007f05a4633e2e84c8c7e0c84c3992bd943c287276e9b5795f720a8",
        ),
        (
            "xchacha20-poly1305",
            hex::encode(&sealed),
            "7c9fb4b71f40912b120f430b4b12b70054f374261b0b77",
        ),
        (
            "sha-256",
            hex::encode(digest),
            "ab530a13e45914982b79f9b7e3fba994cfd1f3fb22f71cea1afbf02b460c6d1d",
        ),
    ] {
        assert_eq!(got, want, "{name}");
    }
    assert_eq!(
        &open(&secret, &nonce, &sealed, b"aad").unwrap()[..],
        b"message"
    );
}
