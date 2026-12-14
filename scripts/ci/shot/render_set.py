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
"""Render a whole screenshot set with a screenshot-mode binary, on the
platform this runs on, in that platform's own look.

Two sets:

- manual: every listed scenario at its default size, light theme. The raw
  PNG keeps its geometry JSON beside it, so the manual's pipeline can still
  draw highlights and crops from it; the framed copy is ready to use.
- store: the shots in resource/shot/store-shots.json, light and dark (a shot
  naming "platforms" only on those), framed on a transparent margin and, where the platform has a store, centred on an
  opaque canvas of the size the store asks for.

Each render goes through scripts/shot/shotrun.py, the runner the manual's
pipeline uses too. One environment probe (--screenshot-env) runs first: when
the platform look cannot be met (fonts, dpi, scaling), nothing is rendered.

    render_set.py --binary <exe|.app|portable folder|AppDir> --out <dir>
                  [--set manual|store|all] [--only name,...]

--binary defaults to $GF_SCREENSHOT_BINARY. A Linux preview on a machine
without the Noto fonts names another font:

    render_set.py --binary build-screenshot/artifacts/gpgfrontend \\
        --out /tmp/shots/linux --only main-window,01-keys \\
        --font-family "DejaVu Sans"

Output, the contract for whatever uses it (paths relative to --out):

    report.json              schema 2, below; always written
    summary.md, index.html   for people: a summary and a contact sheet
    <set>/raw/<stem>.png     the capture as the binary wrote it
    <set>/raw/<stem>.json    its geometry record
    <set>/framed/<stem>.png  with the platform's corners and shadow
    store/<WxH>/<stem>.png   on the store's opaque canvas
    logs/...                 every failed attempt: command, exit, stderr

report.json carries the platform and look, "commit" (the binary's build),
"error" (null, or why the run stopped before or instead of rendering) and
one result per image: id, set, stem, scenario, theme, size, ok, reason,
detail, attempts, log, and files = {raw, geometry, framed, canvas: {WxH}},
each {path, sha256, pixels}.

Exit status: 0 when every render succeeded, 1 when any failed or the run
stopped (the report and every image that did render are written either
way), 2 for usage errors.
"""

from __future__ import annotations

import argparse
import hashlib
import html
import json
import os
import shlex
import shutil
import sys
import time
from dataclasses import asdict, dataclass, field
from pathlib import Path
from typing import Any, Optional

ROOT = Path(__file__).resolve().parents[3]
SHOT = ROOT / "scripts" / "shot"
if str(SHOT) not in sys.path:
    sys.path.insert(0, str(SHOT))

import shotrun  # noqa: E402
from shotrun import UsageError, parse_scenario_list, parse_size  # noqa: E402,F401

CLOCK = "2026-01-15T10:00:00Z"
LOCALE = "en_US"
TIMEOUT_MS = 30000
REPORT_SCHEMA = 2
BINARY_ENV = "GF_SCREENSHOT_BINARY"
# Worth a second try: a readiness wait that ran out on a busy runner, or a
# window that settled at its size only after the capture.
RETRY_REASONS = ("timeout", "geometry")


@dataclass(frozen=True)
class Platform:
    name: str
    caption: str  # the binary's --caption
    fonts: str  # the binary's --font-family
    radius: int  # window corner radius, logical pixels


# What a user of each system sees: its own font and title bar. Linux renders
# under Xvfb without a desktop, so it names its font rather than take
# whatever fontconfig falls back to.
PLATFORMS = {
    "linux": Platform("linux", "gnome", "Noto Sans,Noto Sans CJK SC", 12),
    "macos": Platform("macos", "macos", "system", 10),
    "windows": Platform("windows", "windows11", "system", 8),
}


def host_platform() -> str:
    if sys.platform == "win32":
        return "windows"
    if sys.platform == "darwin":
        return "macos"
    return "linux"


@dataclass(frozen=True)
class Job:
    set: str  # manual | store
    stem: str  # file name without extension
    scenario: str
    theme: str = "light"
    size: Optional[str] = None  # WxH, or None for the scenario's default
    id: str = ""  # the store shot's id, or the scenario

    @property
    def name(self) -> str:
        return self.id or self.scenario


def manual_jobs(scenarios: dict[str, dict[str, str]]) -> list[Job]:
    return [Job("manual", name, name, id=name) for name in scenarios]


