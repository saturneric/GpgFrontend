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

//! The smart card calls of the FFI boundary.

use crate::card::set_host;
use crate::types::GfrCardHost;

/// Give the engine access to smart cards, or take it away with a null `host`.
///
/// The table is copied. Its functions may be called from any thread that runs
/// an engine operation, and must stay callable until another table, or none,
/// was set and every operation that began before has ended.
///
/// Without a host, a key on a card counts as one whose secret is not here.
///
/// # Safety
/// `host` must be null or point to a complete [`GfrCardHost`].
#[unsafe(no_mangle)]
pub unsafe extern "C" fn gfr_card_set_host(host: *const GfrCardHost) {
    // SAFETY: by the contract above.
    set_host(unsafe { host.as_ref() }.copied());
}
