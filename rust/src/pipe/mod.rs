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

//! gfpipe: basic OpenPGP operations with the keys of one key package, for
//! pipes and for git.
//!
//! Read-only by design: it opens a package GpgFrontend wrote and never writes
//! one, keeps no state of its own, and does no key management. It saves two
//! things: when the user says so, the passphrase of a key in the package, in
//! the system's key store (see `unlock`); and beside an OpenPGP key file it
//! is given, the public-only package made of it, which it reads again only
//! when nobody else can have written it (see `open_keys_file`). The keys in the package
//! are trusted as they are; their expiry and revocation are what they were
//! when the package was exported.
//!
//! gfpipe has no settings. GpgFrontend copies it into a folder together with
//! a key package, `NAME.gfpack`, and that package's key, `NAME.gfkey`; from
//! there it runs as it is, with the only package beside it. An option or the
//! environment names another package or key, and wins over what lies beside
//! gfpipe; with several packages beside it, one of them has to be named. The
//! host is a few lines of C++ with no dependencies.
//!
//! What it says follows gpg: its lines on standard error, its status lines,
//! and its exit codes (0 good, 1 a signature that is not good, 2 any other
//! error).

mod args;
mod ops;
mod pinentry;
mod say;
mod unlock;

use std::cell::OnceCell;
use std::collections::HashMap;
use std::ffi::OsString;
use std::io::{Read, Write};
use std::path::{Path, PathBuf};
use std::sync::{Arc, Mutex};

use zeroize::Zeroizing;

use crate::keypack::{self, OpenPackage, Protection, Unlock};

pub use args::Command;
pub use pinentry::find as find_pinentry;
use say::code;
pub use unlock::{Answer, Question, StoreRead, System};

/// The environment variable naming the package, by path, or by name beside
/// gfpipe.
pub const ENV_KEYPACK: &str = "GFPIPE_KEYPACK";
/// The environment variable holding a plain package's key.
pub const ENV_KEY: &str = "GFPIPE_KEY";
/// The environment variable naming a file that holds a plain package's key.
pub const ENV_KEY_FILE: &str = "GFPIPE_KEY_FILE";
/// Set (to anything but 0), gfpipe neither reads nor saves passphrases in the
/// system's key store.
pub const ENV_NO_KEYSTORE: &str = "GFPIPE_NO_KEYSTORE";
/// Set (to anything but 0), gfpipe never asks for a passphrase.
pub const ENV_NO_PROMPT: &str = "GFPIPE_NO_PROMPT";
/// The pinentry gfpipe asks with, in place of the one it would choose.
pub const ENV_PINENTRY: &str = "GFPIPE_PINENTRY";

/// Every variable gfpipe reads.
pub const ENV_ALL: [&str; 6] = [
    ENV_KEYPACK,
    ENV_KEY,
    ENV_KEY_FILE,
    ENV_NO_KEYSTORE,
    ENV_NO_PROMPT,
    ENV_PINENTRY,
];

const PACKAGE_EXTENSION: &str = "gfpack";

/// Extensions of an OpenPGP key file, which gfpipe reads in place of a
/// package when one is named.
const KEYS_EXTENSIONS: [&str; 3] = ["asc", "gpg", "pgp"];

/// The extension of the file holding a package's plain key, beside the
/// package and named as it is.
pub const KEY_FILE_EXTENSION: &str = "gfkey";

/// The engine's own words for its last failure on this thread; reading them
/// clears them.
pub(crate) fn engine_detail() -> String {
    let msg = crate::err::gfr_get_last_error_msg();
    if msg.is_null() {
        return String::new();
    }
    // SAFETY: a non-null pointer from gfr_get_last_error_msg is a C string
    // this crate allocated.
    let text = unsafe { std::ffi::CStr::from_ptr(msg) }
        .to_string_lossy()
        .into_owned();
    crate::ffi::mem::gfr_crypto_free_string(msg);
    text
}

/// The engine's own words for its last failure, or plain words for `status`
/// when it left none.
pub(crate) fn engine_failure(status: crate::types::GfrStatus) -> String {
    let detail = engine_detail();
    if detail.is_empty() {
        status_words(status).to_string()
    } else {
        detail
    }
}

