#!/usr/bin/env python3
# Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
# SPDX-License-Identifier: GPL-3.0-or-later
"""An MSI upgrade lays down every file of the new payload.

Windows Installer costs the new package against the files of the old install,
before RemoveExistingProducts removes them. Without REINSTALLMODE's "a", a file
whose version went down, or that lost its version resource, is judged older
than the one on disk and is not copied; the old one is then deleted with the
old product. liblz4.dll 1.11.1.0 -> unversioned went missing that way.

Checks resource/wix/Package.wxs; no WiX toolset is needed.

Run: python3 -m unittest discover -s scripts/tests
"""

import unittest
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
WXS = ROOT / "resource" / "wix" / "Package.wxs"

WIX_NS = "{http://wixtoolset.org/schemas/v4/wxs}"


def package():
    # The <?define?>/<?if?> processing instructions are ignored by the parser,
    # and both identities share the elements checked here.
    root = ET.parse(WXS).getroot()
    return root.find(WIX_NS + "Package")


class WixUpgradeTest(unittest.TestCase):
    def test_every_file_is_copied_on_upgrade(self):
        props = {p.get("Id"): p.get("Value")
                 for p in package().iter(WIX_NS + "Property")}
        self.assertIn("REINSTALLMODE", props)
        self.assertIn("a", props["REINSTALLMODE"])

    def test_old_product_is_removed_before_anything_is_copied(self):
        # "a" copies over what is on disk; with a late RemoveExistingProducts
        # the old product's removal would then delete the files just written.
        upgrades = list(package().iter(WIX_NS + "MajorUpgrade"))
        self.assertEqual(len(upgrades), 1)
        self.assertEqual(upgrades[0].get("Schedule"), "afterInstallValidate")


if __name__ == "__main__":
    unittest.main()
