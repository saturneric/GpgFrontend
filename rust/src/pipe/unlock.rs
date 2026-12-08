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

//! The passphrase of a secret key in the package, when the command line
//! gave none: from the system's key store, else asked for.
//!
//! The package itself is opened only by its key; this is about the keys in
//! it that keep a passphrase of their own. A passphrase from the command line
//! always wins and is used as it is. Without one, gfpipe looks in the key
//! store under the key's fingerprint, then asks: the system's own dialog,
//! then pinentry (Linux), then the terminal. A passphrase is checked against
//! the key before it is used, and saved only when the user says so.

use std::cell::RefCell;
use std::collections::HashMap;
use std::io::Write;
use std::path::PathBuf;
use std::sync::Arc;

use pgp::composed::{Deserializable, SignedSecretKey};
use pgp::types::KeyDetails;
use zeroize::Zeroizing;

use super::pinentry::{self, Pinentry};
use super::say;
use crate::keypack::OpenPackage;

/// What the key store has under one name.
pub enum StoreRead {
    Found(Zeroizing<Vec<u8>>),
    Absent,
    /// The store is locked, or the user would not open it; the reason.
    Locked(String),
    /// No store can be reached; the reason.
    Unavailable(String),
}

/// What a prompt gave.
pub enum Answer {
    /// The passphrase, and whether the user ticked "save".
    Given {
        secret: Zeroizing<Vec<u8>>,
        save: bool,
    },
    Cancelled,
    /// This prompt cannot be shown here.
    Unavailable,
}

/// What a dialog shows.
pub struct Question<'a> {
    pub title: &'a str,
    pub description: &'a str,
    /// A short name of the key: its key ID.
    pub name: &'a str,
    /// Why it asks again; none the first time.
    pub error: Option<&'a str>,
    /// The text of the "save" checkbox; none for no checkbox.
    pub save_label: Option<&'a str>,
}

/// What the platform gives gfpipe. Nothing of it is required: without it,
/// gfpipe takes passphrases from the command line only.
pub trait System: Send + Sync {
    fn has_store(&self) -> bool;
    fn store_read(&self, account: &str) -> StoreRead;
    fn store_write(&self, account: &str, label: &str, secret: &[u8]) -> Result<(), String>;
    /// `Ok(false)` when nothing was saved under `account`.
    fn store_remove(&self, account: &str) -> Result<bool, String>;
    /// Whether a user sits at a desktop gfpipe can show a window on.
    fn gui_session(&self) -> bool;
    /// The system's own passphrase dialog.
    fn ask_gui(&self, question: &Question) -> Answer;
    /// A line from the user's terminal, not echoed when `secret`.
    fn ask_terminal(&self, prompt: &str, secret: bool) -> Answer;
    /// The pinentry to ask with, when the system has no dialog of its own.
    fn pinentry(&self) -> Option<PathBuf> {
        None
    }
}

/// Why no passphrase came.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Failure {
    /// None was given, none is saved, and none could be asked for.
    NotGiven,
    /// The user closed the prompt.
    Cancelled,
    /// Every passphrase typed was wrong.
    Bad,
}

/// A secret key component to unlock.
pub struct LockedKey {
    /// The component's fingerprint, upper-case.
    pub fpr: String,
    /// The fingerprint of its primary key, upper-case.
    pub primary_fpr: String,
    /// The component's key ID, the name a prompt shows.
    pub key_id: String,
    /// The key's first user ID.
    pub uid: String,
    /// What a prompt says about the key.
    pub description: String,
    /// The key's binary secret key block.
    pub secret: Zeroizing<Vec<u8>>,
}

/// How often a passphrase is asked for before gfpipe gives up, as gpg does.
const TRIES: usize = 3;
const TITLE: &str = "gfpipe";
const SAVE_LABEL: &str = "Save it in this computer's key store";
const TRY_AGAIN: &str = "Bad passphrase, try again.";

/// The key store entry for the passphrase of the key or subkey `fpr`.
pub fn account(fpr: &str) -> String {
    format!("passphrase:{}", fpr.to_uppercase())
}

/// What the key store shows the user for an entry.
pub fn label(uid: &str, fpr: &str) -> String {
    if uid.is_empty() {
        format!("gfpipe: passphrase of {fpr}")
    } else {
        format!("gfpipe: passphrase of {uid} ({fpr})")
    }
}

