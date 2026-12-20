#!/usr/bin/env python3
# Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
# SPDX-License-Identifier: GPL-3.0-or-later
"""scripts/shot/shotrun.py, the one implementation of the screenshot mode's
contract: the command line, the isolated environment, the work root's
safety checks, what a failed run reports and what a well formed record is.
A fake binary stands in where a process is needed.
"""

import json
import os
import shutil
import signal
import stat
import sys
import tempfile
import time
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parent.parent.parent
SHOT = ROOT / "scripts" / "shot"
if str(SHOT) not in sys.path:
    sys.path.insert(0, str(SHOT))

import shotrun  # noqa: E402

try:
    from PIL import Image  # noqa: E402
except ImportError:  # Pillow is only needed by the geometry check
    Image = None


def short_tempdir(prefix: str) -> Path:
    # Short, so a work root inside it stays within the socket budget.
    return Path(tempfile.mkdtemp(prefix=prefix, dir="/tmp" if os.name != "nt" else None))


class CommandTest(unittest.TestCase):
    def test_render_passes_the_look_and_the_demo_data(self):
        request = shotrun.Request("main-window", theme="dark", fonts=("A", "B"),
                                  size="1280x800", caption="macos")
        cmd = shotrun.command(Path("/bin/gf"), Path("/repo"), request, Path("/w/o/x.png"), [])
        self.assertEqual(cmd[:4], ["/bin/gf", "--temp-profile", "--screenshot", "main-window"])

        def value(flag):
            return cmd[cmd.index(flag) + 1]

        self.assertEqual(value("--theme"), "dark")
        self.assertEqual(value("--font-family"), "A,B")
        self.assertEqual(value("--size"), "1280x800")
        self.assertEqual(value("--caption"), "macos")
        self.assertEqual(value("--out"), str(Path("/w/o/x.png")))
        self.assertEqual(Path(value("--demo-gnupghome")), Path("/repo/resource/shot/demo-gnupghome"))
        self.assertEqual(Path(value("--fixtures")), Path("/repo/resource/shot/fixtures"))

    def test_probe_and_defaults_leave_size_and_caption_to_the_binary(self):
        request = shotrun.Request(None)
        self.assertTrue(request.probe)
        cmd = shotrun.command(Path("gf"), Path("/repo"), request, Path("e.json"), ["xvfb-run"])
        self.assertEqual(cmd[:4], ["xvfb-run", "gf", "--temp-profile", "--screenshot-env"])
        self.assertNotIn("--size", cmd)
        self.assertNotIn("--caption", cmd)


class EnvTest(unittest.TestCase):
    def test_scrubs_scaling_and_points_home_into_the_work_dir(self):
        with tempfile.TemporaryDirectory() as tmp:
            work = Path(tmp)
            env = shotrun.subprocess_env(
                {"QT_SCALE_FACTOR": "3", "GNUPGHOME": "/x", "PATH": "/bin"},
                work, work / "s", "127.0.0.1:9")
            self.assertNotIn("QT_SCALE_FACTOR", env)
            self.assertNotIn("GNUPGHOME", env)
            self.assertEqual(env["PATH"], "/bin")
            self.assertEqual(env["TZ"], "UTC")
            self.assertEqual(env[shotrun.SESSION_STORAGE_ENV], str(work / "s"))
            self.assertEqual(env["GF_SCREENSHOT_KEYSERVER_PROXY"], "127.0.0.1:9")
            home = env["USERPROFILE" if os.name == "nt" else "HOME"]
            self.assertTrue(Path(home).is_dir())
            self.assertEqual(Path(home).parent, work)

    @unittest.skipIf(os.name == "nt", "HOME is the home there on POSIX only")
    def test_macos_finds_its_library_in_the_work_dir_too(self):
        with tempfile.TemporaryDirectory() as tmp:
            work = Path(tmp)
            with mock.patch.object(shotrun.sys, "platform", "darwin"):
                env = shotrun.subprocess_env({"CFFIXED_USER_HOME": "/Users/me"},
                                             work, None, None)
            self.assertEqual(env["CFFIXED_USER_HOME"], env["HOME"])
            with mock.patch.object(shotrun.sys, "platform", "linux"):
                env = shotrun.subprocess_env({}, work, None, None)
            self.assertNotIn("CFFIXED_USER_HOME", env)

    def test_xvfb_only_on_linux_and_not_when_switched_off(self):
        with mock.patch.dict(os.environ, {shotrun.NO_XVFB_ENV: "1"}):
            self.assertEqual(shotrun.xvfb_prefix(), [])
        with mock.patch.dict(os.environ, {shotrun.NO_XVFB_ENV: ""}):
            expected = sys.platform.startswith("linux")
            self.assertEqual(bool(shotrun.xvfb_prefix()), expected)


