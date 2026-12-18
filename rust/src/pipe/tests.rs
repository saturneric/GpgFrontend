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

//! gfpipe end to end, in process: the exact command lines git, pass, build
//! tools and scripts send gpg, what they parse from the answers, pipes, and
//! every refusal. The gpg interop tests at the end check the output with gpg
//! itself, both ways.

use std::io::Write;
use std::sync::{Arc, Mutex};

use super::*;
use crate::keypack::{ProtectionRequest, plain_key_text, write_package};
use pgp::composed::{Deserializable, SignedPublicKey, SignedSecretKey};
use pgp::types::KeyDetails;

use crate::testutil::keys::{V4_NISTP256, V4_SIGN, V6_SIGN};
use crate::testutil::rfc9580::A5_V6_SECRET_LOCKED;

/// A key as the package takes it: binary.
fn bin(armored: &str) -> Vec<u8> {
    crate::crypto::dearmor_all(armored.as_bytes()).into_owned()
}

/// A writer the test can read back.
#[derive(Clone, Default)]
struct Shared(Arc<Mutex<Vec<u8>>>);

impl Write for Shared {
    fn write(&mut self, buf: &[u8]) -> std::io::Result<usize> {
        self.0.lock().unwrap().extend_from_slice(buf);
        Ok(buf.len())
    }
    fn flush(&mut self) -> std::io::Result<()> {
        Ok(())
    }
}

impl Shared {
    fn bytes(&self) -> Vec<u8> {
        self.0.lock().unwrap().clone()
    }
    fn text(&self) -> String {
        String::from_utf8_lossy(&self.bytes()).into_owned()
    }
}

struct Outcome {
    code: i32,
    stdout: Shared,
    stderr: Shared,
}

/// A package in a fresh gfpipe folder: V4 with its secret, V6 public only.
struct Fixture {
    dir: tempfile::TempDir,
    key: String,
}

impl Fixture {
    fn new() -> Self {
        Self::with(
            &[bin(&V4_SIGN.secret_armored), bin(&V6_SIGN.public_armored)],
            "default",
        )
    }

    fn with(keys: &[Vec<u8>], name: &str) -> Self {
        let dir = tempfile::tempdir().unwrap();
        let keys: Vec<&[u8]> = keys.iter().map(Vec::as_slice).collect();
        let written = write_package(&keys, ProtectionRequest::Plain, 1_700_000_000).unwrap();
        std::fs::write(dir.path().join(format!("{name}.gfpack")), &written.package).unwrap();
        let key = plain_key_text(written.secret.as_ref().unwrap()).to_string();
        Self { dir, key }
    }

    fn env(&self) -> HashMap<String, String> {
        HashMap::from([(ENV_KEY.to_string(), self.key.clone())])
    }

    fn run(&self, argv: &[&str], stdin: &[u8]) -> Outcome {
        self.run_with(argv, stdin, self.env())
    }

    fn run_with(&self, argv: &[&str], stdin: &[u8], env: HashMap<String, String>) -> Outcome {
        let host = Host {
            program: String::new(),
            program_dir: Some(self.dir.path().to_path_buf()),
            version: "2.3.0".into(),
            env,
            ..Default::default()
        };
        run_on(&host, argv, stdin)
    }

    fn file(&self, name: &str, content: &[u8]) -> String {
        let path = self.dir.path().join(name);
        std::fs::write(&path, content).unwrap();
        path.to_string_lossy().into_owned()
    }
}

fn run_on(host: &Host, argv: &[&str], stdin: &[u8]) -> Outcome {
    let stdout = Shared::default();
    let stderr = Shared::default();
    let mut io = Io {
        stdin: Box::new(std::io::Cursor::new(stdin.to_vec())),
        stdout: Box::new(stdout.clone()),
        stderr: Box::new(stderr.clone()),
    };
    let argv: Vec<std::ffi::OsString> = argv.iter().map(std::ffi::OsString::from).collect();
    let code = run(&argv, host, &mut io);
    Outcome {
        code,
        stdout,
        stderr,
    }
}

const PAYLOAD: &[u8] =
    b"tree 4b825dc642cb6eb9a060e54bf8d69288fbee4904\nauthor A <a@b> 0 +0000\n\nmsg\n";

/// What git checks after signing (gpg-interface.c, sign_buffer_gpg).
fn git_accepts_signing(status: &str) -> bool {
    status.starts_with("[GNUPG:] SIG_CREATED ") || status.contains("\n[GNUPG:] SIG_CREATED ")
}

/// What git checks after verifying (verify_gpg_signed_buffer).
fn git_accepts_verification(status: &str) -> bool {
    status.contains("\n[GNUPG:] GOODSIG ") || status.contains("\n[GNUPG:] EXPKEYSIG ")
}

fn git_sign(f: &Fixture, key: &str) -> Outcome {
    f.run(&["--status-fd=2", "-bsau", key], PAYLOAD)
}

#[test]
fn git_can_sign_a_commit() {
    let f = Fixture::new();
    let out = git_sign(&f, &V4_SIGN.primary_fpr);
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert!(
        out.stdout
            .text()
            .starts_with("-----BEGIN PGP SIGNATURE-----")
    );
    assert!(
        git_accepts_signing(&out.stderr.text()),
        "{}",
        out.stderr.text()
    );
    assert!(
        out.stderr
            .text()
            .contains(&format!("KEY_CONSIDERED {} 0", V4_SIGN.primary_fpr))
    );
}

#[test]
fn git_can_sign_with_the_committer_ident_alone() {
    let f = Fixture::new();
    let out = git_sign(&f, "V4 Fixture <v4@example.test>");
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert!(git_accepts_signing(&out.stderr.text()));
}

/// The fingerprints of the keys that signed, from `SIG_CREATED` lines.
fn signed_by(status: &str) -> Vec<String> {
    status
        .lines()
        .filter(|l| l.contains("SIG_CREATED "))
        .filter_map(|l| l.rsplit(' ').next())
        .map(str::to_string)
        .collect()
}

/// The upper-case key IDs a message is encrypted to.
fn encrypted_to(message: &[u8]) -> Vec<String> {
    crate::crypto::sniff_recipients(message)
        .into_iter()
        .map(|r| r.key_id.to_uppercase())
        .collect()
}

fn key_id_of(fpr: &str) -> &str {
    &fpr[fpr.len() - 16..]
}

/// `V4_SIGN` as `--export-secret-subkeys` leaves it for its signing subkey:
/// the primary a stub, the encryption subkey left out.
fn signing_subkey_only() -> Fixture {
    let export = crate::key::export_secret_subkeys(
        &V4_SIGN.secret_armored,
        &[V4_SIGN.sign_subkey_fpr()],
        false,
    )
    .expect("subkey export");
    Fixture::with(&[export.to_vec()], "default")
}

#[test]
fn git_signs_with_the_subkey_its_signing_key_names() {
    let f = Fixture::new();
    let sub = V4_SIGN.sign_subkey_fpr();
    for name in [
        sub.to_string(),
        format!("{sub}!"),
        key_id_of(sub).to_string(),
    ] {
        let out = git_sign(&f, &name);
        assert_eq!(out.code, 0, "{name}: {}", out.stderr.text());
        assert!(git_accepts_signing(&out.stderr.text()), "{name}");
        assert_eq!(signed_by(&out.stderr.text()), [sub], "{name}");
    }
}

#[test]
fn a_subkey_named_without_a_bang_names_its_key_as_with_gpg() {
    // The encryption subkey cannot sign, but without `!` it only names the
    // key, whose signing subkey signs.
    let f = Fixture::new();
    let enc = V4_SIGN.enc_subkey_fpr();
    let out = git_sign(&f, enc);
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert_eq!(signed_by(&out.stderr.text()), [V4_SIGN.sign_subkey_fpr()]);

    // With `!` it is that subkey or nothing.
    let out = git_sign(&f, &format!("{enc}!"));
    assert_ne!(out.code, 0);
    assert!(
        out.stderr.text().contains(&format!("INV_SGNR 9 {enc}!")),
        "{}",
        out.stderr.text()
    );

    // The primary may sign too, but only `!` makes it.
    let primary = &V4_SIGN.primary_fpr;
    let out = git_sign(&f, &format!("{primary}!"));
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert_eq!(signed_by(&out.stderr.text()), [primary.as_str()]);
}

#[test]
fn a_package_of_one_secret_subkey_signs_by_any_name_of_its_key() {
    let f = signing_subkey_only();
    let sub = V4_SIGN.sign_subkey_fpr();
    let primary = &V4_SIGN.primary_fpr;
    for name in [
        primary.clone(),
        key_id_of(primary).to_string(),
        "V4 Fixture <v4@example.test>".into(),
        sub.to_string(),
        format!("{sub}!"),
    ] {
        let out = git_sign(&f, &name);
        assert_eq!(out.code, 0, "{name}: {}", out.stderr.text());
        assert_eq!(signed_by(&out.stderr.text()), [sub], "{name}");

        // What git checks when it verifies: a good signature, and the
        // primary key's fingerprint last on VALIDSIG.
        let sig = f.file("sig.asc", &out.stdout.bytes());
        let verified = f.run(&["--status-fd=1", "--verify", &sig, "-"], PAYLOAD);
        let status = verified.stdout.text();
        assert!(git_accepts_verification(&status), "{name}: {status}");
        let validsig = status
            .lines()
            .find(|l| l.starts_with("[GNUPG:] VALIDSIG "))
            .expect("VALIDSIG");
        assert!(validsig.ends_with(&format!(" {primary}")), "{validsig}");
    }

    // Its primary secret is not here: the primary itself cannot sign. As
    // with gpg, the name is taken and the signing fails.
    let out = git_sign(&f, &format!("{primary}!"));
    assert_ne!(out.code, 0);
    let said = out.stderr.text();
    assert!(!said.contains("INV_SGNR"), "{said}");
    assert!(said.contains("signing failed: No secret key"), "{said}");
}

#[test]
fn a_secret_that_is_not_here_is_listed_as_gpg_lists_it() {
    let f = signing_subkey_only();
    let out = f.run(&["-K"], b"");
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    let text = out.stdout.text();
    assert!(text.lines().any(|l| l.starts_with("sec#  ")), "{text}");
    assert!(text.lines().any(|l| l.starts_with("ssb   ")), "{text}");

    let out = f.run(&["-K", "--with-colons"], b"");
    let text = out.stdout.text();
    let token = |typ: &str| {
        text.lines()
            .find(|l| l.starts_with(&format!("{typ}:")))
            .and_then(|l| l.split(':').nth(14))
            .map(str::to_string)
    };
    assert_eq!(token("sec").as_deref(), Some("#"), "{text}");
    assert_eq!(token("ssb").as_deref(), Some("+"), "{text}");

    // A full key's secrets are all here.
    let text = Fixture::new().run(&["-K"], b"").stdout.text();
    assert!(text.lines().any(|l| l.starts_with("sec   ")), "{text}");
    assert!(!text.contains('#'), "{text}");
}

/// A key with two signing and two encryption subkeys, all made at once.
static TWO_OF_EACH: std::sync::LazyLock<SignedSecretKey> = std::sync::LazyLock::new(|| {
    use crate::testutil::keys::{cfg, generate};
    use crate::types::{GfrKeyAlgo, GfrOpenPGPKeyVersion};
    let v4 = GfrOpenPGPKeyVersion::V4;
    generate(
        "Two Of Each <two@example.test>",
        &cfg(GfrKeyAlgo::ED25519, true, false, v4),
        &[
            cfg(GfrKeyAlgo::ED25519, true, false, v4),
            cfg(GfrKeyAlgo::ED25519, true, false, v4),
            cfg(GfrKeyAlgo::ED25519, false, true, v4),
            cfg(GfrKeyAlgo::ED25519, false, true, v4),
        ],
    )
});

fn two_of_each() -> (Fixture, [String; 4]) {
    let key = &*TWO_OF_EACH;
    let fprs = std::array::from_fn(|i| {
        key.secret_subkeys[i]
            .key
            .fingerprint()
            .to_string()
            .to_uppercase()
    });
    use pgp::ser::Serialize as _;
    (Fixture::with(&[key.to_bytes().unwrap()], "default"), fprs)
}

#[test]
fn every_subkey_named_with_a_bang_signs() {
    let (f, [s1, s2, ..]) = two_of_each();
    let out = f.run(
        &[
            "--status-fd=2",
            "-bsa",
            "-u",
            &format!("{s1}!"),
            "-u",
            &format!("{s2}!"),
        ],
        PAYLOAD,
    );
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert_eq!(signed_by(&out.stderr.text()), [s1.as_str(), s2.as_str()]);
}

#[test]
fn a_subkey_already_chosen_is_skipped_as_with_gpg() {
    let (f, [s1, s2, ..]) = two_of_each();
    // Made at once, the first wins; both names then choose it.
    let out = f.run(&["--status-fd=2", "-bsa", "-u", &s1, "-u", &s2], PAYLOAD);
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert_eq!(signed_by(&out.stderr.text()), [s1.as_str()]);
    assert!(
        out.stderr
            .text()
            .contains("skipped: secret key already present"),
        "{}",
        out.stderr.text()
    );

    let pinned = format!("{s2}!");
    let out = f.run(
        &["--status-fd=2", "-bsa", "-u", &pinned, "-u", &pinned],
        PAYLOAD,
    );
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert_eq!(signed_by(&out.stderr.text()), [s2.as_str()]);
    assert!(
        out.stderr
            .text()
            .contains(&format!("skipped \"{pinned}\": duplicated")),
        "{}",
        out.stderr.text()
    );
}

#[test]
fn every_encryption_subkey_named_with_a_bang_receives() {
    let (f, [_, _, e1, e2]) = two_of_each();
    let (b1, b2) = (format!("{e1}!"), format!("{e2}!"));
    let out = f.run(&["-e", "-r", &b1, "-r", &b2], b"x");
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert_eq!(
        encrypted_to(&out.stdout.bytes()),
        [key_id_of(&e1), key_id_of(&e2)]
    );

    let out = f.run(&["-e", "-r", &b2], b"x");
    assert_eq!(encrypted_to(&out.stdout.bytes()), [key_id_of(&e2)]);

    // Without `!`, both name the key, which gets the message once.
    let out = f.run(&["-e", "-r", &e1, "-r", &e2], b"x");
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert_eq!(encrypted_to(&out.stdout.bytes()), [key_id_of(&e1)]);
    assert!(
        out.stderr
            .text()
            .contains(&format!("{e2}: skipped: public key already present")),
        "{}",
        out.stderr.text()
    );
}

#[test]
fn git_can_verify_what_was_signed() {
    let f = Fixture::new();
    let signed = git_sign(&f, &V4_SIGN.primary_fpr);
    let sig = f.file("sig.asc", &signed.stdout.bytes());

    let out = f.run(
        &[
            "--keyid-format=long",
            "--status-fd=1",
            "--verify",
            &sig,
            "-",
        ],
        PAYLOAD,
    );
    let status = out.stdout.text();
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert!(git_accepts_verification(&status), "{status}");
    assert!(status.contains("TRUST_ULTIMATE"));
    assert!(out.stderr.text().contains("Good signature"));

    // VALIDSIG's tenth field is what git records as the primary key.
    let validsig = status
        .lines()
        .find(|l| l.starts_with("[GNUPG:] VALIDSIG "))
        .unwrap();
    let fields: Vec<&str> = validsig.split(' ').skip(2).collect();
    assert_eq!(fields[9], V4_SIGN.primary_fpr);
    assert_eq!(fields[0], V4_SIGN.sign_subkey_fpr());
}

#[test]
fn a_changed_commit_does_not_verify() {
    let f = Fixture::new();
    let signed = git_sign(&f, &V4_SIGN.primary_fpr);
    let sig = f.file("sig.asc", &signed.stdout.bytes());

    let out = f.run(
        &[
            "--keyid-format=long",
            "--status-fd=1",
            "--verify",
            &sig,
            "-",
        ],
        b"other",
    );
    assert_eq!(out.code, 1);
    assert!(!git_accepts_verification(&out.stdout.text()));
    assert!(out.stdout.text().contains("BADSIG"));
}

#[test]
fn a_signer_outside_the_package_is_unknown() {
    // Signed with a key the package does not hold.
    let other = Fixture::with(&[bin(&V6_SIGN.secret_armored)], "default");
    let signed = other.run(&["-bsa"], PAYLOAD);
    assert_eq!(signed.code, 0, "{}", signed.stderr.text());

    let only_v4 = Fixture::with(&[bin(&V4_SIGN.public_armored)], "default");
    let sig = only_v4.file("sig.asc", &signed.stdout.bytes());
    let out = only_v4.run(&["--status-fd=1", "--verify", &sig, "-"], PAYLOAD);
    // As with gpg: a signature that cannot be checked is an error (2), not
    // a bad signature (1).
    assert_eq!(out.code, 2);
    assert!(out.stdout.text().contains("ERRSIG"));
    assert!(out.stdout.text().contains("NO_PUBKEY"));
    assert!(
        out.stdout
            .text()
            .ends_with("[GNUPG:] FAILURE gpg-exit 33554433\n")
    );
    assert!(
        out.stderr
            .text()
            .contains("gfpipe: Can't check signature: No public key")
    );
}

#[test]
fn a_public_key_in_the_package_is_trusted_fully() {
    let signer = Fixture::with(&[bin(&V6_SIGN.secret_armored)], "default");
    let signed = signer.run(&["-bsa"], PAYLOAD);

    let f = Fixture::new(); // holds V6 as a public key only
    let sig = f.file("sig.asc", &signed.stdout.bytes());
    let out = f.run(&["--status-fd=1", "--verify", &sig, "-"], PAYLOAD);
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert!(out.stdout.text().contains("TRUST_FULLY"));
}

#[test]
fn clear_signed_text_round_trips_through_files() {
    let f = Fixture::new();
    let input = f.file("note.txt", b"hello\n");
    let output = f.dir.path().join("note.txt.asc");
    let out = f.run(
        &["sign", "--clear", "-o", output.to_str().unwrap(), &input],
        b"",
    );
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    let signed = std::fs::read_to_string(&output).unwrap();
    assert!(signed.starts_with("-----BEGIN PGP SIGNED MESSAGE-----"));

    let out = f.run(&["verify", output.to_str().unwrap()], b"");
    assert_eq!(out.code, 0, "{}", out.stderr.text());
}

