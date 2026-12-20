#!/usr/bin/env python3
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
"""Run the battle scenarios: the major use cases, end to end in the real
application, before a release.

Each scenario runs once per engine in its own process, profile and throwaway
home, through the screenshot-mode binary's --battle option. The harness's own
self-tests run first: when one does not fail the way it should, nothing else
is run, as no result could be trusted.

    battle.py [--binary <exe>] --out <dir> [--tier smoke|full]
              [-k PATTERN[,PATTERN]] [--engine gnupg|rpgp|all] [-j N]
              [--suite module-status]

--binary defaults to $GF_SCREENSHOT_BINARY, then to the checkout's
build-screenshot tree.

Output (paths relative to --out):

    report.json     schema 1; always written
    junit.xml       one test case per scenario and engine, and per suite
    summary.md      for people, with the list of what to try by hand
    runs/<scenario>-<engine>/attempt-<n>/
                    result.json, stderr.log, stdout.log (where the
                    application logs on Windows) and, for a failure, a PNG
                    of every window that was open

A scenario that fails and then passes on a retry is "flaky": it is not
counted as passed, so a flake stays visible. A retry runs with the debug log,
so a failure that repeats leaves the application's account of it. A scenario of several stages
(to check what survives a restart) runs each stage in a process of its own,
on a lasting profile in the same throwaway home. GnuPG runs tagged
needs:pinentry are "skipped" where gpg-agent cannot start the scripted
pinentry (Windows).

Every run gets a mock key server of its own (scripts/shot/hkpmock.py) as the
application's proxy. It answers for the demo key server and refuses every
other host, so nothing leaves the machine; a run not tagged needs:net that
asked it for anything fails as "network-used", with its requests in
network.log. That checks the application reaches out only when asked to.
Traffic that does not go through Qt's network stack is not seen.

--suite adds what already exists, run on the same build, to the report:
module-status (`--module-status` on a fresh home, checked against the
build's module count). Its log is in suites/<name>/.

The usual way in is scripts/run_tests.sh, whose battle phase finds the
screenshot-mode build and runs this beside the other test phases
(`run_tests.sh --battle-only` for the battle alone); run this directly to
work on one scenario (-k, --list, --keep).

Exit status: 0 when every scenario and suite passed on its first attempt (or flaky
ones with --allow-flaky), 1 when any failed or the run stopped, 2 for usage
errors.
"""

from __future__ import annotations

import argparse
import fnmatch
import json
import os
import queue
import shutil
import subprocess
import sys
import threading
import time
import xml.etree.ElementTree as ET
from concurrent.futures import ThreadPoolExecutor
from dataclasses import asdict, dataclass, field
from pathlib import Path
from typing import Any, Optional

ROOT = Path(__file__).resolve().parents[2]
for sub in (ROOT / "scripts" / "shot", ROOT / "scripts" / "ci" / "shot", Path(__file__).parent):
    if str(sub) not in sys.path:
        sys.path.insert(0, str(sub))

import hkpmock  # noqa: E402
import manual  # noqa: E402
import render_set  # noqa: E402
import shotrun  # noqa: E402
import suites  # noqa: E402
from shotrun import UsageError  # noqa: E402

REPORT_SCHEMA = 1
CLOCK = "2026-01-15T10:00:00Z"
LOCALE = "en_US"
TIMEOUT_MS = 90000
ENGINES = ("gnupg", "rpgp")
TIERS = ("smoke", "full")
BINARY_ENV = "GF_SCREENSHOT_BINARY"
DEFAULT_BINARY = ROOT / "build-screenshot" / "artifacts" / "gpgfrontend"
# gpg-agent starts the pinentry itself, which it cannot do with a script on
# Windows: GnuPG runs that need one are skipped there.
PINENTRY = ROOT / "scripts" / "battle" / "pinentry.py"
PINENTRY_TAG = "needs:pinentry"
# A run may reach the network (the mock key server) only with this tag.
NET_TAG = "needs:net"
PROXY_VARS = ("http_proxy", "https_proxy", "HTTP_PROXY", "HTTPS_PROXY")
# Retrying these cannot help: the run never reached the scenario.
NO_RETRY_REASONS = ("usage-or-precondition", "environment-gate", "launch-failed",
                    "network-used")
