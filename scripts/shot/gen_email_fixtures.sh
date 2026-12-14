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
# Regenerate the email fixtures used by the screenshot mode, from the demo
# keyring already committed in resource/shot/demo-gnupghome.
#
# Separate from gen_demo_keyring.sh on purpose: that script makes new keys,
# which changes every fingerprint and invalidates every manual screenshot.
# This one only signs with the existing keys, so it can be run on its own.
# The generated files are committed; the pipeline never runs this script.
#
# Every timestamp is pinned to 2025-02-01 12:00 UTC, before the default clock
# (2026-01-15), the same day as the text fixtures:
#
#   signed-release.eml    PGP/MIME (RFC 3156) message from Alice to Bob,
#                         signed by Alice. Alice holds the only secret key in
#                         the built-in database, so she is the one who signs.
#   draft-release.eml     the same message, unsigned: a draft in the editor
#   newsletter.eml        an HTML-only message, for the HTML preview notice
#
# and Alice's demo mailbox in resource/shot/mailbox, which the local IMAP
# stand-in (scripts/shot/imapmock.py) serves to the Mailbox screenshots:
# mailbox.json names the folders and, per folder, its messages (newest last)
# with their flags. The messages are dated January 2026, just before the
# default clock: mail signed by Alice, mail encrypted to her, mail signed by
# a key that is not in the keyring (made here and thrown away), and plain
# and HTML mail.
#
# Usage:  bash scripts/shot/gen_email_fixtures.sh   (needs gpg)
# ---------------------------------------------------------------------------

set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
OUT_DIR="$REPO_ROOT/resource/shot/fixtures"

# Short on purpose: see gen_demo_keyring.sh.
WORK="$(mktemp -d /tmp/gf-mail.XXXXXX)"
H="$WORK/h"
cleanup() {
  gpgconf --homedir "$H" --kill all >/dev/null 2>&1 || true
  rm -rf "$WORK"
}
trap cleanup EXIT
cp -r "$REPO_ROOT/resource/shot/demo-gnupghome" "$H"
chmod 700 "$H"

T_FIXTURE=20250201T120000
DATE='Sat, 01 Feb 2025 12:00:00 +0000'
BOUNDARY='gf-demo-signed'

# CRLF throughout: the signature covers the part exactly as it travels.
crlf() { sed 's/$/\r/'; }

headers() {
  printf 'From: Alice Example <alice@example.com>\n'
  printf 'To: Bob Example <bob@example.com>\n'
  printf 'Subject: The new GpgFrontend release\n'
  printf 'Date: %s\n' "$DATE"
  printf 'Message-ID: <%s@example.com>\n' "$1"
  printf 'MIME-Version: 1.0\n'
}

body() {
  printf 'Hello Bob,\n\n'
  printf 'the new GpgFrontend release is ready. I signed this mail with my\n'
  printf 'key, so you can see that it really comes from me.\n\n'
  printf 'The installers and their signatures are on the download page.\n'
  printf 'Please check them with GpgFrontend before you update.\n\n'
  printf 'Alice\n'
}

# The signed entity: the first part, up to but not including the CRLF that
# comes before the next boundary (RFC 3156, section 5).
{
  printf 'Content-Type: text/plain; charset=utf-8\n'
  printf 'Content-Transfer-Encoding: 7bit\n\n'
  body
} | crlf >"$WORK/part"

gpg --homedir "$H" --batch --yes --quiet --pinentry-mode loopback \
  --passphrase '' --faked-system-time "${T_FIXTURE}!" \
  --local-user alice@example.com --digest-algo SHA256 \
  --armor --detach-sign --output "$WORK/part.asc" "$WORK/part"

