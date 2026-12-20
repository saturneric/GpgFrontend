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
"""Runs the screenshot mode once, in an isolated throwaway environment.

The one implementation of the binary's contract, shared by every caller: the
CI set renderer (scripts/ci/shot/render_set.py) and the user manual's
pipeline, which imports this from its GpgFrontend clone. It knows the command
line, the exit codes, the environment a render must not inherit, where the
temporary profile is made and what a well formed render record looks like.
What to render, and what to do with the result, is the caller's business.

Each run gets one fixed directory, emptied first: the application shows paths
under it, so its name must be the same every time. Runs therefore go one at a
time, and two callers must not share a work root.

Stdlib only; Pillow is imported only to check a capture's pixel size.
"""

from __future__ import annotations

import json
import os
import shutil
import signal
import subprocess
import sys
import time
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any, Optional

import hkpmock
import imapmock

# The binary's exit codes (src/shot/ScreenshotOptions.h).
EXIT_REASONS = {
    2: "usage-or-precondition",
    3: "timeout",
    4: "output-unwritable",
    5: "unexpected-modal",
    6: "environment-gate",
    7: "check-failed",  # battle runs only
}
CAPTURE_MODES = ("window", "dialog", "composite")
# Added to a run's own --timeout before the runner kills the binary.
TIMEOUT_MARGIN_S = 60
LIST_TIMEOUT_S = 300
# How long a killed run's output pipes are still read before giving up on them.
KILL_GRACE_S = 10
XVFB_SCREEN = "-screen 0 3200x2000x24"
# Must not leak from the parent environment into a render.
SCRUB_ENV = (
    "GNUPGHOME", "QT_SCALE_FACTOR", "QT_SCREEN_SCALE_FACTORS", "QT_AUTO_SCREEN_SCALE_FACTOR",
    "QT_SCALE_FACTOR_ROUNDING_POLICY", "QT_ENABLE_HIGHDPI_SCALING", "QT_FONT_DPI",
    "QT_QPA_PLATFORM", "QT_STYLE_OVERRIDE", "QT_QPA_PLATFORMTHEME",
)
# Where GpgFrontend creates a temporary profile's tree (core/profile).
SESSION_STORAGE_ENV = "GF_PROFILE_PACKAGE_STORAGE_DIR"
# 1: run without xvfb-run on Linux (fake binaries in tests).
NO_XVFB_ENV = "GF_SHOTS_NO_XVFB"

# Unix socket paths are limited to 108 bytes on Linux and 104 on macOS, and
# gpg-agent puts S.gpg-agent.browser inside each demo homedir. The temporary
# profile, gf-tmp-<16 hex>, is made in the session base on Linux and in the
# temporary folder (TMPDIR, in the work dir) elsewhere: the core reads
# GF_PROFILE_PACKAGE_STORAGE_DIR only for memory-backed storage. Its deepest
# homedir is an extra database in dbs/<name>.
SOCKET_LIMIT = 103 if sys.platform == "darwin" else 107
SESSION_SOCKET_TAIL = "/gf-tmp-0123456789abcdef/dbs/work/S.gpg-agent.browser"
# The memory-backed session base, used on Linux.
SHM_DIR = Path("/dev/shm")
# TMPDIR / TEMP below a work dir, see subprocess_env().
TEMP_SUBDIR = "t"


class UsageError(Exception):
    """Something the caller passed or the host lacks; nothing was rendered."""


@dataclass(frozen=True)
class Request:
    """One invocation. @p scenario None runs the environment probe
    (--screenshot-env) with the same look, so the two are comparable."""

    scenario: Optional[str]
    locale: str = "en_US"
    theme: str = "light"
    fonts: tuple[str, ...] = ("Noto Sans", "Noto Sans CJK SC")
    clock: str = "2026-01-15T10:00:00Z"
    timeout_ms: int = 30000
    size: Optional[str] = None  # logical WxH; None for the scenario's own
    caption: Optional[str] = None  # windows11 | macos | gnome; None: the host's

    @property
    def probe(self) -> bool:
        return self.scenario is None


@dataclass
class Attempt:
    """What one invocation left behind. @p png and @p json are the copies in
    the caller's destination, when it asked for them and they were written."""

    command: list[str]
    code: Optional[int]  # None: killed by the runner, or never started
    stderr: str = ""
    launch_error: str = ""
    record: Optional[dict[str, Any]] = None
    record_error: str = ""
    png: Optional[Path] = None
    json: Optional[Path] = None