# The harness's self-tests and the exit code each must end with.
SELFTESTS = {
    "battle-selftest-respond": 0,
    "battle-selftest-modal": 5,
    "battle-selftest-check": 7,
    "battle-selftest-unmet": 7,
    "battle-selftest-timeout": 3,
    # The primitives scenarios are built from: one move that works, a menu
    # path that leads nowhere, an outcome that is not the one asked for.
    "battle-selftest-prim-moves": 0,
    "battle-selftest-prim-menu": 2,
    "battle-selftest-prim-outcome": 7,
}
SELFTEST_ENGINE = "gnupg"
# The timeout self-test waits this long, not a scenario's whole budget.
SELFTEST_TIMEOUT_MS = 15000
# A record the binary writes.
RECORD_NAME = "result.json"


@dataclass(frozen=True)
class Scenario:
    name: str
    tags: tuple[str, ...]
    engines: tuple[str, ...]
    stages: int = 1


@dataclass(frozen=True)
class Job:
    scenario: str
    engine: str
    tags: tuple[str, ...] = ()
    stages: int = 1

    @property
    def name(self) -> str:
        return f"{self.scenario}-{self.engine}"


def parse_battle_list(text: str) -> list[Scenario]:
    """`--battle-list`: name, comma separated tags and engines, and the
    number of stages per line."""
    scenarios = []
    for line in text.splitlines():
        parts = line.strip().split("\t")
        if len(parts) not in (3, 4) or not parts[0]:
            continue
        stages = int(parts[3]) if len(parts) == 4 and parts[3].isdigit() else 1
        split = lambda s: tuple(x for x in s.split(",") if x)  # noqa: E731
        scenarios.append(Scenario(parts[0], split(parts[1]), split(parts[2]), max(stages, 1)))
    return scenarios


def select_jobs(scenarios: list[Scenario], tier: str, patterns: list[str],
                engines: tuple[str, ...]) -> list[Job]:
    """The runs of @p tier (smoke: tagged smoke; full: every scenario) on
    @p engines, narrowed to the scenarios or runs matching @p patterns."""
    jobs = [Job(s.name, engine, s.tags, s.stages) for s in scenarios
            if tier == "full" or "smoke" in s.tags
            for engine in s.engines if engine in engines]
    if not patterns:
        return jobs
    matches = lambda j, p: fnmatch.fnmatchcase(j.scenario, p) or fnmatch.fnmatchcase(j.name, p)  # noqa: E731
    unknown = [p for p in patterns if not any(matches(j, p) for j in jobs)]
    if unknown:
        raise UsageError("-k matches no run: " + ", ".join(unknown))
    return [j for j in jobs if any(matches(j, p) for p in patterns)]


@dataclass
class Attempt:
    """What one run left behind; @p record is its result.json."""

    command: list[str]
    code: Optional[int]  # None: killed by the runner, or never started
    stderr: str = ""
    stdout: str = ""
    launch_error: str = ""
    record: Optional[dict[str, Any]] = None
    record_error: str = ""
    seconds: float = 0.0
    # What the run asked of the network, as the mock saw it.
    requests: list[str] = field(default_factory=list)


def evaluate(attempt: Attempt, net_allowed: bool = True) -> tuple[str, str]:
    """Empty when @p attempt passed, else (reason, detail). A run that may
    not use the network fails when it asked the mock for anything."""
    if attempt.launch_error:
        return "launch-failed", attempt.launch_error
    if attempt.record_error:
        return "invalid-json", attempt.record_error
    if attempt.code != 0:
        return shotrun.failure_of(attempt.code, attempt.stderr, attempt.record)
    if not isinstance(attempt.record, dict):
        return "no-output", f"the binary exited 0 without writing {RECORD_NAME}"
    if attempt.record.get("ok") is not True:
        return "record-not-ok", "the binary exited 0 with a record that is not ok"
    if attempt.requests and not net_allowed:
        return "network-used", "; ".join(attempt.requests[:5])
    return "", ""