class FailureTest(unittest.TestCase):
    def test_names_the_reason_and_the_gates(self):
        record = {"error": {"reason": "gate", "detail": "dpr"},
                  "env": {"gate_failures": ["dpr", "font:system"]}}
        self.assertEqual(shotrun.failure_of(6, "", record),
                         ("environment-gate", "gate (dpr) gates: dpr,font:system"))
        self.assertEqual(shotrun.failure_of(None, "", None)[0], "timeout")
        self.assertEqual(shotrun.failure_of(9, "boom", None), ("exit-9", "boom"))

    def test_reads_both_record_shapes(self):
        # A passed probe writes the env record itself; a failed one wraps it.
        flat = {"schema": 1, "gate_failures": ["dpr"]}
        self.assertEqual(shotrun.env_of(flat), flat)
        self.assertEqual(shotrun.env_of({"env": flat, "error": {}}), flat)
        self.assertIsNone(shotrun.env_of(None))
        self.assertIn("gates: dpr", shotrun.failure_of(6, "", flat, probe=True)[1])


class ScenarioListTest(unittest.TestCase):
    def test_reads_name_size_and_mode(self):
        self.assertEqual(
            shotrun.parse_scenario_list("main-window\t1280x960\twindow\nbroken line\n"),
            {"main-window": {"size": "1280x960", "capture_mode": "window"}})

    def test_size_is_positive_wxh(self):
        self.assertEqual(shotrun.parse_size("2880x1800"), (2880, 1800))
        for bad in ("0x10", "10", "x", "10x-1", "auto"):
            with self.assertRaises(shotrun.UsageError):
                shotrun.parse_size(bad)


