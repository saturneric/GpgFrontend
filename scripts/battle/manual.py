# Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
#
# This file is part of GpgFrontend.
#
# GpgFrontend is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# GpgFrontend is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with GpgFrontend. If not, see <https://www.gnu.org/licenses/>.
#
# SPDX-License-Identifier: GPL-3.0-or-later
"""What the battle scenarios cannot drive, to try by hand before a release.

Each needs hardware, the operating system's own windows, a device or a server
of its own (an update mirror, a mail server). The runner prints this list
after every run, beside the scenarios tagged manual-followup.
"""

from __future__ import annotations

# (area, what to try)
MANUAL_CHECKS: tuple[tuple[str, str], ...] = (
    ("smart card", "generate a key on a card, move a subkey to a card, change the card PIN"),
    ("system keychain", "protect the app key with the keychain, then restart"),
    ("system keychain", "save an email account password and a gfpipe key passphrase"),
    ("file dialogs", "open and save through the platform's native file dialogs"),
    ("print", "print the editor's text"),
    ("drag and drop", "drop a file and a key file from the file manager"),
    ("macOS", "open a .gfp profile package from Finder"),
    ("Linux AppImage", "restart after a settings change from a mounted AppImage"),
    ("updates", "check for and install an update from a local mirror (scripts/release/rehearse.sh)"),
    ("mail", "on a test mail server: add an account, send encrypted and signed, receive, reply"),
    ("Android", "unlock with a fingerprint, share a file to the app"),
    ("Android", "decrypt and sign in Thunderbird through the OpenPGP API"),
)


def lines(followups: list[str]) -> list[str]:
    """The manual list, the scenarios tagged manual-followup first."""
    out = [f"- {name}: check what it could not (tagged manual-followup)" for name in followups]
    out += [f"- {area}: {what}" for area, what in MANUAL_CHECKS]
    return out
