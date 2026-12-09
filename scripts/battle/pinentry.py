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
"""A pinentry for battle runs: answers GETPIN from a file, never asks.

gpg-agent starts it with the environment the application gave the agent,
where GF_BATTLE_PINENTRY_ANSWER names the file a scenario wrote the
passphrases to, one per line. Each GETPIN takes the next line, in this
process or a later one: <answer>.used counts the lines taken, and a scenario
writing new answers removes it. No line left, or a line "!cancel", cancels,
as a person pressing Cancel would. Every GETPIN is logged to <answer>.log
with the prompt's description, so a scenario can tell it was asked. Every
other request is acknowledged.

Stdlib only.
"""

from __future__ import annotations

import os
import sys
from pathlib import Path
from typing import Optional, TextIO

ANSWER_ENV = "GF_BATTLE_PINENTRY_ANSWER"
# GPG_ERR_CANCELED from the pinentry source, as gpg-agent expects it.
CANCELLED = "ERR 83886179 Operation cancelled <Pinentry>"


def escape(text: str) -> str:
    """Assuan data lines escape %, CR and LF."""
    return text.replace("%", "%25").replace("\r", "%0D").replace("\n", "%0A")


CANCEL_LINE = "!cancel"


def next_answer(path: Optional[str]) -> Optional[str]:
    """The next unused line of @p path, marked used; None to cancel."""
    if not path:
        return None
    try:
        lines = Path(path).read_text(encoding="utf-8").splitlines()
    except OSError:
        return None
    used_path = Path(path + ".used")
    try:
        used = int(used_path.read_text(encoding="utf-8").strip() or "0")
    except (OSError, ValueError):
        used = 0
    if used >= len(lines):
        return None
    try:
        used_path.write_text(str(used + 1), encoding="utf-8")
    except OSError:
        return None
    answer = lines[used]
    return None if answer == CANCEL_LINE or not answer else answer


def log(path: Optional[str], text: str) -> None:
    if not path:
        return
    try:
        with open(path + ".log", "a", encoding="utf-8") as handle:
            handle.write(text.replace("\n", " ") + "\n")
    except OSError:
        pass


def unescape(text: str) -> str:
    """Assuan arguments escape with %XX."""
    out, i = [], 0
    while i < len(text):
        if text[i] == "%" and i + 2 < len(text):
            try:
                out.append(chr(int(text[i + 1:i + 3], 16)))
                i += 3
                continue
            except ValueError:
                pass
        out.append(text[i])
        i += 1
    return "".join(out)


def reply(command: str, state: dict[str, object], answer_path: Optional[str]) -> tuple[list[str], bool]:
    """The lines to send for @p command, and whether to stop after them."""
    word, _, arg = command.partition(" ")
    word = word.upper()
    if word == "BYE":
        return ["OK closing connection"], True
    if word == "SETREPEAT":
        state["repeat"] = True
        return ["OK"], False
    if word == "SETDESC":
        state["desc"] = unescape(arg)
        return ["OK"], False
    if word == "SETERROR":
        state["error"] = unescape(arg)
        return ["OK"], False
    if word == "GETPIN":
        answer = next_answer(answer_path)
        log(answer_path, f"GETPIN answered={answer is not None} "
                         f"error={state.pop('error', '')!s} desc={state.get('desc', '')!s}")
        if answer is None:
            return [CANCELLED], False
        lines = ["S PIN_REPEATED"] if state.get("repeat") else []
        state["repeat"] = False
        return [*lines, "D " + escape(answer), "OK"], False
    if word == "GETINFO":
        values = {"pid": str(os.getpid()), "version": "1.3.1",
                  "flavor": "battle", "ttyinfo": "- - - - 0/0 -"}
        value = values.get(arg.strip())
        return ([f"D {value}"] if value else []) + ["OK"], False
    return ["OK"], False


def serve(stdin: TextIO, stdout: TextIO, answer_path: Optional[str]) -> None:
    stdout.write("OK Pleased to meet you\n")
    stdout.flush()
    state: dict[str, object] = {}
    for line in stdin:
        command = line.rstrip("\r\n")
        if not command or command.startswith("#"):
            continue
        lines, stop = reply(command, state, answer_path)
        stdout.write("".join(f"{out}\n" for out in lines))
        stdout.flush()
        if stop:
            return


def main() -> int:
    serve(sys.stdin, sys.stdout, os.environ.get(ANSWER_ENV))
    return 0


if __name__ == "__main__":
    sys.exit(main())
