#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Check the committed entitlement policies before a macOS build is spent: both
# parse, and neither has quietly regained a hardening exception.
#
# The signing job (.github/workflows/sign-apple.yml) reads these exact files
# from its own sparse checkout of the commit, never from the build artifact,
# so they are the single source of what a signed bundle carries. Drift in one
# direction ships an app missing an entitlement it needs, which is loud. A
# restored exception is not loud at all, and is exactly the kind of thing
# nobody notices for a year -- hence this check.
#
# Usage: scripts/check_entitlements.sh

set -u -o pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(dirname "$HERE")"

# The list of forbidden entitlements and why each is, shared with the checks
# on the signed and the shipped bundle.
python3 "$REPO/scripts/ci/apple/forbidden_entitlements.py" \
  "Developer ID" "$REPO/resource/entitlements/Normal.entitlements" \
  "App Store sandbox" "$REPO/resource/entitlements/Sandbox.entitlements"