/// What a run may do to find a passphrase.
#[derive(Clone, Default)]
pub struct Policy {
    pub use_store: bool,
    pub ask_gui: bool,
    pub ask_terminal: bool,
    pub pinentry: Option<PathBuf>,
    pub quiet: bool,
}

struct Run {
    system: Option<Arc<dyn System>>,
    policy: Policy,
    stderr: Box<dyn Write + Send + Sync>,
    /// The passphrases found in this run, by component fingerprint.
    resolved: HashMap<String, Zeroizing<Vec<u8>>>,
    /// Why the last passphrase could not be found.
    failure: Option<Failure>,
    /// The package an engine call that calls back for a passphrase uses.
    pack: *const OpenPackage,
}

thread_local! {
    static RUN: RefCell<Option<Run>> = const { RefCell::new(None) };
}

/// Ends the run's passphrase state when dropped: what was found is wiped.
pub struct RunGuard(());

impl Drop for RunGuard {
    fn drop(&mut self) {
        RUN.with(|r| *r.borrow_mut() = None);
    }
}

/// Starts a run's passphrase state.
pub fn begin(
    system: Option<Arc<dyn System>>,
    policy: Policy,
    stderr: Box<dyn Write + Send + Sync>,
) -> RunGuard {
    RUN.with(|r| {
        *r.borrow_mut() = Some(Run {
            system,
            policy,
            stderr,
            resolved: HashMap::new(),
            failure: None,
            pack: std::ptr::null(),
        });
    });
    RunGuard(())
}

/// Clears the package pointer when dropped.
pub struct PackageGuard(());

impl Drop for PackageGuard {
    fn drop(&mut self) {
        RUN.with(|r| {
            if let Some(run) = r.borrow_mut().as_mut() {
                run.pack = std::ptr::null();
            }
        });
    }
}

/// Makes `pack` the package the engine's passphrase callback looks keys up
/// in, while the guard lives.
pub fn use_package(pack: Option<&OpenPackage>) -> PackageGuard {
    RUN.with(|r| {
        if let Some(run) = r.borrow_mut().as_mut() {
            run.pack = pack.map_or(std::ptr::null(), |p| p as *const OpenPackage);
        }
    });
    PackageGuard(())
}

/// The package set by `use_package`, or null.
pub fn package() -> *const OpenPackage {
    RUN.with(|r| r.borrow().as_ref().map_or(std::ptr::null(), |run| run.pack))
}

/// The passphrase found for `fpr` earlier in this run.
pub fn cached(fpr: &str) -> Option<Zeroizing<Vec<u8>>> {
    RUN.with(|r| {
        r.borrow()
            .as_ref()
            .and_then(|run| run.resolved.get(&fpr.to_uppercase()).cloned())
    })
}

/// Why the last passphrase could not be found; reading it clears it.
pub fn take_failure() -> Option<Failure> {
    RUN.with(|r| r.borrow_mut().as_mut().and_then(|run| run.failure.take()))
}

fn system_and_policy() -> Option<(Arc<dyn System>, Policy)> {
    RUN.with(|r| {
        let run = r.borrow();
        let run = run.as_ref()?;
        Some((run.system.clone()?, run.policy.clone()))
    })
}

fn say(message: impl std::fmt::Display) {
    RUN.with(|r| {
        if let Some(run) = r.borrow_mut().as_mut() {
            if !run.policy.quiet {
                say::line(&mut *run.stderr, message);
            }
        }
    });
}

fn remember(fpr: &str, passphrase: &Zeroizing<Vec<u8>>) {
    RUN.with(|r| {
        if let Some(run) = r.borrow_mut().as_mut() {
            run.resolved.insert(fpr.to_uppercase(), passphrase.clone());
        }
    });
}

fn fail<T>(failure: Failure) -> Result<T, Failure> {
    RUN.with(|r| {
        if let Some(run) = r.borrow_mut().as_mut() {
            run.failure = Some(failure);
        }
    });
    Err(failure)
}