{
  headers signed-release-20250201 | crlf
  printf 'Content-Type: multipart/signed; micalg=pgp-sha256;\r\n'
  printf ' protocol="application/pgp-signature"; boundary="%s"\r\n\r\n' \
    "$BOUNDARY"
  printf -- '--%s\r\n' "$BOUNDARY"
  cat "$WORK/part"
  printf '\r\n--%s\r\n' "$BOUNDARY"
  printf 'Content-Type: application/pgp-signature; name="signature.asc"\r\n'
  printf 'Content-Description: OpenPGP digital signature\r\n\r\n'
  crlf <"$WORK/part.asc"
  printf '\r\n--%s--\r\n' "$BOUNDARY"
} >"$OUT_DIR/signed-release.eml"

{
  headers draft-release-20250201
  printf 'Content-Type: text/plain; charset=utf-8\n'
  printf 'Content-Transfer-Encoding: 7bit\n\n'
  body
} | crlf >"$OUT_DIR/draft-release.eml"

{
  printf 'From: GpgFrontend News <news@example.org>\n'
  printf 'To: Bob Example <bob@example.com>\n'
  printf 'Subject: GpgFrontend News for February\n'
  printf 'Date: %s\n' "$DATE"
  printf 'Message-ID: <news-20250201@example.org>\n'
  printf 'MIME-Version: 1.0\n'
  printf 'Content-Type: text/html; charset=utf-8\n'
  printf 'Content-Transfer-Encoding: 7bit\n\n'
  printf '<html><body>\n<h1>GpgFrontend News</h1>\n'
  printf '<p>What is new in GpgFrontend this month.</p>\n'
  printf '<p><a href="https://example.org/news">Read it online</a></p>\n'
  printf '</body></html>\n'
} | crlf >"$OUT_DIR/newsletter.eml"

# ---------------------------------------------------------------------------
# Alice's demo mailbox.
# ---------------------------------------------------------------------------
BOX_DIR="$REPO_ROOT/resource/shot/mailbox"
rm -rf "$BOX_DIR"
mkdir -p "$BOX_DIR"

# A signer nobody has the key of: made for this run only.
gpg --homedir "$H" --batch --quiet --pinentry-mode loopback --passphrase '' \
  --faked-system-time "20251201T090000!" \
  --quick-gen-key 'Dan Mallory <dan@example.net>' ed25519 sign never

# mail_headers ID FROM TO SUBJECT DATE
mail_headers() {
  printf 'From: %s\n' "$2"
  printf 'To: %s\n' "$3"
  printf 'Subject: %s\n' "$4"
  printf 'Date: %s\n' "$5"
  printf 'Message-ID: <%s>\n' "$1"
  printf 'MIME-Version: 1.0\n'
}

# plain_mail FILE ID FROM TO SUBJECT DATE < body
plain_mail() {
  local file="$1"
  shift
  {
    mail_headers "$@"
    printf 'Content-Type: text/plain; charset=utf-8\n'
    printf 'Content-Transfer-Encoding: 7bit\n\n'
    cat
  } | crlf >"$BOX_DIR/$file"
}

# signed_mail FILE SIGNER FAKED-TIME ID FROM TO SUBJECT DATE < body
signed_mail() {
  local file="$1" signer="$2" when="$3"
  shift 3
  {
    printf 'Content-Type: text/plain; charset=utf-8\n'
    printf 'Content-Transfer-Encoding: 7bit\n\n'
    cat
  } | crlf >"$WORK/part"
  gpg --homedir "$H" --batch --yes --quiet --pinentry-mode loopback \
    --passphrase '' --faked-system-time "${when}!" \
    --local-user "$signer" --digest-algo SHA256 \
    --armor --detach-sign --output "$WORK/part.asc" "$WORK/part"
  {
    mail_headers "$@" | crlf
    printf 'Content-Type: multipart/signed; micalg=pgp-sha256;\r\n'
    printf ' protocol="application/pgp-signature"; boundary="%s"\r\n\r\n' \
      "$BOUNDARY"
    printf -- '--%s\r\n' "$BOUNDARY"
    cat "$WORK/part"
    printf '\r\n--%s\r\n' "$BOUNDARY"
    printf 'Content-Type: application/pgp-signature; name="signature.asc"\r\n'
    printf 'Content-Description: OpenPGP digital signature\r\n\r\n'
    crlf <"$WORK/part.asc"
    printf '\r\n--%s--\r\n' "$BOUNDARY"
  } >"$BOX_DIR/$file"
}

