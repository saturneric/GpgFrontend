#!/usr/bin/env python3
# Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
# SPDX-License-Identifier: GPL-3.0-or-later
"""`gfrelease ci build-mode` (domain/build_mode.py): which runs build what,
and which publish it.

Every signing, provenance, staging and upload job in build.yml gates on
`publish_kind`, so this table is the whole answer to "does a push of this ref
reach users": main's nightlies, release/X.Y's betas and vX.Y.Z releases. A
base tag or a prerelease tag publishes nothing.
"""

import functools
import os
import shutil
import subprocess
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent

import _paths  # noqa: E402
from gfrelease.domain import build_mode  # noqa: E402
from gfrelease.domain import refs  # noqa: E402
from gfrelease.domain import semver  # noqa: E402

from gfrelease.domain import policy  # noqa: E402


_ANDROID = policy.load_product()["android"]
RELEASE_APP, NIGHTLY_APP = _ANDROID["package"], _ANDROID["nightly_package"]


def run_script(event: str, ref: str, **extra):
    env = {k: v for k, v in os.environ.items() if not k.startswith("GITHUB_")
           and k not in ("BUILD_MODE_INPUT", "SCREENSHOT_INPUT")}
    env.update(GITHUB_EVENT_NAME=event, GITHUB_REF=ref, GITHUB_SHA="0" * 40)
    if event == "workflow_dispatch":
        env["BUILD_MODE_INPUT"] = "release"
    env.update(extra)
    return subprocess.run([sys.executable, "-I", str(_paths.GFRELEASE),
                           "ci", "build-mode"], cwd=ROOT, env=env,
                          capture_output=True, text=True)


@functools.cache  # the script reads nothing else: a ref asked again is known
def classify(event: str, ref: str, **extra) -> dict:
    out = run_script(event, ref, **extra)
    out.check_returncode()
    return dict(line.split("=", 1) for line in out.stdout.splitlines()
                if "=" in line)


@unittest.skipUnless(shutil.which("cmake") and shutil.which("git"),
                     "needs cmake and git (the version is derived)")