/// Plain words for a status, for a failure the engine gave no detail for.
pub(crate) fn status_words(status: crate::types::GfrStatus) -> &'static str {
    use crate::types::GfrStatus::*;
    match status {
        Success => "Success",
        ErrorInvalidInput => "Invalid argument",
        ErrorInternal | ErrorPanic => "Internal error",
        ErrorKeygenFailed => "Key generation failed",
        ErrorPasswordFailed | ErrorWrongPassword | ErrorBadPassphrase => "Bad passphrase",
        ErrorNoKey => "Key not found",
        ErrorFetchPasswordFailed => "No passphrase given",
        ErrorPasswordMismatch => "Passphrases do not match",
        ErrorArmorFailed | ErrorBadArmor => "Invalid armor",
        ErrorInvalidData | ErrorDataCorrupted => "Bad data",
        ErrorUnsupportedAlgorithm => "Unsupported algorithm",
        ErrorIo => "Input/output error",
        ErrorDecryptionFailed => "Decryption failed",
        ErrorCanceled => "Operation cancelled",
        ErrorNoPublicKey => "No public key",
        ErrorNoSecretKey => "No secret key",
        ErrorBadSignature => "Bad signature",
        ErrorExpiredKey => "Key expired",
        ErrorRevokedKey => "Key revoked",
        ErrorUnusableKey => "Unusable key",
        ErrorUnsupportedFeature => "Not supported",
        ErrorNoData => "No data",
        ErrorNoCard => "No smart card",
        ErrorCardRemoved => "Smart card removed",
        ErrorWrongCard => "Wrong smart card",
        ErrorCardBusy => "Smart card in use",
        ErrorCardPinBlocked => "Smart card PIN blocked",
        ErrorCardFailed => "Smart card error",
        ErrorCardDisabled => "Smart cards not used",
        ErrorCardWrongPin => "Wrong smart card PIN",
    }
}

/// What the host provides.
#[derive(Default)]
pub struct Host {
    /// The system's key store and prompts, for the passphrases of the keys
    /// in the package. None: passphrases come from the command line only.
    pub system: Option<Arc<dyn System>>,
    /// Whether standard input is the user's terminal.
    pub stdin_is_terminal: bool,
    /// The name gfpipe was started by (`argv[0]`): its messages start with
    /// it, so a gfpipe installed as `gpg` speaks as gpg. Empty means gfpipe.
    pub program: String,
    /// The folder gfpipe is in, where its package and key lie. None when the
    /// platform cannot say.
    pub program_dir: Option<PathBuf>,
    /// The GpgFrontend version gfpipe comes with.
    pub version: String,
    /// The environment, as far as gfpipe reads it.
    pub env: HashMap<String, String>,
}

/// The process's standard streams, or stand-ins for them in tests.
pub struct Io {
    pub stdin: Box<dyn Read + Send + Sync>,
    pub stdout: Box<dyn Write + Send + Sync>,
    pub stderr: Box<dyn Write + Send + Sync>,
}

/// A failure, with the exit code it ends the process with.
#[derive(Debug, Clone)]
pub struct PipeError {
    pub code: i32,
    /// The last line on standard error; none when it was said already.
    pub message: String,
    /// The operation and gpg-error code of gpg's `FAILURE` status line.
    pub failure: Option<(&'static str, u32)>,
}

impl PipeError {
    /// Anything that went wrong but a signature (gpg's exit code 2).
    pub fn error(message: impl Into<String>) -> Self {
        Self {
            code: 2,
            message: message.into(),
            failure: None,
        }
    }

    /// A signature that is not good (gpg's exit code 1).
    pub fn bad_signature(message: impl Into<String>) -> Self {
        Self {
            code: 1,
            message: message.into(),
            failure: None,
        }
    }

    /// With gpg's `FAILURE <operation> <code>` status line.
    pub fn failure(mut self, operation: &'static str, code: u32) -> Self {
        self.failure = Some((operation, code));
        self
    }
}

/// A writer more than one part of a run writes to: the data and the status
/// lines on one stream keep the order they were written in.
#[derive(Clone)]
struct Shared(Arc<Mutex<Box<dyn Write + Send + Sync>>>);

impl Shared {
    fn new(inner: Box<dyn Write + Send + Sync>) -> Self {
        Self(Arc::new(Mutex::new(inner)))
    }
}

impl Write for Shared {
    fn write(&mut self, buf: &[u8]) -> std::io::Result<usize> {
        self.0
            .lock()
            .unwrap_or_else(std::sync::PoisonError::into_inner)
            .write(buf)
    }