#[test]
fn encrypted_and_signed_data_round_trips_through_a_pipe() {
    let f = Fixture::new();
    let fpr = V4_SIGN.primary_fpr.as_str();
    let sealed = f.run(&["encrypt", "-a", "-s", "-r", fpr], b"secret data");
    assert_eq!(sealed.code, 0, "{}", sealed.stderr.text());
    assert!(
        sealed
            .stdout
            .text()
            .starts_with("-----BEGIN PGP MESSAGE-----")
    );

    let opened = f.run(&["decrypt", "--status-fd=2"], &sealed.stdout.bytes());
    assert_eq!(opened.code, 0, "{}", opened.stderr.text());
    assert_eq!(opened.stdout.bytes(), b"secret data");
    assert!(opened.stderr.text().contains("[GNUPG:] DECRYPTION_OKAY"));
    assert!(opened.stderr.text().contains("[GNUPG:] GOODSIG"));
}

#[test]
fn only_keys_in_the_package_are_recipients() {
    let f = Fixture::new();
    let out = f.run(&["--status-fd=1", "-e", "-r", "nobody@example.test"], b"x");
    assert_eq!(out.code, 2);
    let err = out.stderr.text();
    assert!(err.contains("gfpipe: nobody@example.test: skipped: No public key"));
    assert!(err.contains("gfpipe: [stdin]: encryption failed: No public key"));
    let status = out.stdout.text();
    assert!(status.contains("[GNUPG:] INV_RECP 1 nobody@example.test\n"));
    assert!(status.contains("[GNUPG:] FAILURE encrypt 9\n"));
    assert!(!status.contains("BEGIN_ENCRYPTION"));
}

#[test]
fn a_message_for_a_key_without_its_secret_cannot_be_decrypted() {
    let f = Fixture::new();
    let sealed = f.run(&["encrypt", "-r", &V6_SIGN.primary_fpr], b"x");
    assert_eq!(sealed.code, 0, "{}", sealed.stderr.text());
    let opened = f.run(&["decrypt", "--status-fd=1"], &sealed.stdout.bytes());
    assert_eq!(opened.code, 2);
    let status = opened.stdout.text();
    assert!(status.contains("[GNUPG:] NO_SECKEY "));
    assert!(status.contains("[GNUPG:] DECRYPTION_FAILED\n"));
    assert!(!status.contains("PLAINTEXT"));
    assert!(
        opened
            .stderr
            .text()
            .contains("gfpipe: decryption failed: No secret key")
    );
}

#[test]
fn a_key_without_its_secret_cannot_sign() {
    let f = Fixture::new();
    let out = f.run(&["--status-fd=1", "-bsau", &V6_SIGN.primary_fpr], PAYLOAD);
    assert_eq!(out.code, 2);
    let err = out.stderr.text();
    assert!(err.contains(&format!(
        "gfpipe: skipped \"{}\": No secret key",
        V6_SIGN.primary_fpr
    )));
    assert!(err.contains("gfpipe: signing failed: No secret key"));
    assert!(
        out.stdout
            .text()
            .contains(&format!("[GNUPG:] INV_SGNR 9 {}", V6_SIGN.primary_fpr))
    );
}

#[test]
fn a_secret_key_with_a_passphrase_is_refused() {
    let f = Fixture::with(&[bin(A5_V6_SECRET_LOCKED)], "default");
    let out = f.run(&["-bsa"], PAYLOAD);
    assert_eq!(out.code, 2);
    assert!(out.stderr.text().contains("has a passphrase"));
}

#[test]
fn key_management_is_refused() {
    let f = Fixture::new();
    let out = f.run(&["--import"], b"");
    assert_eq!(out.code, 2);
    assert!(out.stderr.text().contains("no key management"));
}

#[test]
fn a_plain_package_needs_its_key() {
    let f = Fixture::new();
    let out = f.run_with(&["-bsa"], PAYLOAD, HashMap::new());
    assert_eq!(out.code, 2);
    assert!(out.stderr.text().contains(ENV_KEY));

    let wrong = HashMap::from([(ENV_KEY.to_string(), format!("gfkp3:{}", "00".repeat(32)))]);
    let out = f.run_with(&["-bsa"], PAYLOAD, wrong);
    assert_eq!(out.code, 2);
    assert!(out.stderr.text().contains("does not open"));

    let key_file = f.file("key.txt", f.key.as_bytes());
    let from_file = HashMap::from([(ENV_KEY_FILE.to_string(), key_file)]);
    assert_eq!(f.run_with(&["-bsa"], PAYLOAD, from_file).code, 0);
}

/// A gfpipe folder holding only `files`, run with no environment.
struct Folder {
    dir: tempfile::TempDir,
}

impl Folder {
    fn new(files: &[(&str, &[u8])]) -> Self {
        let dir = tempfile::tempdir().unwrap();
        for (name, content) in files {
            std::fs::write(dir.path().join(name), content).unwrap();
        }
        Self { dir }
    }

    fn path(&self, name: &str) -> String {
        self.dir.path().join(name).to_string_lossy().into_owned()
    }

    fn read(&self, name: &str) -> Option<Vec<u8>> {
        std::fs::read(self.dir.path().join(name)).ok()
    }

    fn run(&self, argv: &[&str], stdin: &[u8], env: &[(&str, &str)]) -> Outcome {
        let host = Host {
            program: String::new(),
            program_dir: Some(self.dir.path().to_path_buf()),
            version: "2.3.0".into(),
            env: env
                .iter()
                .map(|(k, v)| (k.to_string(), v.to_string()))
                .collect(),
            ..Default::default()
        };
        run_on(&host, argv, stdin)
    }
}

/// A detached signature by the V4 fixture over [`PAYLOAD`].
fn v4_signature() -> Vec<u8> {
    let signed = git_sign(&Fixture::new(), &V4_SIGN.primary_fpr);
    assert_eq!(signed.code, 0, "{}", signed.stderr.text());
    signed.stdout.bytes()
}

fn public_package(keys: &[Vec<u8>]) -> Vec<u8> {
    let keys: Vec<&[u8]> = keys.iter().map(Vec::as_slice).collect();
    write_package(&keys, ProtectionRequest::PublicOnly, 1_700_000_000)
        .unwrap()
        .package
}

/// Verify [`PAYLOAD`] against `sig` in `folder`, with `keypack` named if given.
fn verify_in(folder: &Folder, keypack: Option<&str>, env: &[(&str, &str)]) -> Outcome {
    let sig = folder.path("payload.sig");
    let mut argv = vec!["--status-fd=1"];
    if let Some(keypack) = keypack {
        argv.extend(["--keypack", keypack]);
    }
    argv.extend(["--verify", sig.as_str(), "-"]);
    folder.run(&argv, PAYLOAD, env)
}

fn keypack_header(bytes: &[u8]) -> crate::keypack::Header {
    crate::keypack::SealedPackage::from_bytes(bytes.to_vec())
        .unwrap()
        .header()
        .clone()
}

#[test]
fn a_public_package_needs_no_key() {
    let folder = Folder::new(&[
        (
            "team.gfpack",
            &public_package(&[bin(&V4_SIGN.public_armored), bin(&V6_SIGN.public_armored)]),
        ),
        ("payload.sig", &v4_signature()),
    ]);
    let out = verify_in(&folder, None, &[]);
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert!(git_accepts_verification(&out.stdout.text()));

    // A key set for every job is not needed and not looked at.
    let stray = format!("gfkp3:{}", "00".repeat(32));
    let out = verify_in(
        &folder,
        None,
        &[(ENV_KEY, &stray), (ENV_KEY_FILE, "/nowhere")],
    );
    assert_eq!(out.code, 0, "{}", out.stderr.text());

    let out = folder.run(&["-e", "-r", &V6_SIGN.primary_fpr], b"x", &[]);
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert!(!out.stdout.bytes().is_empty());

    // There is no secret key to sign with.
    let out = folder.run(&["-bsau", &V4_SIGN.primary_fpr], PAYLOAD, &[]);
    assert_ne!(out.code, 0);
    assert!(out.stdout.bytes().is_empty());
}

#[test]
fn an_openpgp_key_file_is_read_through_a_package_beside_it() {
    let armored = format!("{}\n{}", V4_SIGN.public_armored, V6_SIGN.public_armored);
    let binary = [bin(&V4_SIGN.public_armored), bin(&V6_SIGN.public_armored)].concat();
    for (name, content, kept) in [
        ("keys.asc", armored.as_bytes(), "keys.gfpack"),
        ("team.gpg", &binary[..], "team.gfpack"),
    ] {
        let folder = Folder::new(&[(name, content), ("payload.sig", &v4_signature())]);
        let out = verify_in(&folder, Some(&folder.path(name)), &[]);
        assert_eq!(out.code, 0, "{name}: {}", out.stderr.text());
        assert!(git_accepts_verification(&out.stdout.text()));
        assert!(out.stderr.text().contains("Good signature"));

        let header = keypack_header(&folder.read(kept).expect("kept beside it"));
        assert_eq!(header.protection, Protection::PublicOnly);
        assert_eq!(header.key_count, 2);
        use sha2::Digest;
        assert_eq!(
            header.source_digest,
            Some(sha2::Sha256::digest(content).to_vec())
        );
        // No temporary file is left behind.
        let left: Vec<_> = std::fs::read_dir(folder.dir.path())
            .unwrap()
            .filter_map(Result::ok)
            .filter(|e| e.file_name().to_string_lossy().ends_with(".tmp"))
            .collect();
        assert!(left.is_empty());
    }
}

#[test]
fn the_package_beside_a_key_file_is_reused_until_the_file_changes() {
    let folder = Folder::new(&[
        ("keys.asc", V4_SIGN.public_armored.as_bytes()),
        ("payload.sig", &v4_signature()),
    ]);
    let keys = folder.path("keys.asc");
    assert_eq!(verify_in(&folder, Some(&keys), &[]).code, 0);
    let first = folder.read("keys.gfpack").unwrap();

    // Each package has its own random ID, so equal bytes mean it was kept.
    assert_eq!(verify_in(&folder, Some(&keys), &[]).code, 0);
    assert_eq!(folder.read("keys.gfpack").unwrap(), first);

    let both = format!("{}\n{}", V4_SIGN.public_armored, V6_SIGN.public_armored);
    std::fs::write(&keys, &both).unwrap();
    let out = folder.run(
        &["--keypack", &keys, "-e", "-r", &V6_SIGN.primary_fpr],
        b"x",
        &[],
    );
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    let again = folder.read("keys.gfpack").unwrap();
    assert_ne!(again, first);
    assert_eq!(keypack_header(&again).key_count, 2);
}

#[test]
fn a_package_gfpipe_did_not_make_is_never_replaced() {
    let theirs = write_package(
        &[&bin(&V6_SIGN.public_armored)],
        ProtectionRequest::Plain,
        0,
    )
    .unwrap()
    .package;
    let made_elsewhere = public_package(&[bin(&V6_SIGN.public_armored)]);
    for existing in [&theirs, &made_elsewhere, &b"not a package"[..].to_vec()] {
        let folder = Folder::new(&[
            ("keys.asc", V4_SIGN.public_armored.as_bytes()),
            ("keys.gfpack", existing),
            ("payload.sig", &v4_signature()),
        ]);
        let out = verify_in(&folder, Some(&folder.path("keys.asc")), &[]);
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        assert!(out.stderr.text().contains("left as it is"));
        assert_eq!(folder.read("keys.gfpack").as_ref(), Some(existing));
    }
}

/// The digest in a package beside a key file is a field anyone who writes the
/// package fills in. One that someone else could have written is not read: a
/// package of other keys naming the file's digest would otherwise stand in
/// for the file.
#[cfg(unix)]
#[test]
fn a_package_beside_a_key_file_that_others_may_write_is_not_trusted() {
    use sha2::Digest;
    use std::os::unix::fs::PermissionsExt;

    let keys = V4_SIGN.public_armored.as_bytes();
    let others = V6_SIGN.public_armored.as_bytes();
    let made = crate::keypack::public_package_from_key_file(others, 1_700_000_000)
        .unwrap()
        .written
        .package;
    let (theirs, ours) = (sha2::Sha256::digest(others), sha2::Sha256::digest(keys));
    let at = made
        .windows(theirs.len())
        .position(|w| w == &theirs[..])
        .expect("the digest is in the header");
    let mut forged = made.clone();
    forged[at..at + ours.len()].copy_from_slice(&ours);
    assert_eq!(keypack_header(&forged).source_digest, Some(ours.to_vec()));

    let folder = Folder::new(&[
        ("keys.asc", keys),
        ("keys.gfpack", &forged),
        ("payload.sig", &v4_signature()),
    ]);
    let beside = folder.dir.path().join("keys.gfpack");
    std::fs::set_permissions(&beside, std::fs::Permissions::from_mode(0o666)).unwrap();

    let out = verify_in(&folder, Some(&folder.path("keys.asc")), &[]);
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert!(out.stderr.text().contains("Good signature"));

    // Made again from the file, and kept where nobody else may write it.
    let kept = folder.read("keys.gfpack").unwrap();
    assert_ne!(kept, forged);
    assert_eq!(keypack_header(&kept).key_count, 1);
    let mode = std::fs::metadata(&beside).unwrap().permissions().mode();
    assert_eq!(mode & 0o022, 0, "{mode:o}");

    // That one is read in place from then on.
    assert_eq!(
        verify_in(&folder, Some(&folder.path("keys.asc")), &[]).code,
        0
    );
    assert_eq!(folder.read("keys.gfpack").unwrap(), kept);
}

#[cfg(unix)]
#[test]
fn a_key_file_in_a_folder_gfpipe_cannot_write_is_read_in_memory() {
    use std::os::unix::fs::PermissionsExt;

    let folder = Folder::new(&[
        ("keys.asc", V4_SIGN.public_armored.as_bytes()),
        ("payload.sig", &v4_signature()),
    ]);
    let dir = folder.dir.path();
    std::fs::set_permissions(dir, std::fs::Permissions::from_mode(0o555)).unwrap();
    // Root writes anyway; then there is nothing to check.
    let writable = std::fs::write(dir.join("probe"), b"").is_ok();
    let out = verify_in(&folder, Some(&folder.path("keys.asc")), &[]);
    std::fs::set_permissions(dir, std::fs::Permissions::from_mode(0o755)).unwrap();
    if writable {
        return;
    }
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert!(!out.stderr.text().contains("left as it is"));
    assert!(folder.read("keys.gfpack").is_none());
}

#[test]
fn a_key_the_engine_cannot_read_in_a_key_file_is_named_in_a_note() {
    // A v5 primary key packet (GnuPG's LibrePGP keys) between two keys.
    let mut file = crate::crypto::dearmor_all(V4_SIGN.public_armored.as_bytes()).into_owned();
    file.extend(crate::testutil::packets::packet(
        6,
        &[5, 0x60, 0, 0, 0, 22, 0, 0, 0, 3, 1, 2, 3],
    ));
    file.extend(crate::testutil::packets::packet(13, b"x@example.test"));
    file.extend(crate::crypto::dearmor_all(V6_SIGN.public_armored.as_bytes()).into_owned());
    let folder = Folder::new(&[("keys.gpg", &file), ("payload.sig", &v4_signature())]);
    let out = verify_in(&folder, Some(&folder.path("keys.gpg")), &[]);
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert!(
        out.stderr.text().contains("left out 1 key in ")
            && out
                .stderr
                .text()
                .contains("that the rPGP engine cannot read"),
        "{}",
        out.stderr.text()
    );
}

#[test]
fn secret_keys_in_a_key_file_give_only_their_public_part() {
    let folder = Folder::new(&[
        ("keys.asc", V4_SIGN.secret_armored.as_bytes()),
        ("payload.sig", &v4_signature()),
    ]);
    let keys = folder.path("keys.asc");
    let out = verify_in(&folder, Some(&keys), &[]);
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert!(
        out.stderr
            .text()
            .contains("used only the public part of 1 secret key"),
        "{}",
        out.stderr.text()
    );
    let header = keypack_header(&folder.read("keys.gfpack").unwrap());
    assert!(!header.secrets_unprotected);

    let out = folder.run(&["--keypack", &keys, "-bsa"], PAYLOAD, &[]);
    assert_ne!(out.code, 0);
    assert!(out.stdout.bytes().is_empty());
}

#[test]
fn a_key_file_beside_gfpipe_is_not_picked_up_unnamed() {
    let folder = Folder::new(&[
        ("keys.asc", V4_SIGN.public_armored.as_bytes()),
        ("payload.sig", &v4_signature()),
    ]);
    let out = verify_in(&folder, None, &[]);
    assert_eq!(out.code, 2);
    assert!(out.stderr.text().contains("no key package beside gfpipe"));
    assert!(folder.read("keys.gfpack").is_none());
}

#[test]
fn a_named_file_without_keys_is_refused() {
    let folder = Folder::new(&[("notes.asc", b"hello"), ("payload.sig", &v4_signature())]);
    let out = verify_in(&folder, Some(&folder.path("notes.asc")), &[]);
    assert_eq!(out.code, 2);
    assert!(
        out.stderr
            .text()
            .contains("neither a key package nor an OpenPGP key file"),
        "{}",
        out.stderr.text()
    );
    assert!(folder.read("notes.gfpack").is_none());
}

#[test]
fn packages_are_found_by_name_path_and_variable() {
    let f = Fixture::with(&[bin(&V4_SIGN.secret_armored)], "work");
    // The only package beside gfpipe needs no name, whatever it is called.
    assert_eq!(f.run(&["-bsa"], PAYLOAD).code, 0);

    // A name that is not there is not replaced by the one that is.
    let out = f.run(&["--keypack", "home", "-bsa"], PAYLOAD);
    assert_eq!(out.code, 2);
    assert!(out.stderr.text().contains("home.gfpack"));

    assert_eq!(f.run(&["--keypack", "work", "-bsa"], PAYLOAD).code, 0);
    let path = f.dir.path().join("work.gfpack");
    assert_eq!(
        f.run(&["--keypack", path.to_str().unwrap(), "-bsa"], PAYLOAD)
            .code,
        0
    );
    let mut env = f.env();
    env.insert(ENV_KEYPACK.into(), "work".into());
    assert_eq!(f.run_with(&["-bsa"], PAYLOAD, env).code, 0);
}

#[test]
fn a_pin_package_is_refused_with_a_way_out() {
    let dir = tempfile::tempdir().unwrap();
    let written = write_package(
        &[&bin(&V4_SIGN.secret_armored)],
        ProtectionRequest::Pin(Zeroizing::new(b"1234".to_vec())),
        0,
    )
    .unwrap();
    std::fs::write(dir.path().join("default.gfpack"), &written.package).unwrap();
    let host = Host {
        program: String::new(),
        program_dir: Some(dir.path().to_path_buf()),
        version: "2.3.0".into(),
        env: HashMap::new(),
        ..Default::default()
    };
    let out = run_on(&host, &["-bsa"], PAYLOAD);
    assert_eq!(out.code, 2);
    assert!(out.stderr.text().contains("protected by a PIN"));
}