class BuildModeTest(unittest.TestCase):
    CASES = [
        # event, ref, build_mode, publish_kind
        ("push", "refs/heads/main", "nightly", "nightly-main"),
        ("push", "refs/heads/release/2.2", "nightly", "beta"),
        ("push", "refs/heads/release/2.2-fix", "nightly", "none"),
        ("push", "refs/heads/release/2.2/x", "nightly", "none"),
        ("push", "refs/heads/feature/x", "nightly", "none"),
        ("push", "refs/tags/v2.3.0", "release", "final"),
        ("push", "refs/tags/v2.4.0-alpha.0", "nightly", "none"),
        ("push", "refs/tags/v2.3.0-beta.1", "nightly", "none"),
        # A release candidate is published as a beta is; only of X.Y.0.
        ("push", "refs/tags/v2.3.0-rc.1", "nightly", "rc"),
        ("push", "refs/tags/v2.3.1-rc.1", "nightly", "none"),
        ("push", "refs/tags/v2.3.0-rc.01", "nightly", "none"),
        ("push", "refs/tags/v2.08.0", "nightly", "none"),
        ("push", "refs/tags/v2.3.0.1", "nightly", "none"),
        ("pull_request", "refs/pull/7/merge", "pr", "none"),
        ("workflow_dispatch", "refs/heads/main", "release", "none"),
    ]

    def test_each_ref(self):
        for event, ref, mode, kind in self.CASES:
            with self.subTest(event=event, ref=ref):
                out = classify(event, ref)
                self.assertEqual(out["build_mode"], mode)
                self.assertEqual(out["publish_kind"], kind)
                self.assertEqual(out["publishes"],
                                 "false" if kind == "none" else "true")
                # Every build that publishes goes to Play too.
                self.assertEqual(out["play_upload"], out["publishes"])

    def test_build_type(self):
        self.assertEqual(classify("pull_request", "refs/pull/7/merge")
                         ["build_type"], "RelWithDebInfo")
        for event, ref in (("push", "refs/heads/main"),
                           ("push", "refs/tags/v2.3.0"),
                           ("workflow_dispatch", "refs/heads/main")):
            with self.subTest(ref=ref):
                self.assertEqual(classify(event, ref)["build_type"], "Release")

    def test_a_dispatch_without_a_known_mode_fails(self):
        for mode in ("", "beta", "release\n"):
            with self.subTest(mode=mode):
                out = run_script("workflow_dispatch", "refs/heads/main",
                                 BUILD_MODE_INPUT=mode)
                self.assertNotEqual(out.returncode, 0)
                self.assertIn("build_mode", out.stderr)
        self.assertEqual(classify("workflow_dispatch", "refs/heads/main",
                                  BUILD_MODE_INPUT="nightly")["build_mode"],
                         "nightly")

    def test_what_the_ref_is_whatever_the_event(self):
        # mas-sandbox.yml signs on this, on a manual run as on a push.
        for ref, kind in (("refs/heads/main", "main"),
                          ("refs/heads/release/2.2", "release-branch"),
                          ("refs/tags/v2.3.0", "release-tag"),
                          ("refs/tags/v2.3", "other"),
                          ("refs/tags/v2.3.0-rc.1", "rc-tag"),
                          ("refs/tags/v2.3.1-rc.1", "other"),
                          ("refs/heads/release/2.2-fix", "other")):
            for event in ("push", "workflow_dispatch"):
                with self.subTest(ref=ref, event=event):
                    self.assertEqual(classify(event, ref)["ref_kind"], kind)

    def test_the_screenshot_build_is_never_a_release(self):
        out = run_script("push", "refs/tags/v2.3.0", SCREENSHOT_INPUT="true")
        self.assertNotEqual(out.returncode, 0)
        self.assertIn("screenshot", out.stderr)
        beta = run_script("push", "refs/heads/release/2.3",
                          SCREENSHOT_INPUT="true")
        self.assertNotEqual(beta.returncode, 0)
        nightly = classify("push", "refs/heads/main", SCREENSHOT_INPUT="true")
        self.assertIn("SCREENSHOT_MODE=ON", nightly["screenshot_cmake_flag"])

    def test_play_gets_the_nightlies_betas_and_finals(self):
        # Each to the app of its android_package; whether a build is newer
        # than what the app holds is Play's to say (play_upload.py
        # --only-if-newer).
        for event, ref, expected in (
                ("push", "refs/heads/main", "true"),
                ("push", "refs/heads/release/2.3", "true"),
                ("push", "refs/heads/release/2.2-fix", "false"),
                ("push", "refs/tags/v2.4.0", "true"),
                ("push", "refs/tags/v2.3.1", "true"),
                ("push", "refs/tags/v2.4.0-rc.1", "true"),
                ("push", "refs/tags/v2.4.1-rc.1", "false"),
                ("push", "refs/tags/v2.08.0", "false"),
                ("pull_request", "refs/pull/7/merge", "false"),
                ("workflow_dispatch", "refs/tags/v2.4.0", "false")):
            with self.subTest(event=event, ref=ref):
                self.assertEqual(classify(event, ref)["play_upload"], expected)

    def test_a_nightly_is_its_own_android_application(self):
        # A beta (a push to release/X.Y) is built as a release: it installs
        # over the release and opens its profile. A release branch built by
        # hand as a nightly stays one.
        for event, ref, package in (
                ("push", "refs/heads/main", NIGHTLY_APP),
                ("push", "refs/heads/release/2.3", RELEASE_APP),
                ("push", "refs/heads/release/2.2-fix", NIGHTLY_APP),
                ("push", "refs/tags/v2.4.0", RELEASE_APP),
                # A release candidate opens the release's profile, as a beta.
                ("push", "refs/tags/v2.4.0-rc.1", RELEASE_APP),
                ("pull_request", "refs/pull/7/merge", NIGHTLY_APP)):
            with self.subTest(ref=ref):
                out = classify(event, ref)
                self.assertEqual(out["android_package"], package)
                self.assertEqual(out["gpgfrontend_build_mode"] == "release",
                                 package == RELEASE_APP)
        manual = classify("workflow_dispatch", "refs/heads/release/2.3",
                          BUILD_MODE_INPUT="nightly")
        self.assertEqual(manual["android_package"], NIGHTLY_APP)
        # And CMake gives the ids product.json names.
        cmake = (ROOT / "src" / "mob" / "CMakeLists.txt").read_text("utf-8")
        for package in (RELEASE_APP, NIGHTLY_APP):
            self.assertIn(f'set(_gf_android_package_name "{package}")', cmake)

    def test_the_ref_shapes_match_the_tooling(self):
        # What CI publishes and what the signing host takes are decided by
        # the same refs.py: a build CI stages is one the host promotes.
        for tag in ("v2.3.0", "v10.0.1", "v0.0.0", "v2.3.0-beta.1",
                    "v2.4.0-alpha.0", "v2.3", "v2.3.0+meta", "nightly",
                    "v2.08.0", "v02.3.0", "v2.3.0.1"):
            with self.subTest(tag=tag):
                published = classify("push", f"refs/tags/{tag}")[
                    "publish_kind"] == "final"
                self.assertEqual(published, refs.is_release_tag(tag))
                self.assertEqual(published,
                                 bool(semver.RELEASE_TAG.match(tag)))
        for tag in ("v2.4.0-rc.1", "v10.0.0-rc.12", "v2.4.1-rc.1",
                    "v2.4.0-rc.01", "v2.4.0-rc", "v2.4.0-rc.1.1"):
            with self.subTest(tag=tag):
                candidate = classify("push", f"refs/tags/{tag}")[
                    "publish_kind"] == "rc"
                self.assertEqual(candidate, refs.is_rc_tag(tag))
                self.assertEqual(candidate, bool(semver.RC_TAG.match(tag)))
                self.assertEqual(candidate,
                                 refs.promotes(f"refs/tags/{tag}"))
        for branch in ("main", "release/2.2", "release/10.11",
                       "release/2.2-fix", "release/2", "release/2.2/x",
                       "mainline", "feature/release/2.2"):
            ref = f"refs/heads/{branch}"
            with self.subTest(ref=ref):
                published = classify("push", ref)["publish_kind"] != "none"
                self.assertEqual(published, refs.publishes_builds(ref))