def network_env(env: dict[str, str], address: str) -> dict[str, str]:
    """@p env sending the application's traffic to the mock at @p address:
    battle mode sets it as the application proxy once it has started, and
    on Linux Qt's system configuration honours http_proxy before that."""
    env = {k: v for k, v in env.items() if k.lower() != "no_proxy"}
    env[hkpmock.PROXY_ENV] = address
    if sys.platform.startswith("linux"):
        for var in PROXY_VARS:
            env[var] = f"http://{address}"
    return env


def default_work_root() -> Path:
    """Short, for the gpg-agent socket; one folder per parallel job in it."""
    if os.name == "nt":
        return Path((os.environ.get("SystemDrive") or "C:") + "\\") / "gf-battle"
    return Path(f"/tmp/gf-battle-{os.getuid()}")


class BattleRunner:
    """Runs @p binary's battle scenarios with the demo data of the
    GpgFrontend checkout @p repo. Job slot @p slot owns a work folder and a
    session folder, so up to as many runs as slots go at once."""

    def __init__(self, binary: Path, repo: Path, work_root: Optional[Path] = None,
                 xvfb: Optional[list[str]] = None, keep_work: bool = False,
                 pinentry: Optional[Path] = PINENTRY if os.name != "nt" else None,
                 timeout_ms: int = TIMEOUT_MS) -> None:
        self.binary = shotrun.resolve_binary(binary)
        self.repo = Path(repo)
        self.work_root = Path(work_root) if work_root else default_work_root()
        self.xvfb = shotrun.xvfb_prefix() if xvfb is None else list(xvfb)
        if self.xvfb and not shutil.which(self.xvfb[0]):
            raise UsageError(f"{self.xvfb[0]} not found; it is needed on Linux")
        self.keep_work = keep_work
        self.pinentry = Path(pinentry) if pinentry else None
        self.timeout_ms = timeout_ms

    def prepare_root(self) -> None:
        root = self.work_root
        root.mkdir(parents=True, exist_ok=True, mode=0o700)
        shotrun.check_owned_dir(root)
        shotrun.check_socket_budget(self.slot_dir(99) / shotrun.TEMP_SUBDIR)

    def slot_dir(self, slot: int) -> Path:
        return self.work_root / f"j{slot:02d}"

    def session_base(self, slot: int) -> Optional[Path]:
        """The memory-backed folder slot @p slot's temporary profiles are
        made in on Linux, emptied first; None elsewhere (see
        shotrun.Runner.session_base)."""
        if not sys.platform.startswith("linux") or not shotrun.SHM_DIR.is_dir():
            return None
        base = shotrun.SHM_DIR / f"gf-battle-{os.getuid()}-j{slot:02d}"
        shotrun.check_socket_budget(base)
        return shotrun.fresh_dir(base)

    def portable_root(self) -> Optional[Path]:
        """The folder of a portable build (<root>/bin/GpgFrontend.exe), which
        keeps its profile in itself rather than in the home; None otherwise."""
        if self.binary.parent.name == "bin" and self.binary.name.lower() == "gpgfrontend.exe":
            return self.binary.parent.parent
        return None

    def stage_binary(self, job: Job, work: Path, stage: int) -> Path:
        """The executable stage @p stage of @p job runs. A portable build's
        lasting profile is the build's own folder, which every run would
        share: a job of several stages gets a copy in its work folder @p work,
        made at stage 1."""
        root = self.portable_root()
        if job.stages == 1 or root is None:
            return self.binary
        copy = work / "app"
        if stage == 1 or not copy.is_dir():
            shutil.copytree(root, copy, symlinks=True, dirs_exist_ok=True)
        return copy / self.binary.relative_to(root)

    def command(self, job: Job, out: Path, timeout_ms: Optional[int] = None,
                stage: int = 1, binary: Optional[Path] = None,
                log_level: str = "") -> list[str]:
        """A scenario of one stage runs on a temporary profile; one of more
        on the default profile of the slot's throwaway home, which the next
        stage opens again. @p binary overrides the runner's executable;
        @p log_level, when given, the application's log level."""
        shot = self.repo / "resource" / "shot"
        return [
            *self.xvfb, str(binary or self.binary),
            *(["--temp-profile"] if job.stages == 1 else []),
            "--battle", job.scenario, "--engine", job.engine,
            *(["--battle-stage", str(stage)] if job.stages > 1 else []),
            "--locale", LOCALE, "--clock", CLOCK,
            "--demo-gnupghome", str(shot / "demo-gnupghome"),
            "--fixtures", str(shot / "fixtures"),
            "--battle-out", str(out),
            *(["--battle-pinentry", str(self.pinentry)] if self.pinentry else []),
            "--timeout", str(timeout_ms or self.timeout_ms),
            *(["--log-level", log_level] if log_level else []),
        ]

    def list_scenarios(self) -> list[Scenario]:
        self.prepare_root()
        work = shotrun.fresh_dir(self.work_root / "list")
        try:
            env = shotrun.subprocess_env(dict(os.environ), work, None, None)
            proc = subprocess.run([*self.xvfb, str(self.binary), "--battle-list"], env=env,
                                  capture_output=True, timeout=shotrun.LIST_TIMEOUT_S,
                                  check=False)
        except (OSError, subprocess.TimeoutExpired) as exc:
            raise UsageError(f"--battle-list did not run: {exc}") from exc
        finally:
            if not self.keep_work:
                shutil.rmtree(work, ignore_errors=True)
        if proc.returncode != 0:
            raise UsageError(f"--battle-list exited {proc.returncode}: "
                             f"{proc.stderr.decode('utf-8', 'replace').strip()[-600:]}")
        scenarios = parse_battle_list(proc.stdout.decode("utf-8", "replace"))
        if not scenarios:
            raise UsageError("--battle-list listed nothing; is this a screenshot-mode build?")
        return scenarios

    def skips(self, job: Job) -> bool:
        """Whether @p job cannot run here: it needs the scripted pinentry."""
        return self.pinentry is None and job.engine == "gnupg" and PINENTRY_TAG in job.tags

    def finish(self, slot: int) -> None:
        """Drop slot @p slot's work folder, after the last stage of a run."""
        if not self.keep_work:
            shutil.rmtree(self.slot_dir(slot), ignore_errors=True)

    def run(self, job: Job, slot: int, dest: Path, timeout_ms: Optional[int] = None,
            stage: int = 1, log_level: str = "") -> Attempt:
        """Stage @p stage of @p job in slot @p slot, @p timeout_ms overriding
        the runner's. Stage 1 starts from an empty work folder; a later one
        keeps the home the earlier stages left, until finish(). Everything it
        wrote, and its stderr and stdout, is copied to @p dest, passed or not."""
        timeout_ms = timeout_ms or self.timeout_ms
        self.prepare_root()
        work = shotrun.fresh_dir(self.slot_dir(slot)) if stage == 1 else self.slot_dir(slot)
        out = work / "o"
        if out.exists():
            shutil.rmtree(out)
        cmd = self.command(job, out, timeout_ms, stage, self.stage_binary(job, work, stage),
                           log_level)
        attempt = Attempt(cmd, None)
        start = time.monotonic()
        # One per run, so what it saw is this run's alone.
        mock = hkpmock.MockKeyServer(self.repo / "resource" / "shot" / "keyserver")
        try:
            try:
                env = network_env(
                    shotrun.subprocess_env(dict(os.environ), work, self.session_base(slot), None),
                    mock.address)
                proc = subprocess.run(cmd, env=env, capture_output=True,
                                      timeout=timeout_ms / 1000 + shotrun.TIMEOUT_MARGIN_S,
                                      check=False)
                attempt.code = proc.returncode
                attempt.stderr = proc.stderr.decode("utf-8", "replace")
                attempt.stdout = proc.stdout.decode("utf-8", "replace")
            except subprocess.TimeoutExpired as exc:
                attempt.stderr = exc.stderr.decode("utf-8", "replace") \
                    if isinstance(exc.stderr, bytes) else ""
                attempt.stdout = exc.stdout.decode("utf-8", "replace") \
                    if isinstance(exc.stdout, bytes) else ""
                attempt.stderr += "\nthe binary did not exit; killed by the runner"
            except OSError as exc:
                attempt.launch_error = str(exc)
            record = out / RECORD_NAME
            if record.is_file():
                try:
                    attempt.record = json.loads(record.read_bytes().decode("utf-8"))
                except (ValueError, UnicodeDecodeError) as exc:
                    attempt.record_error = str(exc)
            mock.close()
            attempt.requests = list(mock.requests)
            dest.mkdir(parents=True, exist_ok=True)
            if out.is_dir():
                shutil.copytree(out, dest, dirs_exist_ok=True)
            if attempt.requests:
                (dest / "network.log").write_text("\n".join(attempt.requests) + "\n",
                                                  encoding="utf-8")
            (dest / "stderr.log").write_text(
                f"command: {' '.join(cmd)}\nexit: {attempt.code}\n"
                + (f"launch error: {attempt.launch_error}\n" if attempt.launch_error else "")
                + "stderr:\n" + attempt.stderr, encoding="utf-8")
            if attempt.stdout:
                (dest / "stdout.log").write_text(attempt.stdout, encoding="utf-8")
            return attempt
        finally:
            mock.close()
            attempt.seconds = round(time.monotonic() - start, 1)


