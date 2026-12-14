#!/usr/bin/env python3
# Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
# SPDX-License-Identifier: GPL-3.0-or-later
"""scripts/ci/shot/render_set.py and imaging.py: which renders a set is
made of, in which look, what the output tree and report.json (the contract
for later steps) hold, and what is done to a capture afterwards. The binary
itself is not run here; a fake stands in where a process is needed.

Run: python3 -m unittest discover -s scripts/tests
"""

import contextlib
import io
import json
import os
import re
import shutil
import stat
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parent.parent.parent
CI_SHOT = ROOT / "scripts" / "ci" / "shot"
WORKFLOWS = ROOT / ".github" / "workflows"
if str(CI_SHOT) not in sys.path:
    sys.path.insert(0, str(CI_SHOT))

import render_set  # noqa: E402

try:
    from PIL import Image  # noqa: E402

    import imaging  # noqa: E402
except ImportError:  # Pillow is only needed by the imaging tests
    Image = None

SCENARIOS = {
    "main-window": {"size": "1280x960", "capture_mode": "window"},
    "key-details-keypair": {"size": "auto", "capture_mode": "dialog"},
}


class ManualSetTest(unittest.TestCase):
    def test_manual_set_is_every_listed_scenario_at_its_default(self):
        jobs = render_set.manual_jobs(SCENARIOS)
        self.assertEqual([j.stem for j in jobs], ["main-window", "key-details-keypair"])
        self.assertEqual([j.name for j in jobs], ["main-window", "key-details-keypair"])
        self.assertTrue(all(j.size is None and j.theme == "light" for j in jobs))


class StoreSetTest(unittest.TestCase):
    CONFIG = {"schema": 1, "size": "1280x800", "themes": ["light", "dark"],
              "canvas": {"macos": ["2880x1800"]},
              "shots": [{"id": "01-keys", "scenario": "main-window"},
                        {"id": "02-details", "scenario": "key-details-keypair",
                         "size": "auto", "themes": ["dark"]}]}

    def test_each_shot_in_each_theme(self):
        jobs = render_set.store_jobs(self.CONFIG, SCENARIOS)
        self.assertEqual([(j.stem, j.name, j.theme, j.size) for j in jobs],
                         [("01-keys-light", "01-keys", "light", "1280x800"),
                          ("01-keys-dark", "01-keys", "dark", "1280x800"),
                          ("02-details-dark", "02-details", "dark", None)])

    def test_unknown_scenario_is_refused(self):
        config = dict(self.CONFIG, shots=[{"id": "x", "scenario": "gone"}])
        with self.assertRaises(render_set.UsageError):
            render_set.store_jobs(config, SCENARIOS)

    def test_a_shot_naming_platforms_is_rendered_only_there(self):
        config = dict(self.CONFIG, shots=[
            {"id": "01-keys", "scenario": "main-window"},
            {"id": "02-details", "scenario": "key-details-keypair",
             "platforms": ["linux"]}])
        stems = lambda p: [j.name for j in render_set.store_jobs(config, SCENARIOS, p)]  # noqa: E731
        self.assertEqual(stems("linux"), ["01-keys", "01-keys", "02-details", "02-details"])
        self.assertEqual(stems("macos"), ["01-keys", "01-keys"])
        self.assertEqual(len(render_set.store_jobs(config, SCENARIOS)), 4)

    def test_committed_store_set_names_real_scenarios_and_sizes(self):
        config = json.loads((ROOT / "resource" / "shot" / "store-shots.json")
                            .read_text(encoding="utf-8"))
        self.assertEqual(config["schema"], 1)
        self.assertEqual(set(config["canvas"]), set(render_set.PLATFORMS))
        for sizes in config["canvas"].values():
            for size in sizes:
                render_set.parse_size(size)
        ids = [shot["id"] for shot in config["shots"]]
        self.assertEqual(len(ids), len(set(ids)))
        # The scenarios themselves are checked against the binary's list.
        scenarios = {shot["scenario"]: {"size": "auto", "capture_mode": "window"}
                     for shot in config["shots"]}
        self.assertEqual(len(render_set.store_jobs(config, scenarios)),
                         len(ids) * len(config["themes"]))

    def test_committed_store_set_uses_the_scenario_sizes(self):
        # A store shot is the window the manual shows, at the size people
        # keep it: no size of the store set's own.
        config = json.loads((ROOT / "resource" / "shot" / "store-shots.json")
                            .read_text(encoding="utf-8"))
        self.assertNotIn("size", config)
        scenarios = {shot["scenario"]: {"size": "1300x1000", "capture_mode": "window"}
                     for shot in config["shots"]}
        jobs = render_set.store_jobs(config, scenarios)
        self.assertTrue(all(job.size is None for job in jobs))