#[test]
fn the_package_lists_its_keys() {
    let f = Fixture::new();
    let out = f.run(&["keys"], b"");
    assert_eq!(out.code, 0);
    let text = out.stdout.text();
    // As gpg -k: the package, a rule as long as its path, then every key as
    // "pub", its fingerprint below it, its user IDs with their validity.
    let mut lines = text.lines();
    let path = lines.next().unwrap();
    assert!(path.ends_with("default.gfpack"));
    assert_eq!(lines.next().unwrap(), "-".repeat(path.chars().count()));
    assert!(text.contains(&format!("\n      {}\n", V4_SIGN.primary_fpr)));
    assert!(text.contains(&format!("\n      {}\n", V6_SIGN.primary_fpr)));
    assert!(text.contains("\npub   ed25519 "), "{text}");
    assert!(text.contains("uid           [ultimate] V4 Fixture <v4@example.test>"));
    assert!(text.contains("uid           [  full  ] "));
    // -K lists the secret ones as "sec".
    let secret = f.run(&["-K"], b"").stdout.text();
    assert!(secret.contains("\nsec   "));
    assert!(secret.contains(&format!("\n      {}\n", V4_SIGN.primary_fpr)));

    let secret_only = f.run(&["-K"], b"").stdout.text();
    assert!(!secret_only.contains(&V6_SIGN.primary_fpr));
}

#[test]
fn help_and_version_need_no_package() {
    let dir = tempfile::tempdir().unwrap();
    let host = Host {
        program: String::new(),
        program_dir: Some(dir.path().to_path_buf()),
        version: "2.3.0".into(),
        env: HashMap::new(),
        ..Default::default()
    };
    assert!(
        run_on(&host, &["help"], b"")
            .stdout
            .text()
            .contains("Usage: gfpipe")
    );
    let version = run_on(&host, &["--version"], b"").stdout.text();
    assert!(
        version.starts_with("gfpipe (GpgFrontend) 2.3.0\n"),
        "{version}"
    );
    assert!(version.contains("Read-only: keys are managed in GpgFrontend."));
    assert!(version.contains(&format!(
        "Key package format: v{}\n",
        keypack::FORMAT_VERSION
    )));
    let rpgp = format!(
        "OpenPGP engine: rPGP {}\n",
        pgp::VERSION
            .split('.')
            .take(2)
            .collect::<Vec<_>>()
            .join(".")
    );
    assert!(version.ends_with(&rpgp), "{version}");
}

// ----------------------------------------------------- what tools send gpg

/// `fixture`'s secret key with every component locked by `passphrase`.
/// Each test locks its own fixture: the engine's passphrase cache is
/// process-wide.
fn locked(fixture: &crate::testutil::keys::Fixture, passphrase: &str) -> Vec<u8> {
    use pgp::ser::Serialize as _;
    use pgp::types::Password;
    let pw = Password::from(passphrase);
    let mut key = fixture.secret.clone();
    let mut rng = rand::thread_rng();
    key.primary_key.set_password(&mut rng, &pw).unwrap();
    for sub in key.secret_subkeys.iter_mut() {
        sub.key.set_password(&mut rng, &pw).unwrap();
    }
    key.to_bytes().unwrap()
}

/// The fields of a `--with-colons` line.
fn fields(line: &str) -> Vec<&str> {
    line.split(':').collect()
}

fn colon_lines<'a>(text: &'a str, kind: &str) -> Vec<Vec<&'a str>> {
    text.lines()
        .filter(|l| l.starts_with(&format!("{kind}:")))
        .map(fields)
        .collect()
}

#[test]
fn git_tags_and_merges_read_the_trust_of_the_signer() {
    // git merge --verify-signatures and gpg.minTrustLevel read TRUST_*: a
    // key whose secret is in the package is the user's own.
    let f = Fixture::new();
    let signed = git_sign(&f, "v4@example.test");
    let sig = f.file("tag.sig", &signed.stdout.bytes());
    let out = f.run(
        &[
            "--keyid-format=long",
            "--status-fd=1",
            "--verify",
            &sig,
            "-",
        ],
        PAYLOAD,
    );
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert!(git_accepts_verification(&out.stdout.text()));
    assert!(out.stdout.text().contains("\n[GNUPG:] TRUST_ULTIMATE"));
}

#[test]
fn pass_init_finds_the_encryption_subkey_in_the_colon_listing() {
    // pass init: gpg --list-keys --with-colons KEY, then the sub lines whose
    // capabilities (field 12) have an "e" and whose validity is not i, d or r.
    let f = Fixture::new();
    let out = f.run(&["--list-keys", "--with-colons", "v4@example.test"], b"");
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    let text = out.stdout.text();
    let encryption: Vec<String> = colon_lines(&text, "sub")
        .into_iter()
        .filter(|f| !"idr".contains(f[1]) && f[11].contains('e'))
        .map(|f| f[4].to_string())
        .collect();
    let expected = &V4_SIGN.enc_subkey_fpr()[24..];
    assert_eq!(encryption, [expected.to_string()]);
}

#[test]
fn pass_insert_and_show_round_trip() {
    let f = Fixture::new();
    let store = f.dir.path().join("site.gpg");
    let store = store.to_str().unwrap();
    // pass insert
    let out = f.run(
        &[
            "-e",
            "-r",
            &V4_SIGN.primary_fpr,
            "-o",
            store,
            "--quiet",
            "--yes",
            "--compress-algo=none",
            "--no-encrypt-to",
            "--batch",
            "--use-agent",
        ],
        b"hunter2\n",
    );
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    // pass show
    let out = f.run(
        &[
            "-d",
            "--quiet",
            "--yes",
            "--compress-algo=none",
            "--no-encrypt-to",
            "--batch",
            "--use-agent",
            store,
        ],
        b"",
    );
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert_eq!(out.stdout.bytes(), b"hunter2\n");
}

#[test]
fn a_build_tool_signs_an_artifact_with_a_passphrase_on_standard_input() {
    // maven-gpg-plugin: the passphrase is the first line of standard input,
    // the artifact a named file, the signature a named output.
    let f = Fixture::with(&[locked(&V6_SIGN, "artifact pass")], "default");
    let jar = f.file("lib-1.0.jar", b"PK\x03\x04 a jar");
    let asc = format!("{jar}.asc");
    let out = f.run(
        &[
            "--batch",
            "--no-tty",
            "--pinentry-mode",
            "loopback",
            "--passphrase-fd",
            "0",
            "--local-user",
            &V6_SIGN.primary_fpr,
            "--armor",
            "--detach-sign",
            "--output",
            &asc,
            &jar,
        ],
        b"artifact pass\n",
    );
    crate::cache::PASSWORD_CACHE.remove_by_fpr(&V6_SIGN.primary_fpr);
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert!(
        std::fs::read_to_string(&asc)
            .unwrap()
            .starts_with("-----BEGIN PGP SIGNATURE-----")
    );
    let out = f.run(&["--verify", &asc, &jar], b"");
    assert_eq!(out.code, 0, "{}", out.stderr.text());
}

#[test]
fn a_wrong_or_missing_passphrase_fails_without_asking_again() {
    let f = Fixture::with(&[locked(&V4_NISTP256, "right")], "default");
    let pw = f.file("pw.txt", b"wrong\n");
    let out = f.run(
        &["--status-fd=2", "--passphrase-file", &pw, "-bsa"],
        PAYLOAD,
    );
    assert_eq!(out.code, 2, "{}", out.stderr.text());
    assert!(out.stderr.text().contains("[GNUPG:] BAD_PASSPHRASE"));
    assert!(out.stderr.text().contains("signing failed: Bad passphrase"));

    let out = f.run(&["-bsa"], PAYLOAD);
    assert_eq!(out.code, 2);
    assert!(out.stderr.text().contains("--passphrase-fd"));
}

#[test]
fn a_bad_passphrase_names_the_signer_it_did_not_open() {
    use crate::testutil::keys::{cfg, generate};
    use crate::types::{GfrKeyAlgo, GfrOpenPGPKeyVersion};
    use pgp::ser::Serialize as _;
    use pgp::types::Password;
    // Keys of their own: the engine's passphrase cache is process-wide.
    let v4 = GfrOpenPGPKeyVersion::V4;
    let key = |uid: &str, passphrase: &str| {
        let mut key = generate(uid, &cfg(GfrKeyAlgo::ED25519, true, false, v4), &[]);
        key.primary_key
            .set_password(rand::thread_rng(), &Password::from(passphrase))
            .unwrap();
        key
    };
    let first = key("First <first@example.test>", "first");
    let second = key("Second <second@example.test>", "second");
    let fpr = |k: &SignedSecretKey| k.primary_key.fingerprint().to_string().to_uppercase();
    let key_id = |k: &SignedSecretKey| k.primary_key.legacy_key_id().to_string().to_uppercase();
    let f = Fixture::with(
        &[first.to_bytes().unwrap(), second.to_bytes().unwrap()],
        "default",
    );
    let pw = f.file("pw.txt", b"first\n");
    let out = f.run(
        &[
            "--status-fd=2",
            "--passphrase-file",
            &pw,
            "-u",
            &fpr(&first),
            "-u",
            &fpr(&second),
            "-bsa",
        ],
        PAYLOAD,
    );
    for k in [&first, &second] {
        crate::cache::PASSWORD_CACHE.remove_by_fpr(&fpr(k));
    }
    let err = out.stderr.text();
    assert_eq!(out.code, 2, "{err}");
    assert!(
        err.contains(&format!("[GNUPG:] BAD_PASSPHRASE {}\n", key_id(&second))),
        "{err}"
    );
    assert!(
        !err.contains(&format!("BAD_PASSPHRASE {}", key_id(&first))),
        "{err}"
    );
}

#[test]
fn a_bad_passphrase_names_the_recipient_key_it_did_not_open() {
    use crate::testutil::keys::{cfg, generate};
    use crate::types::{GfrKeyAlgo, GfrOpenPGPKeyVersion};
    use pgp::ser::Serialize as _;
    use pgp::types::Password;
    // The message is to X, then Y; the package holds only Y's secret, locked.
    let v4 = GfrOpenPGPKeyVersion::V4;
    let key = |uid: &str| {
        generate(
            uid,
            &cfg(GfrKeyAlgo::ED25519, true, false, v4),
            &[cfg(GfrKeyAlgo::CV25519, false, true, v4)],
        )
    };
    let x = key("X <x@example.test>");
    let mut y = key("Y <y@example.test>");
    let pw = Password::from("y passphrase");
    y.primary_key.set_password(rand::thread_rng(), &pw).unwrap();
    y.secret_subkeys[0]
        .key
        .set_password(rand::thread_rng(), &pw)
        .unwrap();
    let public = |k: &SignedSecretKey| {
        SignedPublicKey::from(k.clone())
            .to_armored_string(crate::utils::armor_opts())
            .unwrap()
    };
    let msg = crate::crypto::encrypt_internal(0, "", PAYLOAD, &[&public(&x), &public(&y)], true)
        .expect("encrypt to both")
        .data;
    let sub_id = |k: &SignedSecretKey| {
        k.secret_subkeys[0]
            .key
            .legacy_key_id()
            .to_string()
            .to_uppercase()
    };
    let f = Fixture::with(&[y.to_bytes().unwrap()], "default");
    let pw_file = f.file("pw.txt", b"wrong\n");
    let out = f.run(
        &[
            "--batch",
            "--status-fd=2",
            "--passphrase-file",
            &pw_file,
            "--decrypt",
        ],
        &msg,
    );
    for k in [
        &y.primary_key.fingerprint(),
        &y.secret_subkeys[0].key.fingerprint(),
    ] {
        crate::cache::PASSWORD_CACHE.remove_by_fpr(&k.to_string());
    }
    let err = out.stderr.text();
    assert_eq!(out.code, 2, "{err}");
    let enc_to: Vec<&str> = err
        .lines()
        .filter_map(|l| l.strip_prefix("[GNUPG:] ENC_TO "))
        .collect();
    assert!(
        enc_to[0].starts_with(&sub_id(&x)),
        "X is listed first: {err}"
    );
    assert!(
        err.contains(&format!("[GNUPG:] BAD_PASSPHRASE {}\n", sub_id(&y))),
        "{err}"
    );
}

#[test]
fn rpm_signs_a_package_with_a_binary_detached_signature() {
    // rpm's %__gpg_sign_cmd.
    let f = Fixture::new();
    let rpm = f.file("pkg.rpm", b"rpm header and payload");
    let sig = f.dir.path().join("pkg.sig");
    let sig = sig.to_str().unwrap();
    let out = f.run(
        &[
            "--no-verbose",
            "--no-armor",
            "--no-secmem-warning",
            "-u",
            "V4 Fixture",
            "-sbo",
            sig,
            "--digest-algo",
            "sha256",
            "--",
            &rpm,
        ],
        b"",
    );
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    let bytes = std::fs::read(sig).unwrap();
    assert_eq!(bytes[0] & 0x80, 0x80, "binary, not armored");
    assert_eq!(f.run(&["--verify", sig, &rpm], b"").code, 0);
}

#[test]
fn clearsigning_a_file_writes_it_next_to_it_and_replaces_only_with_yes() {
    // debsign, release scripts: gpg --clearsign FILE writes FILE.asc.
    let f = Fixture::new();
    let changes = f.file("pkg.changes", b"Format: 1.8\n");
    assert_eq!(f.run(&["--clearsign", &changes], b"").code, 0);
    let asc = format!("{changes}.asc");
    assert!(
        std::fs::read_to_string(&asc)
            .unwrap()
            .starts_with("-----BEGIN PGP SIGNED MESSAGE-----")
    );
    assert_eq!(f.run(&["--verify", &asc], b"").code, 0);

    let again = f.run(&["--status-fd=1", "--clearsign", &changes], b"");
    assert_eq!(again.code, 2);
    // gpg --batch's words and code: EEXIST from gpg.
    assert!(
        again
            .stderr
            .text()
            .contains("gfpipe: signing failed: File exists")
    );
    assert!(
        again
            .stdout
            .text()
            .contains("[GNUPG:] FAILURE sign 33587235\n")
    );
    assert_eq!(f.run(&["--yes", "--clearsign", &changes], b"").code, 0);
}

#[test]
fn files_get_gpg_names_and_a_detached_signature_finds_its_data() {
    let f = Fixture::new();
    let fpr = V4_SIGN.primary_fpr.as_str();
    let doc = f.file("report.pdf", b"%PDF-1.7 report");

    // gpg -e -r KEY FILE -> FILE.gpg; gpg -d FILE.gpg -> standard output.
    assert_eq!(f.run(&["-e", "-r", fpr, &doc], b"").code, 0);
    let out = f.run(&["-d", &format!("{doc}.gpg")], b"");
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert_eq!(out.stdout.bytes(), b"%PDF-1.7 report");

    // gpg -b FILE -> FILE.sig, gpg -ab FILE -> FILE.asc; gpg --verify FILE.sig
    // finds FILE.
    assert_eq!(f.run(&["-b", &doc], b"").code, 0);
    assert_eq!(f.run(&["--verify", &format!("{doc}.sig")], b"").code, 0);
    assert_eq!(f.run(&["-ab", &doc], b"").code, 0);
    let out = f.run(&["--status-fd=1", "--verify", &format!("{doc}.asc")], b"");
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert!(out.stdout.text().contains("[GNUPG:] VALIDSIG"));

    // A detached signature whose data is not there.
    let lone = f.file("lone.sig", &std::fs::read(format!("{doc}.sig")).unwrap());
    let out = f.run(&["--verify", &lone], b"");
    assert_eq!(out.code, 2);
    assert!(out.stderr.text().contains("gfpipe: no signed data"));
    assert!(
        out.stderr
            .text()
            .contains("gfpipe: can't hash datafile: No data")
    );
}

#[test]
fn passphrase_encryption_round_trips_and_needs_no_key_package() {
    // A backup script: gpg -c --batch --passphrase-file F FILE.
    let f = Fixture::new();
    let backup = f.file("db.dump", b"rows");
    let pw = f.file("pw", b"backup secret\n");
    let empty = tempfile::tempdir().unwrap();
    let host = Host {
        program: String::new(),
        program_dir: Some(empty.path().to_path_buf()),
        version: "2.3.0".into(),
        env: HashMap::new(),
        ..Default::default()
    };
    let out = run_on(
        &host,
        &["-c", "--batch", "--passphrase-file", &pw, &backup],
        b"",
    );
    assert_eq!(out.code, 0, "{}", out.stderr.text());

    let sealed = format!("{backup}.gpg");
    let out = f.run(
        &["-d", "--batch", "--passphrase", "backup secret", &sealed],
        b"",
    );
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert_eq!(out.stdout.bytes(), b"rows");

    let out = f.run(&["-d", "--batch", &sealed], b"");
    assert_eq!(out.code, 2);
    assert!(out.stderr.text().contains("encrypted with a passphrase"));

    let out = run_on(&host, &["-c", "--yes", &backup], b"");
    assert_eq!(out.code, 2);
    assert!(out.stderr.text().contains("--passphrase"));
}

#[test]
fn secrets_tools_encrypt_and_decrypt_through_pipes() {
    // sops and similar: armored, standard streams, status on fd 2.
    let f = Fixture::new();
    let out = f.run(
        &[
            "--batch",
            "--no-default-recipient",
            "--encrypt",
            "--armor",
            "--recipient",
            &V4_SIGN.primary_fpr,
            "--trust-model",
            "always",
        ],
        b"data key",
    );
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    let opened = f.run(
        &["--batch", "--status-fd=2", "--decrypt"],
        &out.stdout.bytes(),
    );
    assert_eq!(opened.code, 0, "{}", opened.stderr.text());
    assert_eq!(opened.stdout.bytes(), b"data key");
    let status = opened.stderr.text();
    assert!(status.contains("[GNUPG:] ENC_TO "));
    assert!(status.contains("[GNUPG:] DECRYPTION_OKAY"));
    assert!(status.contains("[GNUPG:] END_DECRYPTION"));
}

