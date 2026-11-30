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

//! gfpipe's one entry point. The gfpipe executable is a few lines of C++ that
//! supply what needs the platform (the key store, the system's prompts) and
//! call this.

use std::collections::HashMap;
use std::ffi::{CStr, CString, OsString, c_char};
use std::panic::{AssertUnwindSafe, catch_unwind};
use std::path::{Path, PathBuf};
use std::sync::Arc;

use zeroize::Zeroizing;

use crate::pipe::{self, Answer, ENV_ALL, Host, Io, Question, StoreRead, System};
use crate::types::{GfrPipeAsk, GfrPipeHost, GfrPipeStore};

/// The most a passphrase or a reason may hold across the boundary.
const PASSPHRASE_CAP: usize = 1024;
const REASON_CAP: usize = 512;

fn c_string(ptr: *const c_char) -> String {
    if ptr.is_null() {
        return String::new();
    }
    unsafe { CStr::from_ptr(ptr) }
        .to_string_lossy()
        .into_owned()
}

/// An argument as the system gave it: on Unix the bytes as they are, so a
/// file name that is not UTF-8 still opens.
#[cfg(unix)]
fn os_arg(ptr: *const c_char) -> OsString {
    use std::os::unix::ffi::OsStringExt;
    if ptr.is_null() {
        return OsString::new();
    }
    OsString::from_vec(unsafe { CStr::from_ptr(ptr) }.to_bytes().to_vec())
}

#[cfg(not(unix))]
fn os_arg(ptr: *const c_char) -> OsString {
    OsString::from(c_string(ptr))
}

/// The arguments after the program name. On Windows the C `argv` is in the
/// ANSI code page, so the process's own wide arguments are taken when they
/// are the same in number.
fn arguments(argc: i32, argv: *const *const c_char) -> Vec<OsString> {
    let given: Vec<OsString> = if argv.is_null() || argc <= 1 {
        Vec::new()
    } else {
        (1..argc as usize)
            .map(|i| os_arg(unsafe { *argv.add(i) }))
            .collect()
    };
    if cfg!(windows) {
        let wide: Vec<OsString> = std::env::args_os().skip(1).collect();
        if wide.len() == given.len() {
            return wide;
        }
    }
    given
}

/// Standard output for data. On Windows, Rust's console stream takes only
/// UTF-8 and refuses other bytes, so decrypted binary data written to a
/// console would fail; the handle is written as it is there, as gpg writes it.
#[cfg(windows)]
fn standard_output() -> Box<dyn std::io::Write + Send + Sync> {
    use std::io::{IsTerminal, Write};
    use std::os::windows::io::{AsRawHandle, FromRawHandle};

    struct Raw(std::mem::ManuallyDrop<std::fs::File>);
    impl Write for Raw {
        fn write(&mut self, buf: &[u8]) -> std::io::Result<usize> {
            self.0.write(buf)
        }
        fn flush(&mut self) -> std::io::Result<()> {
            self.0.flush()
        }
    }

    let stdout = std::io::stdout();
    if !stdout.is_terminal() {
        return Box::new(stdout);
    }
    let handle = stdout.as_raw_handle();
    // SAFETY: the process's own standard output handle, open for the whole
    // run; ManuallyDrop keeps it from being closed here.
    let file = unsafe { std::fs::File::from_raw_handle(handle) };
    Box::new(Raw(std::mem::ManuallyDrop::new(file)))
}

#[cfg(not(windows))]
fn standard_output() -> Box<dyn std::io::Write + Send + Sync> {
    Box::new(std::io::stdout())
}

/// The host's callbacks, as gfpipe uses them.
struct CHost(GfrPipeHost);

// SAFETY: the host's table and its user data are made for the one thread
// gfpipe runs on; gfpipe calls them from that thread only.
unsafe impl Send for CHost {}
unsafe impl Sync for CHost {}

fn c_text(text: &str) -> CString {
    CString::new(text.replace('\0', " ")).unwrap_or_default()
}

fn reason_text(reason: &[u8]) -> String {
    let end = reason.iter().position(|&b| b == 0).unwrap_or(reason.len());
    String::from_utf8_lossy(&reason[..end]).trim().to_string()
}

impl System for CHost {
    fn has_store(&self) -> bool {
        self.0.store_read.is_some()
    }

    fn store_read(&self, account: &str) -> StoreRead {
        let Some(read) = self.0.store_read else {
            return StoreRead::Unavailable(String::new());
        };
        let account = c_text(account);
        let mut out = Zeroizing::new(vec![0u8; PASSPHRASE_CAP]);
        let mut len = 0usize;
        let mut reason = [0u8; REASON_CAP];
        let status = read(
            self.0.user_data,
            account.as_ptr(),
            out.as_mut_ptr(),
            out.len(),
            &mut len,
            reason.as_mut_ptr().cast(),
            reason.len(),
        );
        match status {
            GfrPipeStore::Ok if len <= out.len() => {
                out.truncate(len);
                StoreRead::Found(out)
            }
            GfrPipeStore::Ok => StoreRead::Unavailable("the saved passphrase is too long".into()),
            GfrPipeStore::Absent => StoreRead::Absent,
            GfrPipeStore::Locked => StoreRead::Locked(reason_text(&reason)),
            GfrPipeStore::Unavailable => StoreRead::Unavailable(reason_text(&reason)),
        }
    }

