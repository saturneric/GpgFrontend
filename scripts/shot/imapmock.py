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
"""A local stand-in for an IMAP server, for the Mailbox screenshots.

The e-mail module talks plain IMAP only to a loopback host, and always on
the protocol's own port, so this listens on 127.0.0.1:143. It serves Alice's
demo mailbox from ``resource/shot/mailbox`` (``mailbox.json`` names the
folders and their messages) to any login, and never changes it: moves,
flag changes and deletions are answered as done and forgotten, so every
screenshot run sees the same mailbox.

It speaks the part of IMAP4rev1 (RFC 3501) the module uses, with MOVE
(RFC 6851), UIDPLUS, CHILDREN and SPECIAL-USE: LOGIN, CAPABILITY, LIST,
STATUS, SELECT and EXAMINE, FETCH and SEARCH with and without UID, and the
writes above. Each connection has its own selected folder.
"""

from __future__ import annotations

import ipaddress
import json
import re
import socketserver
import sys
import threading
from dataclasses import dataclass, field
from datetime import datetime, timezone
from email.utils import getaddresses, parsedate_to_datetime
from pathlib import Path
from typing import Optional

ADDRESS_ENV = "GF_SCREENSHOT_MAIL_SERVER"
DEFAULT_HOST = "127.0.0.1"
DEFAULT_PORT = 143
CAPABILITIES = "IMAP4rev1 MOVE UIDPLUS CHILDREN SPECIAL-USE"
SEPARATOR = "/"
UID_VALIDITY = 1736900000
FLAGS = r"\Answered \Flagged \Deleted \Seen \Draft"


# --- the messages ------------------------------------------------------------


def split_head(raw: bytes) -> tuple[bytes, bytes]:
    """The header block (with its blank line) and the body of @p raw."""
    at = raw.find(b"\r\n\r\n")
    if at < 0:
        return raw, b""
    return raw[:at + 4], raw[at + 4:]


def header_fields(head: bytes) -> list[tuple[str, str]]:
    """(name, unfolded value) of each field, in order."""
    fields: list[tuple[str, str]] = []
    for line in head.decode("utf-8", "replace").split("\r\n"):
        if not line:
            continue
        if line[0] in " \t" and fields:
            name, value = fields[-1]
            fields[-1] = (name, value + " " + line.strip())
        elif ":" in line:
            name, value = line.split(":", 1)
            fields.append((name.strip(), value.strip()))
    return fields


def field_value(fields: list[tuple[str, str]], name: str) -> Optional[str]:
    for key, value in fields:
        if key.lower() == name.lower():
            return value
    return None


def parse_content_type(value: Optional[str]) -> tuple[str, str, dict[str, str]]:
    """type, subtype and parameters of a Content-Type (or -Disposition)."""
    if not value:
        return "text", "plain", {"charset": "us-ascii"}
    parts = [p.strip() for p in re.split(r';(?=(?:[^"]*"[^"]*")*[^"]*$)', value)]
    kind = parts[0].lower()
    main, _, sub = kind.partition("/")
    params: dict[str, str] = {}
    for part in parts[1:]:
        if "=" in part:
            key, val = part.split("=", 1)
            params[key.strip().lower()] = val.strip().strip('"')
    return main, sub, params


@dataclass
class Part:
    """A MIME entity: its header block, its body, and its children."""
    head: bytes
    body: bytes
    children: list["Part"] = field(default_factory=list)

    @property
    def fields(self) -> list[tuple[str, str]]:
        return header_fields(self.head)

    @property
    def content_type(self) -> tuple[str, str, dict[str, str]]:
        return parse_content_type(field_value(self.fields, "Content-Type"))


def parse_part(raw: bytes) -> Part:
    head, body = split_head(raw)
    part = Part(head, body)
    main, _, params = part.content_type
    boundary = params.get("boundary")
    if main == "multipart" and boundary:
        delimiter = b"--" + boundary.encode()
        # Every delimiter follows a line break; a body may start with one
        # (no preamble), so give it the line break it then lacks.
        pieces = (b"\r\n" + body).split(b"\r\n" + delimiter)
        # The first piece is the preamble.
        for piece in pieces[1:]:
            if piece.startswith(b"--"):
                break
            piece = piece[piece.find(b"\r\n") + 2:] if b"\r\n" in piece else b""
            part.children.append(parse_part(piece))
    return part