#[test]
fn a_hidden_recipient_message_to_an_expired_subkey_still_decrypts() {
    // gpg decrypts with an expired key; for a hidden recipient the package's
    // keys were offered only while usable, so an expired subkey opened
    // nothing.
    use crate::testutil::keys::V4_DAY_OLD;
    let created = u64::from(V4_DAY_OLD.secret.primary_key.created_at().as_secs());
    let expired = crate::key::update_key_expiration_internal(
        0,
        &V4_DAY_OLD.secret_armored,
        Some(V4_DAY_OLD.enc_subkey_fpr()),
        created + 3600,
        None,
    )
    .expect("an expired subkey");

    let before = Fixture::with(&[bin(&V4_DAY_OLD.secret_armored)], "default");
    let sealed = before.run(&["-e", "-R", &V4_DAY_OLD.primary_fpr], b"sealed earlier");
    assert_eq!(sealed.code, 0, "{}", sealed.stderr.text());

    let after = Fixture::with(&[bin(&expired.secret)], "default");
    let out = after.run(&["-d"], &sealed.stdout.bytes());
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert_eq!(out.stdout.bytes(), b"sealed earlier");
}

#[test]
fn encrypt_to_keys_alone_name_no_recipient() {
    // As gpg: --encrypt-to adds a key to the recipients named, but names
    // nobody by itself. A default recipient stands in when only they were
    // given, and --no-encrypt-to leaves them out.
    let f = Fixture::new();
    let other = V6_SIGN.primary_fpr.as_str();
    let mine = V4_SIGN.primary_fpr.as_str();

    let out = f.run(&["--status-fd=1", "-e", "--encrypt-to", mine], b"x");
    assert_eq!(out.code, 2, "{}", out.stderr.text());
    assert!(out.stderr.text().contains("gfpipe: no valid addressees"));

    let out = f.run(
        &["-e", "--encrypt-to", other, "--default-recipient", mine],
        b"to both",
    );
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert_eq!(
        crate::crypto::sniff_recipients(&out.stdout.bytes()).len(),
        2
    );

    let out = f.run(&["-e", "--encrypt-to", other, "-r", mine], b"to both");
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert_eq!(
        crate::crypto::sniff_recipients(&out.stdout.bytes()).len(),
        2
    );

    let out = f.run(
        &["-e", "--encrypt-to", other, "-r", mine, "--no-encrypt-to"],
        b"to me",
    );
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert_eq!(
        crate::crypto::sniff_recipients(&out.stdout.bytes()).len(),
        1
    );
    let opened = f.run(&["-d"], &out.stdout.bytes());
    assert_eq!(opened.stdout.bytes(), b"to me");
}

#[test]
fn the_default_recipient_stands_in_only_when_nobody_is_named() {
    // gpg: --default-recipient-self "if option --recipient is not used".
    let f = Fixture::new();
    let other = V6_SIGN.primary_fpr.as_str();
    let out = f.run(&["-e", "-r", other, "--default-recipient-self"], b"x");
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert_eq!(
        crate::crypto::sniff_recipients(&out.stdout.bytes()).len(),
        1
    );
}

#[test]
fn encrypting_to_oneself_needs_no_recipient() {
    let f = Fixture::new();
    let out = f.run(&["-e", "--default-recipient-self"], b"note to self");
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    let opened = f.run(&["-d"], &out.stdout.bytes());
    assert_eq!(opened.stdout.bytes(), b"note to self");

    let out = f.run(&["--status-fd=1", "-e"], b"x");
    assert_eq!(out.code, 2);
    assert!(out.stderr.text().contains("gfpipe: no valid addressees"));
    assert!(out.stdout.text().contains("[GNUPG:] NO_RECP 0\n"));
}

#[test]
fn decrypting_a_message_that_is_only_signed_gives_its_content() {
    let f = Fixture::new();
    for (sign, kind) in [("-sa", "inline"), ("--clearsign", "clear")] {
        let signed = f.run(&[sign], b"signed only\n");
        assert_eq!(signed.code, 0, "{kind}: {}", signed.stderr.text());
        let out = f.run(&["--status-fd=2", "-d"], &signed.stdout.bytes());
        assert_eq!(out.code, 0, "{kind}: {}", out.stderr.text());
        assert_eq!(out.stdout.bytes(), b"signed only\n", "{kind}");
        assert!(out.stderr.text().contains("[GNUPG:] GOODSIG"), "{kind}");
    }
}

#[test]
fn max_output_stops_the_plaintext_before_it_reaches_the_output() {
    let f = Fixture::new();
    let plaintext = vec![b'z'; 256 * 1024];
    let limit = "65536";

    let sealed = f.run(&["-e", "-r", &V4_SIGN.primary_fpr], &plaintext);
    assert_eq!(sealed.code, 0, "{}", sealed.stderr.text());
    let signed = f.run(&["-s"], &plaintext);
    assert_eq!(signed.code, 0, "{}", signed.stderr.text());

    for (message, kind) in [
        (sealed.stdout.bytes(), "encrypted"),
        (signed.stdout.bytes(), "signed"),
    ] {
        // To a pipe: not a byte of it, where the copy out used to let
        // through all it could before the limit.
        let out = f.run(&["--max-output", limit, "-d"], &message);
        assert_eq!(out.code, 2, "{kind}: {}", out.stderr.text());
        assert!(out.stdout.bytes().is_empty(), "{kind}");
        assert!(out.stderr.text().contains("--max-output"), "{kind}");

        // To a file: no file.
        let input = f.file(&format!("{kind}.gpg"), &message);
        let path = f.dir.path().join(format!("{kind}.out"));
        let target = path.to_str().unwrap();
        let out = f.run(&["--max-output", limit, "-o", target, "-d", &input], b"");
        assert_eq!(out.code, 2, "{kind}: {}", out.stderr.text());
        assert!(!path.exists(), "{kind}");

        // At the limit, all of it.
        let whole = plaintext.len().to_string();
        let out = f.run(&["--max-output", &whole, "-d"], &message);
        assert_eq!(out.code, 0, "{kind}: {}", out.stderr.text());
        assert_eq!(out.stdout.bytes(), plaintext, "{kind}");
    }
}

/// A key whose user ID would rewrite the terminal: anyone can make one, and
/// send it, or a message encrypted to it.
static TERMINAL_UID_KEY: std::sync::LazyLock<SignedSecretKey> = std::sync::LazyLock::new(|| {
    use crate::testutil::keys::{cfg, generate};
    use crate::types::{GfrKeyAlgo, GfrOpenPGPKeyVersion};
    let v4 = GfrOpenPGPKeyVersion::V4;
    generate(
        "Evil \u{1b}[31mRED\u{1b}[0m \u{202e}cba <evil@example.test>",
        &cfg(GfrKeyAlgo::ED25519, true, false, v4),
        &[cfg(GfrKeyAlgo::ED25519, false, true, v4)],
    )
});

/// Whether `text` holds nothing that steers a terminal or reorders text.
fn inert(text: &str) -> bool {
    !text.contains('\u{1b}') && !text.contains('\u{202e}')
}

#[test]
fn a_user_id_cannot_write_to_the_terminal() {
    use pgp::ser::Serialize as _;
    let key = &*TERMINAL_UID_KEY;
    let f = Fixture::with(&[key.to_bytes().unwrap()], "default");
    let fpr = key.primary_key.fingerprint().to_string().to_uppercase();

    for list in ["-k", "-K"] {
        let out = f.run(&[list], b"");
        assert_eq!(out.code, 0, "{list}: {}", out.stderr.text());
        let text = out.stdout.text();
        assert!(text.contains("Evil \\x{1b}[31mRED"), "{list}: {text}");
        assert!(inert(&text), "{list}: {text}");
    }

    // The keys of a file, shown as gpg --show-keys shows them.
    let public = SignedPublicKey::from(key.clone()).to_bytes().unwrap();
    let file = f.file("evil.gpg", &public);
    let out = f.run(&[&file], b"");
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert!(
        out.stdout.text().contains("\\x{202e}cba"),
        "{}",
        out.stdout.text()
    );
    assert!(inert(&out.stdout.text()), "{}", out.stdout.text());

    // The key a message was encrypted to.
    let sealed = f.run(&["-e", "-r", &fpr], b"x");
    assert_eq!(sealed.code, 0, "{}", sealed.stderr.text());
    let out = f.run(&["-d"], &sealed.stdout.bytes());
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    let err = out.stderr.text();
    assert!(err.contains("encrypted with"), "{err}");
    assert!(inert(&err), "{err}");
}

#[test]
fn public_keys_are_exported_and_secret_keys_never() {
    let f = Fixture::new();
    let out = f.run(&["--armor", "--export", "v4@example.test"], b"");
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    let text = out.stdout.text();
    assert!(text.starts_with("-----BEGIN PGP PUBLIC KEY BLOCK-----"));
    let (cert, _) = SignedPublicKey::from_string(&text).unwrap();
    assert_eq!(
        hex::encode_upper(cert.primary_key.fingerprint().as_bytes()),
        V4_SIGN.primary_fpr
    );

    // Every key, binary.
    let all = f.run(&["--export"], b"");
    assert_eq!(all.code, 0);
    let keys: Vec<_> = SignedPublicKey::from_bytes_many(&all.stdout.bytes()[..])
        .unwrap()
        .collect();
    assert_eq!(keys.len(), 2);

    for opt in ["--export-secret-keys", "--export-secret-subkeys"] {
        let out = f.run(&[opt], b"");
        assert_eq!(out.code, 2);
        assert!(out.stderr.text().contains("no key management"));
    }
    // As gpg: naming nothing exports nothing, which is no error.
    let none = f.run(&["--status-fd=2", "--export", "nobody@example.test"], b"");
    assert_eq!(none.code, 0);
    assert!(none.stdout.bytes().is_empty());
    assert!(
        none.stderr
            .text()
            .contains("gfpipe: WARNING: nothing exported")
    );
    assert!(none.stderr.text().contains("[GNUPG:] EXPORT_RES 0 0 0"));
}

#[test]
fn the_colon_listing_follows_gpg() {
    let f = Fixture::new();
    let out = f.run(&["--list-secret-keys", "--with-colons"], b"");
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    let text = out.stdout.text();

    let sec = colon_lines(&text, "sec");
    assert_eq!(sec.len(), 1, "only keys with their secret");
    let sec = &sec[0];
    assert_eq!(sec.len(), 21, "20 fields and the trailing colon");
    assert_eq!(sec[1], "u", "the user's own key");
    assert_eq!(sec[3], "27", "Ed25519 (RFC 9580)");
    assert_eq!(sec[4], &V4_SIGN.primary_fpr[24..]);
    assert!(sec[5].parse::<u64>().unwrap() > 0, "creation time");
    assert_eq!(sec[14], "+", "the secret is here");
    assert_eq!(sec[16], "ed25519");
    assert_eq!(
        sec[11], "scESC",
        "its own and the whole key's, in gpg's order"
    );

    let fprs: Vec<&str> = colon_lines(&text, "fpr").iter().map(|f| f[9]).collect();
    assert_eq!(fprs[0], V4_SIGN.primary_fpr);
    assert!(fprs.contains(&V4_SIGN.sign_subkey_fpr()));
    assert!(
        colon_lines(&text, "uid")
            .iter()
            .any(|f| f[9] == "V4 Fixture <v4@example.test>")
    );
    assert_eq!(colon_lines(&text, "ssb").len(), 2);

    // --list-keys: every key, as pub and sub; a public-only key fully valid.
    let text = f.run(&["-k", "--with-colons"], b"").stdout.text();
    let public = colon_lines(&text, "pub");
    assert_eq!(public.len(), 2);
    assert!(public.iter().any(|f| f[1] == "f" && f[14].is_empty()));
    assert!(colon_lines(&text, "sec").is_empty());

    // --fingerprint KEY lists that key only; an unknown one is an error.
    let text = f
        .run(&["--fingerprint", &V6_SIGN.primary_fpr], b"")
        .stdout
        .text();
    // In gpg's groups of four.
    let grouped = |fpr: &str| super::say::grouped_fingerprint(fpr);
    assert!(text.contains(&grouped(&V6_SIGN.primary_fpr)), "{text}");
    assert!(!text.contains(&grouped(&V4_SIGN.primary_fpr)));
    let none = f.run(&["--status-fd=1", "-k", "nobody@example.test"], b"");
    assert_eq!(none.code, 2);
    assert!(
        none.stderr
            .text()
            .contains("gfpipe: error reading key: No public key")
    );
    assert!(
        none.stdout
            .text()
            .contains("[GNUPG:] ERROR keylist.getkey 9\n")
    );
    // Patterns that name nothing are passed over while others name keys.
    let some = f.run(&["-k", "nobody@example.test", &V6_SIGN.primary_fpr], b"");
    assert_eq!(some.code, 0);
    assert!(some.stdout.text().contains(&V6_SIGN.primary_fpr));
}

#[test]
fn colons_in_a_user_id_are_escaped() {
    assert_eq!(
        super::ops::colon_escape_for_tests("a:b\\c\n"),
        "a\\x3ab\\x5cc\\x0a"
    );
    assert_eq!(super::ops::colon_escape_for_tests("Jürgen"), "Jürgen");
}

#[test]
fn other_keyrings_are_refused_with_a_pointer_to_the_package() {
    let f = Fixture::new();
    for opt in ["--homedir", "--keyring"] {
        let out = f.run(&[opt, "/somewhere", "-bsa"], PAYLOAD);
        assert_eq!(out.code, 2, "{opt}");
        assert!(out.stderr.text().contains("--keypack"), "{opt}");
    }
}

#[test]
fn the_status_can_go_to_a_file() {
    let f = Fixture::new();
    let path = f.dir.path().join("status.txt");
    let out = f.run(&["--status-file", path.to_str().unwrap(), "-bsa"], PAYLOAD);
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert!(
        std::fs::read_to_string(&path)
            .unwrap()
            .contains("[GNUPG:] SIG_CREATED ")
    );
}

// ------------------------------------------------------------ gpg interop

mod gpg_interop {
    //! gfpipe's output read by gpg, and gpg's read by gfpipe.

    use super::*;
    use crate::testutil::interop::Gnupg;

    /// A package with V4 (secret) and the gpg home's own key (public), and the
    /// gpg home knowing V4's public key.
    fn setup() -> Option<(Fixture, Gnupg)> {
        let gpg = Gnupg::new()?;
        gpg.import(&V4_NISTP256.public_armored);
        let f = Fixture::with(
            &[bin(&V4_NISTP256.secret_armored), bin(&gpg.cert)],
            "default",
        );
        Some((f, gpg))
    }

    fn gpg_ok(out: &std::process::Output, what: &str) -> Vec<u8> {
        assert!(
            out.status.success(),
            "{what}: {}",
            String::from_utf8_lossy(&out.stderr)
        );
        out.stdout.clone()
    }

    #[test]
    fn gpg_verifies_what_gfpipe_signs() {
        let Some((f, gpg)) = setup() else { return };
        let data = f.file("data.txt", b"interop\n");
        assert_eq!(f.run(&["-ab", &data], b"").code, 0);
        let sig = format!("{data}.asc");
        let out = gpg.gpg(["--status-fd=1", "--verify", &sig, &data]);
        let status = String::from_utf8(gpg_ok(&out, "gpg --verify")).unwrap();
        assert!(status.contains("[GNUPG:] GOODSIG"));

        assert_eq!(
            f.run(&["--clearsign", "-o", &format!("{data}.clear"), &data], b"")
                .code,
            0
        );
        gpg_ok(&gpg.gpg(["--verify", &format!("{data}.clear")]), "clear");
    }

    #[test]
    fn gfpipe_verifies_what_gpg_signs() {
        let Some((f, gpg)) = setup() else { return };
        let data = f.file("data.txt", b"interop\n");
        let sig = format!("{data}.sig");
        gpg_ok(
            &gpg.gpg(["--passphrase", "", "-u", &gpg.fpr, "-b", "-o", &sig, &data]),
            "gpg -b",
        );
        let out = f.run(&["--status-fd=1", "--verify", &sig], b"");
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        assert!(out.stdout.text().contains("TRUST_FULLY"));
    }

    #[test]
    fn gpg_decrypts_what_gfpipe_encrypts_and_back() {
        let Some((f, gpg)) = setup() else { return };
        let sealed = f.run(&["-ea", "-r", &gpg.fpr], b"to gpg");
        assert_eq!(sealed.code, 0, "{}", sealed.stderr.text());
        let path = f.file("to-gpg.asc", &sealed.stdout.bytes());
        let plain = gpg_ok(&gpg.gpg(["--passphrase", "", "-d", &path]), "gpg -d");
        assert_eq!(plain, b"to gpg");

        let from_gpg = gpg.encrypt(&V4_NISTP256.primary_fpr, b"from gpg", "zlib", true);
        let out = f.run(&["--status-fd=2", "-d"], &from_gpg);
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        assert_eq!(out.stdout.bytes(), b"from gpg");
        assert!(out.stderr.text().contains("[GNUPG:] GOODSIG"));
    }

    #[test]
    /// gpg's passphrase messages open in gfpipe. The other way does not: gfpipe
    /// writes RFC 9580's v6 SKESK with Argon2 and a SEIPD v2, which gpg 2.4
    /// cannot read.
    fn passphrase_messages_from_gpg_open() {
        let Some((f, gpg)) = setup() else { return };
        let data = f.file("secret.txt", b"shared");
        let from_gpg = f.dir.path().join("gpg.gpg");
        gpg_ok(
            &gpg.gpg([
                "--passphrase",
                "both ways",
                "-c",
                "-o",
                from_gpg.to_str().unwrap(),
                &data,
            ]),
            "gpg -c",
        );
        let out = f.run(
            &[
                "-d",
                "--passphrase",
                "both ways",
                from_gpg.to_str().unwrap(),
            ],
            b"",
        );
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        assert_eq!(out.stdout.bytes(), b"shared");
    }

    /// The status lines of a run, without those gfpipe does not write
    /// (SIG_ID needs a hash of the signature gpg alone computes) and with the
    /// trust a key in the package has.
    fn status_of(text: &str) -> Vec<String> {
        text.lines()
            .filter_map(|l| l.strip_prefix("[GNUPG:] "))
            .filter(|l| !l.starts_with("SIG_ID ") && !l.starts_with("KEY_CONSIDERED "))
            .map(|l| {
                if l.starts_with("TRUST_") {
                    "TRUST".to_string()
                } else {
                    l.split(' ').next().unwrap_or_default().to_string()
                        + l.strip_prefix("FAILURE").unwrap_or("")
                }
            })
            .collect()
    }