    fn flush(&mut self) -> std::io::Result<()> {
        self.0
            .lock()
            .unwrap_or_else(std::sync::PoisonError::into_inner)
            .flush()
    }
}

/// gpg's status lines (`--status-fd`, `--status-file`), written as they
/// happen.
#[derive(Default)]
pub struct Status {
    sinks: Vec<Box<dyn Write + Send + Sync>>,
    /// gpg writes one FAILURE line per run.
    failed: bool,
}

impl Status {
    /// One status line. Its fields are escaped where they are made
    /// ([`say::status_field`]); as a last guard a CR, LF or NUL that still
    /// reached here is escaped too, so no text can end the line early.
    pub fn push(&mut self, line: impl AsRef<str>) {
        let line = line
            .as_ref()
            .replace('\r', "%0D")
            .replace('\n', "%0A")
            .replace('\0', "%00");
        let text = format!("[GNUPG:] {line}\n");
        for sink in &mut self.sinks {
            let _ = sink.write_all(text.as_bytes());
            let _ = sink.flush();
        }
    }

    /// gpg's `FAILURE` line, once per run.
    pub fn failure(&mut self, operation: &str, code: u32) {
        if !self.failed {
            self.failed = true;
            self.push(format!("FAILURE {operation} {code}"));
        }
    }
}

/// Run gfpipe with `argv` (without the program name). Returns the exit code.
pub fn run(argv: &[OsString], host: &Host, io: &mut Io) -> i32 {
    say::set_program(&host.program);

    // Data, messages and status lines on one stream stay in order.
    let out = Shared::new(std::mem::replace(&mut io.stdout, Box::new(std::io::sink())));
    let err = Shared::new(std::mem::replace(&mut io.stderr, Box::new(std::io::sink())));
    io.stdout = Box::new(out.clone());
    io.stderr = Box::new(err.clone());

    let parsed = match args::parse(argv) {
        Ok(parsed) => parsed,
        Err(e) => {
            say::line(&mut *io.stderr, &e);
            let (fd, file) = args::early_status(argv);
            if let Ok(mut status) = open_status(fd, file.as_deref(), &out, &err) {
                // gpg's parser refuses options; the commands it read it
                // refuses after.
                let operation = match e {
                    args::ParseError::ConflictingCommands
                    | args::ParseError::Conflict(_)
                    | args::ParseError::NoOperation => "gpg-exit",
                    _ => "option-parser",
                };
                status.failure(operation, code::exit());
            }
            return 2;
        }
    };
    for note in &parsed.notes {
        say::line(&mut *io.stderr, note);
    }

    let mut status = match open_status(parsed.status_fd, parsed.status_file.as_deref(), &out, &err)
    {
        Ok(status) => status,
        Err(e) => {
            say::line(&mut *io.stderr, e.message);
            return 2;
        }
    };

    let mut result = dispatch(&parsed, host, io, &mut status, &err);
    if let Err(e) = io.stdout.flush()
        && result.is_ok()
    {
        result = Err(
            PipeError::error(format!("[stdout]: write error: {}", say::io_reason(&e)))
                .failure("write", code::system(&e)),
        );
    }

    match result {
        Ok(()) => 0,
        Err(e) => {
            if let Some((operation, code)) = e.failure {
                status.failure(operation, code);
            }
            if !e.message.is_empty() {
                say::line(&mut *io.stderr, &e.message);
            }
            status.failure("gpg-exit", code::exit());
            let _ = io.stderr.flush();
            e.code
        }
    }
}

/// Where the status lines go, opened before anything runs: a status file
/// that cannot be written fails the run before it starts.
fn open_status(
    fd: Option<i32>,
    file: Option<&std::ffi::OsStr>,
    out: &Shared,
    err: &Shared,
) -> Result<Status, PipeError> {
    let mut status = Status::default();
    if let Some(file) = file {
        let f = std::fs::File::create(file).map_err(|e| {
            PipeError::error(format!(
                "can't create {}: {}",
                say::quote(file),
                say::io_reason(&e)
            ))
        })?;
        status.sinks.push(Box::new(f));
    }
    match fd {
        None => {}
        Some(1) => status.sinks.push(Box::new(out.clone())),
        Some(2) => status.sinks.push(Box::new(err.clone())),
        Some(fd) => status.sinks.push(fd_writer(fd)?),
    }
    Ok(status)
}

#[cfg(unix)]
fn fd_writer(fd: i32) -> Result<Box<dyn Write + Send + Sync>, PipeError> {
    struct Fd(i32);
    impl Write for Fd {
        fn write(&mut self, buf: &[u8]) -> std::io::Result<usize> {
            // SAFETY: writes from a valid slice to a descriptor the caller
            // named and owns; it is never closed here.
            let n = unsafe { libc::write(self.0, buf.as_ptr().cast(), buf.len()) };
            if n < 0 {
                Err(std::io::Error::last_os_error())
            } else {
                Ok(n as usize)
            }
        }
        fn flush(&mut self) -> std::io::Result<()> {
            Ok(())
        }
    }
    // SAFETY: fcntl only asks whether the descriptor is open.
    if unsafe { libc::fcntl(fd, libc::F_GETFD) } < 0 {
        return Err(PipeError::error(format!(
            "can't write status to descriptor {fd}: {}",
            say::io_reason(&std::io::Error::last_os_error())
        )));
    }
    Ok(Box::new(Fd(fd)))
}

#[cfg(not(unix))]
fn fd_writer(fd: i32) -> Result<Box<dyn Write + Send + Sync>, PipeError> {
    Err(PipeError::error(format!(
        "status descriptor {fd} is not available here; use 1, 2 or --status-file"
    )))
}

/// The key package, opened the first time an operation needs it: a message
/// encrypted with a passphrase only, or a listing of who a message is for,
/// needs none.
pub struct Package<'a> {
    parsed: &'a args::Args,
    host: &'a Host,
    /// Where notes on opening it go: standard error.
    err: Shared,
    opened: OnceCell<Result<(PathBuf, OpenPackage), PipeError>>,
}