class SelectTest(unittest.TestCase):
    def test_by_scenario_id_or_stem(self):
        jobs = render_set.manual_jobs(SCENARIOS) + render_set.store_jobs(
            StoreSetTest.CONFIG, SCENARIOS)

        def stems(only):
            return [j.stem for j in render_set.select(jobs, only)]

        self.assertEqual(stems(["01-keys-dark"]), ["01-keys-dark"])
        self.assertEqual(stems(["01-keys"]), ["01-keys-light", "01-keys-dark"])
        self.assertEqual(stems(["main-window"]), ["main-window", "01-keys-light", "01-keys-dark"])
        self.assertEqual(render_set.select(jobs, []), jobs)
        with self.assertRaises(render_set.UsageError):
            render_set.select(jobs, ["nope"])


class PlatformTest(unittest.TestCase):
    def test_each_platform_has_its_own_caption(self):
        captions = {p.caption for p in render_set.PLATFORMS.values()}
        self.assertEqual(captions, {"gnome", "macos", "windows11"})
        self.assertIn(render_set.host_platform(), render_set.PLATFORMS)

    def test_linux_names_its_fonts(self):
        # Under Xvfb there is no desktop font to inherit.
        self.assertNotEqual(render_set.PLATFORMS["linux"].fonts, "system")
        self.assertEqual(render_set.PLATFORMS["macos"].fonts, "system")
        self.assertEqual(render_set.PLATFORMS["windows"].fonts, "system")

    def test_request_carries_the_look(self):
        job = render_set.Job("store", "01-keys-dark", "main-window", "dark", "1280x800", "01-keys")
        request = render_set.request_for(job, render_set.PLATFORMS["macos"], "system")
        self.assertEqual((request.scenario, request.theme, request.size, request.caption,
                          request.fonts, request.clock),
                         ("main-window", "dark", "1280x800", "macos", ("system",),
                          render_set.CLOCK))
        probe = render_set.request_for(None, render_set.PLATFORMS["linux"], "A, B")
        self.assertTrue(probe.probe)
        self.assertEqual((probe.caption, probe.fonts), ("gnome", ("A", "B")))


class OutDirTest(unittest.TestCase):
    def test_only_an_earlier_output_is_emptied(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp) / "out"
            out.mkdir()
            (out / "keep").write_text("x")
            with self.assertRaises(render_set.UsageError):
                render_set.prepare_out(out)
            self.assertTrue((out / "keep").is_file())
            (out / "report.json").write_text("{}")
            render_set.prepare_out(out)
            self.assertEqual(list(out.iterdir()), [])


# Lists two scenarios; writes a capture for "good", fails "bad" with an
# unexpected window, and answers the probe with the gates in $FAKE_GATES.
FAKE = r"""#!/bin/sh
if [ "$1" = "--screenshot-list" ]; then
  [ -n "$FAKE_LIST_FAILS" ] && { echo "list broke" >&2; exit 2; }
  printf 'good\tauto\tdialog\nbad\tauto\tdialog\n'; exit 0
fi
probe=
while [ $# -gt 0 ]; do
  case "$1" in --screenshot) scenario=$2 ;; --screenshot-env) probe=1 ;; --out) out=$2 ;; esac
  shift
done
json="${out%.*}.json"
if [ -n "$probe" ]; then
  if [ -n "$FAKE_GATES" ]; then
    printf '{"env":{"build_commit":"abc","gate_failures":["%s"]},"error":{"reason":"gate","detail":"%s"}}' \
      "$FAKE_GATES" "$FAKE_GATES" >"$json"
    exit 6
  fi
  printf '{"schema":1,"build_commit":"abc","gate_failures":[],"error":null}' >"$json"
  exit 0
fi
if [ "$scenario" = bad ]; then
  echo "a window appeared" >&2
  printf '{"error":{"reason":"unexpected-window","detail":"QDialog"}}' >"$json"
  exit 5
fi
cp "$GF_FAKE_PNG" "$out"
printf '{"schema":1,"capture_mode":"dialog","dpr":2,"error":null,"image_size":[40,30],"widgets":{},"missing":[],"env":{"build_commit":"abc","gate_failures":[]}}' >"$json"
"""


