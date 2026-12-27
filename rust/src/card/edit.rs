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

//! Changing a card itself: its holder's data and its codes.

use openpgp_card::Card;
use openpgp_card::ocard::data::{Lang, Sex};
use openpgp_card::state::Transaction;
use zeroize::Zeroizing;

use super::key::{as_code, blocked, forget_pin, show_code};
use super::{CardFailure, CardSerial, CardSession, read_pin_facts, refused};
use crate::err::set_last_error;
use crate::types::{GfrCardCode, GfrCardPrompt, GfrPasswordFetchCb, GfrStatus};
use crate::utils::{CardPinRequest, PassphraseStateInternal, fetch_secret};

/// The longest cardholder's name, and the longest list of languages.
const MAX_NAME_LEN: usize = 39;
const MAX_LANGUAGES_LEN: usize = 8;

/// One thing a card says about its holder, as it is written to the card.
enum Attribute {
    Name(Vec<u8>),
    Languages(Vec<Lang>),
    Sex(Sex),
    Login(Vec<u8>),
    Url(Vec<u8>),
}

impl Attribute {
    /// `value` for the attribute that scdaemon calls `name`.
    fn new(name: &str, value: &str) -> Result<Self, &'static str> {
        match name {
            // The card specification has it in ISO 8859-1.
            "DISP-NAME" => value
                .chars()
                .map(|c| u8::try_from(c).ok())
                .collect::<Option<Vec<u8>>>()
                .filter(|name| name.len() <= MAX_NAME_LEN)
                .map(Self::Name)
                .ok_or("the name is too long, or has letters that a smart card cannot hold"),
            "DISP-LANG" => {
                let (codes, rest) = value.as_bytes().as_chunks::<2>();
                let good = rest.is_empty()
                    && (1..=MAX_LANGUAGES_LEN).contains(&value.len())
                    && value.bytes().all(|c| c.is_ascii_lowercase());
                good.then(|| Self::Languages(codes.iter().map(Lang::from).collect()))
                    .ok_or("up to four languages of two small letters each, such as \"deen\"")
            }
            "DISP-SEX" => match value.as_bytes() {
                [code @ (b'0' | b'1' | b'2' | b'9')] => Ok(Self::Sex(Sex::from(*code))),
                _ => Err("not a code for a sex"),
            },
            "LOGIN-DATA" => Ok(Self::Login(value.into())),
            "PUBKEY-URL" => Ok(Self::Url(value.into())),
            _ => Err("not something that can be set on a smart card"),
        }
    }

    fn write(&self, tx: &mut Card<Transaction<'_>>) -> Result<(), openpgp_card::Error> {
        let card = tx.card();
        match self {
            Self::Name(name) => card.set_name(name),
            Self::Languages(languages) => card.set_lang(languages),
            Self::Sex(sex) => card.set_sex(*sex),
            Self::Login(login) => card.set_login(login),
            Self::Url(url) => card.set_url(url),
        }
    }
}

fn invalid(why: &str) -> GfrStatus {
    set_last_error(why);
    GfrStatus::ErrorInvalidInput
}

/// The changes to one card, by a user who is asked for its codes.
struct Editor<'a> {
    channel: i32,
    serial: &'a CardSerial,
    fetch_cb: Option<GfrPasswordFetchCb>,
}

