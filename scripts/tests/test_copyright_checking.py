#!/usr/bin/env python3
# Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
# SPDX-License-Identifier: GPL-3.0-or-later
"""The copyright check on shell and Python sources: a one-line SPDX header
after the shebang is enough, a file without one fails, and the vendored
flatpak generator is left alone.

Run: python3 -m unittest discover -s scripts/tests
"""

import contextlib
import io
import shutil
import sys
import tempfile
import unittest
from pathlib import Path

import _paths

sys.path.insert(0, str(_paths.ROOT / "scripts"))

import copyright_checking as cc  # noqa: E402

SPDX = "# SPDX-License-Identifier: GPL-3.0-or-later\n"


class CopyrightScriptsTest(unittest.TestCase):

    def setUp(self):
        self.dir = Path(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, self.dir)

    def check(self, files):
        for name, text in files.items():
            (self.dir / name).write_text(text)
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            code = cc.main(["--no-git", str(self.dir)])
        return code, out.getvalue()

    def test_scripts_with_a_spdx_line_pass(self):
        code, out = self.check({
            "run.sh": "#!/usr/bin/env bash\n" + SPDX + "set -e\n",
            "tool.py": "#!/usr/bin/env python3\n# Copyright (C) 2026 x\n"
                       + SPDX + '"""Doc."""\n',
        })
        self.assertEqual(code, 0, out)
        self.assertIn("Scanned 2 files", out)

    def test_a_shell_script_without_a_header_fails(self):
        code, out = self.check({"run.sh": "#!/bin/sh\necho hi\n",
                                "tool.py": SPDX})
        self.assertEqual(code, 1, out)
        self.assertIn("run.sh", out)

    def test_a_python_script_without_a_header_fails(self):
        code, out = self.check({"tool.py": '"""Doc."""\nprint(1)\n'})
        self.assertEqual(code, 1, out)
        self.assertIn("tool.py", out)

    def test_the_scripts_folder_is_scanned_but_not_the_vendored_generator(self):
        self.assertIn("scripts", cc.DEFAULT_ROOTS)
        self.assertTrue(cc.is_excluded_file(
            cc.REPO_ROOT / "scripts" / "flatpak-cargo-generator.py"))
        self.assertFalse(cc.is_excluded_file(
            cc.REPO_ROOT / "scripts" / "copyright_checking.py"))


if __name__ == "__main__":
    unittest.main()