@unittest.skipIf(os.name == "nt", "the fake binary is a shell script")
@unittest.skipIf(Image is None, "Pillow is not installed")
class MainWithFakeBinaryTest(unittest.TestCase):
    """The whole loop against a stand-in for the binary."""

    def setUp(self):
        self.root = Path(tempfile.mkdtemp(prefix="gf", dir="/tmp"))
        self.addCleanup(shutil.rmtree, self.root, True)
        fake = self.root / "gf"
        fake.write_text(FAKE)
        fake.chmod(fake.stat().st_mode | stat.S_IEXEC)
        self.fake = fake
        png = self.root / "capture.png"
        Image.new("RGBA", (40, 30), (200, 10, 10, 255)).save(png)
        patcher = mock.patch.dict(os.environ, {"GF_FAKE_PNG": str(png), "GF_SHOTS_NO_XVFB": "1",
                                               "FAKE_GATES": "", "FAKE_LIST_FAILS": ""})
        patcher.start()
        self.addCleanup(patcher.stop)
        self.out = self.root / "out"

    def main(self, *extra):
        with contextlib.redirect_stdout(io.StringIO()):
            return self._main(*extra)

    def _main(self, *extra):
        return render_set.main(["--binary", str(self.fake), "--out", str(self.out),
                                "--set", "manual", "--platform", "linux",
                                "--work-root", str(self.root / "w"),
                                "--summary", str(self.root / "summary.md"), *extra])

    def report(self):
        return json.loads((self.out / "report.json").read_text())

    def test_writes_what_rendered_and_reports_what_did_not(self):
        self.assertEqual(self.main(), 1)
        report = self.report()
        self.assertEqual((report["schema"], report["ok"], report["failed"]), (2, 1, 1))
        self.assertEqual((report["commit"], report["error"]), ("abc", None))

        good = next(r for r in report["results"] if r["stem"] == "good")
        self.assertEqual(set(good["files"]), {"raw", "geometry", "framed"})
        self.assertEqual(good["files"]["raw"]["path"], "manual/raw/good.png")
        self.assertEqual(good["files"]["raw"]["pixels"], [40, 30])
        self.assertEqual(good["files"]["framed"]["pixels"], [40 + 2 * 48, 30 + 2 * 48])
        for entry in good["files"].values():
            self.assertTrue((self.out / entry["path"]).is_file())
            self.assertEqual(len(entry["sha256"]), 64)

        bad = next(r for r in report["results"] if r["stem"] == "bad")
        self.assertEqual((bad["reason"], bad["attempts"]), ("unexpected-modal", 1))
        self.assertEqual(bad["log"], "logs/manual/bad.log")
        log = (self.out / bad["log"]).read_text()
        self.assertIn("a window appeared", log)
        self.assertIn("--screenshot bad", log)
        # Nothing of the failed render among the images; its record by the log.
        self.assertFalse((self.out / "manual" / "raw" / "bad.json").exists())
        self.assertTrue((self.out / "logs" / "manual" / "bad.json").is_file())

        self.assertIn("| manual | bad | unexpected-modal |", (self.root / "summary.md").read_text())
        index = (self.out / "index.html").read_text()
        self.assertIn("manual/framed/good.png", index)
        self.assertNotIn("manual/raw/good.png", index)

    def test_a_failed_probe_renders_nothing(self):
        os.environ["FAKE_GATES"] = "font:Noto Sans"
        self.assertEqual(self.main(), 1)
        report = self.report()
        self.assertEqual(report["results"], [])
        self.assertEqual((report["error"]["stage"], report["error"]["reason"]),
                         ("probe", "environment-gate"))
        self.assertEqual(report["env"]["gate_failures"], ["font:Noto Sans"])
        self.assertTrue((self.out / "logs" / "probe.log").is_file())
        self.assertFalse((self.out / "manual").exists())

    def test_a_failed_list_still_writes_the_report(self):
        os.environ["FAKE_LIST_FAILS"] = "1"
        self.assertEqual(self.main(), 1)
        report = self.report()
        self.assertEqual(report["error"]["stage"], "list")
        self.assertIn("list broke", report["error"]["detail"])
        self.assertIn("Stopped at list", (self.out / "summary.md").read_text())

    def test_only_the_selected_render_runs(self):
        self.assertEqual(self.main("--only", "good"), 0)
        self.assertEqual([r["stem"] for r in self.report()["results"]], ["good"])


