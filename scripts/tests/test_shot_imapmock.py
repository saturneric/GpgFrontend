#!/usr/bin/env python3
# Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
# SPDX-License-Identifier: GPL-3.0-or-later
"""scripts/shot/imapmock.py, the local mock IMAP server behind the Mailbox
screenshots: what it lists and serves from resource/shot/mailbox."""

import imaplib
import socketserver
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parent.parent.parent
SHOT = ROOT / "scripts" / "shot"
if str(SHOT) not in sys.path:
    sys.path.insert(0, str(SHOT))

import imapmock  # noqa: E402

MAILBOX = ROOT / "resource" / "shot" / "mailbox"


class MockImapServerTest(unittest.TestCase):
    def setUp(self) -> None:
        self.server = imapmock.MockImapServer(MAILBOX, port=0)
        self.addCleanup(self.server.close)
        host, port = self.server.address.split(":")
        self.imap = imaplib.IMAP4(host, int(port), timeout=5)
        self.addCleanup(self.imap.shutdown)
        self.imap.login("alice@example.com", "demo")

    def test_listens_on_loopback_only(self) -> None:
        self.assertTrue(self.server.address.startswith("127.0.0.1:"))

    def test_lists_every_folder_with_its_special_use(self) -> None:
        status, lines = self.imap.list()
        self.assertEqual(status, "OK")
        text = b"\n".join(lines).decode()
        for name in ("INBOX", "Drafts", "Sent", "Archive", "Trash", "Projects"):
            self.assertIn(f'"{name}"', text)
        self.assertIn("\\Archive", text)
        self.assertIn("\\Trash", text)

    def test_inbox_counts_and_unseen(self) -> None:
        status, data = self.imap.status("INBOX", "(MESSAGES UNSEEN)")
        self.assertEqual(status, "OK")
        self.assertIn(b"MESSAGES 6", data[0])
        self.assertIn(b"UNSEEN 2", data[0])
        status, data = self.imap.select("INBOX", readonly=True)
        self.assertEqual((status, data), ("OK", [b"6"]))

    def test_fetches_flags_and_whole_messages(self) -> None:
        self.imap.select("INBOX")
        status, data = self.imap.uid("FETCH", "1:*", "(FLAGS)")
        self.assertEqual(status, "OK")
        self.assertEqual(len(data), 6)
        self.assertIn(b"\\Flagged", data[0])
        status, data = self.imap.uid("FETCH", "5", "(BODY.PEEK[])")
        self.assertEqual(status, "OK")
        raw = data[0][1]
        self.assertEqual(raw, (MAILBOX / "inbox-05-checklist.eml").read_bytes())

    def test_body_structure_names_the_signed_parts(self) -> None:
        self.imap.select("INBOX")
        status, data = self.imap.uid("FETCH", "5", "(BODYSTRUCTURE)")
        self.assertEqual(status, "OK")
        text = b"".join(p if isinstance(p, bytes) else b"".join(p)
                        for p in data).decode().lower()
        self.assertIn('"signed"', text)
        self.assertIn('"pgp-signature"', text)

    def test_header_fields_are_served_alone(self) -> None:
        self.imap.select("INBOX")
        status, data = self.imap.uid(
            "FETCH", "5", "(BODY.PEEK[HEADER.FIELDS (SUBJECT)])")
        self.assertEqual(status, "OK")
        self.assertEqual(data[0][1].strip(), b"Subject: Release checklist")

    def test_search_by_header(self) -> None:
        self.imap.select("INBOX")
        status, data = self.imap.uid("SEARCH", "HEADER", "Subject", "lunch")
        self.assertEqual((status, data), ("OK", [b"4"]))

    def test_writes_are_answered_but_change_nothing(self) -> None:
        self.imap.select("INBOX")
        status, _ = self.imap.uid("STORE", "4", "+FLAGS", "(\\Seen)")
        self.assertEqual(status, "OK")
        status, data = self.imap.status("INBOX", "(UNSEEN)")
        self.assertIn(b"UNSEEN 2", data[0])

    def test_a_missing_mailbox_is_refused(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            with self.assertRaises(OSError):
                imapmock.MockImapServer(Path(tmp), port=0)


class WildcardFallbackTest(unittest.TestCase):
    """macOS refuses a user a port below 1024 on 127.0.0.1 but not on the
    wildcard address: the mock moves there and still names loopback."""

    def serve(self, fallback: bool) -> imapmock.MockImapServer:
        bind = socketserver.TCPServer.server_bind

        def refuse_loopback(server):
            if server.server_address[0] == "127.0.0.1":
                raise PermissionError(13, "Permission denied")
            bind(server)

        with mock.patch.object(socketserver.TCPServer, "server_bind", refuse_loopback):
            return imapmock.MockImapServer(MAILBOX, port=0, wildcard_fallback=fallback)

    def test_a_refused_loopback_moves_to_the_wildcard_address(self) -> None:
        server = self.serve(True)
        self.addCleanup(server.close)
        host, port = server.address.split(":")
        self.assertEqual(host, "127.0.0.1")
        imap = imaplib.IMAP4(host, int(port), timeout=5)
        self.addCleanup(imap.shutdown)
        self.assertEqual(imap.login("alice@example.com", "demo")[0], "OK")

    def test_without_the_fallback_the_refusal_stands(self) -> None:
        with self.assertRaises(PermissionError):
            self.serve(False)


if __name__ == "__main__":
    unittest.main()
