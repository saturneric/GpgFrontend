#!/usr/bin/env python3
# Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
# SPDX-License-Identifier: GPL-3.0-or-later
"""The MSI's finish page offers to launch the application, ticked.

Checks resource/wix/Package.wxs; no WiX toolset is needed.

Run: python3 -m unittest discover -s scripts/tests
"""

import unittest
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
NS = "{http://wixtoolset.org/schemas/v4/wxs}"
PACKAGE = ET.parse(ROOT / "resource" / "wix" / "Package.wxs").getroot().find(
    NS + "Package")


class WixExitDialogTest(unittest.TestCase):
    def test_launch_checkbox_is_offered_and_ticked(self):
        props = {p.get("Id"): p.get("Value") for p in PACKAGE.iter(NS + "Property")}
        # A preprocessor variable, not [ProductName]: the dialog formats the
        # property once and would show a nested property reference as written.
        self.assertEqual(props["WIXUI_EXITDIALOGOPTIONALCHECKBOXTEXT"],
                         "Launch $(ProductName)")
        self.assertEqual(props["WIXUI_EXITDIALOGOPTIONALCHECKBOX"], "1")
        self.assertEqual(props["WixShellExecTarget"],
                         r"[INSTALLFOLDER]bin\GpgFrontend.exe")

    def test_finish_launches_only_after_an_install(self):
        rows = [p for p in PACKAGE.iter(NS + "Publish")
                if p.get("Dialog") == "ExitDialog" and p.get("Control") == "Finish"]
        self.assertEqual(len(rows), 1)
        self.assertEqual(rows[0].get("Value"), "LaunchApplication")
        self.assertEqual(rows[0].get("Condition"),
                         "WIXUI_EXITDIALOGOPTIONALCHECKBOX = 1 AND NOT Installed")
        actions = {a.get("Id"): a for a in PACKAGE.iter(NS + "CustomAction")}
        self.assertEqual(actions["LaunchApplication"].get("DllEntry"), "WixShellExec")


if __name__ == "__main__":
    unittest.main()
