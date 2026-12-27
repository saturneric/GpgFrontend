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

//! Keys whose secret is on an OpenPGP smart card.
//!
//! The host carries the bytes ([`GfrCardHost`]): PC/SC on the desktop, NFC or
//! USB on a phone. Everything about the card itself is here, so it is written
//! and tested once.
//!
//! A stored key names its card in a GnuPG "divert-to-card" stub (see
//! [`stub`]). [`CardKey`] stands in for such a key: it is a `SigningKey` and a
//! `DecryptionKey` for rPGP, and takes the PIN where they take a passphrase.
//! The card is opened for one operation only, and reset after it.

mod edit;
mod key;
mod link;
mod read;
#[cfg(test)]
pub(crate) mod soft;
pub(crate) mod stub;
#[cfg(test)]
mod tests;

use std::collections::HashMap;
use std::ffi::CString;
use std::sync::atomic::{AtomicI32, Ordering};
use std::sync::{Arc, LazyLock};
use std::time::Duration;

use card_backend::{CardBackend, CardCaps, CardTransaction, PinType, SmartcardError};
use openpgp_card::Card;
use openpgp_card::ocard::{KeyType, StatusBytes};
use openpgp_card::state::{Open, Transaction};
use parking_lot::{Mutex, MutexGuard, RwLock};
use zeroize::Zeroizing;

pub(crate) use edit::{change_code, set_attribute};
pub(crate) use key::{CardKey, unsupported_reason};
pub(crate) use link::{link_key, unlink_key};
pub(crate) use read::read_cards;
pub(crate) use stub::CardSerial;

use crate::cancel::is_cancelled;
use crate::err::set_last_error;
use crate::types::{GfrCardCode, GfrCardConnection, GfrCardHost, GfrCardPrompt, GfrStatus};

/// The longest answer a card gives: 65536 bytes and the two status bytes.
const MAX_ANSWER: usize = 65538;
/// How many readers are looked at. Far more than anyone has, but an end.
const MAX_CARDS: u32 = 32;
/// How long one wait for a card lasts before a cancel is looked for.
const WAIT_MS: u32 = 250;
/// How often a card that is there but could not be read is looked at again.
const EXTRA_LOOKS: u32 = 2;

// ----------------------------------------------------------------- the host

struct HostSlot(Option<GfrCardHost>);
// SAFETY: the host promises that its functions may be called from any thread
// with the `user_data` it registered.
unsafe impl Send for HostSlot {}
unsafe impl Sync for HostSlot {}

static HOST: RwLock<HostSlot> = RwLock::new(HostSlot(None));

/// Give the engine smart card access, or take it away with `None`.
pub(crate) fn set_host(host: Option<GfrCardHost>) {
    HOST.write().0 = host;
}

/// The host's smart card access, if it gave any. A test's software card
/// belongs to the thread that made it, as the tests run in parallel.
pub(crate) fn host() -> Option<GfrCardHost> {
    #[cfg(test)]
    if let Some(host) = soft::thread_host() {
        return Some(host);
    }
    HOST.read().0
}

// ----------------------------------------------------------------- failures

/// Why a card operation failed: the status, and the detail for the user.
#[derive(Debug, Clone, PartialEq, Eq)]
pub(crate) struct CardFailure {
    pub(crate) status: GfrStatus,
    pub(crate) detail: String,
}

impl CardFailure {
    fn new(status: GfrStatus, detail: impl Into<String>) -> Self {
        Self {
            status,
            detail: detail.into(),
        }
    }

    /// The failure a host function answered with.
    fn of_host(status: GfrStatus) -> Self {
        Self::new(
            status,
            match status {
                GfrStatus::ErrorNoCard => "no smart card is present",
                GfrStatus::ErrorCardRemoved => "the smart card was removed",
                GfrStatus::ErrorCardBusy => "another program is using the smart card",
                GfrStatus::ErrorCardDisabled => "smart cards cannot be used here",
                GfrStatus::ErrorCanceled => "canceled while waiting for the smart card",
                _ => "the smart card cannot be reached",
            },
        )
    }

    /// Record the detail and give the status, as the engine reports errors.
    pub(crate) fn report(&self) -> GfrStatus {
        set_last_error(&self.detail);
        self.status
    }
}

