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

//! Asking with pinentry, on a desktop without a passphrase dialog of its
//! own: the small part of the Assuan protocol gpg-agent speaks to it.

use std::io::{Read, Write};
use std::path::{Path, PathBuf};
use std::process::{Child, ChildStdin, ChildStdout, Command, Stdio};

use zeroize::Zeroizing;

/// gpg-error's "Operation cancelled" and "Fully cancelled".
const CANCELED: u32 = 99;

/// An Assuan line is at most 1000 bytes; a reply's data, the passphrase,
/// rarely more.
const LINE_CAP: usize = 1024;
const FULLY_CANCELED: u32 = 198;

/// What a GETPIN came to.
pub enum Pin {
    Given(Zeroizing<Vec<u8>>),
    Cancelled,
    /// pinentry could not show its dialog.
    Unavailable,
}

/// A running pinentry.
pub struct Pinentry {
    child: Child,
    input: ChildStdin,
    /// Read unbuffered: a reader's buffer would keep the passphrase line
    /// where nothing wipes it.
    output: ChildStdout,
}

/// One reply: the data lines, then OK, or ERR with its code.
enum Reply {
    Ok(Zeroizing<Vec<u8>>),
    Err(u32),
}

impl Pinentry {
    /// Starts `path` and reads its greeting.
    pub fn start(path: &Path) -> std::io::Result<Self> {
        let mut child = Command::new(path)
            .stdin(Stdio::piped())
            .stdout(Stdio::piped())
            .stderr(Stdio::null())
            .spawn()?;
        let input = child.stdin.take().ok_or(std::io::ErrorKind::BrokenPipe)?;
        let output = child.stdout.take().ok_or(std::io::ErrorKind::BrokenPipe)?;
        let mut pinentry = Self {
            child,
            input,
            output,
        };
        match pinentry.reply()? {
            Reply::Ok(_) => Ok(pinentry),
            Reply::Err(_) => Err(std::io::ErrorKind::InvalidData.into()),
        }
    }

    /// Asks for a passphrase.
    pub fn get_pin(&mut self, title: &str, description: &str, error: Option<&str>) -> Pin {
        let setup = [
            format!("SETTITLE {}", escape(title)),
            format!("SETDESC {}", escape(description)),
            "SETPROMPT Passphrase:".to_string(),
        ];
        for line in &setup {
            if !matches!(self.command(line), Ok(Reply::Ok(_))) {
                return Pin::Unavailable;
            }
        }
        if let Some(error) = error
            && !matches!(
                self.command(&format!("SETERROR {}", escape(error))),
                Ok(Reply::Ok(_))
            )
        {
            return Pin::Unavailable;
        }
        match self.command("GETPIN") {
            Ok(Reply::Ok(pin)) => Pin::Given(pin),
            Ok(Reply::Err(code)) if is_cancel(code) => Pin::Cancelled,
            _ => Pin::Unavailable,
        }
    }

    /// Asks a yes-or-no question; true for `ok`.
    pub fn confirm(&mut self, description: &str, ok: &str, cancel: &str) -> std::io::Result<bool> {
        for line in [
            format!("SETDESC {}", escape(description)),
            format!("SETOK {}", escape(ok)),
            format!("SETCANCEL {}", escape(cancel)),
        ] {
            self.command(&line)?;
        }
        Ok(matches!(self.command("CONFIRM")?, Reply::Ok(_)))
    }

    fn command(&mut self, line: &str) -> std::io::Result<Reply> {
        self.input.write_all(line.as_bytes())?;
        self.input.write_all(b"\n")?;
        self.input.flush()?;
        self.reply()
    }

    /// One line, a byte at a time, into a buffer that is grown only by a copy
    /// whose old buffer is wiped. Empty at the end of the output.
    fn read_line(&mut self) -> std::io::Result<Zeroizing<Vec<u8>>> {
        let mut line = Zeroizing::new(Vec::with_capacity(LINE_CAP));
        let mut byte = Zeroizing::new([0u8; 1]);
        loop {
            match self.output.read(&mut *byte) {
                Ok(0) => break,
                Ok(_) => {
                    crate::utils::extend_zeroizing(&mut line, &*byte);
                    if byte[0] == b'\n' {
                        break;
                    }
                }
                Err(e) if e.kind() == std::io::ErrorKind::Interrupted => {}
                Err(e) => return Err(e),
            }
        }
        Ok(line)
    }

