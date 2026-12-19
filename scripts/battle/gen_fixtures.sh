#!/usr/bin/env bash
#
# Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
#
# This file is part of GpgFrontend.
#
# GpgFrontend is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# GpgFrontend is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with GpgFrontend. If not, see <https://www.gnu.org/licenses/>.
#
# SPDX-License-Identifier: GPL-3.0-or-later
#
# ---------------------------------------------------------------------------
# Regenerate the battle scenarios' own fixtures in resource/shot/fixtures/battle.
#
# The generated files are committed; battle runs never run this script. Key
# material is random, so re-running it changes the fingerprints; nothing
# depends on them. Created 2025-06-01 12:00 UTC, before the pinned clock of
# every run (2026-01-15), in a format both engines read (v4, Ed25519 and
# Curve25519):
#
#   protected-secret.asc  Peggy's key pair, its secret parts protected with
#                         the passphrase below
#   protected-public.asc  her public key alone
#   signed-by-grace.asc   a text Grace clearsigned with her key pair from the
#                         demo Work database; her public key is on the mock
#                         key server and in no database a run starts with
# ---------------------------------------------------------------------------

set -euo pipefail

PASSPHRASE="battle-secret"
UID_PEGGY="Peggy Protected <peggy@example.org>"
CREATED="20250601T120000"

root="$(cd "$(dirname "$0")/../.." && pwd)"
out="$root/resource/shot/fixtures/battle"
home="$(mktemp -d "${TMPDIR:-/tmp}/gfb-gen.XXXXXX")"
trap 'gpgconf --homedir "$home" --kill all >/dev/null 2>&1 || true; rm -rf "$home"' EXIT
chmod 700 "$home"

gpg_() {
  gpg --homedir "$home" --batch --quiet --faked-system-time "$CREATED!" \
    --pinentry-mode loopback --passphrase "$PASSPHRASE" "$@"
}

gpg_ --quick-gen-key "$UID_PEGGY" ed25519 cert,sign never
fpr="$(gpg_ --with-colons --list-keys "$UID_PEGGY" | awk -F: '/^fpr:/ {print $10; exit}')"
gpg_ --quick-add-key "$fpr" cv25519 encr never

mkdir -p "$out"
gpg_ --armor --export-secret-keys "$fpr" >"$out/protected-secret.asc"
gpg_ --armor --export "$fpr" >"$out/protected-public.asc"
echo "Peggy: $fpr"

work="$(mktemp -d "${TMPDIR:-/tmp}/gfb-work.XXXXXX")"
trap 'gpgconf --homedir "$home" --kill all >/dev/null 2>&1 || true
      gpgconf --homedir "$work" --kill all >/dev/null 2>&1 || true
      rm -rf "$home" "$work"' EXIT
cp -R "$root/resource/shot/demo-dbs/work/." "$work"
chmod 700 "$work"
printf 'Signed by Grace, whose key only the key server has.\n' |
  gpg --homedir "$work" --batch --quiet --faked-system-time "$CREATED!" \
    --pinentry-mode loopback --passphrase '' \
    --local-user grace@example.org --clearsign >"$out/signed-by-grace.asc"
echo "Grace's signed text: $out/signed-by-grace.asc"