@dataclass
class Result:
    scenario: str
    engine: str
    tags: list[str]
    status: str = "failed"  # passed | flaky | failed | skipped
    reason: str = ""
    detail: str = ""
    attempts: int = 0
    seconds: float = 0.0
    dir: Optional[str] = None  # runs/<name>, relative to --out
    failed_checks: list[str] = field(default_factory=list)

    @property
    def name(self) -> str:
        return f"{self.scenario}-{self.engine}"


def failed_checks(record: Optional[dict[str, Any]]) -> list[str]:
    if not isinstance(record, dict):
        return []
    return [f"{c.get('label')}: {c.get('detail', '')}"[:300]
            for c in record.get("checks") or [] if isinstance(c, dict) and not c.get("ok")]


def run_job(runner: BattleRunner, job: Job, slot: int, out: Path, retries: int) -> tuple[Result, Optional[Attempt]]:
    """@p job with up to @p retries more attempts after a failure."""
    result = Result(job.scenario, job.engine, list(job.tags))
    if runner.skips(job):
        result.status, result.reason = "skipped", "no-pinentry"
        result.detail = "GnuPG cannot start the scripted pinentry on this platform"
        return result, None
    runs = out / "runs" / job.name
    result.dir = runs.relative_to(out).as_posix()
    attempt = None
    first_failure: tuple[str, str] = ("", "")
    for number in range(1, retries + 2):
        result.attempts = number
        reason, detail = "", ""
        try:
            for stage in range(1, job.stages + 1):
                dest = runs / f"attempt-{number}"
                if job.stages > 1:
                    dest = dest / f"stage-{stage}"
                try:
                    attempt = runner.run(job, slot, dest, stage=stage,
                                         log_level="debug" if number > 1 else "")
                except OSError as exc:
                    # The slot's folder could not be prepared: this run fails,
                    # and the others go on.
                    attempt = None
                    reason, detail = "work-folder", str(exc)
                    break
                result.seconds = round(result.seconds + attempt.seconds, 1)
                reason, detail = evaluate(attempt, NET_TAG in job.tags)
                if reason:
                    if job.stages > 1:
                        detail = f"stage {stage}: {detail}"
                    break
        finally:
            runner.finish(slot)
        if not reason:
            result.status = "passed" if number == 1 else "flaky"
            result.reason, result.detail = first_failure
            break
        if number == 1:
            first_failure = (reason, detail)
            result.failed_checks = failed_checks(attempt.record if attempt else None)
        result.reason, result.detail = reason, detail
        if reason in NO_RETRY_REASONS:
            break
    return result, attempt


