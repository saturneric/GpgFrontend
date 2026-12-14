#!/usr/bin/env python3
# Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
# SPDX-License-Identifier: GPL-3.0-or-later
"""The Android 16 KB page check, offline: a fake readelf and zipalign stand in
for the NDK's, and each library in the APK tells the fake what to answer.

Run: python3 -m unittest discover -s scripts/tests
"""

import os
import shutil
import stat
import subprocess
import tempfile
import unittest
import zipfile
from pathlib import Path

import _paths  # noqa: F401

SCRIPT = _paths.ROOT / "scripts" / "android" / "check-elf-alignment.sh"

# Prints a program header table whose LOAD lines carry the alignments the
# library's own text lists, or fails when it says "unreadable".
FAKE_READELF = """#!/bin/sh
so="$2"
if grep -q unreadable "$so"; then
  echo "readelf: error: '$so': not a valid object file" >&2
  exit 1
fi
echo "Program Headers:"
for align in $(cat "$so"); do
  echo "  LOAD 0x000000 0x0 0x0 0x1000 0x1000 R E $align"
done
"""

FAKE_ZIPALIGN = "#!/bin/sh\nexit 0\n"


@unittest.skipUnless(shutil.which("bash") and shutil.which("unzip"),
                     "needs bash and unzip")
class CheckElfAlignmentTest(unittest.TestCase):

    def setUp(self):
        self.dir = Path(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, self.dir)
        self.env = dict(os.environ,
                        READELF=self.tool("readelf", FAKE_READELF),
                        ZIPALIGN=self.tool("zipalign", FAKE_ZIPALIGN))

    def tool(self, name, text):
        path = self.dir / name
        path.write_text(text)
        path.chmod(path.stat().st_mode | stat.S_IXUSR)
        return str(path)

    def check(self, libraries):
        apk = self.dir / "app.apk"
        with zipfile.ZipFile(apk, "w") as z:
            for name, text in libraries.items():
                z.writestr("lib/arm64-v8a/" + name, text)
        return subprocess.run(["bash", str(SCRIPT), str(apk)], env=self.env,
                              capture_output=True, text=True, check=False)

    def test_libraries_aligned_to_16_kb_pass(self):
        run = self.check({"liba.so": "0x4000 0x4000", "libb.so": "0x10000"})
        self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
        self.assertIn("all 2 shared objects", run.stdout)

    def test_a_library_aligned_to_4_kb_fails(self):
        run = self.check({"liba.so": "0x4000", "libb.so": "0x4000 0x1000"})
        self.assertEqual(run.returncode, 1)
        self.assertIn("FAIL lib/arm64-v8a/libb.so", run.stdout)

    def test_a_library_readelf_cannot_read_fails(self):
        run = self.check({"liba.so": "0x4000", "libb.so": "unreadable"})
        self.assertEqual(run.returncode, 1)
        self.assertIn("FAIL lib/arm64-v8a/libb.so", run.stdout)
        self.assertNotIn("all 2 shared objects", run.stdout)

    def test_a_library_without_load_segments_fails(self):
        run = self.check({"liba.so": "0x4000", "libb.so": ""})
        self.assertEqual(run.returncode, 1)
        self.assertIn("no LOAD segments", run.stdout)

    def test_an_apk_without_libraries_is_an_error(self):
        apk = self.dir / "app.apk"
        with zipfile.ZipFile(apk, "w") as z:
            z.writestr("lib/arm64-v8a/readme.txt", "")
        run = subprocess.run(["bash", str(SCRIPT), str(apk)], env=self.env,
                             capture_output=True, text=True, check=False)
        self.assertEqual(run.returncode, 2)


if __name__ == "__main__":
    unittest.main()