class ResolveBinaryTest(unittest.TestCase):
    def test_finds_the_executable_inside_each_package(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            for rel in ("GpgFrontend.app/Contents/MacOS/GpgFrontend",
                        "portable/bin/GpgFrontend.exe", "AppDir/AppRun"):
                path = root / rel
                path.parent.mkdir(parents=True)
                path.write_text("")
            self.assertEqual(shotrun.resolve_binary(root / "GpgFrontend.app").name, "GpgFrontend")
            self.assertEqual(shotrun.resolve_binary(root / "portable").name, "GpgFrontend.exe")
            self.assertEqual(shotrun.resolve_binary(root / "AppDir").name, "AppRun")
            for missing in (root / "missing", root):
                with self.assertRaises(shotrun.UsageError):
                    shotrun.resolve_binary(missing)


@unittest.skipIf(os.name == "nt", "Unix sockets and ownership only")
class WorkRootTest(unittest.TestCase):
    def setUp(self):
        self.tmp = short_tempdir("gf")
        self.addCleanup(shutil.rmtree, self.tmp, True)
        self.binary = self.tmp / "gf"
        self.binary.write_text("")

    def runner(self, root: Path) -> shotrun.Runner:
        return shotrun.Runner(self.binary, ROOT, root, xvfb=[])

    def test_long_work_root_is_refused(self):
        # The temporary folder in the work dir holds the session outside Linux.
        with self.assertRaises(shotrun.UsageError):
            self.runner(self.tmp / ("x" * 60)).new_workdir()

    def test_session_base_is_memory_backed_or_absent(self):
        shm = self.tmp / "shm"
        shm.mkdir()
        with mock.patch.object(shotrun, "SHM_DIR", shm), \
                mock.patch.object(shotrun.sys, "platform", "linux"):
            self.assertEqual(self.runner(self.tmp / "w").session_base(),
                             shm / f"gf-shot-{os.getuid()}")
        with mock.patch.object(shotrun, "SHM_DIR", self.tmp / "no-shm"), \
                mock.patch.object(shotrun.sys, "platform", "linux"):
            self.assertIsNone(self.runner(self.tmp / "w").session_base())
        with mock.patch.object(shotrun, "SHM_DIR", shm), \
                mock.patch.object(shotrun.sys, "platform", "darwin"):
            self.assertIsNone(self.runner(self.tmp / "w").session_base())

    def test_default_work_root_fits_the_macos_socket_limit(self):
        with mock.patch.object(shotrun, "SOCKET_LIMIT", 103):
            shotrun.check_socket_budget(Path("/tmp/gf-shot-501") / "run" / shotrun.TEMP_SUBDIR)
            with self.assertRaises(shotrun.UsageError):
                shotrun.check_socket_budget(Path("/tmp") / ("x" * 50))

    def test_symlinked_work_root_is_refused(self):
        real = self.tmp / "real"
        real.mkdir()
        (self.tmp / "w").symlink_to(real)
        with self.assertRaises(shotrun.UsageError):
            self.runner(self.tmp / "w").new_workdir()

    def test_work_dir_is_emptied_each_time(self):
        runner = self.runner(self.tmp / "w")
        work = runner.new_workdir()
        (work / "left-over").write_text("x")
        self.assertEqual(runner.new_workdir(), work)
        self.assertEqual(list(work.iterdir()), [])


class RemoveTreeTest(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix="gf"))
        self.addCleanup(shutil.rmtree, self.tmp, True)
        self.tree = self.tmp / "t"
        (self.tree / "Network").mkdir(parents=True)
        (self.tree / "Network" / "Cookies").write_text("x")

    def test_a_file_let_go_of_late_is_waited_for(self):
        real = shutil.rmtree
        calls = []

        def rmtree(path):
            calls.append(path)
            if len(calls) == 1:
                raise PermissionError(32, "in use")
            real(path)

        with mock.patch.object(shotrun.shutil, "rmtree", side_effect=rmtree), \
                mock.patch.object(shotrun.time, "sleep"):
            shotrun.remove_tree(self.tree)
        self.assertFalse(self.tree.exists())

    def test_a_folder_still_written_to_is_waited_for(self):
        real = shutil.rmtree
        calls = []

        def rmtree(path):
            calls.append(path)
            if len(calls) == 1:
                raise OSError(145, "The directory is not empty")
            real(path)

        with mock.patch.object(shotrun.shutil, "rmtree", side_effect=rmtree), \
                mock.patch.object(shotrun.time, "sleep"):
            shotrun.remove_tree(self.tree)
        self.assertFalse(self.tree.exists())

    def test_a_file_kept_open_fails_after_the_wait(self):
        with mock.patch.object(shotrun.shutil, "rmtree",
                               side_effect=PermissionError(32, "in use")):
            with self.assertRaises(PermissionError):
                shotrun.remove_tree(self.tree, wait_s=0)

    def test_a_missing_tree_is_nothing_to_do(self):
        shotrun.remove_tree(self.tmp / "absent")


FAKE = r"""#!/bin/sh
if [ "$1" = "--screenshot-list" ]; then printf 'a\tauto\tdialog\n'; exit 0; fi
while [ $# -gt 0 ]; do
  case "$1" in --out) out=$2 ;; esac; shift
done
printf 'stderr line\n' >&2
printf '{"schema":1}' >"${out%.*}.json"
case "$out" in *.png) printf 'png' >"$out" ;; esac
exit "${FAKE_EXIT:-0}"
"""