impl<'a> Package<'a> {
    fn new(parsed: &'a args::Args, host: &'a Host, err: Shared) -> Self {
        Self {
            parsed,
            host,
            err,
            opened: OnceCell::new(),
        }
    }

    /// The package, or why there is none.
    pub fn get(&self) -> Result<(&Path, &OpenPackage), PipeError> {
        let opened = self.opened.get_or_init(|| {
            let path = package_path(self.parsed, self.host)?;
            let (pack, notes) = open(self.parsed, &path, self.host)?;
            let mut err = self.err.clone();
            for note in notes {
                say::line(&mut err, note);
            }
            Ok((path, pack))
        });
        match opened {
            Ok((path, pack)) => Ok((path.as_path(), pack)),
            Err(e) => Err(e.clone()),
        }
    }

    /// The package when there is one.
    pub fn try_get(&self) -> Option<&OpenPackage> {
        self.get().ok().map(|(_, pack)| pack)
    }
}

fn dispatch(
    parsed: &args::Args,
    host: &Host,
    io: &mut Io,
    status: &mut Status,
    err: &Shared,
) -> Result<(), PipeError> {
    let command = parsed
        .command
        .ok_or_else(|| PipeError::error("nothing to do"))?;
    match command {
        Command::Help => {
            let _ = io.stdout.write_all(HELP.as_bytes());
            Ok(())
        }
        Command::Version => {
            let _ = io.stdout.write_all(version_text(&host.version).as_bytes());
            Ok(())
        }
        Command::ListConfig => {
            let _ = io.stdout.write_all(list_config_text().as_bytes());
            Ok(())
        }
        _ => {
            if command == Command::Default {
                say::line(
                    &mut *io.stderr,
                    "WARNING: no command supplied.  Trying to guess what you mean ...",
                );
            }
            let package = Package::new(parsed, host, err.clone());
            let _unlock = unlock::begin(
                host.system.clone(),
                unlock_policy(parsed, host),
                Box::new(err.clone()),
            );
            ops::run(command, parsed, &package, io, status, host)
        }
    }
}

/// Whether the environment variable `name` is set to anything but 0.
fn env_flag(host: &Host, name: &str) -> bool {
    host.env
        .get(name)
        .is_some_and(|v| !v.is_empty() && v != "0")
}

/// Where a run may look for the passphrase of a key in the package, when
/// the command line gave none.
fn unlock_policy(parsed: &args::Args, host: &Host) -> unlock::Policy {
    // As with gpg, these pinentry modes never ask.
    let may_ask = !env_flag(host, ENV_NO_PROMPT)
        && !matches!(
            parsed.pinentry_mode.as_deref(),
            Some("error" | "cancel" | "loopback")
        );
    let pinentry = match host.env.get(ENV_PINENTRY) {
        Some(path) if !path.is_empty() => Some(PathBuf::from(path)),
        _ => host.system.as_ref().and_then(|s| s.pinentry()),
    };
    unlock::Policy {
        use_store: !env_flag(host, ENV_NO_KEYSTORE),
        ask_gui: may_ask,
        ask_terminal: may_ask && !parsed.no_tty,
        pinentry,
        quiet: parsed.quiet,
    }
}

/// The gpg release whose command line and status lines gfpipe follows: the
/// version tools that check gpg's are told.
pub const GPG_COMPATIBLE_VERSION: &str = "2.4.0";