def section_of(root: Part, path: list[int]) -> Optional[Part]:
    """The part numbered @p path; part 1 of a single-part message is its
    body."""
    part = root
    for number in path:
        if part.children:
            if not 1 <= number <= len(part.children):
                return None
            part = part.children[number - 1]
        elif number != 1:
            return None
    return part


def quote(text: Optional[str]) -> str:
    if text is None:
        return "NIL"
    return '"' + text.replace("\\", "\\\\").replace('"', '\\"') + '"'


def body_structure(part: Part, extended: bool = True) -> str:
    main, sub, params = part.content_type
    disposition = field_value(part.fields, "Content-Disposition")
    if part.children:
        inner = "".join(body_structure(c, extended) for c in part.children)
        out = f"{inner} {quote(sub)}"
        if extended:
            plist = " ".join(f"{quote(k)} {quote(v)}" for k, v in params.items())
            out += f" ({plist})" if plist else " NIL"
            out += " " + disposition_text(disposition) + " NIL NIL"
        return f"({out})"
    plist = " ".join(f"{quote(k)} {quote(v)}" for k, v in params.items())
    encoding = (field_value(part.fields, "Content-Transfer-Encoding") or "7bit")
    out = (f"{quote(main)} {quote(sub)} {('(' + plist + ')') if plist else 'NIL'} "
           f"{quote(field_value(part.fields, 'Content-ID'))} "
           f"{quote(field_value(part.fields, 'Content-Description'))} "
           f"{quote(encoding.lower())} {len(part.body)}")
    if main == "text":
        out += f" {part.body.count(b'\n')}"
    if extended:
        out += " NIL " + disposition_text(disposition) + " NIL NIL"
    return f"({out})"


def disposition_text(value: Optional[str]) -> str:
    if not value:
        return "NIL"
    kind, _, params = parse_content_type(value)
    plist = " ".join(f"{quote(k)} {quote(v)}" for k, v in params.items())
    return f"({quote(kind)} {('(' + plist + ')') if plist else 'NIL'})"


def address_list(value: Optional[str]) -> str:
    if not value:
        return "NIL"
    entries = []
    for name, address in getaddresses([value]):
        mailbox, _, host = address.partition("@")
        entries.append(f"({quote(name or None)} NIL {quote(mailbox)} {quote(host)})")
    return "(" + "".join(entries) + ")" if entries else "NIL"


@dataclass
class Message:
    uid: int
    raw: bytes
    flags: list[str]

    def __post_init__(self) -> None:
        self.root = parse_part(self.raw)
        self.fields = self.root.fields

    def header(self, name: str) -> Optional[str]:
        return field_value(self.fields, name)

    @property
    def date(self) -> datetime:
        try:
            return parsedate_to_datetime(self.header("Date") or "")
        except (TypeError, ValueError):
            return datetime(2026, 1, 1, tzinfo=timezone.utc)

    def envelope(self) -> str:
        sender = self.header("Sender") or self.header("From")
        reply_to = self.header("Reply-To") or self.header("From")
        return "(" + " ".join([
            quote(self.header("Date")), quote(self.header("Subject")),
            address_list(self.header("From")), address_list(sender),
            address_list(reply_to), address_list(self.header("To")),
            address_list(self.header("Cc")), address_list(self.header("Bcc")),
            quote(self.header("In-Reply-To")), quote(self.header("Message-ID")),
        ]) + ")"


@dataclass
class Folder:
    name: str
    use: str
    messages: list[Message]

    @property
    def uid_next(self) -> int:
        return (self.messages[-1].uid + 1) if self.messages else 1

    def unseen(self) -> int:
        return sum(1 for m in self.messages if "\\Seen" not in m.flags)


def load_mailbox(directory: Path) -> list[Folder]:
    config = json.loads((directory / "mailbox.json").read_text(encoding="utf-8"))
    folders = []
    for entry in config["folders"]:
        messages = [Message(i + 1, (directory / m["file"]).read_bytes(), list(m["flags"]))
                    for i, m in enumerate(entry["messages"])]
        folders.append(Folder(entry["name"], entry.get("use", ""), messages))
    return folders