def store_jobs(config: dict[str, Any], scenarios: dict[str, dict[str, str]],
               platform: Optional[str] = None) -> list[Job]:
    """Each store shot in each theme. A shot naming "platforms" is rendered
    only on those; without @p platform, every shot is."""
    if config.get("schema") != 1:
        raise UsageError(f"unsupported store-shots schema {config.get('schema')!r}")
    jobs = []
    for shot in config["shots"]:
        if platform is not None and platform not in shot.get("platforms", [platform]):
            continue
        if shot["scenario"] not in scenarios:
            raise UsageError(f"store shot {shot['id']}: unknown scenario {shot['scenario']!r}")
        size = shot.get("size", config.get("size"))
        size = None if size in (None, "auto") else size
        if size is not None:
            parse_size(size)
        for theme in shot.get("themes", config["themes"]):
            jobs.append(Job("store", f"{shot['id']}-{theme}", shot["scenario"], theme, size,
                            shot["id"]))
    return jobs


def select(jobs: list[Job], only: list[str]) -> list[Job]:
    """Jobs whose scenario, id or file stem is in @p only; all without."""
    if not only:
        return jobs
    names = lambda j: {j.scenario, j.stem, j.name}  # noqa: E731
    picked = [j for j in jobs if names(j) & set(only)]
    unknown = set(only) - set().union(*(names(j) for j in jobs)) if jobs else set(only)
    if unknown:
        raise UsageError("unknown in --only: " + ", ".join(sorted(unknown)))
    return picked


def request_for(job: Optional[Job], platform: Platform, fonts: str) -> shotrun.Request:
    """The render of @p job in @p platform's look; the probe without a job."""
    return shotrun.Request(
        scenario=job.scenario if job else None,
        locale=LOCALE,
        theme=job.theme if job else "light",
        fonts=tuple(f.strip() for f in fonts.split(",") if f.strip()),
        clock=CLOCK,
        timeout_ms=TIMEOUT_MS,
        size=job.size if job else None,
        caption=platform.caption,
    )


def evaluate(attempt: shotrun.Attempt, size: Optional[str]) -> tuple[str, str]:
    """Empty when @p attempt is a good render, else (reason, detail)."""
    if attempt.launch_error:
        return "launch-failed", attempt.launch_error
    if attempt.record_error:
        return "invalid-json", attempt.record_error
    if attempt.code != 0:
        return shotrun.failure_of(attempt.code, attempt.stderr, attempt.record)
    if attempt.record is None or attempt.png is None:
        return "no-output", "the binary exited 0 without writing its PNG and record"
    problem = shotrun.check_geometry(attempt.record, attempt.png,
                                     parse_size(size) if size else None)
    return ("geometry", problem) if problem else ("", "")


def evaluate_probe(attempt: shotrun.Attempt) -> tuple[str, str]:
    if attempt.launch_error:
        return "launch-failed", attempt.launch_error
    if attempt.record_error:
        return "invalid-json", attempt.record_error
    if attempt.code != 0:
        return shotrun.failure_of(attempt.code, attempt.stderr, attempt.record, probe=True)
    if not isinstance(attempt.record, dict):
        return "no-output", "the probe exited 0 without writing its record"
    gates = (shotrun.env_of(attempt.record) or {}).get("gate_failures")
    if gates:
        return "environment-gate", ",".join(map(str, gates))
    return "", ""


def file_entry(path: Path, out: Path) -> dict[str, Any]:
    entry: dict[str, Any] = {"path": path.relative_to(out).as_posix(),
                             "sha256": hashlib.sha256(path.read_bytes()).hexdigest()}
    if path.suffix == ".png":
        from PIL import Image

        with Image.open(path) as image:
            entry["pixels"] = list(image.size)
    return entry


@dataclass
class Result:
    id: str
    set: str
    stem: str
    scenario: str
    theme: str
    size: Optional[str]
    ok: bool = False
    reason: str = ""
    detail: str = ""
    seconds: float = 0.0
    attempts: int = 0
    log: Optional[str] = None
    files: dict[str, Any] = field(default_factory=dict)


