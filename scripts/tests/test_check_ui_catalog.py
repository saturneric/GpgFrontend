#!/usr/bin/env python3
# Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
# SPDX-License-Identifier: GPL-3.0-or-later
"""check_ui_catalog.py finds the desktop strings the catalog lacks.

Run: python3 -m unittest discover -s scripts/tests
"""

import importlib.util
import tempfile
import unittest
from pathlib import Path

import _paths

_SPEC = importlib.util.spec_from_file_location(
    "check_ui_catalog", _paths.ROOT / "scripts" / "check_ui_catalog.py")
check = importlib.util.module_from_spec(_SPEC)
_SPEC.loader.exec_module(check)


def ts(*contexts) -> str:
    """A catalog with the given (context, [(source, translation type)])."""
    body = ""
    for name, messages in contexts:
        body += f"<context><name>{name}</name>"
        for source, kind in messages:
            attr = f' type="{kind}"' if kind else ""
            body += (f'<message><location filename="a.cpp" line="1"/>'
                     f"<source>{source}</source>"
                     f"<translation{attr}></translation></message>")
        body += "</context>"
    return f'<?xml version="1.0"?><TS version="2.1">{body}</TS>'


class MissingTest(unittest.TestCase):
    def run_check(self, probe, catalog):
        with tempfile.TemporaryDirectory() as scratch:
            probe_path = Path(scratch) / "probe.ts"
            catalog_path = Path(scratch) / "catalog.ts"
            probe_path.write_text(probe, encoding="utf-8")
            catalog_path.write_text(catalog, encoding="utf-8")
            return [key for _, key in check.missing(probe_path, catalog_path)]

    def test_a_string_the_catalog_lacks_is_listed(self):
        self.assertEqual(
            self.run_check(ts(("MainWindow", [("Start", None)])),
                           ts(("GpgFrontend::UI::MainWindow", []))),
            [("MainWindow", "Start")])

    def test_the_namespace_of_a_context_does_not_matter(self):
        self.assertEqual(
            self.run_check(ts(("MainWindow", [("Start", None)])),
                           ts(("GpgFrontend::UI::MainWindow",
                               [("Start", None)]))), [])

    def test_the_same_text_in_another_context_does_not_count(self):
        self.assertEqual(
            self.run_check(ts(("MainWindow", [("Start", None)])),
                           ts(("GpgFrontend::UI::KeyMgmt", [("Start", None)]))),
            [("MainWindow", "Start")])

    def test_a_vanished_entry_does_not_count(self):
        self.assertEqual(
            self.run_check(ts(("MainWindow", [("Start", None)])),
                           ts(("MainWindow", [("Start", "vanished")]))),
            [("MainWindow", "Start")])


if __name__ == "__main__":
    unittest.main()
