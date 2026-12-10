#!/usr/bin/env python3
# Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
# SPDX-License-Identifier: GPL-3.0-or-later
"""The module boundary check's Lua rule on a native that has no symbol table
left to read: a stripped ELF, or a PE whose objdump -p shows only imports and
exports. Fake nm, readelf and objdump that see nothing stand in for the real
ones, so only the file's own bytes can give the interpreter away.

Run: python3 -m unittest discover -s scripts/tests
"""

import os
import shutil
import stat
import subprocess
import tempfile
import unittest
from pathlib import Path

import _paths  # noqa: F401

SCRIPT = _paths.ROOT / "scripts" / "check_module_boundary.sh"

LUA_IDENT = (b"$LuaVersion: Lua 5.4.7  Copyright (C) 1994-2024 Lua.org, "
             b"PUC-Rio $$LuaAuthors: R. Ierusalimschy $")
LUA_VM_ERROR = b"attempt to %s a %s value%s"


@unittest.skipUnless(shutil.which("bash"), "needs bash")
class ModuleBoundaryLuaTextTest(unittest.TestCase):

    def setUp(self):
        self.dir = Path(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, self.dir)
        tools = self.dir / "bin"
        tools.mkdir()
        for name in ("nm", "readelf", "objdump", "otool"):
            path = tools / name
            path.write_text("#!/bin/sh\nexit 0\n")
            path.chmod(path.stat().st_mode | stat.S_IXUSR)
        self.env = dict(os.environ,
                        PATH=str(tools) + os.pathsep + os.environ["PATH"])

    def check(self, name, content):
        native = self.dir / name
        native.write_bytes(b"\x7fELF\x02\x01\x01\0" + content + b"\0tail")
        return subprocess.run(["bash", str(SCRIPT), "--quiet", str(native)],
                              env=self.env, capture_output=True, text=True,
                              check=False)

    def test_a_native_without_lua_passes(self):
        for name in ("libm_a.so", "m_a.dll", "libm_a.dylib"):
            run = self.check(name, b"GFModuleGetApi\0Lua scripts are data")
            self.assertEqual(run.returncode, 0, name + run.stderr)

    def test_the_lua_version_ident_is_found_in_every_format(self):
        for name in ("libm_a.so", "m_a.dll", "libm_a.dylib"):
            run = self.check(name, LUA_IDENT)
            self.assertEqual(run.returncode, 1, name)
            self.assertIn("carries a Lua interpreter", run.stderr)
            self.assertIn("$LuaVersion: Lua 5.4.7", run.stderr)

    def test_a_vm_message_is_found_when_the_ident_was_dropped(self):
        run = self.check("libm_a.so", b"\0" + LUA_VM_ERROR + b"\0")
        self.assertEqual(run.returncode, 1)
        self.assertIn("carries a Lua interpreter", run.stderr)


if __name__ == "__main__":
    unittest.main()
