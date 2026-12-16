#!/usr/bin/env python3
# Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
# SPDX-License-Identifier: GPL-3.0-or-later
"""run_tests.sh, the one front door to the tests: unit, then battle.

Each case runs a copy of the script in a throwaway checkout, so what it finds
(build trees, script tests) is what the case put there, not this machine's.

Run: python3 -m unittest discover -s scripts/tests
"""

import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

import _paths

PASSING = '''import unittest


class Good(unittest.TestCase):
    def test_one(self):
        pass

    def test_two(self):
        pass

    @unittest.skip("not here")
    def test_three(self):
        pass
'''

FAILING = '''import unittest


class Bad(unittest.TestCase):
    def test_one(self):
        self.fail("as planned")
'''


# Stands in for gf_core_tests and `gpgfrontend -t`: a GoogleTest summary, a
# failed one when FAKE_CPP_FAIL is set.
FAKE_PROGRAM = """#!/bin/sh
echo "[==========] 2 tests from 1 test suite ran. (1 ms total)"
if [ -n "$FAKE_CPP_FAIL" ]; then
  echo "[  PASSED  ] 1 test."
  echo "[  FAILED  ] 1 test, listed below:"
else
  echo "[  PASSED  ] 2 tests."
fi
"""

# Stands in for cargo: `cargo test`, then the slow ignored tests.
FAKE_CARGO = """#!/bin/sh
case "$*" in
  *--ignored*) echo "test result: ok. 1 passed; 0 failed; 0 ignored; 0 measured" ;;
  *) echo "test result: ok. 3 passed; 0 failed; 1 ignored; 0 measured" ;;
esac
"""