/// What `--list-config` says, in gpg's colon form: the version python-gnupg
/// and others read, and the algorithms (RFC 9580 IDs) gfpipe uses.
pub fn list_config_text() -> String {
    format!(
        "cfg:version:{GPG_COMPATIBLE_VERSION}\n\
         cfg:pubkey:1;18;19;22;25;26;27;28\n\
         cfg:pubkeyname:RSA;ECDH;ECDSA;EDDSA;X25519;X448;Ed25519;Ed448\n\
         cfg:cipher:7;8;9;10;11;12;13\n\
         cfg:ciphername:AES;AES192;AES256;TWOFISH;CAMELLIA128;CAMELLIA192;CAMELLIA256\n\
         cfg:digest:8;9;10;11;12;14\n\
         cfg:digestname:SHA256;SHA384;SHA512;SHA224;SHA3-256;SHA3-512\n\
         cfg:compress:0;1;2;3\n\
         cfg:compressname:Uncompressed;ZIP;ZLIB;BZIP2\n"
    )
}

/// What `--version` says. Started as `gpg` (standing in for it), the first
/// line is in gpg's form, "gpg (GnuPG ...) X.Y.Z", which tools such as
/// maven-gpg-plugin read the version from.
pub fn version_text(version: &str) -> String {
    // rPGP by its minor release, the part that says what it can read.
    let rpgp: Vec<&str> = pgp::VERSION.split('.').take(2).collect();
    let program = say::program();
    let banner = if program.starts_with("gpg") {
        format!("{program} (GnuPG compatible; gfpipe {version}) {GPG_COMPATIBLE_VERSION}\n")
    } else {
        String::new()
    };
    banner
        + &format!(
            "gfpipe (GpgFrontend) {version}\n\
         Signs, verifies, encrypts and decrypts with keys from a GpgFrontend key package.\n\
         Built for scripts and batch jobs: starts fast, no agent, no daemon.\n\
         Read-only: keys are managed in GpgFrontend.\n\
         \n\
         Key package format: v{}\n\
         OpenPGP engine: rPGP {}\n",
            keypack::FORMAT_VERSION,
            rpgp.join(".")
        )
}

/// Where the package is: `--keypack`, then `GFPIPE_KEYPACK`, then the only
/// package beside gfpipe. A value that is not a path is a name, of a package
/// beside gfpipe; an OpenPGP key file (`.asc`, `.gpg`, `.pgp`) is a path. With several packages beside gfpipe and none named, gfpipe
/// does not guess.
pub fn package_path(parsed: &args::Args, host: &Host) -> Result<PathBuf, PipeError> {
    let named: Option<OsString> = parsed
        .keypack
        .clone()
        .or_else(|| host.env.get(ENV_KEYPACK).map(OsString::from))
        .filter(|s| !s.is_empty());

    let Some(named) = named else {
        return package_beside(host);
    };

    let text = named.to_string_lossy();
    let looks_like_path = text.contains('/')
        || text.contains(std::path::MAIN_SEPARATOR)
        || Path::new(&named).extension().is_some_and(|e| {
            e == PACKAGE_EXTENSION || KEYS_EXTENSIONS.iter().any(|k| e.eq_ignore_ascii_case(k))
        });
    if looks_like_path {
        return Ok(PathBuf::from(named));
    }

    let file = format!("{text}.{PACKAGE_EXTENSION}");
    let Some(dir) = host.program_dir.as_ref() else {
        return Err(PipeError::error(format!(
            "cannot tell where gfpipe is, so {file} cannot be found beside it; name the \
             package with --keypack PATH"
        )));
    };
    let path = dir.join(&file);
    if path.is_file() {
        return Ok(path);
    }
    Err(PipeError::error(format!(
        "no key package {}",
        path.display()
    )))
}

/// The one key package in gfpipe's folder, when none is named.
fn package_beside(host: &Host) -> Result<PathBuf, PipeError> {
    let Some(dir) = host.program_dir.as_ref() else {
        return Err(PipeError::error(
            "cannot tell where gfpipe is, so no key package can be found beside it; name \
             the package with --keypack PATH",
        ));
    };

    let mut found: Vec<PathBuf> = std::fs::read_dir(dir)
        .map(|entries| {
            entries
                .filter_map(Result::ok)
                .map(|entry| entry.path())
                .filter(|path| {
                    path.extension().is_some_and(|e| e == PACKAGE_EXTENSION) && path.is_file()
                })
                .collect()
        })
        .unwrap_or_default();
    found.sort();

    match found.len() {
        0 => Err(PipeError::error(format!(
            "no key package beside gfpipe ({}). Export gfpipe with a key package from \
             GpgFrontend, or name one with --keypack or {ENV_KEYPACK}.",
            dir.display()
        ))),
        1 => Ok(found.remove(0)),
        _ => {
            let names: Vec<String> = found
                .iter()
                .filter_map(|p| p.file_name())
                .map(|n| n.to_string_lossy().into_owned())
                .collect();
            Err(PipeError::error(format!(
                "{} key packages beside gfpipe ({}); choose one with --keypack NAME or \
                 {ENV_KEYPACK}",
                found.len(),
                names.join(", ")
            )))
        }
    }
}