@unittest.skipIf(os.name == "nt", "the fake binary is a shell script")
class RunTest(unittest.TestCase):
    def setUp(self):
        self.tmp = short_tempdir("gf")
        self.addCleanup(shutil.rmtree, self.tmp, True)
        self.binary = self.tmp / "gf"
        self.binary.write_text(FAKE)
        self.binary.chmod(self.binary.stat().st_mode | stat.S_IEXEC)
        # An empty checkout: no mock key server is started.
        self.runner = shotrun.Runner(self.binary, self.tmp, self.tmp / "w", xvfb=[])
        self.addCleanup(self.runner.close)

    def test_copies_what_the_run_wrote_and_cleans_up(self):
        with mock.patch.dict(os.environ, {"FAKE_EXIT": "5"}):
            attempt = self.runner.run(shotrun.Request("a"), self.tmp / "dest", "x")
        self.assertEqual(attempt.code, 5)
        self.assertIn("stderr line", attempt.stderr)
        self.assertEqual(attempt.record, {"schema": 1})
        self.assertEqual(attempt.png, self.tmp / "dest" / "x.png")
        self.assertTrue(attempt.json.is_file())
        self.assertFalse((self.tmp / "w" / "run").exists())

    def test_list_and_probe(self):
        self.assertEqual(self.runner.list_scenarios(),
                         {"a": {"size": "auto", "capture_mode": "dialog"}})
        attempt = self.runner.run(shotrun.Request(None), None, "env")
        self.assertEqual((attempt.code, attempt.png, attempt.json), (0, None, None))
        self.assertEqual(attempt.record, {"schema": 1})

    def test_a_missing_binary_is_a_launch_error(self):
        self.runner.binary = self.tmp / "gone"
        attempt = self.runner.run(shotrun.Request("a"), None, "x")
        self.assertIsNone(attempt.code)
        self.assertTrue(attempt.launch_error)


# Like xvfb-run: the application runs as a child of the script it starts.
HANG = r"""#!/bin/sh
sleep 300 &
echo $! >"$HANG_PIDFILE"
wait
"""


def gone(pid: int, within_s: float = 5.0) -> bool:
    """Whether @p pid has exited (a zombie counts) within @p within_s."""
    deadline = time.monotonic() + within_s
    while True:
        try:
            os.kill(pid, 0)
            stat_file = Path(f"/proc/{pid}/stat")
            if stat_file.exists() and stat_file.read_text().split(") ", 1)[1][:1] == "Z":
                return True
        except (ProcessLookupError, FileNotFoundError):
            return True
        if time.monotonic() > deadline:
            return False
        time.sleep(0.05)


@unittest.skipIf(os.name == "nt", "the fake binary is a shell script")
class TimeoutTest(unittest.TestCase):
    def setUp(self):
        self.tmp = short_tempdir("gf")
        self.addCleanup(shutil.rmtree, self.tmp, True)
        self.binary = self.tmp / "gf"
        self.binary.write_text(HANG)
        self.binary.chmod(self.binary.stat().st_mode | stat.S_IEXEC)
        self.pidfile = self.tmp / "pid"
        self.runner = shotrun.Runner(self.binary, self.tmp, self.tmp / "w", xvfb=[])
        self.addCleanup(self.runner.close)

    def test_a_timeout_ends_what_the_binary_started_too(self):
        with mock.patch.object(shotrun, "TIMEOUT_MARGIN_S", 0), \
                mock.patch.dict(os.environ, {"HANG_PIDFILE": str(self.pidfile)}):
            attempt = self.runner.run(shotrun.Request("a", timeout_ms=500), None, "x")
        self.assertIsNone(attempt.code)
        self.assertIn("killed by the runner", attempt.stderr)
        child = int(self.pidfile.read_text())
        alive = not gone(child)
        if alive:
            os.kill(child, signal.SIGKILL)
        self.assertFalse(alive, "the binary's child outlived the run it belonged to")