def run_selftests(runner: BattleRunner, out: Path) -> tuple[list[dict[str, Any]], Optional[dict[str, Any]]]:
    """Each self-test must end with its exit code. The results, and the
    environment the binary reported."""
    results, env = [], None
    for name, want in SELFTESTS.items():
        job = Job(name, SELFTEST_ENGINE)
        attempt = runner.run(job, 0, out / "runs" / "selftest" / name,
                             SELFTEST_TIMEOUT_MS if want == 3 else None)
        runner.finish(0)
        if attempt.launch_error:
            got_ok, detail = False, attempt.launch_error
        else:
            got_ok = attempt.code == want
            detail = "" if got_ok else (f"exit {attempt.code}, want {want}: "
                                        + " ".join(shotrun.failure_of(attempt.code, attempt.stderr,
                                                                      attempt.record)))
        if isinstance(attempt.record, dict) and isinstance(attempt.record.get("env"), dict):
            env = env or attempt.record["env"]
        results.append({"name": name, "want": want, "code": attempt.code, "ok": got_ok,
                        "detail": detail})
    return results, env


def run_jobs(runner: BattleRunner, jobs: list[Job], out: Path, retries: int,
             parallel: int) -> tuple[list[Result], Optional[dict[str, Any]]]:
    slots: "queue.Queue[int]" = queue.Queue()
    for slot in range(parallel):
        slots.put(slot)
    lock = threading.Lock()
    done: list[Result] = []
    env: list[dict[str, Any]] = []

    def one(job: Job) -> Result:
        slot = slots.get()
        try:
            result, attempt = run_job(runner, job, slot, out, retries)
        finally:
            slots.put(slot)
        with lock:
            done.append(result)
            if attempt is not None and isinstance(attempt.record, dict) \
                    and isinstance(attempt.record.get("env"), dict) and not env:
                env.append(attempt.record["env"])
            state = result.status if result.status != "failed" else \
                f"FAILED {result.reason}: {result.detail[:200]}"
            print(f"[{len(done)}/{len(jobs)}] {job.name} {result.seconds}s {state}", flush=True)
        return result

    with ThreadPoolExecutor(max_workers=parallel) as pool:
        results = list(pool.map(one, jobs))
    return results, env[0] if env else None


