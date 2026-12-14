# Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
# SPDX-License-Identifier: GPL-3.0-or-later
"""The one list of hardening exceptions every macOS entitlement check refuses."""

import plistlib
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

import _paths  # noqa: F401

SCRIPT = _paths.ROOT / "scripts" / "ci" / "apple" / "forbidden_entitlements.py"


class ForbiddenEntitlementsTest(unittest.TestCase):
    def run_on(self, *plists):
        args = []
        with tempfile.TemporaryDirectory() as tmp:
            for i, content in enumerate(plists):
                path = Path(tmp) / f"{i}.plist"
                if isinstance(content, bytes):
                    path.write_bytes(content)
                else:
                    path.write_bytes(plistlib.dumps(content))
                args += [f"plist {i}", str(path)]
            return subprocess.run([sys.executable, str(SCRIPT), *args],
                                  capture_output=True, text=True)

    def test_a_plist_without_exceptions_passes(self):
        result = self.run_on({"com.apple.security.app-sandbox": True}, {})
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout.count("  ok  "), 2)

    def test_each_exception_is_refused_with_its_reason(self):
        for key in ("com.apple.security.cs.disable-library-validation",
                    "com.apple.security.cs.allow-jit",
                    "com.apple.security.cs.allow-unsigned-executable-memory"):
            result = self.run_on({}, {key: True})
            self.assertEqual(result.returncode, 1, key)
            self.assertIn(f"plist 1: {key} is back.", result.stderr)

    def test_an_unreadable_plist_fails(self):
        result = self.run_on(b"not a plist")
        self.assertEqual(result.returncode, 1)
        self.assertIn("does not parse", result.stderr)

    def test_the_committed_policies_pass(self):
        root = _paths.ROOT / "resource" / "entitlements"
        result = subprocess.run(
            [sys.executable, str(SCRIPT),
             "Developer ID", str(root / "Normal.entitlements"),
             "App Store sandbox", str(root / "Sandbox.entitlements")],
            capture_output=True, text=True)
        self.assertEqual(result.returncode, 0, result.stderr)


if __name__ == "__main__":
    unittest.main()