/// Open the package at `path`, and what to tell the user about it. A named
/// file that is no package but an OpenPGP key file is read through the
/// public-only package kept beside it (see [`open_keys_file`]).
fn open(
    parsed: &args::Args,
    path: &Path,
    host: &Host,
) -> Result<(OpenPackage, Vec<String>), PipeError> {
    // Read in place: the header now, then the index and only the blocks an
    // operation asks for.
    let mut file = std::fs::File::open(path).map_err(|e| {
        PipeError::error(format!(
            "cannot read the key package {}: {}. Export one for gfpipe from GpgFrontend.",
            path.display(),
            say::io_reason(&e)
        ))
    })?;
    let is_package_file = path.extension().is_some_and(|e| e == PACKAGE_EXTENSION);
    if !is_package_file && !starts_like_package(&mut file) {
        return open_keys_file(path, file);
    }
    let sealed = keypack::SealedPackage::from_file(file)
        .map_err(|e| PipeError::error(format!("{}: {}", path.display(), engine_failure(e))))?;
    let header = sealed.header();

    let secret: Zeroizing<Vec<u8>> = match &header.protection {
        // Anyone may read it; a key given anyway (a CI may set one for every
        // job) is not needed and not looked at.
        Protection::PublicOnly => {
            return sealed
                .unlock(Unlock::NoKey)
                .map(|pack| (pack, Vec::new()))
                .map_err(|e| {
                    PipeError::error(format!("{}: {}", path.display(), engine_failure(e)))
                });
        }
        Protection::PinFile => {
            return Err(PipeError::error(format!(
                "{} is protected by a PIN, which gfpipe cannot ask for. Export it with gfpipe \
                 from GpgFrontend, which protects it with a plain key.",
                path.display()
            )));
        }
        Protection::Plain(_) => plain_key(parsed, path, host)?,
    };

    sealed
        .unlock(Unlock::Secret(&secret))
        .map(|pack| (pack, Vec::new()))
        .map_err(|status| {
            let detail = engine_detail();
            if status == crate::types::GfrStatus::ErrorWrongPassword {
                PipeError::error(format!("the key does not open {}", path.display()))
            } else {
                PipeError::error(format!("{}: {detail}", path.display()))
            }
        })
}

/// Whether `file` starts with a key package's magic. Moves the file's
/// position, which the package reader does not use: it reads by position.
fn starts_like_package(file: &mut std::fs::File) -> bool {
    let mut head = [0u8; 16];
    let head = &mut head[..keypack::MAGIC.len()];
    let mut done = 0;
    while done < head.len() {
        match Read::read(file, &mut head[done..]) {
            Ok(0) => break,
            Ok(n) => done += n,
            Err(e) if e.kind() == std::io::ErrorKind::Interrupted => {}
            Err(_) => break,
        }
    }
    keypack::is_package(&head[..done])
}