# --- the protocol --------------------------------------------------------------


TOKEN = re.compile(r'"((?:[^"\\]|\\.)*)"|(\()|(\))|([^\s()"\[]+(?:\[[^\]]*\](?:<[^>]*>)?)?)')


def tokenize(text: str) -> list:
    """Atoms, quoted strings and nested lists; BODY[...]<...> stays one atom."""
    stack: list[list] = [[]]
    for quoted, opening, closing, atom in TOKEN.findall(text):
        if opening:
            stack.append([])
        elif closing:
            if len(stack) > 1:
                done = stack.pop()
                stack[-1].append(done)
        elif atom:
            stack[-1].append(atom)
        else:
            stack[-1].append(re.sub(r"\\(.)", r"\1", quoted))
    return stack[0]


def parse_set(text: str, largest: int) -> list[int]:
    """The numbers in an IMAP sequence set, in the order given."""
    numbers: list[int] = []
    for piece in text.split(","):
        if ":" in piece:
            low, high = piece.split(":", 1)
            a = largest if low == "*" else int(low)
            b = largest if high == "*" else int(high)
            numbers.extend(range(min(a, b), max(a, b) + 1))
        elif piece:
            numbers.append(largest if piece == "*" else int(piece))
    return numbers


FETCH_SECTION = re.compile(r"^(BODY(?:\.PEEK)?)\[([^\]]*)\](?:<(\d+)(?:\.(\d+))?>)?$", re.I)