# encrypted_mail FILE RECIPIENT FAKED-TIME ID FROM TO SUBJECT DATE < body
encrypted_mail() {
  local file="$1" recipient="$2" when="$3"
  shift 3
  {
    printf 'Content-Type: text/plain; charset=utf-8\n'
    printf 'Content-Transfer-Encoding: 7bit\n\n'
    cat
  } | crlf >"$WORK/part"
  gpg --homedir "$H" --batch --yes --quiet --trust-model always \
    --faked-system-time "${when}!" --recipient "$recipient" \
    --armor --encrypt --output "$WORK/part.asc" "$WORK/part"
  {
    mail_headers "$@" | crlf
    printf 'Content-Type: multipart/encrypted;\r\n'
    printf ' protocol="application/pgp-encrypted"; boundary="gf-demo-encrypted"\r\n\r\n'
    printf -- '--gf-demo-encrypted\r\n'
    printf 'Content-Type: application/pgp-encrypted\r\n'
    printf 'Content-Description: PGP/MIME version identification\r\n\r\n'
    printf 'Version: 1\r\n\r\n'
    printf -- '--gf-demo-encrypted\r\n'
    printf 'Content-Type: application/octet-stream; name="encrypted.asc"\r\n'
    printf 'Content-Description: OpenPGP encrypted message\r\n'
    printf 'Content-Disposition: inline; filename="encrypted.asc"\r\n\r\n'
    crlf <"$WORK/part.asc"
    printf '\r\n--gf-demo-encrypted--\r\n'
  } >"$BOX_DIR/$file"
}

ALICE='Alice Example <alice@example.com>'
BOB='Bob Example <bob@example.com>'
CAROL='Carol Example <carol@example.com>'
TEAM='Project Team <team@example.com>'

printf 'Hi Alice,\n\nthe new GpgFrontend release is out. Thanks for testing it\nso carefully!\n\nBob\n' |
  plain_mail inbox-01-thanks.eml thanks-20260106@example.com "$BOB" "$ALICE" \
    'Re: The new GpgFrontend release' 'Tue, 06 Jan 2026 17:20:00 +0000'

{
  printf '<html><body>\n<h1>GpgFrontend News</h1>\n'
  printf '<p>What is new in GpgFrontend this month.</p>\n'
  printf '<p><a href="https://example.org/news">Read it online</a></p>\n'
  printf '</body></html>\n'
} | {
  {
    mail_headers news-20260108@example.org 'GpgFrontend News <news@example.org>' \
      "$ALICE" 'GpgFrontend News for January' 'Thu, 08 Jan 2026 08:00:00 +0000'
    printf 'Content-Type: text/html; charset=utf-8\n'
    printf 'Content-Transfer-Encoding: 7bit\n\n'
    cat
  } | crlf >"$BOX_DIR/inbox-02-news.eml"
}

printf 'Hello Alice,\n\nwe would like you to speak about OpenPGP at our\nconference in March. Please reply soon.\n\nDan\n' |
  signed_mail inbox-03-conference.eml dan@example.net 20260112T101500 \
    conference-20260112@example.net 'Dan Mallory <dan@example.net>' "$ALICE" \
    'Invitation to speak in March' 'Mon, 12 Jan 2026 10:15:00 +0000'

printf 'Hi Alice,\n\nlunch on Friday at noon? The new place next to the\nstation.\n\nCarol\n' |
  plain_mail inbox-04-lunch.eml lunch-20260113@example.com "$CAROL" "$ALICE" \
    'Lunch on Friday?' 'Tue, 13 Jan 2026 11:05:00 +0000'