/// Open an OpenPGP key file as a public-only package. gfpipe keeps that
/// package beside the file (`keys.asc` gives `keys.gfpack`) and names the
/// file's SHA-256 in it: while the digest matches, the package is read in
/// place and the file is not parsed again; else it is made anew, written to
/// a temporary file and renamed over the old one, so another gfpipe never
/// reads half of it. A package gfpipe did not make is never replaced, and a
/// folder it cannot write to only means the package is made in memory each
/// time.
///
/// The digest proves nothing on its own: it is a field anyone who can write
/// the package fills in, and a package of public keys has no key that would
/// show who wrote it. So the package is read in place only when nobody else
/// can have written it (see [`kept_by_us`]), and is not kept at all where
/// that cannot be told (Windows).
fn open_keys_file(
    path: &Path,
    file: std::fs::File,
) -> Result<(OpenPackage, Vec<String>), PipeError> {
    use sha2::{Digest, Sha256};

    let mut bytes = Vec::new();
    std::io::Seek::rewind(&mut &file)
        .and_then(|()| {
            Read::by_ref(&mut &file)
                .take(ops::MAX_KEYS_FILE + 1)
                .read_to_end(&mut bytes)
        })
        .map_err(|e| {
            PipeError::error(format!(
                "cannot read {}: {}",
                path.display(),
                say::io_reason(&e)
            ))
        })?;
    if bytes.len() as u64 > ops::MAX_KEYS_FILE {
        return Err(PipeError::error(format!(
            "{} is too large for a file of keys",
            path.display()
        )));
    }
    let bytes = Zeroizing::new(bytes);
    let digest = Sha256::digest(&bytes[..]).to_vec();
    let beside = path.with_extension(PACKAGE_EXTENSION);

    // What is beside it now: None when nothing is.
    let existing = open_beside(&beside).map(|file| {
        let trusted = kept_by_us(&file);
        (keypack::SealedPackage::from_file(file), trusted)
    });
    let ours = |header: &keypack::Header| {
        header.protection == Protection::PublicOnly && header.source_digest.is_some()
    };
    let mut replaceable = existing.is_none();
    if let Some((Ok(sealed), trusted)) = existing {
        replaceable = ours(sealed.header());
        let current =
            replaceable && trusted && sealed.header().source_digest.as_deref() == Some(&digest[..]);
        if current && let Ok(pack) = sealed.unlock(Unlock::NoKey) {
            return Ok((pack, Vec::new()));
        }
    }

    let made = keypack::public_package_from_key_file(&bytes, ops::now())
        .map_err(|e| PipeError::error(format!("{}: {}", path.display(), engine_failure(e))))?;
    let mut notes = Vec::new();
    match made.secrets_left_out {
        0 => {}
        n => notes.push(format!(
            "used only the public part of {n} secret key{} in {}; to sign or decrypt, \
             export them in a protected key package from GpgFrontend",
            if n == 1 { "" } else { "s" },
            path.display()
        )),
    }
    match made.unreadable_left_out {
        0 => {}
        n => notes.push(format!(
            "left out {n} key{} in {} that the rPGP engine cannot read",
            if n == 1 { "" } else { "s" },
            path.display()
        )),
    }
    if replaceable {
        // Not being able to keep it costs only the time to make it again.
        // Where it would never be read again, it is not kept.
        if cfg!(unix) {
            let _ = write_replacing(&beside, &made.written.package);
        }
    } else {
        notes.push(format!(
            "{} was not made from {}, so it is left as it is",
            beside.display(),
            path.display()
        ));
    }
    let pack = keypack::SealedPackage::from_bytes(made.written.package)
        .and_then(|sealed| sealed.unlock(Unlock::NoKey))
        .map_err(|e| PipeError::error(format!("{}: {}", path.display(), engine_failure(e))))?;
    Ok((pack, notes))
}

/// The package beside a key file, opened without following a link, or None
/// when there is none. A FIFO there does not stop gfpipe: it is opened
/// without waiting, and is no package.
fn open_beside(path: &Path) -> Option<std::fs::File> {
    let mut options = std::fs::OpenOptions::new();
    options.read(true);
    #[cfg(unix)]
    {
        use std::os::unix::fs::OpenOptionsExt;
        options.custom_flags(libc::O_NOFOLLOW | libc::O_NONBLOCK);
    }
    options.open(path).ok()
}

/// Whether nobody but this user can have written `file`: a regular file of
/// this user's that no one else may write. Asked of the open file, so what is
/// read is what was asked about. Never so where that cannot be told: there
/// are no owners and modes to ask on Windows.
fn kept_by_us(file: &std::fs::File) -> bool {
    #[cfg(unix)]
    {
        use std::os::unix::fs::MetadataExt;
        let Ok(meta) = file.metadata() else {
            return false;
        };
        // SAFETY: geteuid() has no preconditions and cannot fail.
        let euid = unsafe { libc::geteuid() };
        meta.is_file() && meta.uid() == euid && meta.mode() & 0o022 == 0
    }
    #[cfg(not(unix))]
    {
        let _ = file;
        false
    }
}

/// Write `bytes` to a temporary file beside `path`, then rename it to `path`.
/// Nobody else may write it: [`kept_by_us`] reads it again only then.
fn write_replacing(path: &Path, bytes: &[u8]) -> std::io::Result<()> {
    let dir = path.parent().unwrap_or(Path::new("."));
    let name = path
        .file_name()
        .map(|n| n.to_string_lossy().into_owned())
        .unwrap_or_default();
    let mut nonce = [0u8; 8];
    rand::TryRng::try_fill_bytes(&mut rand::rngs::SysRng, &mut nonce)
        .expect("the system random number generator failed");
    let temp = dir.join(format!(".{name}.{}.tmp", hex::encode(nonce)));
    let mut options = std::fs::OpenOptions::new();
    options.write(true).create_new(true);
    #[cfg(unix)]
    {
        use std::os::unix::fs::OpenOptionsExt;
        options.mode(0o644);
    }
    let written = options
        .open(&temp)
        .and_then(|mut file| {
            file.write_all(bytes)?;
            file.sync_all()
        })
        .and_then(|()| std::fs::rename(&temp, path));
    if written.is_err() {
        let _ = std::fs::remove_file(&temp);
    }
    written
}