/// True for a failure of the card or its PIN, as opposed to one packet that the
/// card could not open.
pub(crate) fn is_card_status(status: GfrStatus) -> bool {
    matches!(
        status,
        GfrStatus::ErrorNoCard
            | GfrStatus::ErrorCardRemoved
            | GfrStatus::ErrorWrongCard
            | GfrStatus::ErrorCardBusy
            | GfrStatus::ErrorCardWrongPin
            | GfrStatus::ErrorCardPinBlocked
            | GfrStatus::ErrorCardFailed
            | GfrStatus::ErrorCardDisabled
    )
}

// --------------------------------------------------------------- connection

/// What the last failed transmit of a connection answered, kept because the
/// card library passes on only a text. 0 while all went well.
#[derive(Clone, Default)]
struct LinkState(Arc<AtomicI32>);

impl LinkState {
    fn set(&self, status: GfrStatus) {
        self.0.store(status as i32, Ordering::Relaxed);
    }

    fn failure(&self) -> Option<CardFailure> {
        let raw = self.0.load(Ordering::Relaxed);
        [
            GfrStatus::ErrorCardRemoved,
            GfrStatus::ErrorNoCard,
            GfrStatus::ErrorCardBusy,
            GfrStatus::ErrorCanceled,
        ]
        .into_iter()
        .find(|status| *status as i32 == raw)
        .or((raw != 0).then_some(GfrStatus::ErrorCardFailed))
        .map(CardFailure::of_host)
    }
}

/// A connection to one card, ended when it is dropped.
struct HostCard {
    host: GfrCardHost,
    connection: GfrCardConnection,
    link: LinkState,
}

// SAFETY: as for `HostSlot`.
unsafe impl Send for HostCard {}
unsafe impl Sync for HostCard {}

impl HostCard {
    fn connect(host: GfrCardHost, index: u32) -> Result<Self, GfrStatus> {
        let mut connection = GfrCardConnection {
            session: 0,
            max_command_bytes: 0,
        };
        match (host.connect)(index, &mut connection, host.user_data) {
            GfrStatus::Success => Ok(Self {
                host,
                connection,
                link: LinkState::default(),
            }),
            status => Err(status),
        }
    }

    /// Send `command` and give the whole answer: one that comes in pieces is
    /// put together here, as openpgp-card 0.8 panics over the pieces of an
    /// answer to an extended command.
    fn transmit(&self, command: &[u8]) -> Result<Vec<u8>, SmartcardError> {
        let mut whole = Zeroizing::new(self.transmit_one(command)?);
        while let [.., 0x61, more] = whole[..] {
            let data = whole.len() - 2;
            let next = Zeroizing::new(self.transmit_one(&[0x00, 0xC0, 0x00, 0x00, more])?);
            // One with nothing but its status could go on for ever.
            if next.len() == 2 && next[0] == 0x61 || data + next.len() > MAX_ANSWER {
                return Err(self.endless());
            }
            // Never grown in place, which would leave a copy behind.
            whole = Zeroizing::new([&whole[..data], &next[..]].concat());
        }
        Ok(std::mem::take(&mut *whole))
    }

    fn endless(&self) -> SmartcardError {
        self.link.set(GfrStatus::ErrorCardFailed);
        SmartcardError::Error("the answer is too long".to_string())
    }

    fn transmit_one(&self, command: &[u8]) -> Result<Vec<u8>, SmartcardError> {
        // An answer may be a session key.
        let mut answer = Zeroizing::new(vec![0u8; MAX_ANSWER]);
        let mut len = answer.len();
        let status = (self.host.transmit)(
            self.connection.session,
            command.as_ptr(),
            command.len(),
            answer.as_mut_ptr(),
            &mut len,
            self.host.user_data,
        );
        if status != GfrStatus::Success {
            self.link.set(status);
            return Err(SmartcardError::Error(status.to_string()));
        }
        match answer.get(..len) {
            // An answer always ends in two status bytes. Some readers give an
            // empty one, and no error, for a card that is gone.
            Some([] | [_]) => {
                self.link.set(GfrStatus::ErrorCardRemoved);
                Err(SmartcardError::Error("the card went silent".to_string()))
            }
            Some(answer) => Ok(answer.to_vec()),
            None => Err(self.endless()),
        }
    }
}

impl Drop for HostCard {
    fn drop(&mut self) {
        (self.host.disconnect)(self.connection.session, self.host.user_data);
    }
}

