#!/bin/bash
# Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Installs gfpipe, which the release tooling signs and verifies OpenPGP
# with, into a folder:
#
#   scripts/release/install_gfpipe.sh <folder>
#
# From its release (https://github.com/saturneric/gfpipe/releases), pinned
# here: nothing is unpacked, let alone run, before its checksum matches. For
# another version, change VERSION and the checksums (the release's
# SHA256SUMS.txt). CI and the signing host's image install it with this too.
#
# Runs on Linux and in MSYS2 on Windows. GFPIPE_RELEASE_URL: where to
# download from instead; the checksums stay the ones below.

set -euo pipefail

VERSION=2.3.0
URL="${GFPIPE_RELEASE_URL:-https://github.com/saturneric/gfpipe/releases/download/v$VERSION}"

if [ $# -ne 1 ]; then
  echo "usage: $0 <folder>" >&2
  exit 2
fi

PROGRAM=gfpipe
case "$(uname -s)-$(uname -m)" in
  Linux-x86_64)
    ARCHIVE=gfpipe-linux-x86_64.tar.gz
    SHA256=bb81fee03f3b598469555ef06ab21a6658781fc7e645b9927d5457b778516d60
    ;;
  Linux-aarch64)
    ARCHIVE=gfpipe-linux-arm64.tar.gz
    SHA256=2e92eafa29f2bdf77266c8100f03a7d922b3e9ad77d308b748bf40d3f3dce855
    ;;
  *_NT-*-x86_64)  # MSYS2: named after the environment (MSYS, UCRT64, ...)
    PROGRAM=gfpipe.exe
    ARCHIVE=gfpipe-windows-x86_64.zip
    SHA256=5a612c81c8f9f9fd8ad02ee91cf07d8198f366457e6dd272f35cd879835722b0
    ;;
  *)
    echo "no gfpipe pinned for $(uname -s) $(uname -m)" >&2
    exit 1
    ;;
esac

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

curl -fsSL --retry 3 -o "$TMP/$ARCHIVE" "$URL/$ARCHIVE"
if ! echo "$SHA256  $TMP/$ARCHIVE" | sha256sum -c --quiet -; then
  echo "$ARCHIVE is not the pinned gfpipe $VERSION" >&2
  exit 1
fi

case "$ARCHIVE" in
  *.zip) unzip -q "$TMP/$ARCHIVE" -d "$TMP" ;;
  *) tar -xzf "$TMP/$ARCHIVE" -C "$TMP" --no-same-owner ;;
esac

# The archive holds one folder, named after it. Run once before it is
# installed: a gfpipe that does not start here never gets on PATH.
BINARY="$TMP/${ARCHIVE%%.*}/$PROGRAM"
"$BINARY" version

mkdir -p "$1"
install -m 755 "$BINARY" "$1/$PROGRAM"
echo "installed gfpipe $VERSION in $1"