class WorkflowContractTest(unittest.TestCase):
    """render-screenshots.yml and battle-test.yml download, per platform,
    exactly the screenshot builds screenshot-build.yml has the build
    workflows make and upload; build.yml knows nothing of screenshots."""

    @staticmethod
    def screenshot_values(text: str, key: str) -> list[str]:
        line = re.search(rf"^\s*{key}:\s*(.+)$", text, re.MULTILINE).group(1)
        chosen = re.search(r"inputs\.screenshot && '(\[.*?\])'", line)
        return json.loads(chosen.group(1) if chosen else line.strip("'"))

    def test_matrices_name_the_uploaded_builds(self):
        read = lambda name: (WORKFLOWS / name).read_text(encoding="utf-8")  # noqa: E731
        linux, windows = read("build-linux.yml"), read("build-windows.yml")
        uploaded = {f"screenshot-{os_}-{flavor}"
                    for text in (linux, windows)
                    for os_ in self.screenshot_values(text, "os")
                    for flavor in self.screenshot_values(text, "flavor")}
        builds = read("screenshot-build.yml")
        uploaded |= {f"screenshot-{os_}" for os_ in self.screenshot_values(builds, "runners")}
        for text in (linux, windows, read("build-macos.yml")):
            self.assertIn("name: screenshot-${{ matrix.os }}", text)
        self.assertNotIn("screenshot", read("build.yml").lower())
        for caller in ("render-screenshots.yml", "battle-test.yml"):
            text = read(caller)
            with self.subTest(caller=caller):
                self.assertIn("uses: ./.github/workflows/screenshot-build.yml", text)
                wanted = set(re.findall(r"^\s*build:\s*(screenshot-\S+)$", text, re.MULTILINE))
                self.assertEqual(wanted, uploaded)


@unittest.skipIf(Image is None, "Pillow is not installed")
class ImagingTest(unittest.TestCase):
    def test_frame_rounds_the_corners_and_pads_by_dpr(self):
        image = Image.new("RGBA", (100, 80), (255, 255, 255, 255))
        framed = imaging.apply_frame(image, imaging.Frame(radius=8), dpr=2)
        self.assertEqual(framed.size, (100 + 96, 80 + 96))
        pad = 48
        self.assertLess(framed.getpixel((pad, pad))[3], 255)  # the rounded corner
        self.assertEqual(framed.getpixel((pad + 50, pad + 40)), (255, 255, 255, 255))
        self.assertEqual(framed.getpixel((0, 0))[3], 0)  # the margin is clear

    def test_canvas_has_the_exact_size_and_no_alpha(self):
        framed = Image.new("RGBA", (400, 300), (255, 0, 0, 255))
        canvas = imaging.on_canvas(framed, (2880, 1800), "dark")
        self.assertEqual((canvas.size, canvas.mode), ((2880, 1800), "RGB"))
        self.assertEqual(canvas.getpixel((1440, 900)), (255, 0, 0))

    def test_capture_is_never_enlarged_only_shrunk(self):
        self.assertEqual(imaging.fit_scale((400, 300), (2880, 1800)), 1.0)
        scale = imaging.fit_scale((4000, 1000), (2000, 1000))
        self.assertAlmostEqual(scale, 2000 * 0.88 / 4000)


if __name__ == "__main__":
    unittest.main()
