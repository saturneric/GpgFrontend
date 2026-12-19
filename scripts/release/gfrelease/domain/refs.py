# Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
# SPDX-License-Identifier: GPL-3.0-or-later
"""The git refs the release model knows, spelled once.

Four kinds of ref publish builds, and each feeds one channel:

  refs/heads/main          the nightly channel
  refs/heads/release/X.Y   the beta channel of series X.Y
  refs/tags/vX.Y.0-rc.N    a release candidate of series X.Y, before its
                           first release: a prerelease, published as a beta
                           is (semver.RC_TAG)
  refs/tags/vX.Y.Z         a stable release (semver.RELEASE_TAG)

A version that is exactly a release candidate's (X.Y.0-rc.N) is published
from that tag's build only: main or release/X.Y pushed at the tagged commit
derive the same version, and their builds are not published
(candidate_tag_ref).

Nothing else is ever staged, promoted, signed or listed. CI decides which
of its runs publish from these (build_mode.py, `gfrelease ci build-mode`),
and cmake/GitVersion.cmake derives versions from the same branch shape;
scripts/tests/test_build_mode.py holds the two spellings together.
"""

from __future__ import annotations

import re

from .semver import RC_TAG, RELEASE_TAG, Version

HEADS = "refs/heads/"
TAGS = "refs/tags/"
MAIN_BRANCH = "main"
MAIN = HEADS + MAIN_BRANCH

_RELEASE_BRANCH = re.compile(r"release/([0-9]+\.[0-9]+)")
_COMMIT = re.compile(r"[0-9a-f]{40}")


def is_commit(text) -> bool:
    """A full, lower-case commit id."""
    return isinstance(text, str) and _COMMIT.fullmatch(text) is not None


def branch_of(ref: str) -> str:
    """The branch a full ref names, or "" when it is not a branch."""
    return ref[len(HEADS):] if ref.startswith(HEADS) else ""


def tag_of(ref: str) -> str:
    """The tag a full ref names, or "" when it is not a tag."""
    return ref[len(TAGS):] if ref.startswith(TAGS) else ""


def branch_series(branch: str) -> str:
    """"X.Y" for the branch release/X.Y, "" for any other."""
    m = _RELEASE_BRANCH.fullmatch(branch)
    return m.group(1) if m else ""


def release_series(ref: str) -> str:
    """"X.Y" for refs/heads/release/X.Y, "" for any other ref."""
    return branch_series(branch_of(ref))


def release_branch(series: str) -> str:
    """The branch a released series is maintained on."""
    return f"release/{series}"


def publishes_builds(ref: str) -> bool:
    """A branch whose builds are published: main, or a release branch."""
    return ref == MAIN or bool(release_series(ref))


def is_release_tag(tag: str) -> bool:
    return RELEASE_TAG.fullmatch(tag) is not None


def is_rc_tag(tag: str) -> bool:
    """vX.Y.0-rc.N: a release candidate's tag."""
    return RC_TAG.fullmatch(tag) is not None


def rc_series(ref: str) -> str:
    """"X.Y" for refs/tags/vX.Y.0-rc.N, "" for any other ref."""
    m = RC_TAG.fullmatch(tag_of(ref))
    return f"{m.group(1)}.{m.group(2)}" if m else ""


def candidate_tag_ref(version: Version) -> str:
    """The ref of the tag a release candidate's version is published from
    (refs/tags/vX.Y.0-rc.N), or "" when @p version is not exactly one: no
    .dev part and no build metadata (Version.is_release_candidate)."""
    if not version.is_release_candidate or version.build:
        return ""
    return TAGS + f"v{version}"


def promotes(ref: str) -> bool:
    """A ref whose builds the signing host promotes: main, a release branch,
    or a release candidate's tag. A release tag passes through the offline
    stage instead."""
    return publishes_builds(ref) or bool(rc_series(ref))


def release_tag(version: str) -> str:
    """The tag a final version is released as."""
    return f"v{version}"


def release_tag_ref(version: str) -> str:
    """The ref of that tag."""
    return TAGS + release_tag(version)
