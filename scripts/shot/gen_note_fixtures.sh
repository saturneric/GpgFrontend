#!/usr/bin/env bash
#
# Copyright (C) 2021-2024 Saturneric <eric@bktus.com>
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
# Regenerate the encrypted note used by the screenshot mode, from the demo
# keyring already committed in resource/shot/demo-gnupghome:
#
#   release-plan.textpack.gpg   a TextPack (a zipped TextBundle, as the notes
#                               module saves it) holding a Markdown note,
#                               encrypted to Alice, the one secret key there
#
# Like gen_email_fixtures.sh it makes no keys, so fingerprints stay put. The
# zip's entries carry a fixed time; the encryption is new on every run. The
# generated file is committed; the pipeline never runs this script.
#
# Usage:  bash scripts/shot/gen_note_fixtures.sh   (needs gpg and python3)
# ---------------------------------------------------------------------------

set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
OUT_DIR="$REPO_ROOT/resource/shot/fixtures"

# Short on purpose: see gen_demo_keyring.sh.
WORK="$(mktemp -d /tmp/gf-note.XXXXXX)"
H="$WORK/h"
cleanup() {
  gpgconf --homedir "$H" --kill all >/dev/null 2>&1 || true
  rm -rf "$WORK"
}
trap cleanup EXIT
cp -r "$REPO_ROOT/resource/shot/demo-gnupghome" "$H"
chmod 700 "$H"

# Just before the default clock (2026-01-15).
T_FIXTURE=20260112T090000

cat >"$WORK/text.markdown" <<'EOF'
# Release plan

The **2.3** release goes out on *Thursday*. Everything below stays in this
note: it is encrypted to the release team, so the dates and the open issues
never sit anywhere in plain text.

## Before the release

- [x] Freeze the translations
- [x] Sign the installers with the release key
- [ ] Check the update index on the mirror
- [ ] Write the announcement

## Who does what

| Task | Owner | Due |
| --- | --- | --- |
| Installers | Alice | Tuesday |
| Release notes | Bob | Wednesday |
| Announcement | Carol | Thursday |

> Keep the signing key offline until the installers are final.

## Check a download

```
gpg --verify GpgFrontend-2.3.0.AppImage.sig
```
EOF

cat >"$WORK/info.json" <<'EOF'
{
    "creatorIdentifier": "com.bktus.gpgfrontend",
    "transient": false,
    "type": "net.daringfireball.markdown",
    "version": 2
}
EOF

python3 -I - "$WORK" <<'EOF'
import sys
import zipfile
from pathlib import Path

work = Path(sys.argv[1])
root = "Release plan.textbundle/"
when = (2026, 1, 12, 9, 0, 0)
with zipfile.ZipFile(work / "note.textpack", "w", zipfile.ZIP_DEFLATED) as z:
    z.writestr(zipfile.ZipInfo(root, when), b"")
    for name in ("info.json", "text.markdown"):
        info = zipfile.ZipInfo(root + name, when)
        info.compress_type = zipfile.ZIP_DEFLATED
        z.writestr(info, (work / name).read_bytes())
EOF

gpg --homedir "$H" --batch --yes --quiet --trust-model always \
  --faked-system-time "${T_FIXTURE}!" --recipient alice@example.com \
  --output "$OUT_DIR/release-plan.textpack.gpg" --encrypt "$WORK/note.textpack"