    #[test]
    fn gfpipe_fails_as_gpg_fails() {
        let Some(gpg) = Gnupg::new() else { return };
        let f = Fixture::with(&[bin(&gpg.cert)], "default");
        let garbage = f.file("garbage.gpg", b"\x85\x01\x0cnot a packet");
        let text = f.file("text.txt", b"just text\n");
        let empty = f.file("empty.gpg", b"");
        let data = f.file("data.txt", b"signed\n");
        let lone = f.file("lone.sig", b"");
        gpg_ok(
            &gpg.gpg(["--passphrase", "", "-u", &gpg.fpr, "-b", "-o", &lone, &data]),
            "gpg -b",
        );
        let lone_copy = f.file("elsewhere.sig", &std::fs::read(&lone).unwrap());
        let signed = f.dir.path().join("data.txt.gpg");
        gpg_ok(
            &gpg.gpg([
                "--passphrase",
                "",
                "-u",
                &gpg.fpr,
                "-s",
                "-o",
                signed.to_str().unwrap(),
                &data,
            ]),
            "gpg -s",
        );
        let signed = signed.to_str().unwrap();
        let sym = f.dir.path().join("sym.gpg");
        gpg_ok(
            &gpg.gpg([
                "--passphrase",
                "pw",
                "-c",
                "-o",
                sym.to_str().unwrap(),
                &data,
            ]),
            "gpg -c",
        );
        let sym = sym.to_str().unwrap();

        let cases: Vec<Vec<&str>> = vec![
            vec!["-d", &garbage],
            vec!["-d", &text],
            vec!["-d", &empty],
            vec!["--verify", &garbage],
            vec!["--verify", &empty],
            vec!["--verify", &lone_copy],
            vec!["--verify", &lone],
            vec!["--verify", signed],
            vec!["-d", signed],
            vec!["-e", "-r", "nobody@example.test", &data],
            vec!["-k", "nobody@example.test"],
            vec!["--export", "nobody@example.test"],
            vec!["--frobnicate"],
            vec!["-u"],
            vec!["-s", "--verify", &data],
            vec!["-c", "--passphrase", "", &data],
            vec!["-d", "--passphrase", "pw", sym],
            vec!["-d", "--passphrase", "wrong", sym],
        ];
        for case in cases {
            let mut theirs_args = vec!["--status-fd=1", "--no-auto-key-locate"];
            theirs_args.extend(case.iter().copied());
            let theirs = gpg.gpg(&theirs_args);
            let mut ours_args = vec!["--status-fd=1", "--no-auto-key-locate"];
            ours_args.extend(case.iter().copied());
            let ours = f.run(&ours_args, b"");
            let gpg_text = String::from_utf8_lossy(&theirs.stdout).into_owned();
            // Data on standard output is not compared, only its status lines.
            let ours_text = ours.stdout.text();
            assert_eq!(
                ours.code,
                theirs.status.code().unwrap_or(-1),
                "{case:?}\ngpg: {}\ngfpipe: {}",
                String::from_utf8_lossy(&theirs.stderr),
                ours.stderr.text()
            );
            assert_eq!(
                status_of(&ours_text),
                status_of(&gpg_text),
                "{case:?}\ngpg:\n{gpg_text}\ngfpipe:\n{ours_text}"
            );
        }
    }

    #[test]
    fn the_colon_listing_of_a_gpg_key_matches_gpg() {
        let Some((f, gpg)) = setup() else { return };
        let ours = f.run(&["-k", "--with-colons", &gpg.fpr], b"").stdout.text();
        let theirs = String::from_utf8(gpg_ok(
            &gpg.gpg(["-k", "--with-colons", &gpg.fpr]),
            "gpg -k",
        ))
        .unwrap();
        for kind in ["pub", "sub"] {
            let a = colon_lines(&ours, kind);
            let b = colon_lines(&theirs, kind);
            assert_eq!(a.len(), b.len(), "{kind}");
            for (a, b) in a.iter().zip(&b) {
                // Length, algorithm, key ID, created, expires, capabilities,
                // curve.
                for i in [2, 3, 4, 5, 6, 11, 16] {
                    assert_eq!(a[i], b[i], "{kind} field {}", i + 1);
                }
            }
        }
        // The user ID's hash and the time of its self-signature.
        let a = colon_lines(&ours, "uid");
        let b = colon_lines(&theirs, "uid");
        assert_eq!(a.len(), b.len());
        for (a, b) in a.iter().zip(&b) {
            for i in [5, 7, 9] {
                assert_eq!(a[i], b[i], "uid field {}", i + 1);
            }
        }
        let fprs = |t: &str| -> Vec<String> {
            colon_lines(t, "fpr")
                .iter()
                .map(|f| f[9].to_string())
                .collect()
        };
        assert_eq!(fprs(&ours), fprs(&theirs));
    }

    /// A key gpg makes to choose from: a primary that may sign, a signing
    /// and an encryption subkey, then a newer pair. Its fingerprints in key
    /// order: primary, S1, E1, S2, E2.
    fn key_to_choose_from(gpg: &Gnupg) -> [String; 5] {
        let uid = "Chooser <chooser@example.test>";
        let at = |time: &str, args: &[&str]| {
            let mut argv = vec!["--faked-system-time", time, "--passphrase", ""];
            argv.extend_from_slice(args);
            gpg_ok(&gpg.gpg(argv), args[0]);
        };
        at(
            "20250101T000000!",
            &["--quick-gen-key", uid, "ed25519", "sign", "never"],
        );
        let fprs = || -> Vec<String> {
            let listing = gpg_ok(&gpg.gpg(["--with-colons", "--list-keys", uid]), "list");
            String::from_utf8_lossy(&listing)
                .lines()
                .filter(|l| l.starts_with("fpr:"))
                .map(|l| l.split(':').nth(9).unwrap().to_string())
                .collect()
        };
        let primary = fprs()[0].clone();
        for (time, algo, usage) in [
            ("20250102T000000!", "ed25519", "sign"),
            ("20250102T000000!", "cv25519", "encr"),
            ("20250103T000000!", "ed25519", "sign"),
            ("20250103T000000!", "cv25519", "encr"),
        ] {
            at(time, &["--quick-add-key", &primary, algo, usage, "never"]);
        }
        fprs().try_into().expect("a primary and four subkeys")
    }

    /// What a signing run came to: whether it worked, who signed, and the
    /// reasons of the signers refused.
    fn signing(ok: bool, status: &str) -> (bool, Vec<String>, Vec<String>) {
        let refused = status
            .lines()
            .filter_map(|l| l.strip_prefix("[GNUPG:] INV_SGNR "))
            .map(|l| l.split(' ').next().unwrap_or_default().to_string())
            .collect();
        (ok, signed_by(status), refused)
    }

    /// gpg and gfpipe choose the same subkeys for the same names, to sign
    /// with and to encrypt to.
    fn both_choose_alike(
        gpg: &Gnupg,
        f: &Fixture,
        signers: &[Vec<String>],
        recipients: &[Vec<String>],
    ) {
        let data = f.file("choose.txt", PAYLOAD);
        for names in signers {
            let mut argv = vec![
                "--status-fd=2".to_string(),
                "-o".into(),
                "-".into(),
                "-bsa".into(),
            ];
            for name in names {
                argv.extend(["-u".to_string(), name.clone()]);
            }
            argv.push(data.clone());
            let gpg_run = gpg.gpg(&argv);
            let said = String::from_utf8_lossy(&gpg_run.stderr).into_owned();
            let theirs = signing(gpg_run.status.success(), &said);
            let argv: Vec<&str> = argv.iter().map(String::as_str).collect();
            let run = f.run(&argv, b"");
            let ours = signing(run.code == 0, &run.stderr.text());
            assert_eq!(
                ours,
                theirs,
                "-u {names:?}\ngpg: {said}\ngfpipe: {}",
                run.stderr.text()
            );
        }
        for names in recipients {
            let mut argv = vec![
                "--trust-model".to_string(),
                "always".into(),
                "-o".into(),
                "-".into(),
                "-e".into(),
            ];
            for name in names {
                argv.extend(["-r".to_string(), name.clone()]);
            }
            argv.push(data.clone());
            let sorted = |mut ids: Vec<String>| {
                ids.sort();
                ids
            };
            let theirs = gpg.gpg(&argv);
            let theirs = (
                theirs.status.success(),
                sorted(encrypted_to(&theirs.stdout)),
            );
            let argv: Vec<&str> = argv.iter().map(String::as_str).collect();
            let ours = f.run(&argv, b"");
            let ours = (ours.code == 0, sorted(encrypted_to(&ours.stdout.bytes())));
            assert_eq!(ours, theirs, "-r {names:?}");
        }
    }

    #[test]
    fn gfpipe_chooses_the_subkeys_gpg_chooses() {
        let Some(gpg) = Gnupg::new() else { return };
        let [p, s1, e1, s2, e2] = key_to_choose_from(&gpg);
        let bang = |fpr: &str| format!("{fpr}!");
        let one = |name: &str| vec![name.to_string()];
        let block = gpg_ok(&gpg.gpg(["--export-secret-keys", p.as_str()]), "export");
        let f = Fixture::with(&[block], "default");

        let signers = vec![
            one(&p),
            one(key_id_of(&p)),
            one(&s1),
            one(&s2),
            one(&e1),
            one(&bang(&s1)),
            one(&bang(&s2)),
            one(&bang(&e1)),
            one(&bang(&p)),
            vec![bang(&s1), bang(&s2)],
            vec![s1.clone(), s2.clone()],
            vec![bang(&s1), bang(&s1)],
        ];
        let recipients = vec![
            one(&p),
            one(&e1),
            one(&e2),
            one(&bang(&e1)),
            one(&bang(&e2)),
            one(&bang(&s1)),
            vec![bang(&e1), bang(&e2)],
            vec![e1.clone(), e2.clone()],
        ];
        both_choose_alike(&gpg, &f, &signers, &recipients);

        // Only S1's secret, as `--export-secret-subkeys` leaves a key: gpg
        // holds it as `sec#`, the package as gpg exports it then.
        let subkey_only = gpg_ok(
            &gpg.gpg(["--export-secret-subkeys", bang(&s1).as_str()]),
            "export subkeys",
        );
        gpg_ok(
            &gpg.gpg(["--delete-secret-keys", p.as_str()]),
            "delete secret",
        );
        let path = f.file("subkey-only.gpg", &subkey_only);
        gpg_ok(&gpg.gpg(["--import", path.as_str()]), "import subkeys");
        let block = gpg_ok(
            &gpg.gpg(["--export-secret-keys", p.as_str()]),
            "export again",
        );
        let f = Fixture::with(&[block], "default");
        let signers = vec![
            one(&p),
            one(&s1),
            one(&s2),
            one(&bang(&s1)),
            one(&bang(&s2)),
            one(&bang(&p)),
        ];
        both_choose_alike(&gpg, &f, &signers, &[]);
        // And the package of gpg's export itself.
        let f = Fixture::with(&[subkey_only], "default");
        both_choose_alike(&gpg, &f, &[one(&p), one(&s1), one(&bang(&s1))], &[]);
    }
}

// ------------------------------------------------- what lies beside gfpipe

/// A package and its key in `dir` under `name`, as GpgFrontend's export with
/// gfpipe writes them.
fn beside(dir: &Path, keys: &[Vec<u8>], name: &str) {
    let keys: Vec<&[u8]> = keys.iter().map(Vec::as_slice).collect();
    let written = write_package(&keys, ProtectionRequest::Plain, 1_700_000_000).unwrap();
    std::fs::write(dir.join(format!("{name}.gfpack")), &written.package).unwrap();
    std::fs::write(
        dir.join(format!("{name}.gfkey")),
        plain_key_text(written.secret.as_ref().unwrap()).as_bytes(),
    )
    .unwrap();
}

fn host_in(dir: &Path, env: HashMap<String, String>) -> Host {
    Host {
        program: String::new(),
        program_dir: Some(dir.to_path_buf()),
        version: String::new(),
        env,
        ..Default::default()
    }
}

#[test]
fn gfpipe_runs_with_the_package_and_key_beside_it() {
    let dir = tempfile::tempdir().unwrap();
    beside(dir.path(), &[bin(&V4_SIGN.secret_armored)], "default");
    // No option, no variable: what lies beside gfpipe.
    let out = run_on(&host_in(dir.path(), HashMap::new()), &["-bsa"], PAYLOAD);
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert!(
        out.stdout
            .text()
            .starts_with("-----BEGIN PGP SIGNATURE-----")
    );
}

#[test]
fn nothing_beside_gfpipe_says_how_to_get_it() {
    let dir = tempfile::tempdir().unwrap();
    let out = run_on(&host_in(dir.path(), HashMap::new()), &["-bsa"], PAYLOAD);
    assert_eq!(out.code, 2);
    let text = out.stderr.text();
    assert!(
        text.contains("no key package beside gfpipe") && text.contains("--keypack"),
        "{text}"
    );

    // Something else with the extension is not a package.
    std::fs::create_dir(dir.path().join("folder.gfpack")).unwrap();
    let out = run_on(&host_in(dir.path(), HashMap::new()), &["-bsa"], PAYLOAD);
    assert!(out.stderr.text().contains("no key package beside gfpipe"));
    std::fs::remove_dir(dir.path().join("folder.gfpack")).unwrap();

    // A package without its key: the ways to give it.
    beside(dir.path(), &[bin(&V4_SIGN.secret_armored)], "default");
    std::fs::remove_file(dir.path().join("default.gfkey")).unwrap();
    let out = run_on(&host_in(dir.path(), HashMap::new()), &["-bsa"], PAYLOAD);
    assert_eq!(out.code, 2);
    assert!(out.stderr.text().contains("--key-file"));
}

#[test]
fn a_package_named_by_path_brings_its_own_key_file() {
    let dir = tempfile::tempdir().unwrap();
    beside(dir.path(), &[bin(&V4_SIGN.secret_armored)], "default");
    let other = tempfile::tempdir().unwrap();
    beside(other.path(), &[bin(&V6_SIGN.secret_armored)], "work");

    // --keypack PATH: work.gfkey beside work.gfpack, not default.gfkey.
    let work = other.path().join("work.gfpack");
    let out = run_on(
        &host_in(dir.path(), HashMap::new()),
        &["--keypack", work.to_str().unwrap(), "-K", "--with-colons"],
        b"",
    );
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert!(out.stdout.text().contains(&V6_SIGN.primary_fpr));
}

#[test]
fn explicit_options_win_over_what_lies_beside_gfpipe() {
    let dir = tempfile::tempdir().unwrap();
    beside(dir.path(), &[bin(&V4_SIGN.secret_armored)], "default");
    beside(dir.path(), &[bin(&V6_SIGN.secret_armored)], "work");
    beside(dir.path(), &[bin(&V4_NISTP256.secret_armored)], "other");
    let listed = |host: &Host, argv: &[&str]| {
        let mut full = argv.to_vec();
        full.extend(["-K", "--with-colons"]);
        let out = run_on(host, &full, b"");
        assert_eq!(out.code, 0, "{argv:?}: {}", out.stderr.text());
        out.stdout.text()
    };

    // Three packages and none named: gfpipe does not guess.
    let out = run_on(&host_in(dir.path(), HashMap::new()), &["-K"], b"");
    assert_eq!(out.code, 2);

    // GFPIPE_KEYPACK chooses, --keypack over GFPIPE_KEYPACK.
    let env = HashMap::from([(ENV_KEYPACK.to_string(), "work".to_string())]);
    let host = host_in(dir.path(), env);
    assert!(listed(&host, &[]).contains(&V6_SIGN.primary_fpr));
    assert!(listed(&host, &["--keypack", "other"]).contains(&V4_NISTP256.primary_fpr));

    // A key given explicitly wins over the key file beside the package: the
    // wrong key in GFPIPE_KEY fails although default.gfkey would open it.
    let wrong = format!("gfkp3:{}", "00".repeat(32));
    let host = host_in(
        dir.path(),
        HashMap::from([
            (ENV_KEY.to_string(), wrong),
            (ENV_KEYPACK.to_string(), "default".to_string()),
        ]),
    );
    let out = run_on(&host, &["-K"], b"");
    assert_eq!(out.code, 2);
    assert!(out.stderr.text().contains("does not open"));

    // --key-file wins over GFPIPE_KEY.
    let key_file = dir.path().join("default.gfkey");
    assert!(
        listed(&host, &["--key-file", key_file.to_str().unwrap()]).contains(&V4_SIGN.primary_fpr)
    );
}

#[test]
fn several_packages_beside_gfpipe_need_a_choice() {
    let dir = tempfile::tempdir().unwrap();
    beside(dir.path(), &[bin(&V4_SIGN.secret_armored)], "KeyPackage_a");
    beside(dir.path(), &[bin(&V6_SIGN.secret_armored)], "KeyPackage_b");

    let out = run_on(&host_in(dir.path(), HashMap::new()), &["-bsa"], PAYLOAD);
    assert_eq!(out.code, 2);
    assert!(out.stdout.text().is_empty());
    let text = out.stderr.text();
    assert!(
        text.contains("KeyPackage_a.gfpack")
            && text.contains("KeyPackage_b.gfpack")
            && text.contains("--keypack")
            && text.contains(ENV_KEYPACK),
        "{text}"
    );

    let listed = |host: &Host, argv: &[&str]| {
        let mut full = argv.to_vec();
        full.extend(["-K", "--with-colons"]);
        let out = run_on(host, &full, b"");
        assert_eq!(out.code, 0, "{argv:?}: {}", out.stderr.text());
        out.stdout.text()
    };
    let host = host_in(dir.path(), HashMap::new());
    assert!(listed(&host, &["--keypack", "KeyPackage_a"]).contains(&V4_SIGN.primary_fpr));
    let env = HashMap::from([(ENV_KEYPACK.to_string(), "KeyPackage_b".to_string())]);
    assert!(listed(&host_in(dir.path(), env), &[]).contains(&V6_SIGN.primary_fpr));
}

// ------------------------------------------------------------- native pipes

/// More than gfpipe looks at to tell a message's kind, so the rest streams.
fn big_payload() -> Vec<u8> {
    (0..3 * 1024 * 1024u32)
        .map(|i| (i.wrapping_mul(2_654_435_761) >> 24) as u8)
        .collect()
}

#[test]
fn large_messages_stream_through_pipes() {
    let f = Fixture::new();
    let data = big_payload();
    for armor in [false, true] {
        let mut argv = vec!["-e", "-r", V4_SIGN.primary_fpr.as_str()];
        if armor {
            argv.push("-a");
        }
        let sealed = f.run(&argv, &data);
        assert_eq!(sealed.code, 0, "{}", sealed.stderr.text());

        let opened = f.run(&["--status-fd=2", "-d"], &sealed.stdout.bytes());
        assert_eq!(opened.code, 0, "armor={armor}: {}", opened.stderr.text());
        assert!(opened.stdout.bytes() == data, "armor={armor}");
        assert!(opened.stderr.text().contains("[GNUPG:] ENC_TO "));
    }
}