impl CardBackend for HostCard {
    fn limit_card_caps(&self, caps: CardCaps) -> CardCaps {
        let Ok(limit) = u16::try_from(self.connection.max_command_bytes) else {
            return caps;
        };
        if limit == 0 || caps.max_cmd_bytes() <= limit {
            return caps;
        }
        // An extended command carries 9 bytes around its data: what does not
        // fit is sent in chained short commands instead.
        CardCaps::new(
            caps.ext_support() && limit > 0xFF + 9,
            caps.chaining_support(),
            limit.saturating_sub(9).max(0xFF),
            caps.max_rsp_bytes(),
            caps.pw1_max_len(),
            caps.pw3_max_len(),
        )
    }

    fn transaction(
        &mut self,
        _reselect: Option<&[u8]>,
    ) -> Result<Box<dyn CardTransaction + Send + Sync + '_>, SmartcardError> {
        // The host holds the card from connecting to disconnecting.
        Ok(Box::new(HostTransaction(self)))
    }
}

struct HostTransaction<'a>(&'a HostCard);

impl CardTransaction for HostTransaction<'_> {
    fn transmit(&mut self, cmd: &[u8], _buf_size: usize) -> Result<Vec<u8>, SmartcardError> {
        self.0.transmit(cmd)
    }

    fn feature_pinpad_verify(&self) -> bool {
        false
    }

    fn feature_pinpad_modify(&self) -> bool {
        false
    }

    fn pinpad_verify(
        &mut self,
        _pin: PinType,
        _caps: &Option<CardCaps>,
    ) -> Result<Vec<u8>, SmartcardError> {
        Err(SmartcardError::Error("no PIN pad".to_string()))
    }

    fn pinpad_modify(
        &mut self,
        _pin: PinType,
        _caps: &Option<CardCaps>,
    ) -> Result<Vec<u8>, SmartcardError> {
        Err(SmartcardError::Error("no PIN pad".to_string()))
    }

    fn was_reset(&self) -> bool {
        false
    }
}

/// The cards in the readers of `host`, with their place, up to the first place
/// that has none.
fn cards_in(host: GfrCardHost) -> impl Iterator<Item = (u32, Result<HostCard, GfrStatus>)> {
    (0..MAX_CARDS)
        .map(move |index| (index, HostCard::connect(host, index)))
        .take_while(|(_, card)| !matches!(card, Err(GfrStatus::ErrorNoCard)))
}

/// The OpenPGP cards present; none when cards may not be used.
pub(crate) fn cards_present(channel: i32) -> Vec<CardSerial> {
    CardSession::begin(channel).map_or_else(|_| Vec::new(), |session| session.present())
}

// ------------------------------------------------------------------ session

/// The right to use the cards, held by one operation at a time. The files of
/// one job are signed at once: without turns the second would find the card in
/// use, by us, and each would ask for a missing card.
static TURN: Mutex<()> = Mutex::new(());

fn take_turn(channel: i32) -> Result<MutexGuard<'static, ()>, CardFailure> {
    loop {
        if let Some(turn) = TURN.try_lock_for(Duration::from_millis(WAIT_MS.into())) {
            return Ok(turn);
        }
        if is_cancelled(channel) {
            return Err(CardFailure::of_host(GfrStatus::ErrorCanceled));
        }
    }
}

/// The use of a card for one operation. The prompt it may have shown goes
/// away with it.
struct CardSession {
    host: GfrCardHost,
    channel: i32,
    shown: Option<GfrCardPrompt>,
    /// The last look saw a card that could not be opened.
    unreadable: bool,
    _turn: MutexGuard<'static, ()>,
}

/// A card with its OpenPGP application open.
struct OpenCard {
    card: Card<Open>,
    link: LinkState,
    serial: CardSerial,
}

impl OpenCard {
    /// Run `work` on the card. What the connection itself failed with says
    /// more than what the card library made of it.
    fn with<R>(
        &mut self,
        work: impl FnOnce(&mut Card<Transaction<'_>>) -> Result<R, CardFailure>,
    ) -> Result<R, CardFailure> {
        let card = &mut self.card;
        card_library(|| {
            card.transaction()
                .map_err(|e| refused(&e))
                .and_then(|mut tx| work(&mut tx))
        })
        .map_err(|e| self.link.failure().unwrap_or(e))
    }
}

impl CardSession {
    /// Ask the host whether a card may be used now.
    fn begin(channel: i32) -> Result<Self, CardFailure> {
        let Some(host) = host() else {
            return Err(CardFailure::of_host(GfrStatus::ErrorCardDisabled));
        };
        let turn = take_turn(channel)?;
        match (host.begin)(channel, host.user_data) {
            GfrStatus::Success => Ok(Self {
                host,
                channel,
                shown: None,
                unreadable: false,
                _turn: turn,
            }),
            status => Err(CardFailure::of_host(status)),
        }
    }