impl Editor<'_> {
    fn ask(
        &self,
        code: GfrCardCode,
        tries_left: Option<u8>,
    ) -> Result<Zeroizing<Vec<u8>>, GfrStatus> {
        // Without a count of tries, it is a new code.
        let is_new = tries_left.is_none();
        fetch_secret(
            self.channel,
            PassphraseStateInternal {
                fpr: String::new(),
                info: String::new(),
                retry: false,
                ask_for_new: is_new,
                should_confirm: is_new,
            },
            Some(CardPinRequest {
                serial: self.serial.ident(),
                tries_left,
                each_signature: false,
                code,
            }),
            self.fetch_cb,
        )
    }

    /// Run `work` on the card, once it is there.
    fn on_card<R>(
        &self,
        work: impl FnOnce(&mut Card<Transaction<'_>>) -> Result<R, CardFailure>,
    ) -> Result<R, GfrStatus> {
        CardSession::begin(self.channel)
            .and_then(|mut session| {
                let mut open = session.wait_for(self.serial)?;
                session.show(GfrCardPrompt::Working, Some(self.serial));
                open.with(work)
            })
            .map_err(|e| e.report())
    }

    /// The code the card has now. Not asked for when it is blocked.
    fn ask_current(&self, code: GfrCardCode) -> Result<Zeroizing<Vec<u8>>, GfrStatus> {
        let left = self.on_card(|tx| {
            let facts = read_pin_facts(tx, self.serial).map_err(|e| refused(&e))?;
            match facts.left(code) {
                0 => Err(blocked(self.serial, code)),
                left => Ok(left),
            }
        })?;
        self.ask(code, Some(left))
    }

    /// Show the card the Admin PIN, then run `work`, which needs it.
    fn as_admin(
        &self,
        admin_pin: &[u8],
        work: impl FnOnce(&mut Card<Transaction<'_>>) -> Result<(), openpgp_card::Error>,
    ) -> Result<(), GfrStatus> {
        self.on_card(|tx| {
            show_code(
                tx,
                self.serial,
                GfrCardCode::AdminPin,
                admin_pin,
                |_| false,
                |tx, pin| tx.verify_admin_pin(pin),
            )?;
            work(tx).map_err(|e| refused(&e))
        })
    }
}

/// Set what the card `serial` says about its holder: `name` is `DISP-NAME`,
/// `DISP-LANG`, `DISP-SEX`, `LOGIN-DATA` or `PUBKEY-URL`. The user is asked for
/// the Admin PIN, which is not kept.
pub(crate) fn set_attribute(
    channel: i32,
    serial: &CardSerial,
    name: &str,
    value: &str,
    fetch_cb: Option<GfrPasswordFetchCb>,
) -> Result<(), GfrStatus> {
    let attribute = Attribute::new(name, value).map_err(invalid)?;
    let editor = Editor {
        channel,
        serial,
        fetch_cb,
    };
    let admin_pin = editor.ask_current(GfrCardCode::AdminPin)?;
    editor.as_admin(&admin_pin, |tx| attribute.write(tx))
}

/// Change the PIN or the Admin PIN of the card `serial`, with the one it has,
/// or set its Reset Code, with the Admin PIN. The user is asked for both.
pub(crate) fn change_code(
    channel: i32,
    serial: &CardSerial,
    code: GfrCardCode,
    fetch_cb: Option<GfrPasswordFetchCb>,
) -> Result<(), GfrStatus> {
    let editor = Editor {
        channel,
        serial,
        fetch_cb,
    };
    let shown = match code {
        GfrCardCode::Pin => GfrCardCode::Pin,
        GfrCardCode::ResetCode | GfrCardCode::AdminPin => GfrCardCode::AdminPin,
    };
    let current = editor.ask_current(shown)?;
    let new = as_code(code, &editor.ask(code, None)?).map_err(|why| invalid(&why))?;

    if code == GfrCardCode::ResetCode {
        return editor.as_admin(&current, |tx| {
            tx.as_admin_card(None)?.set_resetting_code(new)
        });
    }
    editor.on_card(|tx| {
        show_code(
            tx,
            serial,
            shown,
            &current,
            |_| false,
            |tx, current| {
                if code == GfrCardCode::Pin {
                    tx.change_user_pin(current, new)
                } else {
                    tx.change_admin_pin(current, new)
                }
            },
        )
    })?;
    if code == GfrCardCode::Pin {
        forget_pin(serial);
    }
    Ok(())
}