#[test]
fn a_damaged_message_puts_nothing_into_the_pipe() {
    let f = Fixture::new();
    let sealed = f.run(&["-e", "-r", &V4_SIGN.primary_fpr], &big_payload());
    assert_eq!(sealed.code, 0, "{}", sealed.stderr.text());
    let mut damaged = sealed.stdout.bytes();
    let at = damaged.len() - 100;
    damaged[at] ^= 1;

    let opened = f.run(&["--status-fd=2", "-d"], &damaged);
    assert_ne!(opened.code, 0);
    assert!(
        opened.stdout.bytes().is_empty(),
        "no unauthenticated plaintext"
    );
    assert!(opened.stderr.text().contains("[GNUPG:] DECRYPTION_FAILED"));
}

/// Runs `f` with the pipe's hold-back limit at `limit` bytes on this thread.
fn with_held_limit<T>(limit: usize, f: impl FnOnce() -> T) -> T {
    use crate::crypto::TEST_STAGE_MEMORY_LIMIT;
    struct Reset;
    impl Drop for Reset {
        fn drop(&mut self) {
            TEST_STAGE_MEMORY_LIMIT.set(None);
        }
    }
    let _reset = Reset;
    TEST_STAGE_MEMORY_LIMIT.set(Some(limit));
    f()
}

#[test]
fn a_message_larger_than_is_held_back_streams_into_the_pipe() {
    let f = Fixture::new();
    let data = big_payload();
    let sealed = f.run(&["-e", "-r", &V4_SIGN.primary_fpr], &data);
    assert_eq!(sealed.code, 0, "{}", sealed.stderr.text());
    let signed = f.run(&["-s"], &data);
    assert_eq!(signed.code, 0, "{}", signed.stderr.text());

    for message in [sealed.stdout.bytes(), signed.stdout.bytes()] {
        let opened = with_held_limit(64 * 1024, || f.run(&["--status-fd=2", "-d"], &message));
        assert_eq!(opened.code, 0, "{}", opened.stderr.text());
        assert!(opened.stdout.bytes() == data);
        assert!(!opened.stderr.text().contains("must be discarded"));
    }
}

#[test]
fn a_damaged_message_larger_than_is_held_back_fails_and_says_so() {
    let f = Fixture::new();
    let data = big_payload();
    let sealed = f.run(&["-e", "-r", &V4_SIGN.primary_fpr], &data);
    assert_eq!(sealed.code, 0, "{}", sealed.stderr.text());
    let mut damaged = sealed.stdout.bytes();
    let at = damaged.len() - 100;
    damaged[at] ^= 1;
    let signed = f.run(&["-s"], &data);
    assert_eq!(signed.code, 0, "{}", signed.stderr.text());
    let bytes = signed.stdout.bytes();
    let cut = bytes[..bytes.len() - 40].to_vec();

    for (message, status) in [(damaged, "DECRYPTION_FAILED"), (cut, "NODATA 2")] {
        let opened = with_held_limit(64 * 1024, || f.run(&["--status-fd=2", "-d"], &message));
        assert_ne!(opened.code, 0, "{status}");
        // There is no holding back that much: the part read before the
        // failure is out, and the run says it is worthless.
        let out = opened.stdout.bytes();
        assert!(!out.is_empty() && data.starts_with(&out), "{status}");
        let said = opened.stderr.text();
        assert!(
            said.contains("the output written so far is not verified and must be discarded"),
            "{status}: {said}"
        );
        assert!(said.contains(&format!("[GNUPG:] {status}")), "{said}");
        assert!(!said.contains("no decrypted output was kept"), "{said}");

        // To a file nothing is left behind, and nothing is said about it.
        let target = f.dir.path().join("out.bin");
        let path = target.to_string_lossy().into_owned();
        let opened = with_held_limit(64 * 1024, || f.run(&["-o", &path, "-d"], &message));
        assert_ne!(opened.code, 0, "{status}");
        assert!(!target.exists(), "{status}");
        assert!(!opened.stderr.text().contains("must be discarded"));
    }
}

#[test]
fn large_signed_data_verifies_from_a_pipe() {
    let f = Fixture::new();
    let data = big_payload();
    let signed = f.run(&["-bsa"], &data);
    assert_eq!(signed.code, 0, "{}", signed.stderr.text());
    let sig = f.file("big.asc", &signed.stdout.bytes());
    let out = f.run(&["--status-fd=1", "--verify", &sig, "-"], &data);
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert!(git_accepts_verification(&out.stdout.text()));

    let mut changed = data.clone();
    changed[1_500_000] ^= 1;
    let out = f.run(&["--status-fd=1", "--verify", &sig, "-"], &changed);
    assert_eq!(out.code, 1);
    assert!(out.stdout.text().contains("[GNUPG:] BADSIG"));
}

/// Text past what gfpipe looks at to tell a message's kind, with lines a
/// clear-text signature escapes.
fn big_text() -> Vec<u8> {
    let mut text = Vec::new();
    let mut i = 0u32;
    while text.len() < 3 * 1024 * 1024 {
        text.extend_from_slice(format!("line {i}\n- dashed\nFrom here\n").as_bytes());
        i += 1;
    }
    text
}

#[test]
fn large_signed_messages_verify_and_open_from_pipes() {
    let f = Fixture::new();
    let data = big_payload();
    let text = big_text();
    for (argv, content) in [
        (&["-s"][..], &data),
        (&["-sa"][..], &data),
        (&["--clearsign"][..], &text),
    ] {
        let signed = f.run(argv, content);
        assert_eq!(signed.code, 0, "{argv:?}: {}", signed.stderr.text());

        let out = f.run(&["--status-fd=1", "--verify"], &signed.stdout.bytes());
        assert_eq!(out.code, 0, "{argv:?}: {}", out.stderr.text());
        assert!(git_accepts_verification(&out.stdout.text()), "{argv:?}");

        let opened = f.run(&["--status-fd=2", "-d"], &signed.stdout.bytes());
        assert_eq!(opened.code, 0, "{argv:?}: {}", opened.stderr.text());
        assert!(opened.stdout.bytes() == *content, "{argv:?}");
        assert!(
            opened.stderr.text().contains("[GNUPG:] GOODSIG "),
            "{argv:?}"
        );
    }
}

#[test]
fn a_damaged_signed_message_puts_nothing_into_the_pipe() {
    let f = Fixture::new();
    let signed = f.run(&["-s"], &big_payload());
    assert_eq!(signed.code, 0, "{}", signed.stderr.text());
    let bytes = signed.stdout.bytes();
    let cut = &bytes[..bytes.len() - 40];

    let opened = f.run(&["--status-fd=2", "-d"], cut);
    assert_ne!(opened.code, 0);
    assert!(opened.stdout.bytes().is_empty(), "no unverified content");
    assert!(opened.stderr.text().contains("[GNUPG:] NODATA 2"));
}

#[test]
fn a_pasted_detached_signature_still_finds_its_data() {
    let f = Fixture::new();
    let data = b"signed beside its signature\n";
    let signed = f.run(&["-bsa"], data);
    assert_eq!(signed.code, 0, "{}", signed.stderr.text());
    // Indented base64, as a signature pasted from a mail often is.
    let mut in_body = false;
    let mut pasted = String::new();
    for line in signed.stdout.text().lines() {
        if in_body && !line.starts_with("-----") {
            pasted.push_str(&format!("    {line}  \n"));
        } else {
            pasted.push_str(line);
            pasted.push('\n');
        }
        in_body |= line.is_empty();
    }
    f.file("data.txt", data);
    let sig = f.file("data.txt.asc", pasted.as_bytes());
    let out = f.run(&["--status-fd=1", "--verify", &sig], b"");
    assert_eq!(out.code, 0, "{}", out.stderr.text());
    assert!(git_accepts_verification(&out.stdout.text()));
}

// ------------------------------------------------------ gpg's own behaviour

mod as_gpg {
    //! What gpg does with odd command lines, odd data and failures, and
    //! gfpipe the same: its words, its status lines, its exit codes.

    use super::*;
    use crate::testutil::keys::V4_PRIMARY_ONLY;

    /// Run as a gfpipe installed under the name `gpg`.
    fn as_gpg(f: &Fixture, argv: &[&str], stdin: &[u8]) -> Outcome {
        let host = Host {
            program: "/usr/local/bin/gpg".into(),
            program_dir: Some(f.dir.path().to_path_buf()),
            version: "2.3.0".into(),
            env: f.env(),
            ..Default::default()
        };
        run_on(&host, argv, stdin)
    }

    fn statuses(text: &str) -> Vec<&str> {
        text.lines()
            .filter_map(|l| l.strip_prefix("[GNUPG:] "))
            .collect()
    }

    fn sealed_to_v4(f: &Fixture, data: &[u8]) -> Vec<u8> {
        let out = f.run(&["-ea", "-r", &V4_SIGN.primary_fpr], data);
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        out.stdout.bytes()
    }

    /// The files in the fixture's folder, to tell that nothing was left.
    fn files(f: &Fixture) -> Vec<String> {
        let mut names: Vec<String> = std::fs::read_dir(f.dir.path())
            .unwrap()
            .map(|e| e.unwrap().file_name().to_string_lossy().into_owned())
            .collect();
        names.sort();
        names
    }

    #[test]
    fn messages_carry_the_name_gfpipe_was_started_by() {
        let f = Fixture::new();
        let out = as_gpg(&f, &["--frobnicate"], b"");
        assert_eq!(out.code, 2);
        assert_eq!(out.stderr.text(), "gpg: invalid option \"--frobnicate\"\n");
        let out = f.run(&["--de"], b"");
        assert_eq!(out.stderr.text(), "gfpipe: option \"--de\" is ambiguous\n");
    }

    #[test]
    fn in_gpgs_form_options_after_a_file_are_files() {
        let f = Fixture::new();
        let doc = f.file("doc.txt", b"doc");
        let out = f.run(&["-b", &doc, "--armor"], b"");
        assert_eq!(out.code, 2);
        let err = out.stderr.text();
        assert!(err.contains("gfpipe: Note: '--armor' is not considered an option"));
        assert!(err.contains("usage: gfpipe [options] --detach-sign [filename]"));
        assert!(!Path::new(&format!("{doc}.sig")).exists());
    }

    #[test]
    fn more_files_than_an_operation_takes_are_refused() {
        let f = Fixture::new();
        let a = f.file("a.txt", b"a");
        let b = f.file("b.txt", b"b");
        let out = f.run(&["-e", "-r", &V4_SIGN.primary_fpr, &a, &b], b"");
        assert_eq!(out.code, 2);
        assert_eq!(
            out.stderr.text(),
            "usage: gfpipe [options] --encrypt [filename]\n"
        );
        assert!(!Path::new(&format!("{a}.gpg")).exists());
        let out = f.run(&["-d", &a, &b], b"");
        assert!(out.stderr.text().contains("--decrypt [filename]"));
        let out = f.run(&["--verify", &a, &b, &a], b"");
        assert_eq!(out.code, 2);
    }

    #[test]
    fn standard_input_is_read_once() {
        let f = Fixture::new();
        let out = f.run(&["--verify", "-", "-"], PAYLOAD);
        assert_eq!(out.code, 2);
        assert!(
            out.stderr
                .text()
                .contains("standard input can be read only once")
        );

        // rpm 4.14 and later: -o - is standard output, not a second input.
        let out = f.run(&["-sbo", "-", "--", "-"], PAYLOAD);
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        assert!(!out.stdout.bytes().is_empty());
    }

    #[test]
    fn the_output_is_never_one_of_the_inputs() {
        let f = Fixture::new();
        let doc = f.file("doc.txt", b"precious");
        let out = f.run(
            &["-c", "--passphrase", "pw", "--yes", "-o", &doc, &doc],
            b"",
        );
        assert_eq!(out.code, 2);
        assert!(out.stderr.text().contains("is also an input"));
        assert_eq!(std::fs::read(&doc).unwrap(), b"precious");
    }

    #[test]
    fn a_failed_run_leaves_the_file_it_would_replace_and_nothing_else() {
        let f = Fixture::new();
        let target = f.file("out.txt", b"old");
        let garbage = f.file("garbage.gpg", b"\x85\x01\x0cnot a real packet at all");
        let before = files(&f);
        let out = f.run(&["-d", "--yes", "-o", &target, &garbage], b"");
        assert_eq!(out.code, 2);
        assert_eq!(std::fs::read(&target).unwrap(), b"old");
        assert_eq!(files(&f), before, "a stage was left behind");

        // A new file appears only once the run succeeded.
        let fresh = f.dir.path().join("fresh.txt");
        let sealed = f.file("m.asc", &sealed_to_v4(&f, b"plain"));
        let out = f.run(&["-d", "-o", fresh.to_str().unwrap(), &sealed], b"");
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        assert_eq!(std::fs::read(&fresh).unwrap(), b"plain");
    }

    #[cfg(unix)]
    #[test]
    fn a_device_is_written_as_it_is_and_needs_no_yes() {
        let f = Fixture::new();
        let out = f.run(&["-ba", "-o", "/dev/null"], PAYLOAD);
        assert_eq!(out.code, 0, "{}", out.stderr.text());
    }

    #[cfg(unix)]
    #[test]
    fn a_new_file_gets_the_mode_gpgs_would_and_a_replaced_one_keeps_its_own() {
        use std::os::unix::fs::PermissionsExt;
        let f = Fixture::new();
        let doc = f.file("doc.txt", b"doc");
        let sig = format!("{doc}.sig");
        assert_eq!(f.run(&["-b", &doc], b"").code, 0);
        let mode = std::fs::metadata(&sig).unwrap().permissions().mode() & 0o777;
        // 0666 less the umask: never the 0600 of a temporary file.
        assert_ne!(mode, 0o600, "{mode:o}");
        std::fs::set_permissions(&sig, std::fs::Permissions::from_mode(0o640)).unwrap();
        assert_eq!(f.run(&["--yes", "-b", &doc], b"").code, 0);
        let mode = std::fs::metadata(&sig).unwrap().permissions().mode() & 0o777;
        assert_eq!(mode, 0o640);
    }

    #[test]
    fn text_before_an_armored_message_is_skipped_but_not_before_signed_text() {
        let f = Fixture::new();
        let mut mail = b"Hi,\r\n\r\nhere it is:\r\n\r\n".to_vec();
        mail.extend(sealed_to_v4(&f, b"inside a mail"));
        let out = f.run(&["-d"], &mail);
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        assert_eq!(out.stdout.bytes(), b"inside a mail");

        // RFC 9580 §7.1: a clear-text signed message starts at its header
        // line; text before it could be taken as signed, so it is refused.
        let signed = f.run(&["--clearsign"], b"signed in a mail\n");
        let mut mail = b"Forwarded:\n\n".to_vec();
        mail.extend(signed.stdout.bytes());
        let out = f.run(&["--verify"], &mail);
        assert_ne!(out.code, 0, "{}", out.stderr.text());
        let mut blank = b"\n \n".to_vec();
        blank.extend(signed.stdout.bytes());
        let out = f.run(&["--verify"], &blank);
        assert_eq!(out.code, 0, "{}", out.stderr.text());
    }

    #[test]
    fn data_that_is_not_openpgp_is_said_to_be_so() {
        let f = Fixture::new();
        let quoted = b"see -----BEGIN PGP SIGNED MESSAGE----- in this text\n";
        for (input, nodata) in [
            (&quoted[..], vec!["NODATA 1", "NODATA 2"]),
            (b"", vec!["NODATA 2"]),
        ] {
            let out = f.run(&["--status-fd=1", "-d"], input);
            assert_eq!(out.code, 2);
            let text = out.stdout.text();
            let lines = statuses(&text);
            assert_eq!(
                lines,
                [nodata.as_slice(), &["FAILURE decrypt 4294967295"]].concat()
            );
            assert!(
                out.stderr
                    .text()
                    .ends_with("gfpipe: decrypt_message failed: Unknown system error\n")
            );
        }
        let out = f.run(&["-d"], quoted);
        assert!(
            out.stderr
                .text()
                .starts_with("gfpipe: no valid OpenPGP data found.\n")
        );
    }

    #[test]
    fn one_recipient_that_cannot_receive_fails_the_whole_message() {
        let f = Fixture::with(
            &[
                bin(&V4_NISTP256.public_armored),
                bin(&V4_PRIMARY_ONLY.public_armored),
            ],
            "default",
        );
        let doc = f.file("doc.txt", b"for both");
        let out = f.run(
            &[
                "--status-fd=1",
                "-e",
                "-r",
                &V4_NISTP256.primary_fpr,
                "-r",
                &V4_PRIMARY_ONLY.primary_fpr,
                &doc,
            ],
            b"",
        );
        assert_eq!(out.code, 2);
        let text = out.stdout.text();
        assert!(text.contains(&format!("KEY_CONSIDERED {} 3", V4_PRIMARY_ONLY.primary_fpr)));
        assert!(text.contains(&format!("INV_RECP 0 {}", V4_PRIMARY_ONLY.primary_fpr)));
        assert!(text.contains("FAILURE encrypt 53"));
        assert!(
            out.stderr
                .text()
                .contains(&format!("{doc}: encryption failed: Unusable public key"))
        );
        assert!(!Path::new(&format!("{doc}.gpg")).exists());
        // gpg writes one FAILURE line per run.
        assert_eq!(text.matches("FAILURE").count(), 1);
    }

    #[test]
    fn a_name_two_usable_keys_answer_to_is_ambiguous() {
        let f = Fixture::with(
            &[
                bin(&V4_SIGN.public_armored),
                bin(&V4_NISTP256.public_armored),
            ],
            "default",
        );
        let out = f.run(&["--status-fd=1", "-e", "-r", "*fixture"], b"x");
        assert_eq!(out.code, 2);
        assert!(out.stdout.text().contains("INV_RECP 2 *fixture"));
        assert!(
            out.stderr
                .text()
                .contains("*fixture: skipped: Ambiguous name")
        );
        // A name only one usable key answers to is that key.
        let f = Fixture::with(
            &[
                bin(&V4_NISTP256.public_armored),
                bin(&V4_PRIMARY_ONLY.public_armored),
            ],
            "default",
        );
        let out = f.run(&["-e", "-r", "@example.test"], b"x");
        assert_eq!(out.code, 0, "{}", out.stderr.text());
    }