class Session:
    """One client connection."""

    def __init__(self, folders: list[Folder], log: list[str]) -> None:
        self.folders = folders
        self.log = log
        self.selected: Optional[Folder] = None

    def folder(self, name: str) -> Optional[Folder]:
        for folder in self.folders:
            if folder.name == name or (name.upper() == "INBOX" and folder.name == "INBOX"):
                return folder
        return None

    def handle(self, tag: str, words: list) -> tuple[bytes, bool]:
        """The answer to one command, and whether to close afterwards."""
        verb = str(words[0]).upper() if words else ""
        args = words[1:]
        self.log.append(f"{verb} {' '.join(str(a) for a in args)}".strip())
        if verb == "UID" and args:
            return self.uid_command(tag, str(args[0]).upper(), args[1:]), False
        handler = {
            "CAPABILITY": self.capability, "LOGIN": self.login, "NOOP": self.ok,
            "CHECK": self.ok, "LIST": self.list, "LSUB": self.list,
            "STATUS": self.status, "SELECT": self.select, "EXAMINE": self.select,
            "CLOSE": self.close, "UNSELECT": self.close, "FETCH": self.fetch,
            "SEARCH": self.search, "STORE": self.ok, "COPY": self.ok, "MOVE": self.ok,
            "EXPUNGE": self.ok, "CREATE": self.ok, "DELETE": self.ok, "RENAME": self.ok,
            "SUBSCRIBE": self.ok, "UNSUBSCRIBE": self.ok, "APPEND": self.ok,
        }.get(verb)
        if verb == "LOGOUT":
            return f"* BYE logging out\r\n{tag} OK LOGOUT completed\r\n".encode(), True
        if handler is None:
            return f"{tag} BAD unknown command\r\n".encode(), False
        return handler(tag, verb, args), False

    def ok(self, tag: str, verb: str, args: list) -> bytes:
        return f"{tag} OK {verb} completed\r\n".encode()

    def capability(self, tag: str, verb: str, args: list) -> bytes:
        return f"* CAPABILITY {CAPABILITIES}\r\n{tag} OK CAPABILITY completed\r\n".encode()

    def login(self, tag: str, verb: str, args: list) -> bytes:
        return (f"* CAPABILITY {CAPABILITIES}\r\n"
                f"{tag} OK LOGIN completed\r\n").encode()

    def list(self, tag: str, verb: str, args: list) -> bytes:
        pattern = str(args[1]) if len(args) > 1 else ""
        out = ""
        if pattern == "":
            out += f'* {verb} (\\Noselect) "{SEPARATOR}" ""\r\n'
        else:
            for folder in self.folders:
                attrs = " ".join(a for a in ["\\HasNoChildren", folder.use] if a)
                out += f'* {verb} ({attrs}) "{SEPARATOR}" {quote(folder.name)}\r\n'
        return (out + f"{tag} OK {verb} completed\r\n").encode()

    def status(self, tag: str, verb: str, args: list) -> bytes:
        folder = self.folder(str(args[0])) if args else None
        if folder is None:
            return f"{tag} NO no such mailbox\r\n".encode()
        values = {"MESSAGES": len(folder.messages), "UNSEEN": folder.unseen(),
                  "UIDNEXT": folder.uid_next, "UIDVALIDITY": UID_VALIDITY, "RECENT": 0}
        items = args[1] if len(args) > 1 and isinstance(args[1], list) else []
        answer = " ".join(f"{str(i).upper()} {values.get(str(i).upper(), 0)}" for i in items)
        return f"* STATUS {quote(folder.name)} ({answer})\r\n{tag} OK STATUS completed\r\n".encode()

    def select(self, tag: str, verb: str, args: list) -> bytes:
        folder = self.folder(str(args[0])) if args else None
        if folder is None:
            return f"{tag} NO no such mailbox\r\n".encode()
        self.selected = folder
        mode = "READ-ONLY" if verb == "EXAMINE" else "READ-WRITE"
        return (f"* FLAGS ({FLAGS})\r\n"
                f"* OK [PERMANENTFLAGS ({FLAGS})] flags\r\n"
                f"* {len(folder.messages)} EXISTS\r\n* 0 RECENT\r\n"
                f"* OK [UIDVALIDITY {UID_VALIDITY}] uids valid\r\n"
                f"* OK [UIDNEXT {folder.uid_next}] next uid\r\n"
                f"{tag} OK [{mode}] {verb} completed\r\n").encode()

    def close(self, tag: str, verb: str, args: list) -> bytes:
        self.selected = None
        return self.ok(tag, verb, args)

    def uid_command(self, tag: str, verb: str, args: list) -> bytes:
        if verb == "FETCH":
            return self.fetch(tag, verb, args, by_uid=True)
        if verb == "SEARCH":
            return self.search(tag, verb, args, by_uid=True)
        return f"{tag} OK UID {verb} completed\r\n".encode()

    def messages_for(self, spec: str, by_uid: bool) -> list[tuple[int, Message]]:
        """(sequence number, message) of each message @p spec names."""
        if self.selected is None:
            return []
        messages = self.selected.messages
        if by_uid:
            largest = messages[-1].uid if messages else 0
            wanted = parse_set(spec, largest)
            by = {m.uid: (i + 1, m) for i, m in enumerate(messages)}
            return [by[u] for u in wanted if u in by]
        wanted = parse_set(spec, len(messages))
        return [(n, messages[n - 1]) for n in wanted if 1 <= n <= len(messages)]

    def fetch(self, tag: str, verb: str, args: list, by_uid: bool = False) -> bytes:
        if self.selected is None or len(args) < 2:
            return f"{tag} BAD no folder selected\r\n".encode()
        items = args[1] if isinstance(args[1], list) else [args[1]]
        macros = {
            "ALL": ["FLAGS", "INTERNALDATE", "RFC822.SIZE", "ENVELOPE"],
            "FAST": ["FLAGS", "INTERNALDATE", "RFC822.SIZE"],
            "FULL": ["FLAGS", "INTERNALDATE", "RFC822.SIZE", "ENVELOPE", "BODY"],
        }
        expanded: list[str] = []
        for item in items:
            expanded += macros.get(str(item).upper(), [str(item)])
        if by_uid and not any(e.upper() == "UID" for e in expanded):
            expanded.insert(0, "UID")
        out = bytearray()
        for number, message in self.messages_for(str(args[0]), by_uid):
            out += f"* {number} FETCH (".encode()
            out += b" ".join(self.fetch_item(message, item) for item in expanded)
            out += b")\r\n"
        out += f"{tag} OK FETCH completed\r\n".encode()
        return bytes(out)

    def fetch_item(self, message: Message, item: str) -> bytes:
        upper = item.upper()
        if upper == "UID":
            return f"UID {message.uid}".encode()
        if upper == "FLAGS":
            return f"FLAGS ({' '.join(message.flags)})".encode()
        if upper == "RFC822.SIZE":
            return f"RFC822.SIZE {len(message.raw)}".encode()
        if upper == "INTERNALDATE":
            stamp = message.date.strftime("%d-%b-%Y %H:%M:%S %z")
            return f'INTERNALDATE "{stamp}"'.encode()
        if upper == "ENVELOPE":
            return f"ENVELOPE {message.envelope()}".encode()
        if upper == "BODYSTRUCTURE":
            return f"BODYSTRUCTURE {body_structure(message.root)}".encode()
        if upper == "BODY":
            return f"BODY {body_structure(message.root, extended=False)}".encode()
        if upper == "RFC822":
            return literal("RFC822", message.raw)
        if upper == "RFC822.HEADER":
            return literal("RFC822.HEADER", message.root.head)
        if upper == "RFC822.TEXT":
            return literal("RFC822.TEXT", message.root.body)
        match = FETCH_SECTION.match(item)
        if match:
            section = match.group(2)
            data = section_bytes(message, section)
            origin = match.group(3)
            name = f"BODY[{section.upper() if 'HEADER' in section.upper() else section}]"
            if origin is not None:
                start = int(origin)
                length = int(match.group(4)) if match.group(4) else len(data)
                data = data[start:start + length]
                name += f"<{start}>"
            return literal(name, data)
        return f"{item} NIL".encode()

    def search(self, tag: str, verb: str, args: list, by_uid: bool = False) -> bytes:
        if self.selected is None:
            return f"{tag} BAD no folder selected\r\n".encode()
        keys = list(args)
        if keys and str(keys[0]).upper() == "CHARSET":
            keys = keys[2:]
        hits = []
        for number, message in enumerate(self.selected.messages, start=1):
            rest = list(keys)
            if all_match(message, rest):
                hits.append(message.uid if by_uid else number)
        found = " ".join(str(h) for h in hits)
        return f"* SEARCH{(' ' + found) if found else ''}\r\n{tag} OK SEARCH completed\r\n".encode()