def parse_size(text: str) -> tuple[int, int]:
    w, _, h = text.partition("x")
    if not (w.isdigit() and h.isdigit()) or int(w) <= 0 or int(h) <= 0:
        raise UsageError(f"not a WxH size: {text!r}")
    return int(w), int(h)


def resolve_binary(path: Path) -> Path:
    """The executable inside what CI unpacks: a macOS bundle, the Windows
    portable folder, an extracted AppImage; or the executable itself."""
    path = Path(path)
    if path.is_dir():
        for candidate in (path / "Contents" / "MacOS" / "GpgFrontend",
                          path / "bin" / "GpgFrontend.exe",
                          path / "AppRun"):
            if candidate.is_file():
                return candidate
        raise UsageError(f"no GpgFrontend executable inside {path}")
    if not path.is_file():
        raise UsageError(f"binary not found: {path}")
    return path


def default_work_root() -> Path:
    """Fixed and free of the user's name: the application shows paths under
    it (on Windows the temporary profile lives under TEMP, which points in
    here). Short, for the gpg-agent socket."""
    if os.name == "nt":
        return Path((os.environ.get("SystemDrive") or "C:") + "\\") / "gf-shot"
    return Path(f"/tmp/gf-shot-{os.getuid()}")


def xvfb_prefix() -> list[str]:
    """xvfb-run on Linux, whichever look is rendered; nothing elsewhere."""
    if os.environ.get(NO_XVFB_ENV) == "1" or not sys.platform.startswith("linux"):
        return []
    return ["xvfb-run", "-a", "-s", XVFB_SCREEN]


def check_owned_dir(path: Path) -> None:
    """Refuse a directory someone else could have planted."""
    if path.is_symlink():
        raise UsageError(f"{path} is a symlink; refusing to use it")
    if os.name != "nt" and path.exists() and os.lstat(path).st_uid != os.getuid():
        raise UsageError(f"{path} is not owned by this user; refusing to use it")


def check_socket_budget(base: Path, tail: str = SESSION_SOCKET_TAIL) -> None:
    if os.name == "nt":
        return
    if len(str(base)) + len(tail) > SOCKET_LIMIT:
        raise UsageError(
            f"{base} is too long: the gpg-agent socket path would exceed {SOCKET_LIMIT} bytes. "
            "Use a shorter work root.")


# On Windows a file still open cannot be removed, and WebView2's helper
# processes can hold their profile in the work folder for a moment after the
# application exited: still writing there, they make a folder "not empty"
# (WinError 145) between the removal of its files and of itself.
REMOVE_WAIT_S = 20.0


def remove_tree(path: Path, wait_s: float = REMOVE_WAIT_S) -> None:
    """Remove @p path, trying again for up to @p wait_s while a file in it is
    in use or still being written."""
    deadline = time.monotonic() + wait_s
    while path.exists():
        try:
            shutil.rmtree(path)
        except OSError:
            if time.monotonic() >= deadline:
                raise
            time.sleep(0.25)


def fresh_dir(path: Path) -> Path:
    """@p path, emptied and made private."""
    check_owned_dir(path)
    remove_tree(path)
    path.mkdir(parents=True, mode=0o700)
    return path


def parse_scenario_list(text: str) -> dict[str, dict[str, str]]:
    """`--screenshot-list`: name, default size and capture mode per line."""
    scenarios = {}
    for line in text.splitlines():
        parts = line.strip().split("\t")
        if len(parts) == 3:
            scenarios[parts[0]] = {"size": parts[1], "capture_mode": parts[2]}
    return scenarios


def command(binary: Path, repo: Path, request: Request, out: Path,
            xvfb: list[str]) -> list[str]:
    mode = ["--screenshot-env"] if request.probe else ["--screenshot", request.scenario or ""]
    shot = Path(repo) / "resource" / "shot"
    return [
        *xvfb, str(binary), "--temp-profile", *mode,
        "--locale", request.locale,
        "--theme", request.theme,
        "--font-family", ",".join(request.fonts),
        *(["--size", request.size] if request.size else []),
        *(["--caption", request.caption] if request.caption else []),
        "--clock", request.clock,
        "--demo-gnupghome", str(shot / "demo-gnupghome"),
        "--fixtures", str(shot / "fixtures"),
        "--out", str(out),
        "--timeout", str(request.timeout_ms),
    ]


def end_process_group(proc: subprocess.Popen) -> None:
    """Kill @p proc and every process it started: its group outside
    Windows, its process tree (taskkill /T) on Windows."""
    if os.name == "nt":
        try:
            subprocess.run(["taskkill", "/T", "/F", "/PID", str(proc.pid)],
                           capture_output=True, timeout=KILL_GRACE_S, check=False)
        except (OSError, subprocess.TimeoutExpired):
            pass
    else:
        try:
            os.killpg(proc.pid, signal.SIGKILL)
        except OSError:
            pass
    proc.kill()