    #[test]
    fn keys_are_named_as_gpg_names_them() {
        let f = Fixture::new();
        let key_id = &V4_SIGN.primary_fpr[V4_SIGN.primary_fpr.len() - 16..];
        for name in [
            &V4_SIGN.primary_fpr[V4_SIGN.primary_fpr.len() - 8..],
            &format!("0x{key_id}"),
            "=V4 Fixture <v4@example.test>",
            "<v4@example.test>",
            "@v4@exam",
            "*V4 FIX",
            "Someone Else <v4@example.test>",
        ] {
            let out = f.run(&["-k", "--with-colons", name], b"");
            assert_eq!(out.code, 0, "{name}: {}", out.stderr.text());
            assert!(out.stdout.text().contains(&V4_SIGN.primary_fpr), "{name}");
            assert!(!out.stdout.text().contains(&V6_SIGN.primary_fpr), "{name}");
        }
        for name in ["=V4 Fixture", "<v4@example>", "&ABCDEF", "#123"] {
            assert_eq!(f.run(&["-k", name], b"").code, 2, "{name}");
        }
    }

    #[test]
    fn status_lines_and_data_on_one_stream_keep_their_order() {
        let f = Fixture::new();
        let sealed = sealed_to_v4(&f, b"PAYLOAD-BYTES\n");
        let out = f.run(&["--status-fd=1", "-d"], &sealed);
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        let text = out.stdout.text();
        let begin = text.find("[GNUPG:] BEGIN_DECRYPTION").unwrap();
        let data = text.find("PAYLOAD-BYTES").unwrap();
        let okay = text.find("[GNUPG:] DECRYPTION_OKAY").unwrap();
        assert!(begin < data && data < okay, "{text}");
        let lines = statuses(&text);
        assert!(
            lines.iter().any(|l| l.starts_with("DECRYPTION_KEY ")),
            "{text}"
        );
        assert!(lines.iter().any(|l| l.starts_with("DECRYPTION_INFO ")));
        assert!(lines.iter().any(|l| l.starts_with("PLAINTEXT ")));
        assert_eq!(*lines.last().unwrap(), "END_DECRYPTION");
    }

    #[test]
    fn pass_learns_who_a_file_is_for_without_decrypting_it() {
        // pass's reencrypt_path, through a gfpipe installed as gpg.
        let f = Fixture::new();
        let sealed = f.file("site.gpg", &sealed_to_v4(&f, b"hunter2"));
        let out = as_gpg(
            &f,
            &[
                "-v",
                "--no-secmem-warning",
                "--no-permission-warning",
                "--decrypt",
                "--list-only",
                "--keyid-format",
                "long",
                &sealed,
            ],
            b"",
        );
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        assert!(out.stdout.bytes().is_empty());
        let ids: Vec<&str> = out
            .stderr
            .text()
            .lines()
            .filter_map(|l| l.strip_prefix("gpg: public key is "))
            .map(str::to_string)
            .collect::<Vec<_>>()
            .leak()
            .iter()
            .map(String::as_str)
            .collect();
        assert_eq!(ids.len(), 1);
        assert_eq!(ids[0].len(), 16);
        assert!(
            ids[0]
                .chars()
                .all(|c| c.is_ascii_hexdigit() && !c.is_ascii_lowercase())
        );
    }

    #[test]
    fn a_passphrase_message_opens_without_a_key_package() {
        let f = Fixture::new();
        let sealed = f.run(&["-c", "--passphrase", "pw"], b"no keys needed");
        assert_eq!(sealed.code, 0);
        let empty = tempfile::tempdir().unwrap();
        let host = host_in(empty.path(), HashMap::new());
        let out = run_on(&host, &["-d", "--passphrase", "pw"], &sealed.stdout.bytes());
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        assert_eq!(out.stdout.bytes(), b"no keys needed");

        let out = run_on(
            &host,
            &["-d", "--passphrase", "wrong"],
            &sealed.stdout.bytes(),
        );
        assert_eq!(out.code, 2);
        assert!(
            out.stderr
                .text()
                .contains("decryption failed: Bad session key")
        );
    }

    #[test]
    fn an_empty_passphrase_is_refused_as_gpg_refuses_it() {
        let f = Fixture::new();
        let out = f.run(&["--status-fd=2", "-c", "--passphrase", ""], b"empty");
        assert_eq!(out.code, 2);
        let err = out.stderr.text();
        assert!(err.contains("[GNUPG:] NEED_PASSPHRASE_SYM 9 4 0\n"));
        assert!(err.contains("[GNUPG:] MISSING_PASSPHRASE\n"));
        assert!(err.contains("gfpipe: error creating passphrase: Invalid passphrase\n"));
        assert!(err.contains("[GNUPG:] FAILURE symencrypt 33554463\n"));
        assert!(
            err.ends_with("gfpipe: symmetric encryption of '[stdin]' failed: Invalid passphrase\n")
        );
        assert!(out.stdout.bytes().is_empty());

        let sealed = f.run(&["-c", "--passphrase", "pw"], b"x");
        let out = f.run(
            &["--status-fd=2", "-d", "--passphrase", ""],
            &sealed.stdout.bytes(),
        );
        assert_eq!(out.code, 2);
        let err = out.stderr.text();
        assert!(err.contains("[GNUPG:] MISSING_PASSPHRASE\n"));
        assert!(err.contains("gfpipe: AES256.OCB encrypted data\n"));
        assert!(err.contains("gfpipe: encrypted with 1 passphrase\n"));
        assert!(err.contains("decryption failed: Bad session key"));
    }

    #[test]
    fn begin_encryption_names_the_container_written() {
        let f = Fixture::new();
        let begin = |fpr: &str| {
            let out = f.run(&["--status-fd=2", "-e", "-r", fpr], b"x");
            assert_eq!(out.code, 0, "{}", out.stderr.text());
            let text = out.stderr.text();
            text.lines()
                .find_map(|l| l.strip_prefix("[GNUPG:] BEGIN_ENCRYPTION "))
                .unwrap()
                .to_string()
        };
        // A v4 key: a v1 SEIPD (MDC, method 2) and no AEAD mode.
        let v4 = begin(&V4_SIGN.primary_fpr);
        assert!(v4.starts_with("2 ") && v4.split(' ').count() == 2, "{v4}");
        // A v6 key: a v2 SEIPD (AEAD) and its mode.
        let v6 = begin(&V6_SIGN.primary_fpr);
        assert!(v6.starts_with("0 ") && v6.split(' ').count() == 3, "{v6}");
    }

    #[test]
    fn a_hidden_recipient_is_tried_with_every_secret_key() {
        let f = Fixture::with(
            &[
                bin(&V4_SIGN.secret_armored),
                bin(&V4_NISTP256.secret_armored),
            ],
            "default",
        );
        for fpr in [&V4_SIGN.primary_fpr, &V4_NISTP256.primary_fpr] {
            let sealed = f.run(&["-e", "-R", fpr], b"hidden");
            assert_eq!(sealed.code, 0, "{}", sealed.stderr.text());
            let out = f.run(&["-d"], &sealed.stdout.bytes());
            assert_eq!(out.code, 0, "{fpr}: {}", out.stderr.text());
            assert_eq!(out.stdout.bytes(), b"hidden");
        }
    }

    #[test]
    fn the_colon_listing_carries_the_user_ids_time_and_hash() {
        let f = Fixture::new();
        let text = f
            .run(&["-k", "--with-colons", &V4_SIGN.primary_fpr], b"")
            .stdout
            .text();
        let uid = colon_lines(&text, "uid").remove(0);
        assert_eq!(uid[9], "V4 Fixture <v4@example.test>");
        assert!(uid[5].parse::<u64>().is_ok(), "{uid:?}");
        let hash = pgp::crypto::hash::HashAlgorithm::Ripemd160
            .digest(uid[9].as_bytes())
            .unwrap();
        assert_eq!(uid[7], hex::encode_upper(hash));
        assert!(text.starts_with("tru::1:"));
    }

    #[test]
    fn hidden_recipients_are_not_named_and_still_decrypt() {
        let f = Fixture::new();
        for hide in [
            vec!["-R", V4_SIGN.primary_fpr.as_str()],
            vec!["--throw-keyids", "-r", V4_SIGN.primary_fpr.as_str()],
        ] {
            let mut argv = vec!["-e"];
            argv.extend(hide.iter().copied());
            let sealed = f.run(&argv, b"for nobody known");
            assert_eq!(sealed.code, 0, "{}", sealed.stderr.text());
            let named = crate::crypto::sniff_recipients(&sealed.stdout.bytes());
            assert!(
                named.iter().all(|r| r.key_id.chars().all(|c| c == '0')),
                "{hide:?}"
            );
            let out = f.run(&["-d"], &sealed.stdout.bytes());
            assert_eq!(out.code, 0, "{}", out.stderr.text());
            assert_eq!(out.stdout.bytes(), b"for nobody known");
        }
    }

    #[test]
    fn verify_with_an_output_writes_the_signed_content() {
        let f = Fixture::new();
        let signed = f.file(
            "note.asc",
            &f.run(&["--clearsign"], b"the text\n").stdout.bytes(),
        );
        let content = f.dir.path().join("note.txt");
        let out = f.run(&["--verify", "-o", content.to_str().unwrap(), &signed], b"");
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        assert_eq!(std::fs::read(&content).unwrap(), b"the text\n");
    }

    #[test]
    fn the_signature_report_reads_as_gpgs() {
        let f = Fixture::new();
        let sig = f.file("sig.asc", &f.run(&["-ba"], PAYLOAD).stdout.bytes());
        let out = f.run(&["--verify", &sig, "-"], PAYLOAD);
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        let err = out.stderr.text();
        let lines: Vec<&str> = err.lines().collect();
        assert!(lines[0].starts_with("gfpipe: Signature made "), "{err}");
        assert!(
            lines[1].starts_with("gfpipe:                using "),
            "{err}"
        );
        assert_eq!(
            lines[2],
            "gfpipe: Good signature from \"V4 Fixture <v4@example.test>\" [ultimate]"
        );

        // A changed text: BAD, exit 1, and no line of gfpipe's own after it.
        let out = f.run(&["--verify", &sig, "-"], b"changed");
        assert_eq!(out.code, 1);
        assert!(
            out.stderr.text().trim_end().ends_with(
                "gfpipe: BAD signature from \"V4 Fixture <v4@example.test>\" [ultimate]"
            )
        );
    }

    #[test]
    fn the_default_key_signs_only_when_no_key_is_named() {
        let f = Fixture::with(
            &[
                bin(&V4_SIGN.secret_armored),
                bin(&V4_NISTP256.secret_armored),
            ],
            "default",
        );
        let out = f.run(
            &[
                "--status-fd=1",
                "--default-key",
                &V4_NISTP256.primary_fpr,
                "-u",
                &V4_SIGN.primary_fpr,
                "-bsa",
            ],
            PAYLOAD,
        );
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        assert_eq!(out.stdout.text().matches("SIG_CREATED").count(), 1);
        let out = f.run(
            &["--default-key", &V4_NISTP256.primary_fpr, "-bsa"],
            PAYLOAD,
        );
        assert_eq!(out.code, 0, "{}", out.stderr.text());
    }

    #[test]
    fn without_a_command_gfpipe_guesses_as_gpg_does() {
        let f = Fixture::new();
        let sealed = f.file("letter.txt.gpg", &sealed_to_v4(&f, b"dear"));
        let out = f.run(&[&sealed], b"");
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        assert!(out.stderr.text().starts_with(
            "gfpipe: WARNING: no command supplied.  Trying to guess what you mean ...\n"
        ));
        let letter = sealed.trim_end_matches(".gpg");
        assert_eq!(std::fs::read(letter).unwrap(), b"dear");
        // Not again without --yes.
        let again = f.run(&[&sealed], b"");
        assert_eq!(again.code, 2);
        assert!(again.stderr.text().contains("File exists"));

        // A detached signature finds its data.
        let doc = f.file("doc.txt", b"doc");
        assert_eq!(f.run(&["-b", &doc], b"").code, 0);
        assert_eq!(f.run(&[&format!("{doc}.sig")], b"").code, 0);

        // Keys are shown, not imported.
        let keys = f.file("keys.asc", V6_SIGN.public_armored.as_bytes());
        let out = f.run(&[&keys], b"");
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        let text = out.stdout.text();
        assert!(text.starts_with("pub   "), "{text}");
        assert!(text.contains(&format!("      {}\n", V6_SIGN.primary_fpr)));
        assert!(text.contains("uid           V6 Fixture <v6@example.test>\n"));

        // Anything else is no OpenPGP data.
        let text = f.file("plain.txt", b"just text");
        let out = f.run(&["--status-fd=1", &text], b"");
        assert_eq!(out.code, 2);
        assert!(out.stdout.text().contains("[GNUPG:] FAILURE - 4294967295"));
    }

    #[test]
    fn a_write_that_fails_fails_the_run() {
        struct Full;
        impl Write for Full {
            fn write(&mut self, _: &[u8]) -> std::io::Result<usize> {
                Err(std::io::Error::from_raw_os_error(28))
            }
            fn flush(&mut self) -> std::io::Result<()> {
                Err(std::io::Error::from_raw_os_error(28))
            }
        }
        let f = Fixture::new();
        let stderr = Shared::default();
        let mut io = Io {
            stdin: Box::new(std::io::empty()),
            stdout: Box::new(Full),
            stderr: Box::new(stderr.clone()),
        };
        let host = Host {
            program: String::new(),
            program_dir: Some(f.dir.path().to_path_buf()),
            version: "2.3.0".into(),
            env: f.env(),
            ..Default::default()
        };
        let argv: Vec<std::ffi::OsString> = vec!["-k".into()];
        assert_eq!(run(&argv, &host, &mut io), 2);
        assert!(stderr.text().contains("[stdout]: write error: "));
    }
}

// ------------------------------------------- key passphrases, key store

/// The key store, the prompts and the desktop gfpipe sees, as a test sets
/// them; it records what gfpipe asked of it.
mod key_store {
    use std::collections::VecDeque;

    use super::*;
    use crate::testutil::keys::V4_SIGN;

    /// What a fake prompt answers.
    #[derive(Clone)]
    enum Reply {
        Give(&'static str, bool),
        Cancel,
        Unavailable,
    }

    #[derive(Default)]
    struct FakeSystem {
        store: Mutex<HashMap<String, Vec<u8>>>,
        /// A store that is locked, or cannot be reached, with the reason.
        locked: Option<&'static str>,
        unavailable: Option<&'static str>,
        gui: bool,
        gui_replies: Mutex<VecDeque<Reply>>,
        terminal_replies: Mutex<VecDeque<Reply>>,
        calls: Mutex<Vec<String>>,
    }

    impl FakeSystem {
        fn saved(self, account: &str, passphrase: &str) -> Self {
            self.store
                .lock()
                .unwrap()
                .insert(account.to_string(), passphrase.as_bytes().to_vec());
            self
        }
        fn gui(mut self, replies: &[Reply]) -> Self {
            self.gui = true;
            self.gui_replies = Mutex::new(replies.iter().cloned().collect());
            self
        }
        fn terminal(self, replies: &[Reply]) -> Self {
            *self.terminal_replies.lock().unwrap() = replies.iter().cloned().collect();
            self
        }
        fn entry(&self, account: &str) -> Option<String> {
            self.store
                .lock()
                .unwrap()
                .get(account)
                .map(|v| String::from_utf8_lossy(v).into_owned())
        }
        fn calls(&self, kind: &str) -> usize {
            self.calls
                .lock()
                .unwrap()
                .iter()
                .filter(|c| c.starts_with(kind))
                .count()
        }
        fn record(&self, call: String) {
            self.calls.lock().unwrap().push(call);
        }
        fn reply(replies: &Mutex<VecDeque<Reply>>) -> Answer {
            match replies.lock().unwrap().pop_front() {
                Some(Reply::Give(text, save)) => Answer::Given {
                    secret: Zeroizing::new(text.as_bytes().to_vec()),
                    save,
                },
                Some(Reply::Cancel) => Answer::Cancelled,
                Some(Reply::Unavailable) | None => Answer::Unavailable,
            }
        }
    }

    impl System for FakeSystem {
        fn has_store(&self) -> bool {
            true
        }
        fn store_read(&self, account: &str) -> StoreRead {
            self.record(format!("read {account}"));
            if let Some(reason) = self.unavailable {
                return StoreRead::Unavailable(reason.into());
            }
            if let Some(reason) = self.locked {
                return StoreRead::Locked(reason.into());
            }
            match self.store.lock().unwrap().get(account) {
                Some(v) => StoreRead::Found(Zeroizing::new(v.clone())),
                None => StoreRead::Absent,
            }
        }
        fn store_write(&self, account: &str, _label: &str, secret: &[u8]) -> Result<(), String> {
            self.record(format!("write {account}"));
            self.store
                .lock()
                .unwrap()
                .insert(account.to_string(), secret.to_vec());
            Ok(())
        }
        fn store_remove(&self, account: &str) -> Result<bool, String> {
            self.record(format!("remove {account}"));
            Ok(self.store.lock().unwrap().remove(account).is_some())
        }
        fn gui_session(&self) -> bool {
            self.gui
        }
        fn ask_gui(&self, question: &Question) -> Answer {
            self.record(format!("gui {}", question.error.unwrap_or("")));
            assert!(question.description.contains("V4 Fixture"));
            Self::reply(&self.gui_replies)
        }
        fn ask_terminal(&self, prompt: &str, secret: bool) -> Answer {
            self.record(format!("terminal {secret} {prompt}"));
            Self::reply(&self.terminal_replies)
        }
    }

    const RIGHT: &str = "key store right";

    /// The engine's passphrase cache is process-wide: these tests take turns
    /// on the one key they lock, and leave nothing in it.
    static TURN: Mutex<()> = Mutex::new(());

