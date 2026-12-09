#!/usr/bin/env python3
# Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
# SPDX-License-Identifier: GPL-3.0-or-later
"""Check that every desktop string is in the application catalog.

The catalogs are kept by hand: new <message> blocks are inserted rather than
running a full lupdate, which churns thousands of unrelated lines. A feature
whose strings were never inserted ships them untranslated without a word. This
runs lupdate over the desktop sources into a scratch file and lists every
string the en_US catalog does not have.

Contexts are compared by their last part: without the project's include
paths lupdate cannot always see the namespace a class is declared in.

Usage: check_ui_catalog.py [LUPDATE]
Run from anywhere; LUPDATE defaults to the lupdate on PATH.
"""

import shutil
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SOURCES = ["src/ui", "src/core/function/SettingCatalog.h"]
CATALOG = ROOT / "resource/lfs/locale/ts/GpgFrontend.en_US.ts"


def messages(ts_path) -> dict:
    """(short context, source) -> "file:line" of each live message."""
    found = {}
    for context in ET.parse(ts_path).getroot().iter("context"):
        name = context.findtext("name", "").split("::")[-1]
        for message in context.iter("message"):
            translation = message.find("translation")
            if translation is not None and translation.get("type") in (
                    "vanished", "obsolete"):
                continue
            location = message.find("location")
            where = "" if location is None else (
                f"{location.get('filename')}:{location.get('line')}")
            found.setdefault((name, message.findtext("source", "")), where)
    return found


def missing(probe_ts, catalog_ts) -> list:
    """What @p probe_ts has that @p catalog_ts lacks, sorted."""
    have = messages(catalog_ts)
    return sorted((where, key) for key, where in messages(probe_ts).items()
                  if key not in have)


def main() -> int:
    lupdate = sys.argv[1] if len(sys.argv) > 1 else shutil.which("lupdate")
    if not lupdate:
        print("lupdate was not found; pass its path", file=sys.stderr)
        return 2

    with tempfile.TemporaryDirectory() as scratch:
        probe = Path(scratch) / "probe.ts"
        subprocess.run([lupdate, "-silent", "-locations", "relative",
                        *[str(ROOT / s) for s in SOURCES], "-ts", str(probe)],
                       check=True, cwd=scratch, stderr=subprocess.DEVNULL)
        gaps = missing(probe, CATALOG)

    for where, (context, source) in gaps:
        print(f"{where}: [{context}] {source!r}")
    if gaps:
        print(f"{len(gaps)} string(s) are missing from {CATALOG.name}; insert "
              "their <message> blocks by hand", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