    /// Show `prompt`, unless it is shown already. False if nobody sees it.
    fn show(&mut self, prompt: GfrCardPrompt, serial: Option<&CardSerial>) -> bool {
        if self.shown == Some(prompt) {
            return true;
        }
        let serial = serial.map(|s| CString::new(s.ident()).unwrap_or_default());
        self.shown = Some(prompt);
        (self.host.prompt)(
            self.channel,
            prompt,
            serial.as_ref().map_or(std::ptr::null(), |s| s.as_ptr()),
            self.host.user_data,
        ) == GfrStatus::Success
    }

    /// The card `wanted` among those present. Says why there is none: another
    /// card is there, or it is in use, or no card at all.
    fn find(&mut self, wanted: &CardSerial) -> Result<OpenCard, CardFailure> {
        self.unreadable = false;
        let mut why = CardFailure::of_host(GfrStatus::ErrorNoCard);
        for (index, card) in cards_in(self.host) {
            let backend = match card {
                Ok(backend) => backend,
                Err(GfrStatus::ErrorCardBusy) => {
                    why = CardFailure::of_host(GfrStatus::ErrorCardBusy);
                    continue;
                }
                // Taken away while the readers were looked at.
                Err(GfrStatus::ErrorCardRemoved) => {
                    self.unreadable = true;
                    continue;
                }
                Err(GfrStatus::ErrorCanceled) => {
                    return Err(CardFailure::of_host(GfrStatus::ErrorCanceled));
                }
                // One that cannot be read must not hide another that can.
                Err(status) => {
                    if why.status == GfrStatus::ErrorNoCard {
                        why = CardFailure::of_host(status);
                    }
                    continue;
                }
            };
            match open_application(backend) {
                Ok(open) if wanted.same_card(&open.serial) => return Ok(open),
                // A card in use may be the wanted one, so that says more.
                Ok(_) | Err(_) if why.status == GfrStatus::ErrorCardBusy => {}
                Ok(open) => {
                    why = CardFailure::new(
                        GfrStatus::ErrorWrongCard,
                        format!("the smart card present is {}", open.serial.ident()),
                    );
                }
                // Such as a bank card, or one taken away while it was read.
                Err(e) => {
                    self.unreadable = true;
                    log::info!("the card at {index} cannot be used: {}", e.detail);
                    if why.status == GfrStatus::ErrorNoCard {
                        why = CardFailure::new(
                            GfrStatus::ErrorWrongCard,
                            "the card present is not an OpenPGP card",
                        );
                    }
                }
            }
        }
        Err(why)
    }

    /// The cards present that can be opened now.
    fn present(&self) -> Vec<CardSerial> {
        cards_in(self.host)
            .filter_map(|(_, card)| Some(open_application(card.ok()?).ok()?.serial))
            .collect()
    }