def gnupg_homedirs(work: Path) -> list[Path]:
    """Every GnuPG home a run left under @p work: the demo homedirs and the
    key databases, each with its own agent."""
    homes = {p.parent for pattern in ("S.gpg-agent", "private-keys-v1.d")
             for p in work.rglob(pattern)}
    return sorted(homes)


def stop_gnupg_agents(work: Path) -> None:
    """Stop the agents a run started in @p work. A killed run never stopped
    them, and they kept the next run's homedirs busy."""
    gpgconf = shutil.which("gpgconf")
    if gpgconf is None or not work.is_dir():
        return
    for home in gnupg_homedirs(work):
        try:
            subprocess.run([gpgconf, "--homedir", str(home), "--kill", "all"],
                           capture_output=True, timeout=KILL_GRACE_S, check=False)
        except (OSError, subprocess.TimeoutExpired):
            pass


def run_process(cmd: list[str], env: dict[str, str],
                timeout: float) -> subprocess.CompletedProcess:
    """subprocess.run(capture_output=True), except that a timeout or an
    interrupt ends the binary's whole process group, not the direct child
    alone.

    On Linux the direct child is xvfb-run, a shell script. Killed alone, it
    left Xvfb and the application running in the fixed work dir and session
    base that the next run empties and reuses. On Windows the binary gets a
    process group of its own and its whole tree is killed.
    """
    group = ({"creationflags": subprocess.CREATE_NEW_PROCESS_GROUP}
             if os.name == "nt" else {"start_new_session": True})
    with subprocess.Popen(cmd, env=env, stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE, **group) as proc:
        try:
            stdout, stderr = proc.communicate(timeout=timeout)
        except subprocess.TimeoutExpired as exc:
            end_process_group(proc)
            try:
                exc.stdout, exc.stderr = proc.communicate(timeout=KILL_GRACE_S)
            except subprocess.TimeoutExpired:
                pass  # a process outside the group holds the pipes
            raise
        except BaseException:
            end_process_group(proc)
            raise
    return subprocess.CompletedProcess(cmd, proc.returncode, stdout, stderr)


def subprocess_env(base: dict[str, str], work: Path, session: Optional[Path],
                   keyserver: Optional[str],
                   mail_server: Optional[str] = None) -> dict[str, str]:
    """@p base without what must not leak, with every per-user location
    pointed into @p work."""
    env = {k: v for k, v in base.items() if k not in SCRUB_ENV}
    env["TZ"] = "UTC"
    if os.name == "nt":
        layout = {"LOCALAPPDATA": "la", "APPDATA": "ra", "TEMP": TEMP_SUBDIR,
                  "TMP": TEMP_SUBDIR, "USERPROFILE": "alice"}
    else:
        layout = {"HOME": "alice", "XDG_DATA_HOME": "d", "XDG_CONFIG_HOME": "c",
                  "XDG_STATE_HOME": "s", "XDG_CACHE_HOME": "k", "TMPDIR": TEMP_SUBDIR}
    for var, sub in layout.items():
        path = work / sub
        path.mkdir(exist_ok=True)
        env[var] = str(path)
    if sys.platform == "darwin":
        # macOS finds the user's Library, and the application's data in it,
        # from the account, not from HOME: without this, every run shared the
        # real one, and a lasting profile was the user's own.
        env["CFFIXED_USER_HOME"] = env["HOME"]
    if session is not None:
        env[SESSION_STORAGE_ENV] = str(session)
    if keyserver is not None:
        env[hkpmock.PROXY_ENV] = keyserver
    if mail_server is not None:
        env[imapmock.ADDRESS_ENV] = mail_server
    return env


def env_of(record: Optional[dict[str, Any]]) -> Optional[dict[str, Any]]:
    """The environment record inside what a run wrote: a render's record
    and a failed probe's carry it under "env"; a probe that passed writes
    it as the whole record."""
    if not isinstance(record, dict):
        return None
    return record["env"] if isinstance(record.get("env"), dict) else record


