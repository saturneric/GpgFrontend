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

//! The stubs that say "this key's secret is on that card": GnuPG's S2K
//! extension 1002, divert-to-card. Written as GnuPG writes it, so a key linked
//! in either engine names its card the same way.

use openpgp_card::ocard::data::ApplicationIdentifier;
use pgp::types::{KeyVersion, SecretParams};

use crate::key::{gnu_extension, gnu_stub_params};

/// The mode of GnuPG's S2K extension that names a card (1002).
const DIVERT_TO_CARD: u8 = 2;
/// The application of the FSFE's registered identifier that is OpenPGP.
const OPENPGP_APPLICATION: u8 = 1;

/// An OpenPGP card's application identifier, which holds its serial number.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(crate) struct CardSerial(ApplicationIdentifier);

impl CardSerial {
    /// The identifier in `bytes`, if they are an OpenPGP card's.
    pub(crate) fn from_bytes(bytes: &[u8]) -> Option<Self> {
        ApplicationIdentifier::try_from(bytes)
            .ok()
            .filter(|aid| aid.application() == OPENPGP_APPLICATION)
            .map(Self)
    }

    /// The identifier from its hex digits, as [`CardSerial::hex`] gives them.
    pub(crate) fn from_hex(text: &str) -> Option<Self> {
        Self::from_bytes(&hex::decode(text.trim()).ok()?)
    }

    /// The whole identifier in hex: what GnuPG calls a card's serial number.
    pub(crate) fn hex(&self) -> String {
        self.0.to_string().replace(' ', "")
    }

    /// Manufacturer and serial number, as printed on most cards.
    pub(crate) fn ident(&self) -> String {
        self.0.ident().replace(':', " ")
    }

    /// Whether both name one card. The version in between is the card's
    /// software, which an update may change.
    pub(crate) fn same_card(&self, other: &Self) -> bool {
        self.0.ident() == other.0.ident()
    }
}

impl From<ApplicationIdentifier> for CardSerial {
    fn from(aid: ApplicationIdentifier) -> Self {
        Self(aid)
    }
}

/// The card that holds the secret of a key with `params`, if they are a
/// divert-to-card stub for an OpenPGP card.
pub(crate) fn card_serial(params: &SecretParams) -> Option<CardSerial> {
    // The mode, then the serial number after its length.
    let [DIVERT_TO_CARD, len, serial @ ..] = gnu_extension(params)? else {
        return None;
    };
    CardSerial::from_bytes(serial.get(..usize::from(*len))?)
}

/// The stub for a v4 key whose secret is on `serial`.
pub(crate) fn card_secret_params(serial: &CardSerial) -> SecretParams {
    let aid = hex::decode(serial.hex()).unwrap_or_default();
    let mut extension = vec![DIVERT_TO_CARD, aid.len() as u8];
    extension.extend(aid);
    gnu_stub_params(KeyVersion::V4, &extension)
}
