#!/usr/bin/env python3
# Copyright (C) 2021-2024 Saturneric <eric@bktus.com>
# SPDX-License-Identifier: GPL-3.0-or-later
"""The MSI's two identities: a nightly ("GpgFrontend Testing") installs beside
a release, never over it.

Checks the preprocessor blocks of resource/wix/Package.wxs, and that the build
hands the identity through to WiX. No WiX toolset is needed: what matters is
which values each identity defines and what is guarded by it.

Run: python3 -m unittest discover -s scripts/tests
"""

import re
import unittest
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
WXS = (ROOT / "resource" / "wix" / "Package.wxs").read_text(encoding="utf-8")
BUILD_MSI = (ROOT / "scripts" / "ci" / "windows" / "build_msi.ps1").read_text(
    encoding="utf-8")
CMAKE = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")

PER_IDENTITY = ("ProductName", "UpgradeCode", "ProfileProgId",
                "GuidProductInformation", "GuidProfileFileAssociation",
                "GuidAppDir", "GuidShortcuts")

WIX_NS = "{http://wixtoolset.org/schemas/v4/wxs}"


def defines(identity):
    block = re.search(
        r'<\?(?:else)?if \$\(Identity\) = "' + identity + r'" \?>(.*?)<\?(?:elseif|else)',
        WXS, re.S).group(1)
    return dict(re.findall(r'<\?define (\w+) = "([^"]*)" \?>', block))


def guarded_by_stable():
    return "".join(re.findall(
        r'<\?if \$\(Identity\) = "stable" \?>\n(.*?)<\?endif\?>', WXS, re.S)[1:])


class WixIdentityTest(unittest.TestCase):
    def test_each_identity_defines_everything(self):
        for identity in ("stable", "testing"):
            self.assertEqual(sorted(defines(identity)), sorted(PER_IDENTITY),
                             identity)

    def test_identities_share_nothing(self):
        stable, testing = defines("stable"), defines("testing")
        for name in PER_IDENTITY:
            self.assertNotEqual(stable[name].lower(), testing[name].lower(), name)

    def test_stable_keeps_what_existing_installs_have(self):
        # Changing any of these would orphan every installed release.
        stable = defines("stable")
        self.assertEqual(stable["ProductName"], "GpgFrontend")
        self.assertEqual(stable["UpgradeCode"],
                         "3c642b54-3921-43ce-b744-a2bf0b4fc309")
        self.assertEqual(stable["ProfileProgId"], "GpgFrontend.Profile.1")
        self.assertEqual(stable["GuidAppDir"],
                         "{6F8D11AA-3B0C-4695-8C6A-622C60768DA7}")

    def test_no_literal_where_the_identity_belongs(self):
        body = WXS.split("<Wix ", 1)[1]
        self.assertIn('UpgradeCode="$(UpgradeCode)"', body)
        self.assertIn('Name="$(ProductName)"', body)
        self.assertNotRegex(body, r'Guid="\{[0-9A-F-]+\}"')
        self.assertNotIn("GpgFrontend.Profile.1", body)

    def test_shared_names_are_stable_only(self):
        # .gfp's default handler and Applications\GpgFrontend.exe are keyed by
        # names both identities would share.
        guarded = guarded_by_stable()
        self.assertIn(r'Key="Software\Classes\.gfp"', guarded)
        self.assertIn(r"Applications\GpgFrontend.exe", guarded)
        unguarded = WXS
        for block in re.findall(r'<\?if \$\(Identity\) = "stable" \?>\n.*?<\?endif\?>',
                                WXS, re.S):
            unguarded = unguarded.replace(block, "")
        self.assertNotIn(r"Applications\GpgFrontend.exe", unguarded)
        self.assertNotIn(r'Key="Software\Classes\.gfp">', unguarded)

    def test_the_build_names_the_identity(self):
        self.assertIn('"identity": "$<IF:${GPGFRONTEND_BUILD_STABLE_INT},'
                      'stable,testing>"', CMAKE.replace('\\"', '"'))
        self.assertIn('-d Identity="$identity"', BUILD_MSI)
        self.assertIn("$info.identity", BUILD_MSI)


def components_with_shortcuts():
    # The <?if?> blocks are processing instructions to the parser, so both
    # identities' rows are seen at once, which is what these checks want.
    root = ET.fromstring(WXS.split("?>", 1)[1])
    return [(c, c.findall(WIX_NS + "Shortcut"))
            for c in root.iter(WIX_NS + "Component")
            if c.find(WIX_NS + "Shortcut") is not None]


class WixShortcutTest(unittest.TestCase):
    def test_every_shortcut_is_keyed_by_hkcu(self):
        # A non-advertised shortcut in a per-user package needs an HKCU value as
        # its component's keypath (ICE43): with a directory keypath a fresh
        # install could leave the shortcut out while a repair put it back.
        found = components_with_shortcuts()
        self.assertTrue(found)
        for component, _ in found:
            keys = [r for r in component.iter(WIX_NS + "RegistryValue")
                    if r.get("KeyPath") == "yes"]
            self.assertEqual(len(keys), 1, component.get("Id"))
            self.assertEqual(keys[0].get("Root"), "HKCU", component.get("Id"))

    def test_start_menu_and_desktop(self):
        dirs = sorted(s.get("Directory")
                      for _, shortcuts in components_with_shortcuts()
                      for s in shortcuts)
        self.assertEqual(dirs, ["DesktopFolder", "ProgramMenuFolder"])

    def test_app_dir_owns_no_shortcut(self):
        for component, _ in components_with_shortcuts():
            self.assertNotEqual(component.get("Id"), "APPDIR")


if __name__ == "__main__":
    unittest.main()