def literal(name: str, data: bytes) -> bytes:
    return f"{name} {{{len(data)}}}\r\n".encode() + data


def section_bytes(message: Message, section: str) -> bytes:
    """The octets of BODY[@p section]."""
    upper = section.upper()
    if upper == "":
        return message.raw
    path: list[int] = []
    rest = upper
    while rest and rest[0].isdigit():
        number, _, rest = rest.partition(".")
        path.append(int(number))
    part = section_of(message.root, path) if path else message.root
    if part is None:
        return b""
    if rest == "":
        return part.body
    if rest == "MIME":
        return part.head
    if rest == "TEXT":
        return part.body
    if rest == "HEADER":
        return part.head
    fields = re.match(r"HEADER\.FIELDS(\.NOT)?\s*\(([^)]*)\)", rest)
    if fields:
        names = {n.lower() for n in fields.group(2).split()}
        keep = []
        for line in unfold_lines(part.head):
            name = line.split(":", 1)[0].strip().lower()
            if (name in names) != bool(fields.group(1)):
                keep.append(line)
        return ("".join(keep) + "\r\n").encode()
    return b""


def unfold_lines(head: bytes) -> list[str]:
    """The header block as one string per field, folding kept."""
    lines: list[str] = []
    for line in head.decode("utf-8", "replace").split("\r\n"):
        if not line:
            continue
        if line[0] in " \t" and lines:
            lines[-1] += line + "\r\n"
        else:
            lines.append(line + "\r\n")
    return lines


def all_match(message: Message, keys: list) -> bool:
    while keys:
        if not one_match(message, keys):
            return False
    return True