class GnuPGAgentTest(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, self.tmp, ignore_errors=True)

    def test_every_homedir_a_run_left_gets_its_agents_stopped(self):
        demo = self.tmp / "demo-gnupghome"
        (demo / "private-keys-v1.d").mkdir(parents=True)
        db = self.tmp / "d" / "dbs" / "temp"
        db.mkdir(parents=True)
        (db / "S.gpg-agent").write_text("")
        (self.tmp / "unrelated").mkdir()

        self.assertEqual(shotrun.gnupg_homedirs(self.tmp), sorted([demo, db]))
        with mock.patch.object(shotrun.shutil, "which", return_value="/bin/gpgconf"), \
                mock.patch.object(shotrun.subprocess, "run") as run:
            shotrun.stop_gnupg_agents(self.tmp)
        homes = sorted(Path(c.args[0][2]) for c in run.call_args_list)
        self.assertEqual(homes, sorted([demo, db]))
        for c in run.call_args_list:
            self.assertEqual(c.args[0][0], "/bin/gpgconf")
            self.assertEqual(c.args[0][3:], ["--kill", "all"])

    def test_nothing_runs_without_gpgconf(self):
        (self.tmp / "private-keys-v1.d").mkdir()
        with mock.patch.object(shotrun.shutil, "which", return_value=None), \
                mock.patch.object(shotrun.subprocess, "run") as run:
            shotrun.stop_gnupg_agents(self.tmp)
        run.assert_not_called()

    def test_windows_kills_the_whole_tree(self):
        proc = mock.Mock(pid=4242)
        with mock.patch.object(shotrun.os, "name", "nt"), \
                mock.patch.object(shotrun.subprocess, "run") as run:
            shotrun.end_process_group(proc)
        self.assertEqual(run.call_args.args[0], ["taskkill", "/T", "/F", "/PID", "4242"])
        proc.kill.assert_called_once()


@unittest.skipIf(Image is None, "Pillow is not installed")
class CheckGeometryTest(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix="gfgeo"))
        self.addCleanup(shutil.rmtree, self.tmp, True)

    def record(self, image, window, **extra):
        png = self.tmp / "r.png"
        Image.new("RGBA", image, (240, 240, 240, 255)).save(png)
        record = {"schema": 1, "capture_mode": "window", "dpr": 2, "error": None,
                  "image_size": list(image), "widgets": {}, "missing": [],
                  "layers": [{"name": "window", "rect": window}]}
        record.update(extra)
        return record, png

    def test_window_at_the_requested_size_passes(self):
        record, png = self.record((2200, 1360), [0, 0, 2200, 1360])
        self.assertEqual(shotrun.check_geometry(record, png, (1100, 680)), "")

    def test_window_resized_late_is_caught(self):
        record, png = self.record((2482, 1712), [0, 0, 2482, 1712])
        self.assertIn("size-mismatch", shotrun.check_geometry(record, png, (1100, 680)))

    def test_composite_checks_the_window_layer_not_the_canvas(self):
        record, png = self.record((2400, 1360), [0, 0, 2200, 1360], capture_mode="composite")
        self.assertEqual(shotrun.check_geometry(record, png, (1100, 680)), "")

    def test_record_and_png_must_agree(self):
        record, png = self.record((300, 200), [0, 0, 300, 200])
        self.assertEqual(shotrun.check_geometry(record, png, None), "")
        self.assertIn("does not match", shotrun.check_geometry(
            dict(record, image_size=[10, 10]), png, None))
        self.assertIn("dpr-mismatch", shotrun.check_geometry(dict(record, dpr=1), png, None))
        self.assertIn("capture_mode", shotrun.check_geometry(
            dict(record, capture_mode="x"), png, None))
        self.assertIn("not written", shotrun.check_geometry(record, self.tmp / "none.png", None))
        self.assertIn("error", shotrun.check_geometry(dict(record, error={"r": 1}), png, None))
        json.dumps(record)  # the record stays plain JSON


if __name__ == "__main__":
    unittest.main()
