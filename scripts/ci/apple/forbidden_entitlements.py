#!/usr/bin/env python3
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
"""Refuse the hardening exceptions a GpgFrontend bundle must never carry.

The one list of them, read by every check: scripts/check_entitlements.sh on
the committed policies, the signing job on the signed bundle and the smoke
test on the shipped one. It lives here because the signing job's sparse
checkout holds only scripts/ci/apple and resource/entitlements.

Usage: forbidden_entitlements.py <label> <plist> [<label> <plist> ...]
Exit 0 when no plist carries one, 1 when one does or a plist does not parse.
"""

import plistlib
import sys

# Entitlements that must never come back without redoing the experiment that
# justified removing them. See section 15 of the packaging plan.
FORBIDDEN = {
    "com.apple.security.cs.disable-library-validation":
        "module code ships inside Contents/Frameworks signed with the app's "
        "own identity, which Library Validation permits; if modules stop "
        "loading the cause is a wrong Team ID, not a missing exception",
    # Normal.entitlements says why these two stay out: nothing in the process
    # generates code at run time.
    "com.apple.security.cs.allow-jit":
        "nothing in the process compiles code at run time: Lua is "
        "interpreted, the desktop application has no QML or JavaScript "
        "engine, and a web engine renders in its own helper process",
    "com.apple.security.cs.allow-unsigned-executable-memory":
        "nothing in the process generates code at run time (see allow-jit); "
        "unsigned executable memory would only weaken the hardened runtime",
}


def check(label, path):
    """The failures for one plist; prints an ok line when there are none."""
    try:
        with open(path, "rb") as f:
            entitlements = plistlib.load(f)
    except Exception as exc:  # noqa: BLE001
        return [f"{label}: {path} does not parse: {exc}"]
    bad = [f"{label}: {key} is back. {why}"
           for key, why in FORBIDDEN.items() if key in entitlements]
    if not bad:
        print(f"  ok    {label}: {len(entitlements)} entitlement(s), "
              "no hardening exception")
    return bad


def main(argv):
    if len(argv) < 2 or len(argv) % 2:
        print("usage: forbidden_entitlements.py <label> <plist> [...]",
              file=sys.stderr)
        return 2
    failures = []
    for label, path in zip(argv[0::2], argv[1::2]):
        failures.extend(check(label, path))
    for failure in failures:
        print(f"  FAIL  {failure}", file=sys.stderr)
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
