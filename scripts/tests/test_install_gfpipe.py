#!/usr/bin/env python3
# Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
# SPDX-License-Identifier: GPL-3.0-or-later
"""scripts/release/install_gfpipe.sh: nothing but the pinned release is
unpacked, run or installed. No network: the release is a local folder."""

import os
import platform
import re
import subprocess
import sys
import tarfile
import tempfile
import unittest
from pathlib import Path

import _paths  # noqa: F401
from gfrelease.adapters.files import sha256_file
from trustutil import ROOT, stand_in, tools

SCRIPT = ROOT / "scripts" / "release" / "install_gfpipe.sh"


@unittest.skipUnless(sys.platform == "linux" and tools("curl"),
                     "needs Linux and curl")
class InstallGfpipeTest(unittest.TestCase):

    def setUp(self):
        tmp = tempfile.TemporaryDirectory(prefix="gfr-install-")
        self.addCleanup(tmp.cleanup)
        self.tmp = Path(tmp.name)
        self.release = self.tmp / "release"
        self.release.mkdir()
        self.target = self.tmp / "bin"
        self.ran = self.tmp / "ran"
        # The pinned archive in all but its checksum; its program tells that
        # it ran.
        folder = "gfpipe-linux-" + {"aarch64": "arm64"}.get(
            platform.machine(), platform.machine())
        (self.tmp / folder).mkdir()
        stand_in(self.tmp / folder, "gfpipe",
                 f"open({str(self.ran)!r}, 'w')\n")
        self.archive = self.release / f"{folder}.tar.gz"
        with tarfile.open(self.archive, "w:gz") as t:
            t.add(self.tmp / folder, folder)

    def install(self, script=SCRIPT):
        return subprocess.run(
            ["bash", script, self.target], capture_output=True, text=True,
            env=os.environ | {"GFPIPE_RELEASE_URL": self.release.as_uri()})

    def test_another_archive_is_neither_run_nor_installed(self):
        out = self.install()
        self.assertEqual(out.returncode, 1, out.stderr)
        self.assertIn("is not the pinned gfpipe", out.stderr)
        self.assertFalse(self.ran.exists())
        self.assertFalse(self.target.exists())

    def test_the_pinned_archive_is_installed(self):
        # The same script, pinning this archive.
        text, n = re.subn(
            rf"(ARCHIVE={re.escape(self.archive.name)}\n\s+SHA256=)\w+",
            rf"\g<1>{sha256_file(self.archive)}", SCRIPT.read_text())
        self.assertEqual(n, 1)
        script = self.tmp / "install.sh"
        script.write_text(text)
        out = self.install(script)
        self.assertEqual(out.returncode, 0, out.stderr)
        self.assertTrue(self.ran.exists())
        self.assertTrue(os.access(self.target / "gfpipe", os.X_OK))


if __name__ == "__main__":
    unittest.main()