def write_log(path: Path, number: int, attempt: shotrun.Attempt, reason: str, detail: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("a", encoding="utf-8") as log:
        log.write(f"=== attempt {number}: {reason}: {detail}\n")
        log.write(f"command: {shlex.join(attempt.command)}\n")
        log.write(f"exit: {attempt.code}\n")
        if attempt.launch_error:
            log.write(f"launch error: {attempt.launch_error}\n")
        log.write("stderr:\n" + attempt.stderr.rstrip() + "\n\n")


def postprocess(job: Job, png: Path, out: Path, platform: Platform,
                record: dict[str, Any], store_config: dict[str, Any]) -> dict[str, Any]:
    """Frame the raw capture; for a store shot also put it on each of the
    platform's store canvases. Returns the typed files written."""
    import imaging

    dpr = int(record.get("dpr") or 0)
    files: dict[str, Any] = {"raw": file_entry(png, out),
                             "geometry": file_entry(png.with_suffix(".json"), out)}
    framed_path = out / job.set / "framed" / f"{job.stem}.png"
    framed = imaging.frame_file(png, framed_path, imaging.Frame(platform.radius), dpr)
    files["framed"] = file_entry(framed_path, out)
    if job.set == "store":
        files["canvas"] = {}
        for canvas in store_config.get("canvas", {}).get(platform.name, []):
            path = out / job.set / canvas / f"{job.stem}.png"
            imaging.save_png(imaging.on_canvas(framed, parse_size(canvas), job.theme), path)
            files["canvas"][canvas] = file_entry(path, out)
    return files


class SetRenderer:
    def __init__(self, runner: shotrun.Runner, platform: Platform, fonts: str, out: Path,
                 store_config: dict[str, Any], retries: int) -> None:
        self.runner = runner
        self.platform = platform
        self.fonts = fonts
        self.out = out
        self.store_config = store_config
        self.retries = retries

    def probe(self) -> tuple[Optional[dict[str, Any]], Optional[dict[str, str]]]:
        """The environment record, or why the look cannot be rendered here."""
        attempt = self.runner.run(request_for(None, self.platform, self.fonts), None, "env")
        reason, detail = evaluate_probe(attempt)
        if not reason:
            return attempt.record, None
        log = self.out / "logs" / "probe.log"
        write_log(log, 1, attempt, reason, detail)
        if attempt.record is not None:
            (self.out / "logs" / "probe.json").write_text(
                json.dumps(attempt.record, indent=2) + "\n", encoding="utf-8")
        error = {"stage": "probe", "reason": reason, "detail": detail,
                 "log": log.relative_to(self.out).as_posix()}
        return shotrun.env_of(attempt.record), error

    def render(self, job: Job) -> Result:
        result = Result(job.name, job.set, job.stem, job.scenario, job.theme, job.size)
        raw_dir = self.out / job.set / "raw"
        log = self.out / "logs" / job.set / f"{job.stem}.log"
        request = request_for(job, self.platform, self.fonts)
        start = time.monotonic()
        attempt = None
        for number in range(1, self.retries + 2):
            result.attempts = number
            attempt = self.runner.run(request, raw_dir, job.stem)
            result.reason, result.detail = evaluate(attempt, job.size)
            if not result.reason:
                result.ok = True
                break
            write_log(log, number, attempt, result.reason, result.detail)
            result.log = log.relative_to(self.out).as_posix()
            # Nothing of a failed render stays among the images; its record
            # goes beside the log.
            if attempt.json is not None:
                shutil.move(attempt.json, log.with_suffix(".json"))
            if attempt.png is not None:
                attempt.png.unlink(missing_ok=True)
            if result.reason not in RETRY_REASONS:
                break
        if result.ok and attempt is not None and attempt.png is not None:
            try:
                result.files = postprocess(job, attempt.png, self.out, self.platform,
                                           attempt.record or {}, self.store_config)
            except (OSError, ValueError) as exc:
                result.ok, result.reason, result.detail = False, "postprocess", str(exc)
        result.seconds = round(time.monotonic() - start, 1)
        return result


def build_report(platform: Platform, fonts: str, binary: str, env: Optional[dict[str, Any]],
                 error: Optional[dict[str, str]], results: list[Result],
                 store_config: dict[str, Any]) -> dict[str, Any]:
    return {
        "schema": REPORT_SCHEMA,
        "platform": platform.name,
        "caption": platform.caption,
        "fonts": fonts,
        "clock": CLOCK,
        "locale": LOCALE,
        "binary": binary,
        "commit": (env or {}).get("build_commit", ""),
        "github_run_id": os.environ.get("GITHUB_RUN_ID") or None,
        "canvases": list(store_config.get("canvas", {}).get(platform.name, [])),
        "env": env,
        "error": error,
        "ok": sum(r.ok for r in results),
        "failed": sum(not r.ok for r in results),
        "results": [asdict(r) for r in results],
    }


def summary_markdown(report: dict[str, Any]) -> str:
    env = report.get("env") or {}
    lines = [
        f"### Screenshots: {report['platform']}",
        "",
        f"{report['ok']} rendered, {report['failed']} failed. "
        f"Caption `{report['caption']}`, fonts `{report['fonts']}`.",
    ]
    if env.get("qt_version"):
        os_info = env.get("os") or {}
        screen = env.get("screen") or {}
        lines.append(f"Qt {env.get('qt_version', '?')} on {os_info.get('product', '?')}, "
                     f"style `{env.get('style', '?')}`, font `{(env.get('font_resolved') or ['?'])[0]}`, "
                     f"screen {screen.get('size', '?')} at dpr {screen.get('dpr', '?')}.")
    error = report.get("error")
    if error:
        lines += ["", f"**Stopped at {error['stage']}: {error['reason']}**: "
                  f"{str(error.get('detail', '')).strip()[:600]}"]
    failed = [r for r in report["results"] if not r["ok"]]
    if failed:
        lines += ["", "| set | image | reason | detail |", "| --- | --- | --- | --- |"]
        for r in failed:
            detail = r["detail"].replace("|", "\\|").replace("\n", " ")[:300]
            lines.append(f"| {r['set']} | {r['stem']} | {r['reason']} | {detail} |")
    return "\n".join(lines) + "\n"


def shown_files(files: dict[str, Any]) -> list[str]:
    """What the contact sheet shows of a result: framed and its canvases."""
    paths = [files["framed"]["path"]] if "framed" in files else []
    return paths + [entry["path"] for entry in (files.get("canvas") or {}).values()]


def index_html(report: dict[str, Any]) -> str:
    """A contact sheet of everything rendered, to review the set at a
    glance."""
    cards = []
    for r in report["results"]:
        if not r["ok"]:
            log = (f' (<a href="{html.escape(r["log"])}">log</a>)' if r.get("log") else "")
            cards.append(f'<figure class="bad"><figcaption>{html.escape(r["set"])}/'
                         f'{html.escape(r["stem"])}: {html.escape(r["reason"])}{log}'
                         f'</figcaption></figure>')
            continue
        for rel in shown_files(r["files"]):
            cards.append(f'<figure><a href="{html.escape(rel)}"><img loading="lazy" '
                         f'src="{html.escape(rel)}"></a><figcaption>{html.escape(rel)}'
                         f'</figcaption></figure>')
    title = f"GpgFrontend screenshots: {report['platform']}"
    error = report.get("error")
    stopped = (f"<p class=\"err\">Stopped at {html.escape(error['stage'])}: "
               f"{html.escape(error['reason'])}</p>" if error else "")
    return f"""<!doctype html>
<meta charset="utf-8"><title>{html.escape(title)}</title>
<style>
body {{ font: 14px system-ui, sans-serif; margin: 24px; background: #f4f5f7; }}
main {{ display: grid; grid-template-columns: repeat(auto-fill, minmax(360px, 1fr)); gap: 16px; }}
figure {{ margin: 0; background: #fff; border-radius: 8px; padding: 8px; }}
figure.bad, p.err {{ background: #fde8e8; }}
img {{ width: 100%; height: auto; }}
figcaption {{ color: #555; word-break: break-all; }}
</style>
<h1>{html.escape(title)}</h1>
<p>{report['ok']} rendered, {report['failed']} failed.</p>
{stopped}
<main>
{chr(10).join(cards)}
</main>
"""


def prepare_out(out: Path) -> Path:
    """@p out, emptied. Only an earlier output (it has report.json) or an
    empty directory is emptied: a mistyped --out never deletes anything."""
    if out.exists():
        if not out.is_dir() or out.is_symlink():
            raise UsageError(f"--out {out} is not a directory")
        if any(out.iterdir()) and not (out / "report.json").is_file():
            raise UsageError(f"--out {out} is not empty and holds no earlier report.json; "
                             "refusing to empty it")
        shutil.rmtree(out)
    out.mkdir(parents=True)
    return out


def write_outputs(out: Path, report: dict[str, Any], summary_target: Optional[Path]) -> None:
    (out / "report.json").write_text(json.dumps(report, indent=2, ensure_ascii=False) + "\n",
                                     encoding="utf-8")
    (out / "index.html").write_text(index_html(report), encoding="utf-8")
    summary = summary_markdown(report)
    (out / "summary.md").write_text(summary, encoding="utf-8")
    if summary_target is not None:
        with summary_target.open("a", encoding="utf-8") as handle:
            handle.write(summary)
    print(summary)


def main(argv: Optional[list[str]] = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--binary", type=Path,
                        default=Path(os.environ[BINARY_ENV]) if os.environ.get(BINARY_ENV) else None,
                        help=f"screenshot-mode executable, .app bundle, portable folder or AppDir "
                             f"(default: ${BINARY_ENV})")
    parser.add_argument("--out", required=True, type=Path,
                        help="output directory; emptied first if it holds an earlier report")
    parser.add_argument("--repo", type=Path, default=ROOT, help="GpgFrontend checkout (demo data)")
    parser.add_argument("--set", choices=("manual", "store", "all"), default="all")
    parser.add_argument("--only", default="", help="comma separated scenarios, ids or file stems")
    parser.add_argument("--platform", choices=sorted(PLATFORMS), default=host_platform(),
                        help="whose look to render; the host's by default")
    parser.add_argument("--font-family", default=None,
                        help="override the platform's fonts (e.g. a local preview)")
    parser.add_argument("--work-root", type=Path, default=None)
    parser.add_argument("--retries", type=int, default=1)
    parser.add_argument("--summary", type=Path, default=None,
                        help="append the Markdown summary here (default: $GITHUB_STEP_SUMMARY)")
    args = parser.parse_args(argv)
    if args.binary is None:
        parser.error(f"--binary or ${BINARY_ENV} is required")

    try:
        out = prepare_out(args.out.resolve())
    except (UsageError, OSError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 2

    platform = PLATFORMS[args.platform]
    fonts = args.font_family or platform.fonts
    summary_target = args.summary or (Path(os.environ["GITHUB_STEP_SUMMARY"])
                                      if os.environ.get("GITHUB_STEP_SUMMARY") else None)
    store_config: dict[str, Any] = {}
    env: Optional[dict[str, Any]] = None
    error: Optional[dict[str, str]] = None
    results: list[Result] = []
    rc = 0
    runner: Optional[shotrun.Runner] = None
    stage = "setup"
    try:
        repo = args.repo.resolve()
        store_config = json.loads((repo / "resource" / "shot" / "store-shots.json")
                                  .read_text(encoding="utf-8"))
        only = [x.strip() for x in args.only.split(",") if x.strip()]
        runner = shotrun.Runner(args.binary.resolve(), repo,
                                args.work_root.resolve() if args.work_root else None)
        stage = "list"
        scenarios = runner.list_scenarios()
        jobs: list[Job] = []
        if args.set in ("manual", "all"):
            jobs += manual_jobs(scenarios)
        if args.set in ("store", "all"):
            jobs += store_jobs(store_config, scenarios, platform.name)
        jobs = select(jobs, only)

        stage = "probe"
        renderer = SetRenderer(runner, platform, fonts, out, store_config, args.retries)
        env, error = renderer.probe()
        if error is None:
            stage = "render"
            for index, job in enumerate(jobs, 1):
                result = renderer.render(job)
                state = "ok" if result.ok else f"FAILED {result.reason}: {result.detail[:200]}"
                print(f"[{index}/{len(jobs)}] {job.set}/{job.stem} {result.seconds}s {state}",
                      flush=True)
                results.append(result)
    except (UsageError, OSError, ValueError, KeyError) as exc:
        error = {"stage": stage, "reason": "usage" if isinstance(exc, UsageError) else "error",
                 "detail": str(exc)}
        print(f"error: {exc}", file=sys.stderr)
        rc = 2 if stage == "setup" else 1
    finally:
        if runner is not None:
            runner.close()

    report = build_report(platform, fonts, args.binary.name, env, error, results, store_config)
    write_outputs(out, report, summary_target)
    if rc:
        return rc
    return 0 if report["error"] is None and report["failed"] == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