def build_report(tier: str, engines: tuple[str, ...], binary: str, env: Optional[dict[str, Any]],
                 error: Optional[dict[str, str]], selftests: list[dict[str, Any]],
                 results: list[Result],
                 suite_results: Optional[list[suites.SuiteResult]] = None) -> dict[str, Any]:
    count = lambda status: sum(r.status == status for r in results)  # noqa: E731
    followups = sorted({r.scenario for r in results if "manual-followup" in r.tags})
    return {
        "schema": REPORT_SCHEMA,
        "platform": render_set.host_platform(),
        "tier": tier,
        "engines": list(engines),
        "clock": CLOCK,
        "locale": LOCALE,
        "binary": binary,
        "commit": (env or {}).get("build_commit", ""),
        "github_run_id": os.environ.get("GITHUB_RUN_ID") or None,
        "env": env,
        "error": error,
        "passed": count("passed"),
        "flaky": count("flaky"),
        "failed": count("failed"),
        "skipped": count("skipped"),
        "selftests": selftests,
        "results": [asdict(r) for r in results],
        "suites": [asdict(s) for s in suite_results or []],
        "manual": manual.lines(followups),
    }


def junit_xml(report: dict[str, Any]) -> str:
    """One test case per run; a flaky one is a failure of type "flaky"."""
    results = report["results"]
    failed_suites = sum(s["status"] != "passed" for s in report.get("suites", []))
    suite = ET.Element("testsuite", name="battle",
                       tests=str(len(results) + len(report.get("suites", []))),
                       failures=str(report["failed"] + report["flaky"] + failed_suites),
                       errors="1" if report.get("error") else "0",
                       skipped=str(report["skipped"]),
                       time=str(round(sum(r["seconds"] for r in results), 1)))
    if report.get("error"):
        case = ET.SubElement(suite, "testcase", classname="battle", name="harness")
        ET.SubElement(case, "error", message=report["error"]["reason"]).text = \
            str(report["error"].get("detail", ""))
    for s in report.get("suites", []):
        case = ET.SubElement(suite, "testcase", classname="battle.suite", name=s["name"],
                             time=str(s["seconds"]))
        if s["status"] != "passed":
            node = ET.SubElement(case, "failure", type="suite-failed", message=s["detail"][:300])
            node.text = f"{s['detail']}\nlog: {s['log']}"
    for r in results:
        case = ET.SubElement(suite, "testcase", classname=f"battle.{r['engine']}",
                             name=r["scenario"], time=str(r["seconds"]))
        if r["status"] == "failed":
            node = ET.SubElement(case, "failure", type=r["reason"], message=r["detail"][:300])
            node.text = "\n".join([r["detail"], *r["failed_checks"], f"files: {r['dir']}"])
        elif r["status"] == "skipped":
            ET.SubElement(case, "skipped", message=r["detail"])
        elif r["status"] == "flaky":
            node = ET.SubElement(case, "failure", type="flaky",
                                 message=f"passed on attempt {r['attempts']}")
            node.text = f"first attempt: {r['reason']}: {r['detail']}\nfiles: {r['dir']}"
    ET.indent(suite)
    return '<?xml version="1.0" encoding="UTF-8"?>\n' + ET.tostring(suite, encoding="unicode") + "\n"