    fn store_write(&self, account: &str, label: &str, secret: &[u8]) -> Result<(), String> {
        let Some(write) = self.0.store_write else {
            return Err("there is no key store on this system".into());
        };
        let (account, label) = (c_text(account), c_text(label));
        let mut reason = [0u8; REASON_CAP];
        match write(
            self.0.user_data,
            account.as_ptr(),
            label.as_ptr(),
            secret.as_ptr(),
            secret.len(),
            reason.as_mut_ptr().cast(),
            reason.len(),
        ) {
            GfrPipeStore::Ok => Ok(()),
            _ => Err(reason_text(&reason)),
        }
    }

    fn store_remove(&self, account: &str) -> Result<bool, String> {
        let Some(remove) = self.0.store_remove else {
            return Err("there is no key store on this system".into());
        };
        let account = c_text(account);
        let mut reason = [0u8; REASON_CAP];
        match remove(
            self.0.user_data,
            account.as_ptr(),
            reason.as_mut_ptr().cast(),
            reason.len(),
        ) {
            GfrPipeStore::Ok => Ok(true),
            GfrPipeStore::Absent => Ok(false),
            _ => Err(reason_text(&reason)),
        }
    }

    fn gui_session(&self) -> bool {
        self.0.gui_session
    }

    fn ask_gui(&self, question: &Question) -> Answer {
        let Some(ask) = self.0.ask_gui else {
            return Answer::Unavailable;
        };
        let title = c_text(question.title);
        let description = c_text(question.description);
        let name = c_text(question.name);
        let error = question.error.map(c_text);
        let save_label = question.save_label.map(c_text);
        let mut out = Zeroizing::new(vec![0u8; PASSPHRASE_CAP]);
        let mut len = 0usize;
        let mut save = 0i32;
        let status = ask(
            self.0.user_data,
            title.as_ptr(),
            description.as_ptr(),
            name.as_ptr(),
            error.as_ref().map_or(std::ptr::null(), |e| e.as_ptr()),
            save_label.as_ref().map_or(std::ptr::null(), |l| l.as_ptr()),
            out.as_mut_ptr(),
            out.len(),
            &mut len,
            &mut save,
        );
        answer(status, out, len, save != 0)
    }

    fn ask_terminal(&self, prompt: &str, secret: bool) -> Answer {
        let Some(ask) = self.0.ask_terminal else {
            return Answer::Unavailable;
        };
        let prompt = c_text(prompt);
        let mut out = Zeroizing::new(vec![0u8; PASSPHRASE_CAP]);
        let mut len = 0usize;
        let status = ask(
            self.0.user_data,
            prompt.as_ptr(),
            i32::from(secret),
            out.as_mut_ptr(),
            out.len(),
            &mut len,
        );
        answer(status, out, len, false)
    }

    fn pinentry(&self) -> Option<PathBuf> {
        pipe::find_pinentry()
    }
}

fn answer(status: GfrPipeAsk, mut out: Zeroizing<Vec<u8>>, len: usize, save: bool) -> Answer {
    match status {
        GfrPipeAsk::Ok if len <= out.len() => {
            out.truncate(len);
            Answer::Given { secret: out, save }
        }
        GfrPipeAsk::Ok | GfrPipeAsk::Unavailable => Answer::Unavailable,
        GfrPipeAsk::Cancelled => Answer::Cancelled,
    }
}

/// Run gfpipe with the process's `argc`/`argv` (program name included) on its
/// standard streams. Returns the exit code.
///
/// `version` is the GpgFrontend version gfpipe comes with. The package and
/// its key are looked for beside the executable unless they are named.
#[unsafe(no_mangle)]
pub extern "C" fn gfr_pipe_run(
    argc: i32,
    argv: *const *const c_char,
    version: *const c_char,
    host: *const GfrPipeHost,
) -> i32 {
    // SAFETY: the host's table, when given, lives for the whole call.
    let system: Option<Arc<dyn System>> =
        unsafe { host.as_ref() }.map(|table| Arc::new(CHost(*table)) as Arc<dyn System>);
    let result = catch_unwind(AssertUnwindSafe(|| {
        let args = arguments(argc, argv);
        let program = if argv.is_null() || argc < 1 {
            String::new()
        } else {
            c_string(unsafe { *argv })
        };

        let env: HashMap<String, String> = ENV_ALL
            .iter()
            .filter_map(|name| std::env::var(name).ok().map(|v| (name.to_string(), v)))
            .collect();

        let host = Host {
            system: system.clone(),
            stdin_is_terminal: std::io::IsTerminal::is_terminal(&std::io::stdin()),
            program,
            program_dir: std::env::current_exe()
                .ok()
                .and_then(|exe| exe.parent().map(Path::to_path_buf)),
            version: c_string(version),
            env,
        };
        let mut io = Io {
            stdin: Box::new(std::io::stdin()),
            stdout: Box::new(std::io::BufWriter::new(standard_output())),
            stderr: Box::new(std::io::stderr()),
        };
        pipe::run(&args, &host, &mut io)
    }));
    result.unwrap_or_else(|_| {
        eprintln!("gfpipe: internal error");
        2
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn help_runs_through_the_entry_point() {
        let program = std::ffi::CString::new("gfpipe").unwrap();
        let version = std::ffi::CString::new("--version").unwrap();
        let argv = [program.as_ptr(), version.as_ptr()];
        assert_eq!(
            gfr_pipe_run(2, argv.as_ptr(), std::ptr::null(), std::ptr::null()),
            0
        );
    }

    #[test]
    fn a_missing_package_is_an_error_not_a_crash() {
        let program = std::ffi::CString::new("gfpipe").unwrap();
        let keys = std::ffi::CString::new("keys").unwrap();
        let argv = [program.as_ptr(), keys.as_ptr()];
        // Nothing lies beside the test program.
        assert_eq!(
            gfr_pipe_run(2, argv.as_ptr(), std::ptr::null(), std::ptr::null()),
            2
        );
    }
}