def failure_of(code: Optional[int], stderr: str, record: Optional[dict[str, Any]],
               probe: bool = False) -> tuple[str, str]:
    """Why a run that did not exit 0 failed: its exit code, the error and
    gate failures its record names, else the tail of its stderr. @p probe is
    kept for callers that name it; both record shapes are read either way."""
    if code is None:
        return "timeout", (stderr.strip()[-400:] or "the binary did not exit; killed by the runner")
    reason = EXIT_REASONS.get(code, f"exit-{code}")
    detail = ""
    if isinstance(record, dict):
        err = record.get("error") or {}
        if isinstance(err, dict) and err.get("reason"):
            detail = str(err["reason"]) + (f" ({err['detail']})" if err.get("detail") else "")
        env = env_of(record)
        if isinstance(env, dict) and env.get("gate_failures"):
            detail += " gates: " + ",".join(map(str, env["gate_failures"]))
    return reason, (detail or stderr.strip()[-400:]).strip()


def check_geometry(geometry: dict[str, Any], png: Path,
                   size: Optional[tuple[int, int]] = None) -> str:
    """Whether a render record is well formed and matches its PNG; empty
    when it is, else the problem.

    With @p size (logical, as requested), the captured window must also be
    exactly that size, so a window resized after the binary's own check is
    not taken for a good render.
    """
    from PIL import Image

    if geometry.get("schema") != 1:
        return f"unsupported geometry schema {geometry.get('schema')!r}"
    if geometry.get("error"):
        return f"record carries an error: {geometry['error']}"
    if geometry.get("capture_mode") not in CAPTURE_MODES:
        return f"unknown capture_mode {geometry.get('capture_mode')!r}"
    if geometry.get("dpr") != 2:
        return f"dpr-mismatch: expected 2, got {geometry.get('dpr')!r}"
    if not Path(png).exists():
        return f"{Path(png).name} was not written"
    with Image.open(png) as img:
        actual = list(img.size)
    if list(geometry.get("image_size") or []) != actual:
        return f"image_size {geometry.get('image_size')} does not match the PNG {actual}"
    if not isinstance(geometry.get("widgets"), dict) or not isinstance(geometry.get("missing", []), list):
        return "widgets/missing malformed"
    if size is not None:
        expected = [size[0] * 2, size[1] * 2]
        window = next((layer for layer in geometry.get("layers") or []
                       if isinstance(layer, dict) and layer.get("name") == "window"), None)
        rect = window.get("rect") if window else None
        if not isinstance(rect, list) or len(rect) != 4:
            return "no window layer to check the size against"
        if list(rect[2:]) != expected:
            return (f"size-mismatch: window captured at {rect[2]}x{rect[3]}, "
                    f"expected {expected[0]}x{expected[1]}")
    return ""