    fn reply(&mut self) -> std::io::Result<Reply> {
        let mut data = Zeroizing::new(Vec::with_capacity(LINE_CAP));
        loop {
            let mut line = self.read_line()?;
            if line.is_empty() {
                return Err(std::io::ErrorKind::UnexpectedEof.into());
            }
            if line.last() == Some(&b'\n') {
                line.pop();
            }
            if line.as_slice() == b"OK" || line.starts_with(b"OK ") {
                return Ok(Reply::Ok(data));
            }
            if let Some(rest) = line.strip_prefix(b"ERR ") {
                let code = String::from_utf8_lossy(rest)
                    .split(' ')
                    .next()
                    .and_then(|c| c.parse::<u32>().ok())
                    .unwrap_or(0);
                return Ok(Reply::Err(code));
            }
            if let Some(rest) = line.strip_prefix(b"D ") {
                unescape_into(rest, &mut data);
                continue;
            }
            if line.starts_with(b"INQUIRE") {
                // Nothing gfpipe sends asks for one.
                self.input.write_all(b"CAN\n")?;
                self.input.flush()?;
            }
            // Status lines ("S ...") and comments ("# ...") say nothing here.
        }
    }
}

impl Drop for Pinentry {
    fn drop(&mut self) {
        let _ = self.input.write_all(b"BYE\n");
        let _ = self.input.flush();
        if !matches!(self.child.try_wait(), Ok(Some(_))) {
            // It ends on BYE; one that does not is not left behind.
            for _ in 0..20 {
                std::thread::sleep(std::time::Duration::from_millis(10));
                if matches!(self.child.try_wait(), Ok(Some(_))) {
                    return;
                }
            }
            let _ = self.child.kill();
            let _ = self.child.wait();
        }
    }
}

fn is_cancel(code: u32) -> bool {
    matches!(code & 0xffff, CANCELED | FULLY_CANCELED)
}

/// Assuan's escaping of a command's text.
fn escape(text: &str) -> String {
    let mut out = String::with_capacity(text.len());
    for c in text.chars() {
        match c {
            '%' => out.push_str("%25"),
            '\n' => out.push_str("%0A"),
            '\r' => out.push_str("%0D"),
            c => out.push(c),
        }
    }
    out
}

fn unescape_into(data: &[u8], out: &mut Zeroizing<Vec<u8>>) {
    let hex = |b: u8| (b as char).to_digit(16).map(|d| d as u8);
    let mut i = 0;
    while i < data.len() {
        if data[i] == b'%'
            && i + 2 < data.len()
            && let (Some(hi), Some(lo)) = (hex(data[i + 1]), hex(data[i + 2]))
        {
            crate::utils::extend_zeroizing(out, &[hi << 4 | lo]);
            i += 3;
            continue;
        }
        crate::utils::extend_zeroizing(out, &data[i..=i]);
        i += 1;
    }
}

/// The pinentry with a dialog of its own, on this desktop: pinentry-gnome3
/// is left out, as the system prompt it uses was asked first, and so are the
/// terminal ones, as gfpipe asks on the terminal itself.
pub fn find() -> Option<PathBuf> {
    if !cfg!(any(target_os = "linux", target_os = "freebsd")) {
        return None;
    }
    let path = std::env::var_os("PATH")?;
    [
        "pinentry-qt",
        "pinentry-gtk",
        "pinentry-gtk-2",
        "pinentry-gtk2",
    ]
    .iter()
    .find_map(|name| {
        std::env::split_paths(&path)
            .map(|dir| dir.join(name))
            .find(|candidate| candidate.is_file())
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn text_and_data_are_escaped_as_assuan_escapes_them() {
        assert_eq!(escape("50% done\nnext"), "50%25 done%0Anext");
        let mut out = Zeroizing::new(Vec::new());
        unescape_into(b"a%25b%0Ac%2", &mut out);
        assert_eq!(out.as_slice(), b"a%b\nc%2");
    }

    #[test]
    fn both_cancel_codes_cancel() {
        assert!(is_cancel((5 << 24) | CANCELED));
        assert!(is_cancel(FULLY_CANCELED));
        assert!(!is_cancel((5 << 24) | 83));
    }
}
