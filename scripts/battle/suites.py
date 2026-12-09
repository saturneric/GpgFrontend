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
"""The suites a battle report can carry beside the scenarios.

They are what already exists, run on the same build: the module status
report the packaged smoke tests read, and the unit tests. No CI job runs the
unit tests otherwise.

Stdlib only.
"""

from __future__ import annotations

import json
import os
import re
import subprocess
import sys
import time
from dataclasses import dataclass
from pathlib import Path
from typing import Optional

import shotrun

SUITES = ("module-status", "unit")
MODULE_STATUS_TIMEOUT_S = 180
UNIT_TIMEOUT_S = 3600
BUILD_INFO = "build-info.json"


@dataclass
class SuiteResult:
    name: str
    status: str  # "passed" or "failed"
    seconds: float
    detail: str
    log: str  # relative to the report's folder


def find_build_info(binary: Path) -> Optional[Path]:
    """The build record CMake wrote beside @p binary, or in a folder above
    it (a bundle keeps the executable deeper down)."""
    for folder in [binary.parent, *binary.parents][:4]:
        if (folder / BUILD_INFO).is_file():
            return folder / BUILD_INFO
    return None


def find_build_dir(binary: Path) -> Optional[Path]:
    """The CMake tree @p binary was built in: <tree>/artifacts/<binary>."""
    tree = binary.parent.parent
    return tree if (tree / "CMakeCache.txt").is_file() else None


def expected_modules(build_info: Path) -> int:
    return len(json.loads(build_info.read_text(encoding="utf-8")).get("modules") or {})


def _run(cmd: list[str], env: Optional[dict[str, str]], timeout_s: int,
         log: Path, cwd: Optional[Path] = None) -> tuple[Optional[int], list[str]]:
    """Run @p cmd, its output into @p log; its exit code (None when it did not
    finish) and its non-empty lines."""
    try:
        proc = subprocess.run(cmd, env=env, cwd=cwd, capture_output=True, timeout=timeout_s,
                              check=False)
        code: Optional[int] = proc.returncode
        output = (proc.stdout + proc.stderr).decode("utf-8", "replace")
    except subprocess.TimeoutExpired as exc:
        code = None
        output = "".join(part.decode("utf-8", "replace") if isinstance(part, bytes) else ""
                         for part in (exc.stdout, exc.stderr))
        output += f"\nkilled after {timeout_s}s"
    except OSError as exc:
        code, output = None, f"did not start: {exc}"
    with log.open("a", encoding="utf-8") as handle:
        handle.write(f"command: {' '.join(cmd)}\nexit: {code}\n{output}\n")
    return code, [line.strip() for line in output.splitlines() if line.strip()]


def module_status(binary: Path, xvfb: list[str], work: Path, out: Path,
                  build_info: Optional[Path]) -> SuiteResult:
    """`--module-status` on a fresh home: nothing refused, something loaded,
    and as many loaded as the build made when its record is at hand."""
    start = time.monotonic()
    folder = out / "suites" / "module-status"
    folder.mkdir(parents=True, exist_ok=True)
    log = folder / "log.txt"
    status = folder / "status.json"
    env = shotrun.subprocess_env(dict(os.environ), shotrun.fresh_dir(work), None, None)
    code, lines = _run([*xvfb, str(binary), "--module-status", str(status)], env,
                       MODULE_STATUS_TIMEOUT_S, log)
    ok, detail = code == 0, " / ".join(lines[-3:]) or f"exit {code}"
    if ok and build_info is not None:
        count = expected_modules(build_info)
        checker = Path(__file__).resolve().parents[1] / "check_module_status.py"
        code, lines = _run([sys.executable, str(checker), str(status), str(count)], None, 60, log)
        # Its first line is the verdict; the module names follow.
        ok, detail = code == 0, lines[0] if lines else f"exit {code}"
    elif ok:
        detail = f"no {BUILD_INFO} beside the binary; the count was not checked"
    return SuiteResult("module-status", "passed" if ok else "failed",
                       round(time.monotonic() - start, 1), detail,
                       str(log.relative_to(out)))


def unit_tests(repo: Path, build_dir: Optional[Path], out: Path) -> SuiteResult:
    """The unit tests of @p build_dir, sharded, each shard in a throwaway home."""
    start = time.monotonic()
    folder = out / "suites" / "unit"
    folder.mkdir(parents=True, exist_ok=True)
    log = folder / "log.txt"
    if build_dir is None:
        return SuiteResult("unit", "failed", 0.0,
                           "no build tree beside the binary; pass --unit-build-dir",
                           str(log.relative_to(out)))
    code, lines = _run(["bash", str(repo / "scripts" / "run_tests.sh"), "--build-dir",
                        str(build_dir), "--no-build", "--unit-only", "-p", "auto"],
                       None, UNIT_TIMEOUT_S, log, cwd=repo)
    return SuiteResult("unit", "passed" if code == 0 else "failed",
                       round(time.monotonic() - start, 1),
                       " / ".join(unit_summary(lines)) or f"exit {code}",
                       str(log.relative_to(out)))


def unit_summary(lines: list[str]) -> list[str]:
    """run_tests.sh's verdict: one row per phase of its summary, then its
    RESULT line; the last lines when it printed none."""
    rows = [re.sub(r"\s+\(.*\)$", "", re.sub(r"\s+", " ", line)) for line in lines
            if re.match(r"^\w+ +(ok|FAIL\w*) +passed=", line)]
    verdict = [line for line in lines if line.startswith("RESULT:")]
    return rows + verdict[-1:] if rows or verdict else lines[-3:]