    struct Turn(#[allow(dead_code)] std::sync::MutexGuard<'static, ()>);

    impl Turn {
        fn take() -> Self {
            let turn = Self(
                TURN.lock()
                    .unwrap_or_else(std::sync::PoisonError::into_inner),
            );
            forget_cached();
            turn
        }
    }

    impl Drop for Turn {
        fn drop(&mut self) {
            forget_cached();
        }
    }

    fn forget_cached() {
        let cache = &crate::cache::PASSWORD_CACHE;
        cache.remove_by_fpr(&V4_SIGN.primary_fpr);
        for f in V4_SIGN
            .sign_subkey_fprs
            .iter()
            .chain(&V4_SIGN.enc_subkey_fprs)
        {
            cache.remove_by_fpr(f);
        }
    }

    fn primary() -> String {
        unlock::account(&V4_SIGN.primary_fpr)
    }

    fn fixture() -> Fixture {
        Fixture::with(&[locked(&V4_SIGN, RIGHT)], "default")
    }

    fn run_with_system(
        f: &Fixture,
        system: &Arc<FakeSystem>,
        argv: &[&str],
        stdin: &[u8],
        env: &[(&str, &str)],
    ) -> Outcome {
        let mut vars = f.env();
        for (k, v) in env {
            vars.insert(k.to_string(), v.to_string());
        }
        let host = Host {
            system: Some(system.clone() as Arc<dyn System>),
            program: String::new(),
            program_dir: Some(f.dir.path().to_path_buf()),
            version: "2.3.0".into(),
            env: vars,
            ..Default::default()
        };
        run_on(&host, argv, stdin)
    }

    fn sign(f: &Fixture, system: &Arc<FakeSystem>, argv: &[&str], env: &[(&str, &str)]) -> Outcome {
        let mut all = vec!["--status-fd=2"];
        all.extend_from_slice(argv);
        all.push("-bsa");
        run_with_system(f, system, &all, PAYLOAD, env)
    }

    #[test]
    fn a_passphrase_saved_in_the_key_store_signs() {
        let _turn = Turn::take();
        let f = fixture();
        let system = Arc::new(FakeSystem::default().saved(&primary(), RIGHT).gui(&[]));
        let out = sign(&f, &system, &[], &[]);
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        assert!(
            out.stdout
                .text()
                .starts_with("-----BEGIN PGP SIGNATURE-----")
        );
        assert_eq!(system.calls("gui"), 0);
        assert_eq!(system.calls("write"), 0);
    }

    #[test]
    fn the_command_line_passphrase_wins_over_the_key_store() {
        let _turn = Turn::take();
        let f = fixture();
        let system = Arc::new(FakeSystem::default().saved(&primary(), "stale"));
        let out = sign(&f, &system, &["--passphrase", RIGHT], &[]);
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        assert_eq!(system.calls("read"), 0);
    }

    #[test]
    fn decrypting_takes_the_subkeys_own_entry_before_the_keys() {
        let _turn = Turn::take();
        let f = fixture();
        let sealed = f.run(&["-e", "-r", &V4_SIGN.primary_fpr], b"for the subkey");
        assert_eq!(sealed.code, 0, "{}", sealed.stderr.text());
        let system = Arc::new(
            FakeSystem::default()
                .saved(&unlock::account(V4_SIGN.enc_subkey_fpr()), RIGHT)
                .saved(&primary(), "stale"),
        );
        let out = run_with_system(&f, &system, &["-d"], &sealed.stdout.bytes(), &[]);
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        assert_eq!(out.stdout.bytes(), b"for the subkey");
        assert_eq!(system.calls("read"), 1);
    }

    #[test]
    fn a_protected_subkey_with_nothing_saved_cannot_decrypt() {
        let _turn = Turn::take();
        let f = fixture();
        let sealed = f.run(&["-e", "-r", &V4_SIGN.primary_fpr], b"secret");
        let system = Arc::new(FakeSystem::default());
        let out = run_with_system(&f, &system, &["-d"], &sealed.stdout.bytes(), &[]);
        assert_eq!(out.code, 2);
        let err = out.stderr.text();
        assert!(
            err.contains("decryption failed: No passphrase given"),
            "{err}"
        );
        assert!(err.contains("gfpipe passphrase set"), "{err}");
    }

    #[test]
    fn a_stale_saved_passphrase_is_asked_for_and_replaced_on_yes() {
        let _turn = Turn::take();
        let f = fixture();
        let system = Arc::new(
            FakeSystem::default()
                .saved(&primary(), "stale")
                .gui(&[Reply::Give(RIGHT, true)]),
        );
        let out = sign(&f, &system, &[], &[]);
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        let err = out.stderr.text();
        assert!(
            err.contains("saved in the key store does not open"),
            "{err}"
        );
        assert!(
            err.contains("is saved in this computer's key store"),
            "{err}"
        );
        assert_eq!(system.entry(&primary()).as_deref(), Some(RIGHT));
    }

    #[test]
    fn nothing_is_saved_without_a_yes() {
        let _turn = Turn::take();
        let f = fixture();
        let system = Arc::new(FakeSystem::default().gui(&[Reply::Give(RIGHT, false)]));
        let out = sign(&f, &system, &[], &[]);
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        assert_eq!(system.calls("write"), 0);
    }

    #[test]
    fn a_cancelled_dialog_does_not_fall_back_to_the_terminal() {
        let _turn = Turn::take();
        let f = fixture();
        let system = Arc::new(
            FakeSystem::default()
                .gui(&[Reply::Cancel])
                .terminal(&[Reply::Give(RIGHT, false)]),
        );
        let out = sign(&f, &system, &[], &[]);
        assert_eq!(out.code, 2);
        assert!(
            out.stderr
                .text()
                .contains("signing failed: Operation cancelled")
        );
        assert_eq!(system.calls("terminal"), 0);
    }

    #[test]
    fn without_a_dialog_the_terminal_asks_and_asks_to_save() {
        let _turn = Turn::take();
        let f = fixture();
        let system = Arc::new(
            FakeSystem::default()
                .gui(&[Reply::Unavailable])
                .terminal(&[Reply::Give(RIGHT, false), Reply::Give("y", false)]),
        );
        let out = sign(&f, &system, &[], &[]);
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        assert_eq!(system.calls("terminal true"), 1);
        assert_eq!(system.calls("terminal false"), 1);
        assert_eq!(system.entry(&primary()).as_deref(), Some(RIGHT));
    }

    #[test]
    fn without_a_desktop_only_the_terminal_is_asked() {
        let _turn = Turn::take();
        let f = fixture();
        let system = Arc::new(
            FakeSystem::default().terminal(&[Reply::Give(RIGHT, false), Reply::Give("n", false)]),
        );
        let out = sign(&f, &system, &[], &[]);
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        assert_eq!(system.calls("gui"), 0);
        assert_eq!(system.calls("write"), 0);
    }

    #[test]
    fn a_wrong_passphrase_is_asked_for_three_times() {
        let _turn = Turn::take();
        let f = fixture();
        let system = Arc::new(FakeSystem::default().gui(&[
            Reply::Give("one", false),
            Reply::Give("two", false),
            Reply::Give("three", false),
            Reply::Give(RIGHT, false),
        ]));
        let out = sign(&f, &system, &[], &[]);
        assert_eq!(out.code, 2);
        let err = out.stderr.text();
        assert!(err.contains("[GNUPG:] BAD_PASSPHRASE"), "{err}");
        assert!(err.contains("signing failed: Bad passphrase"), "{err}");
        assert_eq!(system.calls("gui"), 3);
        assert_eq!(system.calls("gui Bad passphrase, try again."), 2);
    }

    #[test]
    fn the_switches_turn_the_key_store_and_the_prompts_off() {
        let _turn = Turn::take();
        let f = fixture();
        let system = Arc::new(
            FakeSystem::default()
                .saved(&primary(), RIGHT)
                .gui(&[Reply::Give(RIGHT, false)])
                .terminal(&[Reply::Give(RIGHT, false)]),
        );
        let off = [(ENV_NO_KEYSTORE, "1"), (ENV_NO_PROMPT, "1")];
        let out = sign(&f, &system, &[], &off);
        assert_eq!(out.code, 2);
        assert!(
            out.stderr
                .text()
                .contains("has a passphrase, and none was given")
        );
        // The box as the export wizard labels it.
        assert!(
            out.stderr
                .text()
                .contains("\"Remove the passphrase from the private keys\"")
        );
        assert!(system.calls.lock().unwrap().is_empty());

        // gpg's pinentry modes that never ask, and --no-tty.
        let out = sign(
            &f,
            &system,
            &["--pinentry-mode", "loopback"],
            &[(ENV_NO_KEYSTORE, "1")],
        );
        assert_eq!(out.code, 2);
        let out = sign(&f, &system, &["--no-tty"], &[(ENV_NO_KEYSTORE, "1")]);
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        assert_eq!(system.calls("terminal"), 0);
        assert_eq!(system.calls("gui"), 1);
    }

    #[test]
    fn a_locked_key_store_says_why_and_asks() {
        let _turn = Turn::take();
        let f = fixture();
        let system = Arc::new(
            FakeSystem {
                locked: Some("the user refused to unlock it"),
                ..FakeSystem::default()
            }
            .terminal(&[Reply::Give(RIGHT, false), Reply::Give("n", false)]),
        );
        let out = sign(&f, &system, &[], &[]);
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        assert!(
            out.stderr
                .text()
                .contains("the key store is locked: the user refused to unlock it")
        );
    }

    #[test]
    fn an_unreachable_key_store_offers_no_save() {
        let _turn = Turn::take();
        let f = fixture();
        let system = Arc::new(
            FakeSystem {
                unavailable: Some("no D-Bus session bus"),
                ..FakeSystem::default()
            }
            .terminal(&[Reply::Give(RIGHT, false)]),
        );
        let out = sign(&f, &system, &[], &[]);
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        assert!(
            out.stderr
                .text()
                .contains("cannot be reached: no D-Bus session bus")
        );
        // No "[y/N]" question.
        assert_eq!(system.calls("terminal false"), 0);
    }

    #[test]
    fn passphrase_set_checks_the_passphrase_before_saving_it() {
        let _turn = Turn::take();
        let f = fixture();
        let system = Arc::new(FakeSystem::default());
        let out = run_with_system(
            &f,
            &system,
            &["passphrase", "set", &V4_SIGN.primary_fpr],
            b"wrong\n",
            &[],
        );
        assert_eq!(out.code, 2);
        assert!(out.stderr.text().contains("does not open the key"));
        assert_eq!(system.calls("write"), 0);

        let line = format!("{RIGHT}\n");
        let out = run_with_system(
            &f,
            &system,
            &["passphrase", "set", "v4@example.test"],
            line.as_bytes(),
            &[],
        );
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        assert_eq!(system.entry(&primary()).as_deref(), Some(RIGHT));

        // A subkey named with "!" gets an entry of its own.
        let sub = V4_SIGN.enc_subkey_fpr();
        let pinned = format!("{sub}!");
        let out = run_with_system(
            &f,
            &system,
            &["passphrase", "set", &pinned, "--passphrase", RIGHT],
            b"",
            &[],
        );
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        assert_eq!(system.entry(&unlock::account(sub)).as_deref(), Some(RIGHT));
    }

    #[test]
    fn passphrase_forget_removes_the_entry() {
        let _turn = Turn::take();
        let f = fixture();
        let system = Arc::new(FakeSystem::default().saved(&primary(), RIGHT));
        let forget = ["passphrase", "forget", V4_SIGN.primary_fpr.as_str()];
        let out = run_with_system(&f, &system, &forget, b"", &[]);
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        assert!(out.stderr.text().contains("is removed from the key store"));
        assert_eq!(system.entry(&primary()), None);

        let out = run_with_system(&f, &system, &forget, b"", &[]);
        assert_eq!(out.code, 0);
        assert!(out.stderr.text().contains("no passphrase of"));
    }

    #[test]
    fn passphrase_set_needs_a_key_store() {
        let f = fixture();
        let out = f.run(&["passphrase", "set", &V4_SIGN.primary_fpr], b"x\n");
        assert_eq!(out.code, 2);
        assert!(out.stderr.text().contains("no key store"));
        let out = f.run_with(
            &["passphrase", "set", &V4_SIGN.primary_fpr],
            b"x\n",
            HashMap::from([
                (ENV_KEY.to_string(), f.key.clone()),
                (ENV_NO_KEYSTORE.to_string(), "1".to_string()),
            ]),
        );
        assert_eq!(out.code, 2);
    }

    /// A pinentry that answers as told, written to `dir`.
    #[cfg(unix)]
    fn fake_pinentry(dir: &Path, getpin: &str, confirm: &str) -> String {
        use std::os::unix::fs::PermissionsExt;
        let path = dir.join("pinentry-fake");
        let script = format!(
            "#!/bin/sh\necho 'OK ready'\nwhile read -r line; do\n  case \"$line\" in\n    \
             GETPIN) printf '%s\\n' {getpin} ;;\n    CONFIRM) echo '{confirm}' ;;\n    \
             BYE) echo OK; exit 0 ;;\n    *) echo OK ;;\n  esac\ndone\n"
        );
        std::fs::write(&path, script).unwrap();
        std::fs::set_permissions(&path, std::fs::Permissions::from_mode(0o755)).unwrap();
        path.to_string_lossy().into_owned()
    }

    #[cfg(unix)]
    #[test]
    fn pinentry_asks_when_the_desktop_has_no_dialog_of_its_own() {
        let _turn = Turn::take();
        let f = fixture();
        let data = format!("'D {}' 'OK'", RIGHT.replace(' ', "%20"));
        let pinentry = fake_pinentry(f.dir.path(), &data, "OK");
        let system = Arc::new(FakeSystem::default().gui(&[Reply::Unavailable]));
        let out = sign(&f, &system, &[], &[(ENV_PINENTRY, &pinentry)]);
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        assert_eq!(system.entry(&primary()).as_deref(), Some(RIGHT));
        assert_eq!(system.calls("terminal"), 0);
    }

    #[cfg(unix)]
    #[test]
    fn a_cancelled_pinentry_cancels() {
        let _turn = Turn::take();
        let f = fixture();
        let pinentry = fake_pinentry(f.dir.path(), "'ERR 83886179 Operation cancelled'", "OK");
        let system = Arc::new(
            FakeSystem::default()
                .gui(&[Reply::Unavailable])
                .terminal(&[Reply::Give(RIGHT, false)]),
        );
        let out = sign(&f, &system, &[], &[(ENV_PINENTRY, &pinentry)]);
        assert_eq!(out.code, 2);
        assert!(out.stderr.text().contains("Operation cancelled"));
        assert_eq!(system.calls("terminal"), 0);
    }
}

mod message_shape {
    //! What a message is, told from its packets, and what gfpipe makes of
    //! it.

    use super::*;
    use crate::testutil::{packets, rfc9580};

    fn statuses(text: &str) -> Vec<&str> {
        text.lines()
            .filter_map(|l| l.strip_prefix("[GNUPG:] "))
            .collect()
    }

    /// OPS, Literal, Signature by V4, uncompressed: its literal data can be
    /// seen in the bytes.
    fn binary_signed(data: &[u8]) -> Vec<u8> {
        crate::crypto::sign_internal(
            0,
            "",
            data,
            &[&V4_SIGN.secret_armored],
            None,
            crate::types::GfrSignMode::Inline,
            false,
        )
        .expect("sign")
        .data
    }

    #[test]
    fn armor_inside_a_binary_message_is_its_data() {
        // A binary signed message whose content is another, clear-signed
        // message: the content is the armored text, verbatim, not the text
        // inside it.
        let f = Fixture::new();
        let inner = f.run(&["--clearsign"], b"inner text\n").stdout.bytes();
        let outer = f.file("outer.gpg", &binary_signed(&inner));
        let content = f.dir.path().join("content");
        let out = f.run(&["--verify", "-o", content.to_str().unwrap(), &outer], b"");
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        assert_eq!(std::fs::read(&content).unwrap(), inner);
    }

    #[test]
    fn marker_and_padding_packets_in_front_are_ignored() {
        // RFC 9580 §5.8, §5.14: both MUST be ignored.
        let f = Fixture::new();
        let mut filler = packets::marker_packet();
        filler.extend(packets::padding_packet(32));

        let mut message = filler.clone();
        message.extend(binary_signed(b"padded\n"));
        let signed = f.file("padded.gpg", &message);
        let content = f.dir.path().join("content");
        let out = f.run(&["--verify", "-o", content.to_str().unwrap(), &signed], b"");
        assert_eq!(out.code, 0, "{}", out.stderr.text());
        assert_eq!(std::fs::read(&content).unwrap(), b"padded\n");

        let mut detached = filler;
        detached.extend(f.run(&["-b"], PAYLOAD).stdout.bytes());
        let sig = f.file("padded.sig", &detached);
        let out = f.run(&["--verify", &sig, "-"], PAYLOAD);
        assert_eq!(out.code, 0, "{}", out.stderr.text());
    }

    #[test]
    fn a_message_without_a_signature_gives_no_content() {
        let f = Fixture::new();
        let literal = packets::literal(b'b', b"", 0, b"unsigned text\n");
        for (name, message) in [
            ("literal.gpg", literal.clone()),
            ("compressed.gpg", packets::nested_compressed(2, &literal)),
        ] {
            let input = f.file(name, &message);
            let content = f.dir.path().join(format!("{name}.out"));
            let out = f.run(
                &[
                    "--status-fd=2",
                    "--verify",
                    "-o",
                    content.to_str().unwrap(),
                    &input,
                ],
                b"",
            );
            let err = out.stderr.text();
            assert_eq!(out.code, 2, "{err}");
            assert!(statuses(&err).contains(&"NODATA 3"), "{err}");
            assert!(err.contains("no signature found"), "{err}");
            assert!(!statuses(&err).iter().any(|l| l.starts_with("GOODSIG")));
            assert!(!content.exists(), "unsigned text reached -o");
        }
    }

    #[test]
    fn junk_after_a_detached_signature_is_refused() {
        let f = Fixture::new();
        let mut sig = f.run(&["-b"], PAYLOAD).stdout.bytes();
        sig.extend_from_slice(b"\xff\xff junk");
        let sig = f.file("junk.sig", &sig);
        let out = f.run(&["--status-fd=2", "--verify", &sig, "-"], PAYLOAD);
        let err = out.stderr.text();
        assert_ne!(out.code, 0, "{err}");
        assert!(
            !statuses(&err).iter().any(|l| l.starts_with("GOODSIG")),
            "{err}"
        );
    }

    #[test]
    fn a_passphrase_message_reports_the_aead_mode_it_names() {
        // RFC 9580 A.9 (EAX) and A.11 (GCM); OCB is only one of three.
        let f = Fixture::new();
        for (vector, info, said) in [
            (
                rfc9580::A9_EAX_SKESK,
                "DECRYPTION_INFO 0 7 1",
                ".EAX encrypted data",
            ),
            (
                rfc9580::A10_OCB_SKESK,
                "DECRYPTION_INFO 0 7 2",
                ".OCB encrypted data",
            ),
            (
                rfc9580::A11_GCM_SKESK,
                "DECRYPTION_INFO 0 7 3",
                ".GCM encrypted data",
            ),
        ] {
            let out = f.run(
                &["--status-fd=2", "-d", "--passphrase", "password"],
                vector.as_bytes(),
            );
            let err = out.stderr.text();
            assert_eq!(out.code, 0, "{err}");
            assert_eq!(out.stdout.bytes(), rfc9580::A_PLAINTEXT_HELLO);
            assert!(statuses(&err).contains(&info), "{err}");
            assert!(err.contains(said), "{err}");
            let infos = statuses(&err)
                .into_iter()
                .filter(|l| l.starts_with("DECRYPTION_INFO "))
                .collect::<Vec<_>>();
            assert!(infos.iter().all(|l| *l == info), "{err}");
        }
    }
}