def summary_markdown(report: dict[str, Any]) -> str:
    env = report.get("env") or {}
    lines = [
        f"### Battle test: {report['platform']}, {report['tier']} tier",
        "",
        f"{report['passed']} passed, {report['flaky']} flaky, {report['failed']} failed, "
        f"{report['skipped']} skipped "
        f"on {', '.join(report['engines'])}.",
    ]
    if env.get("qt_version"):
        lines.append(f"Commit `{str(report.get('commit', ''))[:12]}`, Qt {env['qt_version']}, "
                     f"GnuPG {env.get('gnupg_version', '?')}.")
    error = report.get("error")
    if error:
        lines += ["", f"**Stopped at {error['stage']}: {error['reason']}**: "
                  f"{str(error.get('detail', '')).strip()[:600]}"]
    for s in report.get("suites", []):
        lines.append(f"Suite {s['name']}: {s['status']} ({s['seconds']}s), "
                     f"{s['detail'].replace(chr(10), ' ')[:300]}")
    bad = [r for r in report["results"] if r["status"] != "passed"]
    if bad:
        lines += ["", "| run | status | reason | detail |", "| --- | --- | --- | --- |"]
        for r in bad:
            detail = r["detail"].replace("|", "\\|").replace("\n", " ")[:300]
            lines.append(f"| {r['scenario']} ({r['engine']}) | {r['status']} | {r['reason']} | {detail} |")
    lines += ["", "Try by hand:", "", *report["manual"]]
    return "\n".join(lines) + "\n"


def write_outputs(out: Path, report: dict[str, Any], summary_target: Optional[Path]) -> None:
    (out / "report.json").write_text(json.dumps(report, indent=2, ensure_ascii=False) + "\n",
                                     encoding="utf-8")
    (out / "junit.xml").write_text(junit_xml(report), encoding="utf-8")
    summary = summary_markdown(report)
    (out / "summary.md").write_text(summary, encoding="utf-8")
    if summary_target is not None:
        with summary_target.open("a", encoding="utf-8") as handle:
            handle.write(summary)
    print(summary)


def exit_status(report: dict[str, Any], allow_flaky: bool) -> int:
    if report.get("error") or report["failed"]:
        return 1
    if any(s["status"] != "passed" for s in report.get("suites", [])):
        return 1
    return 0 if allow_flaky or not report["flaky"] else 1


def default_binary() -> Optional[Path]:
    if os.environ.get(BINARY_ENV):
        return Path(os.environ[BINARY_ENV])
    return DEFAULT_BINARY if DEFAULT_BINARY.exists() else None


def tolerate_console_encoding() -> None:
    """Print what the console has no character for as an escape. A Windows
    console is cp1252, and a check's detail can hold any text the application
    showed (Qt puts U+202F into times): one such line ended the whole battle."""
    for stream in (sys.stdout, sys.stderr):
        reconfigure = getattr(stream, "reconfigure", None)
        if reconfigure is not None:
            reconfigure(errors="backslashreplace")