def one_match(message: Message, keys: list) -> bool:
    """Whether @p message matches the next search key; consumes it."""
    key = keys.pop(0)
    if isinstance(key, list):
        return all_match(message, list(key))
    upper = str(key).upper()
    text = lambda name: (message.header(name) or "").lower()
    if upper in ("ALL", "UNDELETED", "UNDRAFT", "OLD", "NEW", "RECENT"):
        return True
    if upper in ("SEEN", "FLAGGED", "DRAFT", "ANSWERED", "DELETED"):
        return "\\" + upper.capitalize() in message.flags
    if upper in ("UNSEEN", "UNFLAGGED", "UNANSWERED"):
        return "\\" + upper[2:].capitalize() not in message.flags
    if upper == "NOT":
        return not one_match(message, keys)
    if upper == "OR":
        first = one_match(message, keys)
        second = one_match(message, keys)
        return first or second
    if upper == "HEADER":
        name, value = str(keys.pop(0)), str(keys.pop(0)).lower()
        return value in text(name)
    if upper in ("FROM", "TO", "CC", "BCC", "SUBJECT"):
        return str(keys.pop(0)).lower() in text(upper.capitalize())
    if upper in ("BODY", "TEXT"):
        return str(keys.pop(0)).lower().encode() in message.raw.lower()
    if upper in ("LARGER", "SMALLER"):
        size = int(keys.pop(0))
        return len(message.raw) > size if upper == "LARGER" else len(message.raw) < size
    if upper in ("SENTSINCE", "SENTBEFORE", "SINCE", "BEFORE", "ON", "SENTON",
                 "KEYWORD", "UNKEYWORD"):
        keys.pop(0)
        return True
    return True


# --- the server ----------------------------------------------------------------


COMMAND = re.compile(rb"^(\S+) (.*)$")
LITERAL = re.compile(rb"\{(\d+)\+?\}$")


class MockImapServer:
    """Serves Alice's demo mailbox until closed. Raises OSError when the
    address is taken or not allowed.

    macOS lets a user listen below port 1024 only on the wildcard address:
    there, a refused loopback address is retried on it, and anyone but the
    machine itself is hung up on. The address named to the app stays the
    loopback one."""

    def __init__(self, directory: Path, host: str = DEFAULT_HOST,
                 port: int = DEFAULT_PORT, wildcard_fallback: Optional[bool] = None
                 ) -> None:
        self.folders = load_mailbox(Path(directory))
        self.commands: list[str] = []
        self._closed = False
        self._host = host
        server = self

        class Handler(socketserver.StreamRequestHandler):
            def handle(self) -> None:
                if not ipaddress.ip_address(self.client_address[0]).is_loopback:
                    return
                session = Session(server.folders, server.commands)
                self.wfile.write(f"* OK [CAPABILITY {CAPABILITIES}] "
                                 "GpgFrontend demo mail ready\r\n".encode())
                while True:
                    line = self.rfile.readline()
                    if not line:
                        return
                    # A literal in a command: its octets follow the line.
                    while (m := LITERAL.search(line.rstrip(b"\r\n"))) is not None:
                        size = int(m.group(1))
                        if not m.group(0).endswith(b"+}"):
                            self.wfile.write(b"+ go ahead\r\n")
                        data = self.rfile.read(size)
                        line = (line.rstrip(b"\r\n")[:m.start()]
                                + b'"' + data.replace(b'"', b'\\"') + b'"'
                                + self.rfile.readline())
                    match = COMMAND.match(line.rstrip(b"\r\n"))
                    if match is None:
                        self.wfile.write(b"* BAD empty command\r\n")
                        continue
                    tag = match.group(1).decode("ascii", "replace")
                    words = tokenize(match.group(2).decode("utf-8", "replace"))
                    answer, done = session.handle(tag, words)
                    self.wfile.write(answer)
                    if done:
                        return

        class Server(socketserver.ThreadingTCPServer):
            allow_reuse_address = True
            daemon_threads = True

        if wildcard_fallback is None:
            wildcard_fallback = sys.platform == "darwin"
        try:
            self._server = Server((host, port), Handler)
        except PermissionError:
            if not (wildcard_fallback and ipaddress.ip_address(host).is_loopback):
                raise
            self._server = Server(("0.0.0.0", port), Handler)
        self._thread = threading.Thread(target=self._server.serve_forever,
                                        kwargs={"poll_interval": 0.05}, daemon=True)
        self._thread.start()

    @property
    def address(self) -> str:
        port = self._server.server_address[1]
        return f"{self._host}:{port}"

    def close(self) -> None:
        """Stop serving; closing again does nothing."""
        if self._closed:
            return
        self._closed = True
        self._server.shutdown()
        self._server.server_close()