/// Whether `passphrase` unlocks the component `fpr` of the binary secret
/// key `secret`.
pub fn opens(secret: &[u8], fpr: &str, passphrase: &[u8]) -> bool {
    let Ok(key) = SignedSecretKey::from_bytes(secret) else {
        return false;
    };
    let password = crate::utils::password_from_zeroizing_bytes(Zeroizing::new(passphrase.to_vec()));
    let same = |f: String| f.eq_ignore_ascii_case(fpr);
    // An Argon2 this build cannot allocate opens nothing (and would panic).
    let reachable = |p| crate::crypto::secret_argon2_beyond_reach(p).is_none();
    if same(key.primary_key.fingerprint().to_string()) {
        return reachable(key.primary_key.secret_params())
            && key
                .primary_key
                .unlock(&password, |_, _| Ok(()))
                .is_ok_and(|r| r.is_ok());
    }
    key.secret_subkeys
        .iter()
        .find(|s| same(s.key.fingerprint().to_string()))
        .is_some_and(|s| {
            reachable(s.key.secret_params())
                && s.key
                    .unlock(&password, |_, _| Ok(()))
                    .is_ok_and(|r| r.is_ok())
        })
}

/// The passphrase of `target`'s component: found earlier in this run, in
/// the key store, or asked for.
pub fn resolve(target: &LockedKey) -> Result<Zeroizing<Vec<u8>>, Failure> {
    if let Some(found) = cached(&target.fpr) {
        return Ok(found);
    }
    let Some((system, policy)) = system_and_policy() else {
        return fail(Failure::NotGiven);
    };

    // The component's own entry, then its key's.
    let mut accounts = vec![account(&target.fpr)];
    if !target.primary_fpr.eq_ignore_ascii_case(&target.fpr) {
        accounts.push(account(&target.primary_fpr));
    }
    let mut store = policy.use_store && system.has_store();
    // A saved passphrase that no longer opens the key is replaced there.
    let mut save_to = accounts.last().cloned().unwrap_or_default();
    if store {
        for name in &accounts {
            match system.store_read(name) {
                StoreRead::Found(passphrase) => {
                    if opens(&target.secret, &target.fpr, &passphrase) {
                        remember(&target.fpr, &passphrase);
                        return Ok(passphrase);
                    }
                    say(format!(
                        "the passphrase saved in the key store does not open the key {}",
                        target.fpr
                    ));
                    save_to = name.clone();
                }
                StoreRead::Absent => {}
                StoreRead::Locked(reason) => {
                    say(with_reason("the key store is locked", &reason));
                    break;
                }
                StoreRead::Unavailable(reason) => {
                    say(with_reason("the key store cannot be reached", &reason));
                    store = false;
                    break;
                }
            }
        }
    }

    let save_label = store.then_some(SAVE_LABEL);
    match ask(&*system, &policy, target, save_label) {
        Ok((passphrase, save)) => {
            if save && store {
                match system.store_write(
                    &save_to,
                    &label(&target.uid, &target.primary_fpr),
                    &passphrase,
                ) {
                    Ok(()) => say("the passphrase is saved in this computer's key store"),
                    Err(reason) => say(with_reason(
                        "the passphrase could not be saved in the key store",
                        &reason,
                    )),
                }
            }
            remember(&target.fpr, &passphrase);
            Ok(passphrase)
        }
        Err(failure) => fail(failure),
    }
}

fn with_reason(what: &str, reason: &str) -> String {
    if reason.is_empty() {
        what.to_string()
    } else {
        format!("{what}: {reason}")
    }
}

/// What one prompt came to.
enum Outcome {
    Given(Zeroizing<Vec<u8>>, bool),
    Failed(Failure),
    /// This prompt cannot be shown: the next one is tried.
    Unavailable,
}

fn ask(
    system: &dyn System,
    policy: &Policy,
    target: &LockedKey,
    save_label: Option<&str>,
) -> Result<(Zeroizing<Vec<u8>>, bool), Failure> {
    let gui = policy.ask_gui && system.gui_session();
    let tries: [(bool, &dyn Fn() -> Outcome); 3] = [
        (gui, &|| ask_gui(system, target, save_label)),
        (gui && policy.pinentry.is_some(), &|| {
            ask_pinentry(policy.pinentry.as_ref(), target, save_label)
        }),
        (policy.ask_terminal, &|| {
            ask_terminal(system, target, save_label)
        }),
    ];
    for (allowed, prompt) in tries {
        if !allowed {
            continue;
        }
        match prompt() {
            Outcome::Given(passphrase, save) => return Ok((passphrase, save)),
            Outcome::Failed(failure) => return Err(failure),
            Outcome::Unavailable => {}
        }
    }
    Err(Failure::NotGiven)
}