printf 'Hello team,\n\nbefore the release, please:\n\n- run the tests on your platform\n- check the installers against their signatures\n- read the release notes once more\n\nAlice\n' |
  signed_mail inbox-05-checklist.eml alice@example.com 20260113T164000 \
    checklist-20260113@example.com "$ALICE" "$TEAM" \
    'Release checklist' 'Tue, 13 Jan 2026 16:40:00 +0000'

printf 'Hi Alice,\n\nhere are the budget figures for the first quarter, as\npromised. Please keep them to yourself for now.\n\nBob\n' |
  encrypted_mail inbox-06-budget.eml alice@example.com 20260114T091200 \
    budget-20260114@example.com "$BOB" "$ALICE" \
    'Budget figures for Q1' 'Wed, 14 Jan 2026 09:12:00 +0000'

printf 'Hello Bob,\n\nthe slides for Thursday are attached to the wiki page.\n\nAlice\n' |
  signed_mail sent-01-slides.eml alice@example.com 20260109T150000 \
    slides-20260109@example.com "$ALICE" "$BOB" \
    'Slides for Thursday' 'Fri, 09 Jan 2026 15:00:00 +0000'

printf 'Hi Carol,\n\nFriday works for me. See you there!\n\nAlice\n' |
  plain_mail sent-02-lunch.eml lunch-reply-20260113@example.com "$ALICE" "$CAROL" \
    'Re: Lunch on Friday?' 'Tue, 13 Jan 2026 12:30:00 +0000'

printf 'Dear Dan,\n\nthank you for the invitation. \n' |
  plain_mail drafts-01-reply.eml conference-reply-20260114@example.com "$ALICE" \
    'Dan Mallory <dan@example.net>' 'Re: Invitation to speak in March' \
    'Wed, 14 Jan 2026 18:00:00 +0000'

printf 'Hi Alice,\n\nthe meeting notes from December are in the shared folder.\n\nBob\n' |
  plain_mail archive-01-notes.eml notes-20251218@example.com "$BOB" "$ALICE" \
    'Meeting notes' 'Thu, 18 Dec 2025 14:00:00 +0000'

printf 'Hi all,\n\nthe 2.3 roadmap is on the wiki. Comments welcome.\n\nCarol\n' |
  plain_mail projects-01-roadmap.eml roadmap-20260105@example.com "$CAROL" "$TEAM" \
    'Roadmap for 2.3' 'Mon, 05 Jan 2026 10:00:00 +0000'

cat >"$BOX_DIR/mailbox.json" <<'JSON'
{
  "schema": 1,
  "account": "alice@example.com",
  "folders": [
    {"name": "INBOX", "messages": [
      {"file": "inbox-01-thanks.eml", "flags": ["\\Seen", "\\Flagged"]},
      {"file": "inbox-02-news.eml", "flags": ["\\Seen"]},
      {"file": "inbox-03-conference.eml", "flags": ["\\Seen"]},
      {"file": "inbox-04-lunch.eml", "flags": []},
      {"file": "inbox-05-checklist.eml", "flags": ["\\Seen"]},
      {"file": "inbox-06-budget.eml", "flags": []}
    ]},
    {"name": "Drafts", "use": "\\Drafts", "messages": [
      {"file": "drafts-01-reply.eml", "flags": ["\\Seen", "\\Draft"]}
    ]},
    {"name": "Sent", "use": "\\Sent", "messages": [
      {"file": "sent-01-slides.eml", "flags": ["\\Seen"]},
      {"file": "sent-02-lunch.eml", "flags": ["\\Seen"]}
    ]},
    {"name": "Archive", "use": "\\Archive", "messages": [
      {"file": "archive-01-notes.eml", "flags": ["\\Seen"]}
    ]},
    {"name": "Trash", "use": "\\Trash", "messages": []},
    {"name": "Projects", "messages": [
      {"file": "projects-01-roadmap.eml", "flags": []}
    ]}
  ]
}
JSON

echo "email fixtures written to $OUT_DIR, mailbox to $BOX_DIR"
