#!/usr/bin/env python3
# Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
# SPDX-License-Identifier: GPL-3.0-or-later
"""check_workflow_steps.py: an `env:` name reaches only the steps it encloses.

Run: python3 -m unittest discover -s scripts/tests
"""

import contextlib
import importlib.util
import io
import tempfile
import textwrap
import unittest
from pathlib import Path

import _paths

_SPEC = importlib.util.spec_from_file_location(
    "check_workflow_steps", _paths.ROOT / "scripts" / "check_workflow_steps.py")
check = importlib.util.module_from_spec(_SPEC)
_SPEC.loader.exec_module(check)

WORKFLOW = """\
name: scopes
on:
  workflow_dispatch:
env:
  WIDE: everywhere
jobs:
  count:
    runs-on: ubuntu-latest
    env:
      JOB_ONLY: count
    steps:
      - name: Count
        id: count
        env:
          EXPECTED: ${{ steps.x.outputs.n }}
        run: |
          echo "$EXPECTED $JOB_ONLY $WIDE"
      - name: Later In The Same Job
        run: |
          echo "$JOB_ONLY $WIDE $EXPECTED"
  check:
    runs-on: ubuntu-latest
    needs: count
    steps:
      - name: Check
        run: |
          tool --expect-count "$EXPECTED" --job "$JOB_ONLY" --wide "$WIDE"
      - name: Check In PowerShell
        shell: pwsh
        run: |
          tool --expect-count "$EXPECTED"
"""


class EnvScopeTest(unittest.TestCase):
    def run_check(self, text):
        with tempfile.TemporaryDirectory() as scratch:
            path = Path(scratch) / "w.yml"
            path.write_text(textwrap.dedent(text))
            out = io.StringIO()
            with contextlib.redirect_stdout(out):
                checked, failures = check.check(path)
        reported = [line.split("reads $", 1)[1].split(",", 1)[0]
                    for line in out.getvalue().splitlines() if "reads $" in line]
        steps = [line.split("] ", 1)[1] for line in out.getvalue().splitlines()
                 if line.startswith("FAIL ")]
        return checked, failures, list(zip(steps, reported))

    def test_a_name_from_another_job_or_step_is_reported(self):
        checked, failures, reported = self.run_check(WORKFLOW)
        self.assertEqual(checked, 4)
        self.assertEqual(reported, [
            ("Later In The Same Job", "EXPECTED"),
            ("Check", "EXPECTED"),
            ("Check", "JOB_ONLY"),
            ("Check In PowerShell", "expected"),
        ])
        self.assertEqual(failures, 4)

    def test_workflow_job_and_own_step_env_are_in_scope(self):
        checked, failures, reported = self.run_check("""\
            env:
              WIDE: x
            jobs:
              build:
                env:
                  JOB_ONLY: y
                steps:
                  - name: Uses All Three
                    env:
                      OWN: z
                    run: echo "$WIDE $JOB_ONLY $OWN"
            """)
        self.assertEqual((checked, failures, reported), (1, 0, []))

    def test_a_service_containers_env_reaches_no_step(self):
        checked, failures, reported = self.run_check("""\
            jobs:
              build:
                container:
                  image: debian
                  env:
                    IN_CONTAINER: y
                services:
                  db:
                    image: postgres
                    env:
                      POSTGRES_PASSWORD: secret
                steps:
                  - name: Run
                    run: echo "$IN_CONTAINER $POSTGRES_PASSWORD"
            """)
        self.assertEqual(reported, [("Run", "POSTGRES_PASSWORD")])

    def test_single_quotes_in_a_substitution_are_literal(self):
        checked, failures, reported = self.run_check("""\
            jobs:
              build:
                steps:
                  - name: Filter
                    run: |
                      found="$(jq -c --arg names "$PWD" \\
                        '($names | split("\\n")) as $have
                         | map(select(.a | IN($have[]))) | (length)' <<<"[]")"
                      echo "$found $(( 1 + (2) )) $(echo "$MISSING")"
            """)
        self.assertEqual(reported, [("Filter", "MISSING")])

    def test_a_local_actions_env_reaches_later_steps(self):
        with tempfile.TemporaryDirectory() as scratch:
            root = Path(scratch)
            action = root / ".github" / "actions" / "prep"
            action.mkdir(parents=True)
            (action / "action.yml").write_text(textwrap.dedent("""\
                runs:
                  using: composite
                  steps:
                    - shell: bash
                      run: echo "PREPARED=$RUNNER_TEMP/x" >> "$GITHUB_ENV"
                """))
            workflows = root / ".github" / "workflows"
            workflows.mkdir()
            path = workflows / "w.yml"
            path.write_text(textwrap.dedent("""\
                jobs:
                  build:
                    steps:
                      - name: Prepare
                        uses: ./.github/actions/prep
                      - name: Use
                        run: echo "$PREPARED"
                  other:
                    steps:
                      - name: Elsewhere
                        run: echo "$PREPARED"
                """))
            out = io.StringIO()
            with contextlib.redirect_stdout(out):
                checked, failures = check.check(path)
        self.assertEqual((checked, failures), (2, 1))
        self.assertIn("[other] Elsewhere", out.getvalue())


if __name__ == "__main__":
    unittest.main()