@unittest.skipIf(os.name == "nt", "run_tests.sh is a bash script")
class RunTestsTest(unittest.TestCase):
    """A copy of the script in a throwaway checkout, with a tree whose test
    programs and cargo are fakes, so each case sees only what it put there."""

    def setUp(self):
        self.repo = Path(tempfile.mkdtemp(prefix="gfrt-"))
        scripts = self.repo / "scripts"
        scripts.mkdir()
        shutil.copy2(_paths.ROOT / "scripts" / "run_tests.sh", scripts)
        shutil.copytree(_paths.ROOT / "scripts" / "testing", scripts / "testing")
        (scripts / "tests").mkdir()
        (scripts / "tests" / "test_good.py").write_text(PASSING)
        (self.repo / "rust").mkdir()
        tree = self.repo / "build"
        (tree / "artifacts").mkdir(parents=True)
        (tree / "CMakeCache.txt").write_text("GPGFRONTEND_BUILD_TESTS:BOOL=ON\n")
        self.bin = self.repo / "bin"
        self.bin.mkdir()
        for path, text in ((tree / "artifacts" / "gf_core_tests", FAKE_PROGRAM),
                           (tree / "artifacts" / "gpgfrontend", FAKE_PROGRAM),
                           (self.bin / "cargo", FAKE_CARGO)):
            path.write_text(text)
            path.chmod(0o755)

    def tearDown(self):
        shutil.rmtree(self.repo, ignore_errors=True)

    def run_tests(self, *args, **env):
        base = {k: v for k, v in os.environ.items()
                if k not in ("CI", "GF_SCREENSHOT_BINARY", "BUILD_DIR", "FAKE_CPP_FAIL")}
        base["PATH"] = f"{self.bin}{os.pathsep}{base['PATH']}"
        # Serial (-p 1) runs in HOME: the case's own.
        base["HOME"] = str(self.repo)
        proc = subprocess.run(["bash", str(self.repo / "scripts" / "run_tests.sh"), "-p", "1",
                               *args],
                              cwd=self.repo, env={**base, "GF_PYTHON": sys.executable, **env},
                              capture_output=True, text=True, timeout=120, check=False)
        return proc.returncode, proc.stdout + proc.stderr

    @staticmethod
    def summary(output):
        """{phase: verdict} and {part: [verdict, secs, passed=, failed=,
        skipped=, ...]} from the summary."""
        text = output[output.rindex("Summary"):]
        phases = {line.split()[0]: line.split()[1] for line in text.splitlines()
                  if line.startswith("  ") and not line.startswith("    ")
                  and len(line.split()) == 3}
        parts = {line.split()[0]: line.split()[1:] for line in text.splitlines()
                 if line.startswith("    ")}
        return phases, parts

    def test_help_names_the_phases_and_options(self):
        code, output = self.run_tests("--help")
        self.assertEqual(code, 0)
        for word in ("--unit-only", "--battle-only", "--cpp-only", "--battle-full",
                     "unit ", "battle ", "--interop-only", "--fuzz-only", "-f, --filter"):
            self.assertIn(word, output)

    def test_an_unknown_option_is_a_usage_error(self):
        self.assertEqual(self.run_tests("--no-such-option")[0], 2)
        self.assertEqual(self.run_tests("--scripts-only")[0], 2)

    def test_the_unit_phase_runs_and_counts_every_part(self):
        code, output = self.run_tests("--unit-only")
        self.assertEqual(code, 0, output)
        phases, parts = self.summary(output)
        self.assertEqual(phases, {"unit": "ok"})
        self.assertEqual(list(parts), ["cpp", "modules", "rust", "scripts", "web"])
        self.assertEqual(parts["cpp"][:1] + parts["cpp"][2:5],
                         ["ok", "passed=4", "failed=0", "skipped=0"])
        self.assertEqual(parts["modules"][0], "SKIPPED")
        self.assertEqual(parts["rust"][2:5], ["passed=4", "failed=0", "skipped=1"])
        self.assertEqual(parts["scripts"][2:5], ["passed=2", "failed=0", "skipped=1"])
        self.assertEqual(parts["web"][0], "SKIPPED", "no editor page in the copy")
        self.assertIn("RESULT: PASS", output)

    def test_a_failing_part_fails_its_phase_and_the_run(self):
        (self.repo / "scripts" / "tests" / "test_bad.py").write_text(FAILING)
        code, output = self.run_tests("--unit-only", FAKE_CPP_FAIL="1")
        self.assertEqual(code, 1)
        phases, parts = self.summary(output)
        self.assertEqual(phases, {"unit": "FAIL"})
        self.assertEqual(parts["cpp"][0], "FAIL")
        self.assertEqual(parts["scripts"][:1] + parts["scripts"][2:4],
                         ["FAIL", "passed=2", "failed=1"])
        self.assertEqual(parts["rust"][0], "ok")
        self.assertIn("RESULT: FAIL", output)

    def test_no_script_tests_is_not_a_pass(self):
        (self.repo / "scripts" / "tests" / "test_good.py").unlink()
        code, output = self.run_tests("--unit-only")
        self.assertEqual(code, 1, output)
        self.assertEqual(self.summary(output)[1]["scripts"][0], "FAIL")

    def test_a_filter_runs_the_cpp_part_alone(self):
        code, output = self.run_tests("-f", "Some.*")
        self.assertEqual(code, 0, output)
        self.assertEqual(list(self.summary(output)[1]), ["cpp"])

    def test_the_plain_run_is_unit_then_battle(self):
        code, output = self.run_tests()
        self.assertEqual(code, 0, output)
        phases, parts = self.summary(output)
        self.assertEqual(list(phases), ["unit", "battle"])
        self.assertEqual(parts["battle"][0], "SKIPPED")

    def test_on_ci_a_missing_screenshot_build_fails(self):
        code, output = self.run_tests("--battle-only", CI="true")
        self.assertEqual(code, 1, output)
        self.assertEqual(self.summary(output)[1]["battle"][0], "FAIL")

    def test_a_given_battle_binary_that_is_not_there_fails(self):
        code, output = self.run_tests("--battle-only",
                                      GF_SCREENSHOT_BINARY=str(self.repo / "nothing"))
        self.assertEqual(code, 1)
        self.assertIn("no battle binary", output)


if __name__ == "__main__":
    unittest.main()