fn ask_gui(system: &dyn System, target: &LockedKey, save_label: Option<&str>) -> Outcome {
    for attempt in 0..TRIES {
        let question = Question {
            title: TITLE,
            description: &target.description,
            name: &target.key_id,
            error: (attempt > 0).then_some(TRY_AGAIN),
            save_label,
        };
        match system.ask_gui(&question) {
            Answer::Given { secret, save } => {
                if opens(&target.secret, &target.fpr, &secret) {
                    return Outcome::Given(secret, save);
                }
            }
            Answer::Cancelled => return Outcome::Failed(Failure::Cancelled),
            Answer::Unavailable if attempt == 0 => return Outcome::Unavailable,
            Answer::Unavailable => return Outcome::Failed(Failure::NotGiven),
        }
    }
    Outcome::Failed(Failure::Bad)
}

fn ask_pinentry(path: Option<&PathBuf>, target: &LockedKey, save_label: Option<&str>) -> Outcome {
    let Some(path) = path else {
        return Outcome::Unavailable;
    };
    let Ok(mut pinentry) = Pinentry::start(path) else {
        return Outcome::Unavailable;
    };
    for attempt in 0..TRIES {
        let error = (attempt > 0).then_some(TRY_AGAIN);
        match pinentry.get_pin(TITLE, &target.description, error) {
            pinentry::Pin::Given(secret) => {
                if !opens(&target.secret, &target.fpr, &secret) {
                    continue;
                }
                let save = save_label.is_some()
                    && pinentry
                        .confirm(
                            "Save this passphrase in this computer's key store, so gfpipe \
                             does not ask for it again?",
                            "Save",
                            "Don't save",
                        )
                        .unwrap_or(false);
                return Outcome::Given(secret, save);
            }
            pinentry::Pin::Cancelled => return Outcome::Failed(Failure::Cancelled),
            pinentry::Pin::Unavailable if attempt == 0 => return Outcome::Unavailable,
            pinentry::Pin::Unavailable => return Outcome::Failed(Failure::NotGiven),
        }
    }
    Outcome::Failed(Failure::Bad)
}

fn ask_terminal(system: &dyn System, target: &LockedKey, save_label: Option<&str>) -> Outcome {
    for attempt in 0..TRIES {
        let prompt = if attempt == 0 {
            format!("{}\nPassphrase: ", target.description)
        } else {
            format!("{TRY_AGAIN}\nPassphrase: ")
        };
        match system.ask_terminal(&prompt, true) {
            Answer::Given { secret, .. } => {
                if !opens(&target.secret, &target.fpr, &secret) {
                    continue;
                }
                let save = save_label.is_some()
                    && matches!(
                        system.ask_terminal("Save it in this computer's key store? [y/N] ", false),
                        Answer::Given { secret: answer, .. } if is_yes(&answer)
                    );
                return Outcome::Given(secret, save);
            }
            Answer::Cancelled => return Outcome::Failed(Failure::Cancelled),
            Answer::Unavailable if attempt == 0 => return Outcome::Unavailable,
            Answer::Unavailable => return Outcome::Failed(Failure::NotGiven),
        }
    }
    Outcome::Failed(Failure::Bad)
}

fn is_yes(answer: &[u8]) -> bool {
    let answer = String::from_utf8_lossy(answer);
    matches!(answer.trim().to_ascii_lowercase().as_str(), "y" | "yes")
}

/// Reads a passphrase for `gfpipe passphrase set` from the terminal, not
/// echoed. None when there is no terminal or the user gave up.
pub fn read_from_terminal(prompt: &str) -> Option<Zeroizing<Vec<u8>>> {
    let (system, _) = system_and_policy()?;
    match system.ask_terminal(prompt, true) {
        Answer::Given { secret, .. } => Some(secret),
        _ => None,
    }
}

/// The run's system, when it has a key store gfpipe may use.
pub fn store() -> Result<Arc<dyn System>, String> {
    let Some((system, policy)) = system_and_policy() else {
        return Err("there is no key store on this system".into());
    };
    if !policy.use_store {
        return Err(format!(
            "the key store is turned off ({} is set)",
            super::ENV_NO_KEYSTORE
        ));
    }
    if !system.has_store() {
        return Err("there is no key store on this system".into());
    }
    Ok(system)
}
