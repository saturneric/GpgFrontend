#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
#
# The m_notes editor page (modules/src/m_notes/web/) is a unit of its own:
# build, test, check and update are its npm scripts (see its package.json).
# This installs the packages its package-lock.json pins, then runs one of
# them. dist/ is committed: building the application never needs Node.
#
#   scripts/build_note_editor.sh            rebuild dist/ and the notices, run the tests
#   scripts/build_note_editor.sh --check    prove dist/ and the notices are what the
#                                           sources build to; change nothing
set -euo pipefail
cd "$(cd "$(dirname "$0")/.." && pwd)/modules/src/m_notes/web"

npm ci --no-audit --no-fund --silent
if [[ "${1:-}" == "--check" ]]; then
  npm run --silent check
else
  npm run --silent build
  npm test --silent
  echo "built $(wc -c < dist/editor.js) bytes of editor.js"
fi