class Runner:
    """Runs @p binary with the demo data of the GpgFrontend checkout @p repo.

    Starts the mock key server on first use, when the checkout has its keys;
    close() (or leaving a with block) stops it.
    """

    def __init__(self, binary: Path, repo: Path, work_root: Optional[Path] = None,
                 xvfb: Optional[list[str]] = None, keep_work: bool = False) -> None:
        self.binary = resolve_binary(binary)
        self.repo = Path(repo)
        self.work_root = Path(work_root) if work_root else default_work_root()
        self.xvfb = xvfb_prefix() if xvfb is None else list(xvfb)
        if self.xvfb and not shutil.which(self.xvfb[0]):
            raise UsageError(f"{self.xvfb[0]} not found; it is needed on Linux")
        self.keep_work = keep_work
        self._key_server: Optional[hkpmock.MockKeyServer] = None
        self._mail_server: Optional[imapmock.MockImapServer] = None
        self._mail_server_tried = False

    def __enter__(self) -> "Runner":
        return self

    def __exit__(self, *exc: object) -> None:
        self.close()

    def close(self) -> None:
        if self._key_server is not None:
            self._key_server.close()
            self._key_server = None
        if self._mail_server is not None:
            self._mail_server.close()
            self._mail_server = None

    def key_server(self) -> Optional[hkpmock.MockKeyServer]:
        """The local mock key server; None without demo keys."""
        directory = self.repo / "resource" / "shot" / "keyserver"
        if self._key_server is None and (directory / "listing.colons").is_file():
            self._key_server = hkpmock.MockKeyServer(directory)
        return self._key_server

    def mail_server(self) -> Optional[imapmock.MockImapServer]:
        """The local mock IMAP server on 127.0.0.1:143; None without the demo
        mailbox, or when the port cannot be had (the Mailbox scenarios then
        fail and say so)."""
        directory = self.repo / "resource" / "shot" / "mailbox"
        if not self._mail_server_tried and (directory / "mailbox.json").is_file():
            self._mail_server_tried = True
            try:
                self._mail_server = imapmock.MockImapServer(directory)
            except OSError as exc:
                print(f"warning: no mock mail server on "
                      f"{imapmock.DEFAULT_HOST}:{imapmock.DEFAULT_PORT}: {exc}",
                      file=sys.stderr)
        return self._mail_server

    def prepare_root(self) -> None:
        root = self.work_root
        root.mkdir(parents=True, exist_ok=True, mode=0o700)
        check_owned_dir(root)
        check_socket_budget(root / "run" / TEMP_SUBDIR)

    def new_workdir(self) -> Path:
        self.prepare_root()
        return fresh_dir(self.work_root / "run")

    def session_base(self) -> Optional[Path]:
        """The memory-backed folder the temporary profile is made in on
        Linux, emptied first; None elsewhere.

        The profile has the same name on every run, so it must land in a
        folder the runner owns and empties: a session a crash left in the
        application's default folder could not be found again and would
        stand in the next run's way. Without memory-backed storage (macOS,
        Windows, a Linux without /dev/shm) the core makes the session in the
        temporary folder, which already points into the throwaway work dir.
        """
        if not sys.platform.startswith("linux") or not SHM_DIR.is_dir():
            return None
        base = SHM_DIR / f"gf-shot-{os.getuid()}"
        check_socket_budget(base)
        return fresh_dir(base)

    def subprocess_env(self, work: Path) -> dict[str, str]:
        server = self.key_server()
        mail = self.mail_server()
        return subprocess_env(dict(os.environ), work, self.session_base(),
                              server.address if server is not None else None,
                              mail.address if mail is not None else None)

    def command(self, request: Request, out: Path) -> list[str]:
        return command(self.binary, self.repo, request, out, self.xvfb)

    def _cleanup(self, work: Path) -> None:
        # Even when the work dir is kept: an agent left running would hold
        # its homedir for the next run.
        stop_gnupg_agents(work)
        if not self.keep_work:
            shutil.rmtree(work, ignore_errors=True)

    def list_scenarios(self) -> dict[str, dict[str, str]]:
        work = self.new_workdir()
        try:
            proc = run_process([*self.xvfb, str(self.binary), "--screenshot-list"],
                               self.subprocess_env(work), LIST_TIMEOUT_S)
        except (OSError, subprocess.TimeoutExpired) as exc:
            raise UsageError(f"--screenshot-list did not run: {exc}") from exc
        finally:
            self._cleanup(work)
        if proc.returncode != 0:
            raise UsageError(f"--screenshot-list exited {proc.returncode}: "
                             f"{proc.stderr.decode('utf-8', 'replace').strip()[-600:]}")
        scenarios = parse_scenario_list(proc.stdout.decode("utf-8", "replace"))
        if not scenarios:
            raise UsageError("--screenshot-list listed nothing")
        return scenarios

    def run(self, request: Request, dest_dir: Optional[Path], stem: str) -> Attempt:
        """One invocation. Whatever PNG and JSON it wrote are copied to
        @p dest_dir as <stem>.png / <stem>.json, success or not."""
        work = self.new_workdir()
        try:
            out_dir = work / "o"
            out_dir.mkdir()
            out = out_dir / (f"{stem}.json" if request.probe else f"{stem}.png")
            json_path = out.with_suffix(".json")
            cmd = self.command(request, out)
            attempt = Attempt(cmd, None)
            try:
                proc = run_process(cmd, self.subprocess_env(work),
                                   request.timeout_ms / 1000 + TIMEOUT_MARGIN_S)
                attempt.code = proc.returncode
                attempt.stderr = proc.stderr.decode("utf-8", "replace")
            except subprocess.TimeoutExpired as exc:
                attempt.stderr = (exc.stderr or b"").decode("utf-8", "replace") \
                    if isinstance(exc.stderr, bytes) else ""
                attempt.stderr += "\nthe binary did not exit; killed by the runner"
            except OSError as exc:
                attempt.launch_error = str(exc)
                return attempt
            if json_path.exists():
                try:
                    attempt.record = json.loads(json_path.read_bytes().decode("utf-8"))
                except (ValueError, UnicodeDecodeError) as exc:
                    attempt.record_error = str(exc)
            if dest_dir is not None:
                dest_dir.mkdir(parents=True, exist_ok=True)
                if not request.probe and out.exists():
                    attempt.png = dest_dir / out.name
                    shutil.copyfile(out, attempt.png)
                if json_path.exists():
                    attempt.json = dest_dir / json_path.name
                    shutil.copyfile(json_path, attempt.json)
            return attempt
        finally:
            self._cleanup(work)