class CandidateVersionTest(unittest.TestCase):
    """main or release/X.Y pushed at the commit an rc tag names derive the
    candidate's own version: only the tag's run publishes it."""

    def decide(self, ref, version):
        return build_mode.decide("push", ref, version=version,
                                 android=_ANDROID)

    def test_only_the_tag_publishes_a_candidates_version(self):
        for ref, version, kind in (
                ("refs/heads/release/2.3", "2.3.0-rc.2", "none"),
                ("refs/heads/main", "2.3.0-rc.2", "none"),
                ("refs/tags/v2.3.0-rc.2", "2.3.0-rc.2", "rc"),
                ("refs/heads/release/2.3", "2.3.0-rc.2.dev.1+g0123456789ab",
                 "beta"),
                ("refs/heads/main", "2.4.0-alpha.3+g0123456789ab",
                 "nightly-main"),
                ("refs/heads/release/2.2", "2.2.5-beta.1+g0123456789ab",
                 "beta")):
            with self.subTest(ref=ref, version=version):
                out = self.decide(ref, version)
                self.assertEqual(out["publish_kind"], kind)
                self.assertEqual(out["publishes"],
                                 "false" if kind == "none" else "true")
                self.assertEqual(out["play_upload"], out["publishes"])

    def test_the_build_stays_what_its_ref_makes_it(self):
        out = self.decide("refs/heads/release/2.3", "2.3.0-rc.2")
        self.assertEqual(out[build_mode.IDENTITY], "release")
        self.assertEqual(out["android_package"], RELEASE_APP)

    def test_the_candidate_tag_ref(self):
        for version, ref in (("2.3.0-rc.2", "refs/tags/v2.3.0-rc.2"),
                             ("2.3.0-rc.2.dev.1+g0123456789ab", ""),
                             ("2.3.0-rc.2+meta", ""),
                             ("2.3.1-rc.1", ""),
                             ("2.3.0", ""),
                             ("2.3.0-beta.1", "")):
            with self.subTest(version=version):
                self.assertEqual(
                    refs.candidate_tag_ref(semver.Version.parse(version)), ref)


if __name__ == "__main__":
    unittest.main()