/// A plain package's key: `--key-file`, then `GFPIPE_KEY`, then
/// `GFPIPE_KEY_FILE`, then the `.gfkey` file beside the package and named as
/// it is.
fn plain_key(
    parsed: &args::Args,
    package: &Path,
    host: &Host,
) -> Result<Zeroizing<Vec<u8>>, PipeError> {
    let read = |file: &Path, what: &str| -> Result<Zeroizing<String>, PipeError> {
        std::fs::read_to_string(file)
            .map(Zeroizing::new)
            .map_err(|e| {
                PipeError::error(format!(
                    "cannot read {what} ({}): {}",
                    file.display(),
                    say::io_reason(&e)
                ))
            })
    };
    let beside = package.with_extension(KEY_FILE_EXTENSION);
    let (text, from) = if let Some(file) = &parsed.key_file {
        (
            read(Path::new(file), "--key-file")?,
            "--key-file".to_string(),
        )
    } else if let Some(key) = host.env.get(ENV_KEY) {
        (Zeroizing::new(key.clone()), ENV_KEY.to_string())
    } else if let Some(file) = host.env.get(ENV_KEY_FILE) {
        (
            read(Path::new(file), ENV_KEY_FILE)?,
            ENV_KEY_FILE.to_string(),
        )
    } else if beside.is_file() {
        (read(&beside, "the key file")?, beside.display().to_string())
    } else {
        return Err(PipeError::error(format!(
            "{} opens with its key, which is not beside it ({}). Give it with --key-file, \
             {ENV_KEY} or {ENV_KEY_FILE}.",
            package.display(),
            beside.display()
        )));
    };
    keypack::parse_plain_key(&text)
        .map_err(|_| PipeError::error(format!("the key in {from} is not a key package key")))
}

const HELP: &str = "\
Usage: gfpipe <command> [options] [file]
       gfpipe [gpg options] [file]

Basic OpenPGP operations with the keys of one GpgFrontend key package.
Data is read from standard input and written to standard output, unless
files are named; signing or encrypting a named file writes FILE.gpg,
FILE.sig or FILE.asc next to it, as gpg does.

Commands:
  sign [--detach | --clear] [-u KEY]   sign (-s, -b, --clearsign)
  verify [SIGNATURE] [DATA]            verify a signature (--verify)
  encrypt -r KEY... [-s -u KEY]        encrypt, and sign with -s (-e)
  -c, --symmetric                      encrypt with a passphrase only
  decrypt                              decrypt, and verify if signed (-d)
  keys [KEY...]                        list keys (-k, -K, --with-colons)
  export [KEY...]                      public keys (--export, -a)
  passphrase set KEY                   save a key's passphrase in the
                                       system's key store
  passphrase forget KEY                remove it from there
  version, help

Options:
  -u, --local-user KEY      the key to sign with
  -r, --recipient KEY       a key to encrypt to (only keys in the package)
  -a, --armor               ASCII armored output
  -o, --output FILE         write to FILE; --yes replaces an existing one
  --passphrase-file FILE    a passphrase: for a key that has one, or -c
  --passphrase-fd N         ... read from descriptor N (0: standard input)
  --status-fd N             gpg status lines on descriptor N
  --keypack NAME|PATH       the key package
  --key-file FILE           the file holding its key

The package: --keypack, then GFPIPE_KEYPACK, then the only .gfpack file
beside gfpipe; with several there, name one. A name is of a package beside
gfpipe. Its key, when it has a plain one: --key-file, then GFPIPE_KEY, then
GFPIPE_KEY_FILE, then the .gfkey file beside the package. GpgFrontend puts
gfpipe, the package and the key in a folder together when it exports a key
package with gfpipe. A package of public keys only needs no key.

--keypack may also name an OpenPGP key file (.asc, .gpg, .pgp), as
gpg --export writes it: gfpipe uses its public keys and, except on Windows,
keeps a .gfpack of them beside it, made again when the file changes.

A secret key with a passphrase of its own: --passphrase-file or
--passphrase-fd, else the passphrase saved in the system's key store, else
gfpipe asks (a system dialog, or the terminal) and can save it there.
GFPIPE_NO_KEYSTORE=1 leaves the key store alone; GFPIPE_NO_PROMPT=1 or
--pinentry-mode loopback never asks.

gpg's command line is understood, so git and other tools can use gfpipe in
place of gpg:  git config --global gpg.program gfpipe
gfpipe does no key management; manage keys in GpgFrontend.
";

#[cfg(test)]
mod tests;
