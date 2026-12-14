#!/usr/bin/env python3
# Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
# SPDX-License-Identifier: GPL-3.0-or-later
"""Run a folder's unittest files at the same time, one process per file.

    unittest_pool.py <folder> [-j N]

The same tests `python -m unittest discover -s <folder>` runs, each file in a
process of its own so a slow file no longer holds up the rest. Each file's
output is printed whole, in name order, as its process ends; the last line is
the total the run_tests.sh scripts part reads:

    TOTAL ran=N passed=P failed=F skipped=S files=K

Exit status: 0 when every file passed and at least one test ran, else 1.

Stdlib only.
"""

from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

RAN = re.compile(r"^Ran (\d+) tests? in", re.MULTILINE)
VERDICT = re.compile(r"^(OK|FAILED)(?: \((.*)\))?$", re.MULTILINE)
# A file that runs longer is stopped, and counted as failed.
FILE_TIMEOUT_S = 600


def counts(output: str) -> tuple[int, int, int]:
    """(ran, failed, skipped) from one unittest run's output."""
    ran = sum(int(n) for n in RAN.findall(output))
    failed = skipped = 0
    for _, detail in VERDICT.findall(output):
        for part in (detail or "").split(","):
            key, _, value = part.strip().partition("=")
            if not value.isdigit():
                continue
            if key in ("failures", "errors", "unexpected successes"):
                failed += int(value)
            elif key == "skipped":
                skipped += int(value)
    return ran, failed, skipped


def run_file(folder: Path, name: str) -> tuple[str, int, str, float]:
    start = time.monotonic()
    cmd = [sys.executable, "-m", "unittest", "discover", "-s", str(folder), "-p", name]
    try:
        proc = subprocess.run(cmd, capture_output=True, text=True, timeout=FILE_TIMEOUT_S,
                              check=False)
        code, output = proc.returncode, proc.stdout + proc.stderr
    except subprocess.TimeoutExpired as exc:
        code = 1
        output = "".join(part if isinstance(part, str) else (part or b"").decode("utf-8", "replace")
                         for part in (exc.stdout, exc.stderr))
        output += f"\n{name}: killed after {FILE_TIMEOUT_S}s\n"
    return name, code, output, time.monotonic() - start


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("folder", type=Path)
    parser.add_argument("-j", "--jobs", type=int, default=max(1, (os.cpu_count() or 2) // 2))
    args = parser.parse_args(argv)

    files = sorted(p.name for p in args.folder.glob("test*.py"))
    total_ran = total_failed = total_skipped = 0
    broken: list[str] = []
    with ThreadPoolExecutor(max_workers=max(1, args.jobs)) as pool:
        # map() yields in name order, so the log reads the same every run.
        for name, code, output, seconds in pool.map(lambda n: run_file(args.folder, n), files):
            ran, failed, skipped = counts(output)
            if code != 0 and failed == 0:
                failed = 1  # it did not get as far as a verdict
            if code != 0:
                broken.append(name)
            total_ran += ran
            total_failed += failed
            total_skipped += skipped
            print(f"--- {name} ({seconds:.1f}s) ---", flush=True)
            print(output.rstrip(), flush=True)
    passed = max(0, total_ran - total_failed - total_skipped)
    if broken:
        print("failed: " + ", ".join(broken))
    print(f"TOTAL ran={total_ran} passed={passed} failed={total_failed} "
          f"skipped={total_skipped} files={len(files)}")
    return 0 if not broken and total_ran > 0 else 1


if __name__ == "__main__":
    sys.exit(main())