def main(argv: Optional[list[str]] = None) -> int:
    tolerate_console_encoding()
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--binary", type=Path, default=default_binary(),
                        help=f"screenshot-mode executable, .app bundle, portable folder or AppDir "
                             f"(default: ${BINARY_ENV}, then {DEFAULT_BINARY.relative_to(ROOT)})")
    parser.add_argument("--out", type=Path, default=None,
                        help="output directory; emptied first if it holds an earlier report")
    parser.add_argument("--repo", type=Path, default=ROOT, help="GpgFrontend checkout (demo data)")
    parser.add_argument("--tier", choices=TIERS, default="smoke")
    parser.add_argument("-k", dest="patterns", default="",
                        help="comma separated glob patterns on scenario or <scenario>-<engine>")
    parser.add_argument("--engine", choices=(*ENGINES, "all"), default="all")
    parser.add_argument("-j", "--jobs", type=int, default=1, help="runs at once")
    parser.add_argument("--retries", type=int, default=1,
                        help="attempts after a failure; a later pass is reported as flaky")
    parser.add_argument("--allow-flaky", action="store_true",
                        help="exit 0 when the only problems are flaky runs")
    parser.add_argument("--timeout-ms", type=int, default=TIMEOUT_MS)
    parser.add_argument("--no-selftest", action="store_true",
                        help="skip the harness's self-tests (when iterating on one scenario)")
    parser.add_argument("--list", action="store_true", help="print the selected runs and stop")
    parser.add_argument("--work-root", type=Path, default=None)
    parser.add_argument("--keep", action="store_true", help="keep each run's work folder")
    parser.add_argument("--suite", dest="suites", action="append", default=[],
                        choices=suites.SUITES,
                        help="also run this suite on the same build and report it (repeatable)")
    parser.add_argument("--build-info", type=Path, default=None,
                        help="the build record giving the module count "
                             "(default: build-info.json beside the binary)")
    parser.add_argument("--summary", type=Path, default=None,
                        help="append the Markdown summary here (default: $GITHUB_STEP_SUMMARY)")
    args = parser.parse_args(argv)
    if args.binary is None:
        parser.error(f"--binary or ${BINARY_ENV} is required")
    if args.jobs < 1 or args.retries < 0:
        parser.error("-j must be at least 1 and --retries at least 0")
    if not args.list and args.out is None:
        parser.error("--out is required")

    engines = ENGINES if args.engine == "all" else (args.engine,)
    patterns = [p.strip() for p in args.patterns.split(",") if p.strip()]
    try:
        runner = BattleRunner(args.binary.resolve(), args.repo.resolve(),
                              args.work_root.resolve() if args.work_root else None,
                              keep_work=args.keep, timeout_ms=args.timeout_ms)
        jobs = select_jobs(runner.list_scenarios(), args.tier, patterns, engines)
        if args.list:
            for job in jobs:
                print(f"{job.scenario}\t{job.engine}\t{','.join(job.tags)}\t{job.stages}")
            return 0
        out = render_set.prepare_out(args.out.resolve())
    except (UsageError, OSError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 2

    summary_target = args.summary or (Path(os.environ["GITHUB_STEP_SUMMARY"])
                                      if os.environ.get("GITHUB_STEP_SUMMARY") else None)
    env: Optional[dict[str, Any]] = None
    error: Optional[dict[str, str]] = None
    selftests: list[dict[str, Any]] = []
    results: list[Result] = []
    stage = "selftest"
    try:
        if not args.no_selftest:
            selftests, env = run_selftests(runner, out)
            broken = [s for s in selftests if not s["ok"]]
            for s in selftests:
                print(f"selftest {s['name']}: {'ok' if s['ok'] else 'FAILED ' + s['detail']}",
                      flush=True)
            if broken:
                error = {"stage": "selftest", "reason": "harness-broken",
                         "detail": "; ".join(f"{s['name']}: {s['detail']}" for s in broken)}
        if error is None:
            stage = "run"
            results, run_env = run_jobs(runner, jobs, out, args.retries, args.jobs)
            env = env or run_env
    except (UsageError, OSError) as exc:
        error = {"stage": stage, "reason": "usage" if isinstance(exc, UsageError) else "error",
                 "detail": str(exc)}
        print(f"error: {exc}", file=sys.stderr)

    suite_results: list[suites.SuiteResult] = []
    if error is None:
        for name in dict.fromkeys(args.suites):
            print(f"suite {name} ...", flush=True)
            build_info = args.build_info or suites.find_build_info(runner.binary)
            result = suites.module_status(runner.binary, runner.xvfb,
                                          runner.work_root / "suite-module-status", out,
                                          build_info)
            print(f"suite {name}: {result.status} {result.detail[:200]}", flush=True)
            suite_results.append(result)

    report = build_report(args.tier, engines, args.binary.name, env, error, selftests, results,
                          suite_results)
    write_outputs(out, report, summary_target)
    return exit_status(report, args.allow_flaky)


if __name__ == "__main__":
    sys.exit(main())