    /// [`CardSession::find`], asking the user for the card and waiting for it
    /// for as long as it is not there.
    fn wait_for(&mut self, wanted: &CardSerial) -> Result<OpenCard, CardFailure> {
        let mut looks_left = EXTRA_LOOKS;
        loop {
            if is_cancelled(self.channel) {
                return Err(CardFailure::of_host(GfrStatus::ErrorCanceled));
            }
            let why = match self.find(wanted) {
                Ok(open) => return Ok(open),
                Err(why) => why,
            };
            let prompt = match why.status {
                GfrStatus::ErrorNoCard => GfrCardPrompt::Insert,
                GfrStatus::ErrorWrongCard => GfrCardPrompt::WrongCard,
                _ => return Err(why),
            };
            if !self.show(prompt, Some(wanted)) {
                return Err(why);
            }
            // Cards are looked at again only once something changed: every
            // look resets them. One that was just put in may not answer yet,
            // so it gets a few more.
            loop {
                match (self.host.wait)(WAIT_MS, self.host.user_data) {
                    GfrStatus::Success => {
                        looks_left = EXTRA_LOOKS;
                        break;
                    }
                    GfrStatus::ErrorNoCard
                        if self.unreadable && looks_left > 0 && !is_cancelled(self.channel) =>
                    {
                        looks_left -= 1;
                        break;
                    }
                    GfrStatus::ErrorNoCard if !is_cancelled(self.channel) => {}
                    GfrStatus::ErrorNoCard => {
                        return Err(CardFailure::of_host(GfrStatus::ErrorCanceled));
                    }
                    status => return Err(CardFailure::of_host(status)),
                }
            }
        }
    }
}

impl Drop for CardSession {
    fn drop(&mut self) {
        if self.shown.is_some() {
            self.show(GfrCardPrompt::Hide, None);
        }
    }
}

/// Select the OpenPGP application of the card behind `backend`.
fn open_application(backend: HostCard) -> Result<OpenCard, CardFailure> {
    let link = backend.link.clone();
    let backend: Box<dyn CardBackend + Send + Sync> = Box::new(backend);
    let opened = card_library(|| {
        Card::<Open>::new(backend)
            .and_then(|mut card| {
                let aid = card.transaction()?.application_identifier()?;
                Ok((card, aid))
            })
            .map_err(|e| refused(&e))
    });
    match opened {
        Ok((card, aid)) => Ok(OpenCard {
            card,
            link,
            serial: CardSerial::from(aid),
        }),
        Err(e) => Err(link.failure().unwrap_or(e)),
    }
}

/// Run `work`, which calls the card library: openpgp-card 0.8 panics over some
/// answers that a card should not give. The card is not used after that.
fn card_library<R>(work: impl FnOnce() -> Result<R, CardFailure>) -> Result<R, CardFailure> {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(work)).unwrap_or_else(|_| {
        Err(CardFailure::new(
            GfrStatus::ErrorCardFailed,
            "the smart card's answer makes no sense",
        ))
    })
}

/// The failure for a card that answered with an error, or nothing usable.
fn refused(err: &openpgp_card::Error) -> CardFailure {
    let detail = match err {
        openpgp_card::Error::CardStatus(StatusBytes::TerminationState) => {
            "the smart card's OpenPGP application is blocked for good".to_string()
        }
        _ => format!("the smart card refused: {err}"),
    };
    CardFailure::new(GfrStatus::ErrorCardFailed, detail)
}

/// Whether the card wants to be touched when the key in `slot` is used.
fn touch_required(tx: &mut Card<Transaction<'_>>, slot: KeyType) -> bool {
    matches!(
        tx.user_interaction_flag(slot),
        Ok(Some(flag)) if flag.touch_policy().touch_required()
    )
}

// ----------------------------------------------------- what cards said last

/// What a card said about its PIN when it was read last. A PIN is asked for
/// before the card is there (a phone wants it held still, not waited for), so
/// the prompt can only show this. It decides nothing: the PIN may have been
/// changed or unblocked with another program since.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(crate) struct PinFacts {
    /// Wrong ones it still takes: of the PIN, the Reset Code and the Admin PIN.
    pub(crate) tries: [u8; 3],
    /// The card wants the PIN for every signature.
    pub(crate) each_signature: bool,
}

impl PinFacts {
    pub(crate) fn left(&self, code: GfrCardCode) -> u8 {
        self.tries[code as usize - 1]
    }
}

static PIN_FACTS: LazyLock<Mutex<HashMap<String, PinFacts>>> =
    LazyLock::new(|| Mutex::new(HashMap::new()));

fn known_pin_facts(serial: &CardSerial) -> Option<PinFacts> {
    PIN_FACTS.lock().get(&serial.ident()).copied()
}

/// Read a card's PIN counters and remember them.
///
/// They are read afresh, and not through `Card::pw_status_bytes`, which gives
/// what was read when the card was opened, or panics if that was dropped and
/// the card is gone (openpgp-card 0.8).
fn read_pin_facts(
    tx: &mut Card<Transaction<'_>>,
    serial: &CardSerial,
) -> Result<PinFacts, openpgp_card::Error> {
    let status = tx.card().application_related_data()?.pw_status_bytes()?;
    let facts = PinFacts {
        tries: [
            status.err_count_pw1(),
            status.err_count_rc(),
            status.err_count_pw3(),
        ],
        each_signature: status.pw1_cds_valid_once(),
    };
    PIN_FACTS.lock().insert(serial.ident(), facts);
    Ok(facts)
}
