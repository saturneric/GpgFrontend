#!/usr/bin/env python3
# Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
# SPDX-License-Identifier: GPL-3.0-or-later
"""scripts/battle/battle.py, the battle scenario runner: which runs a tier
selects, how a run is judged, retries and flakes, the self-test gate and the
reports. A fake binary stands in for the application.
"""

import json
import os
import stat
import sys
import tempfile
import textwrap
import unittest
import xml.etree.ElementTree as ET
from dataclasses import asdict
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parent.parent.parent
BATTLE = ROOT / "scripts" / "battle"
if str(BATTLE) not in sys.path:
    sys.path.insert(0, str(BATTLE))

import battle  # noqa: E402
import shotrun  # noqa: E402
import suites  # noqa: E402

LISTING = ("text-round-trip\tsmoke\tgnupg,rpgp\t1\n"
           "key-expiry\tfull\tgnupg,rpgp\t1\n"
           "gnupg-only\tsmoke,needs:gnupg\tgnupg\t1\n"
           "restart\tfull\tgnupg\t2\n"
           "pinned\tfull,needs:pinentry\tgnupg,rpgp\t1\n"
           "online\tfull,needs:net\tgnupg\t1\n"
           "broken line\n")

# Stands in for the screenshot-mode binary. A run's outcome comes from
# FAKE_PLAN, a JSON map of "<scenario>-<engine>" to a list of exit codes, one
# per attempt (the last repeats); a self-test exits with its own code unless
# the plan names it. Attempts are counted in the folder FAKE_COUNTS, a file
# per run grown by one byte an attempt: runs side by side (-j 2) would lose
# counts, or read half a file, sharing one.
FAKE_BINARY = textwrap.dedent("""\
    #!{python}
    import json, os, sys
    from pathlib import Path
    args = sys.argv[1:]
    if "--battle-list" in args:
        sys.stdout.write({listing!r})
        sys.exit(0)
    if "--module-status" in args:
        loaded = int(os.environ.get("FAKE_MODULES", "2"))
        Path(args[args.index("--module-status") + 1]).write_text(json.dumps(
            {{"discovered": loaded, "loaded": loaded, "refused": 0,
              "loaded_modules": ["m%d" % i for i in range(loaded)]}}))
        sys.exit(0)
    value = lambda flag: args[args.index(flag) + 1]
    name = value("--battle") + "-" + value("--engine")
    if "--battle-stage" in args:
        name += "-stage-" + value("--battle-stage")
        # A later stage finds what the first left in the home.
        marker = Path(os.environ["HOME"]) / "stage-marker"
        if value("--battle-stage") == "1":
            marker.write_text("1")
        elif not marker.exists() or "--temp-profile" in args:
            sys.exit(2)
    selftests = {{"battle-selftest-respond": 0, "battle-selftest-modal": 5,
                  "battle-selftest-check": 7, "battle-selftest-unmet": 7,
                  "battle-selftest-timeout": 3, "battle-selftest-prim-moves": 0,
                  "battle-selftest-prim-menu": 2, "battle-selftest-prim-outcome": 7}}
    plan = json.loads(os.environ.get("FAKE_PLAN") or "{{}}")
    counts_dir = Path(os.environ["FAKE_COUNTS"])
    counts_dir.mkdir(exist_ok=True)
    with open(counts_dir / name, "ab") as tally:
        tally.write(b"x")
    counts = {{name: (counts_dir / name).stat().st_size}}
    codes = plan.get(name, [selftests.get(value("--battle"), 0)])
    code = codes[min(counts[name], len(codes)) - 1]
    if name in (os.environ.get("FAKE_NET") or "").split(","):
        import urllib.request
        proxy = "http://" + os.environ["GF_SCREENSHOT_KEYSERVER_PROXY"]
        opener = urllib.request.build_opener(urllib.request.ProxyHandler({{"http": proxy}}))
        try:
            opener.open("http://updates.example.com/check", timeout=10).read()
        except Exception:
            pass
    out = Path(value("--battle-out"))
    out.mkdir(parents=True, exist_ok=True)
    error = None if code == 0 else {{"code": code, "reason": "check-failed", "detail": "fake"}}
    record = {{"schema": 1, "scenario": value("--battle"), "engine": value("--engine"),
               "ok": code == 0, "error": error,
               "env": {{"build_commit": "abc123", "qt_version": "6.10.3"}},
               "checks": [{{"label": "decrypt-ok", "ok": code == 0, "detail": "status=2"}}]}}
    (out / "result.json").write_text(json.dumps(record))
    if code:
        (out / "window-1.png").write_bytes(b"png")
    sys.stderr.write("fake stderr for " + name + "\\n")
    sys.stdout.write("fake stdout for " + name + "\\n")
    sys.exit(code)
    """)


def short_tempdir(prefix: str) -> Path:
    # Short, so a work root inside it stays within the socket budget.
    return Path(tempfile.mkdtemp(prefix=prefix, dir="/tmp" if os.name != "nt" else None))


class ListTest(unittest.TestCase):
    def test_reads_name_tags_engines_and_stages(self):
        scenarios = battle.parse_battle_list(LISTING)
        self.assertEqual([s.name for s in scenarios],
                         ["text-round-trip", "key-expiry", "gnupg-only", "restart", "pinned",
                          "online"])
        self.assertEqual(scenarios[2].tags, ("smoke", "needs:gnupg"))
        self.assertEqual(scenarios[2].engines, ("gnupg",))
        self.assertEqual([s.stages for s in scenarios], [1, 1, 1, 2, 1, 1])

    def test_an_older_binary_without_stages_lists_one(self):
        self.assertEqual(battle.parse_battle_list("a\tsmoke\tgnupg\n")[0].stages, 1)


class SelectTest(unittest.TestCase):
    scenarios = battle.parse_battle_list(LISTING)

    def names(self, jobs):
        return [j.name for j in jobs]

    def test_smoke_takes_the_smoke_tag_on_each_engine_it_supports(self):
        jobs = battle.select_jobs(self.scenarios, "smoke", [], battle.ENGINES)
        self.assertEqual(self.names(jobs), ["text-round-trip-gnupg", "text-round-trip-rpgp",
                                            "gnupg-only-gnupg"])

    def test_full_takes_everything(self):
        jobs = battle.select_jobs(self.scenarios, "full", [], battle.ENGINES)
        self.assertEqual(len(jobs), 9)

    def test_engine_narrows(self):
        jobs = battle.select_jobs(self.scenarios, "full", [], ("rpgp",))
        self.assertEqual(self.names(jobs), ["text-round-trip-rpgp", "key-expiry-rpgp",
                                            "pinned-rpgp"])

    def test_patterns_match_scenario_or_run(self):
        jobs = battle.select_jobs(self.scenarios, "full", ["key-*", "text-round-trip-rpgp"],
                                  battle.ENGINES)
        self.assertEqual(self.names(jobs), ["text-round-trip-rpgp", "key-expiry-gnupg",
                                            "key-expiry-rpgp"])

    def test_a_pattern_matching_nothing_is_a_usage_error(self):
        with self.assertRaises(shotrun.UsageError):
            battle.select_jobs(self.scenarios, "smoke", ["key-*"], battle.ENGINES)


class EvaluateTest(unittest.TestCase):
    def test_reasons(self):
        ok = battle.Attempt([], 0, record={"ok": True})
        self.assertEqual(battle.evaluate(ok), ("", ""))
        self.assertEqual(battle.evaluate(battle.Attempt([], 0))[0], "no-output")
        self.assertEqual(battle.evaluate(battle.Attempt([], 0, record={"ok": False}))[0],
                         "record-not-ok")
        self.assertEqual(battle.evaluate(battle.Attempt([], None, launch_error="x"))[0],
                         "launch-failed")
        self.assertEqual(battle.evaluate(battle.Attempt([], None))[0], "timeout")
        failed = battle.Attempt([], 7, record={"error": {"reason": "check-failed",
                                                         "detail": "decrypt-ok"}})
        self.assertEqual(battle.evaluate(failed), ("check-failed", "check-failed (decrypt-ok)"))
        self.assertEqual(battle.evaluate(battle.Attempt([], 5))[0], "unexpected-modal")

    def test_failed_checks_lists_only_the_failures(self):
        record = {"checks": [{"label": "a", "ok": True}, {"label": "b", "ok": False, "detail": "d"}]}
        self.assertEqual(battle.failed_checks(record), ["b: d"])
        self.assertEqual(battle.failed_checks(None), [])


class CommandTest(unittest.TestCase):
    def test_passes_scenario_engine_demo_data_and_pinentry(self):
        with mock.patch.object(shotrun, "resolve_binary", lambda p: Path(p)):
            runner = battle.BattleRunner(Path("/bin/gf"), Path("/repo"), Path("/tmp/w"), xvfb=[],
                                         pinentry=Path("/p.py"), timeout_ms=5000)
        cmd = runner.command(battle.Job("text-round-trip", "rpgp"), Path("/w/o"))
        value = lambda flag: cmd[cmd.index(flag) + 1]  # noqa: E731
        self.assertEqual(cmd[:4], ["/bin/gf", "--temp-profile", "--battle", "text-round-trip"])
        self.assertEqual(value("--engine"), "rpgp")
        self.assertEqual(value("--battle-out"), str(Path("/w/o")))
        self.assertEqual(value("--battle-pinentry"), str(Path("/p.py")))
        self.assertEqual(value("--timeout"), "5000")
        self.assertEqual(Path(value("--demo-gnupghome")), Path("/repo/resource/shot/demo-gnupghome"))
        cmd = runner.command(battle.Job("x", "gnupg"), Path("/w/o"), 1000)
        self.assertEqual(cmd[cmd.index("--timeout") + 1], "1000")
        self.assertNotIn("--battle-stage", cmd)
        self.assertNotIn("--log-level", cmd)
        cmd = runner.command(battle.Job("x", "gnupg"), Path("/w/o"), log_level="debug")
        self.assertEqual(cmd[cmd.index("--log-level") + 1], "debug")

    def test_a_staged_run_names_its_stage_on_a_lasting_profile(self):
        with mock.patch.object(shotrun, "resolve_binary", lambda p: Path(p)):
            runner = battle.BattleRunner(Path("/bin/gf"), Path("/repo"), Path("/tmp/w"), xvfb=[])
        cmd = runner.command(battle.Job("restart", "gnupg", stages=2), Path("/w/o"), stage=2)
        self.assertNotIn("--temp-profile", cmd)
        self.assertEqual(cmd[cmd.index("--battle-stage") + 1], "2")

    def test_a_staged_job_on_a_portable_build_runs_its_own_copy(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp) / "portable"
            (root / "bin").mkdir(parents=True)
            (root / "bin" / "GpgFrontend.exe").write_text("exe")
            runner = battle.BattleRunner(root, Path("/repo"), Path(tmp) / "w", xvfb=[])
            work = Path(tmp) / "slot"
            staged = battle.Job("restart", "gnupg", stages=2)
            first = runner.stage_binary(staged, work, 1)
            self.assertEqual(first, work / "app" / "bin" / "GpgFrontend.exe")
            self.assertEqual(first.read_text(), "exe")
            (work / "app" / "profile-of-stage-1").write_text("kept")
            self.assertEqual(runner.stage_binary(staged, work, 2), first)
            self.assertTrue((work / "app" / "profile-of-stage-1").is_file())
            self.assertEqual(runner.stage_binary(battle.Job("x", "gnupg"), work, 1),
                             runner.binary)
            plain = Path(tmp) / "gf"
            plain.write_text("exe")
            other = battle.BattleRunner(plain, Path("/repo"), Path(tmp) / "w", xvfb=[])
            self.assertIsNone(other.portable_root())
            self.assertEqual(other.stage_binary(staged, work, 1), plain)

    def test_without_a_pinentry_gnupg_runs_that_need_one_are_skipped(self):
        with mock.patch.object(shotrun, "resolve_binary", lambda p: Path(p)):
            runner = battle.BattleRunner(Path("/bin/gf"), Path("/repo"), Path("/tmp/w"), xvfb=[],
                                         pinentry=None)
        self.assertTrue(runner.skips(battle.Job("pinned", "gnupg", ("needs:pinentry",))))
        self.assertFalse(runner.skips(battle.Job("pinned", "rpgp", ("needs:pinentry",))))
        self.assertFalse(runner.skips(battle.Job("plain", "gnupg")))
        self.assertNotIn("--battle-pinentry", runner.command(battle.Job("x", "gnupg"), Path("/o")))


class ReportTest(unittest.TestCase):
    def report(self, statuses, error=None):
        results = []
        for i, status in enumerate(statuses):
            r = battle.Result(f"s{i}", "gnupg", ["smoke"], status=status, attempts=1 if status != "flaky" else 2,
                              seconds=1.0, dir=f"runs/s{i}-gnupg")
            if status != "passed":
                r.reason, r.detail = "check-failed", "decrypt-ok"
            results.append(r)
        return battle.build_report("smoke", ("gnupg",), "gf", {"build_commit": "abc"}, error, [], results)

    def test_skipped_runs_do_not_fail(self):
        report = self.report(["passed", "skipped"])
        self.assertEqual(report["skipped"], 1)
        self.assertEqual(battle.exit_status(report, allow_flaky=False), 0)
        suite = ET.fromstring(battle.junit_xml(report))
        self.assertEqual(suite.get("skipped"), "1")
        self.assertIsNotNone(suite.findall("testcase")[1].find("skipped"))

    def test_flaky_is_not_green_unless_allowed(self):
        report = self.report(["passed", "flaky"])
        self.assertEqual((report["passed"], report["flaky"], report["failed"]), (1, 1, 0))
        self.assertEqual(battle.exit_status(report, allow_flaky=False), 1)
        self.assertEqual(battle.exit_status(report, allow_flaky=True), 0)
        self.assertEqual(battle.exit_status(self.report(["passed"]), False), 0)
        self.assertEqual(battle.exit_status(self.report(["failed"]), True), 1)
        error = {"stage": "selftest", "reason": "harness-broken", "detail": "x"}
        self.assertEqual(battle.exit_status(self.report([], error), True), 1)

    def test_junit_marks_failures_and_flakes(self):
        report = self.report(["passed", "failed", "flaky"])
        suite = ET.fromstring(battle.junit_xml(report))
        self.assertEqual(suite.get("tests"), "3")
        self.assertEqual(suite.get("failures"), "2")
        types = [case.find("failure").get("type") if case.find("failure") is not None else None
                 for case in suite.findall("testcase")]
        self.assertEqual(types, [None, "check-failed", "flaky"])

    def test_summary_names_the_bad_runs_and_the_manual_list(self):
        summary = battle.summary_markdown(self.report(["passed", "failed"]))
        self.assertIn("| s1 (gnupg) | failed | check-failed |", summary)
        self.assertNotIn("| s0 ", summary)
        self.assertIn("smart card", summary)

    def test_a_failed_suite_fails_the_run(self):
        results = [battle.Result("s0", "gnupg", ["smoke"], status="passed", attempts=1)]
        suite_results = [suites.SuiteResult("module-status", "failed", 9.0, "1 refused", "b")]
        report = battle.build_report("smoke", ("gnupg",), "gf", None, None, [], results,
                                     suite_results)
        self.assertEqual([s["status"] for s in report["suites"]], ["failed"])
        self.assertEqual(battle.exit_status(report, allow_flaky=True), 1)
        report["suites"].pop()
        self.assertEqual(battle.exit_status(report, allow_flaky=False), 0)
        report["suites"].append(asdict(suite_results[0]))
        junit = ET.fromstring(battle.junit_xml(report))
        self.assertEqual((junit.get("tests"), junit.get("failures")), ("2", "1"))
        cases = [c for c in junit.findall("testcase") if c.get("classname") == "battle.suite"]
        self.assertEqual([c.find("failure") is None for c in cases], [False])
        self.assertIn("Suite module-status: failed (9.0s), 1 refused",
                      battle.summary_markdown(report))

    def test_followup_scenarios_lead_the_manual_list(self):
        r = battle.Result("cards", "gnupg", ["full", "manual-followup"], status="passed")
        report = battle.build_report("full", ("gnupg",), "gf", None, None, [], [r])
        self.assertTrue(report["manual"][0].startswith("- cards:"))


@unittest.skipIf(os.name == "nt", "the fake binary is a script")
class ConsoleTest(unittest.TestCase):
    def test_a_character_the_console_cannot_show_is_escaped(self):
        import io
        raw = io.BytesIO()
        console = io.TextIOWrapper(raw, encoding="cp1252", errors="strict")
        with mock.patch.object(sys, "stdout", console), \
                mock.patch.object(sys, "stderr", console):
            battle.tolerate_console_encoding()
            print("10:00\u202fAM", flush=True)
        self.assertEqual(raw.getvalue().replace(b"\r", b""), b"10:00\\u202fAM\n")


class EndToEndTest(unittest.TestCase):
    def setUp(self):
        self.tmp = short_tempdir("gfbt-")
        self.binary = self.tmp / "gf"
        self.binary.write_text(FAKE_BINARY.format(python=sys.executable, listing=LISTING))
        self.binary.chmod(self.binary.stat().st_mode | stat.S_IXUSR)
        self.counts = self.tmp / "counts"
        self.out = self.tmp / "out"
        self.env = {shotrun.NO_XVFB_ENV: "1", "FAKE_COUNTS": str(self.counts), "FAKE_PLAN": ""}
        # The runner's slots in /dev/shm have fixed names: a real battle on
        # this machine would share them with the test.
        (self.tmp / "shm").mkdir()
        shm = mock.patch.object(shotrun, "SHM_DIR", self.tmp / "shm")
        shm.start()
        self.addCleanup(shm.stop)

    def tearDown(self):
        import shutil
        shutil.rmtree(self.tmp, ignore_errors=True)

    def main(self, *args, plan=None):
        env = dict(self.env, FAKE_PLAN=json.dumps(plan or {}))
        with mock.patch.dict(os.environ, env):
            return battle.main(["--binary", str(self.binary), "--out", str(self.out),
                                "--work-root", str(self.tmp / "w"), "--summary", str(self.tmp / "s.md"),
                                *args])

    def report(self):
        return json.loads((self.out / "report.json").read_text())

    def test_all_pass(self):
        self.assertEqual(self.main("-j", "2"), 0)
        report = self.report()
        self.assertEqual(report["passed"], 3)
        self.assertEqual(report["commit"], "abc123")
        self.assertTrue(all(s["ok"] for s in report["selftests"]))
        self.assertTrue((self.out / "junit.xml").is_file())
        self.assertTrue((self.out / "runs" / "text-round-trip-rpgp" / "attempt-1" / "result.json").is_file())
        self.assertIn("fake stderr", (self.out / "runs" / "text-round-trip-rpgp" / "attempt-1"
                                      / "stderr.log").read_text())
        # Where the application logs on Windows.
        self.assertIn("fake stdout", (self.out / "runs" / "text-round-trip-rpgp" / "attempt-1"
                                      / "stdout.log").read_text())

    def test_a_run_that_reaches_out_fails_unless_it_needs_the_network(self):
        with mock.patch.dict(os.environ, {"FAKE_NET": "text-round-trip-gnupg,online-gnupg"}):
            self.assertEqual(self.main("--tier", "full", "-k", "text-round-trip,online"), 1)
        results = {r["scenario"] + "-" + r["engine"]: r for r in self.report()["results"]}
        failed = results["text-round-trip-gnupg"]
        self.assertEqual((failed["status"], failed["reason"]), ("failed", "network-used"))
        self.assertIn("GET updates.example.com/check", failed["detail"])
        self.assertEqual(failed["attempts"], 1)  # not retried
        self.assertTrue((self.out / failed["dir"] / "attempt-1" / "network.log").is_file())
        self.assertEqual(results["online-gnupg"]["status"], "passed")
        self.assertEqual(results["text-round-trip-rpgp"]["status"], "passed")

    def test_the_module_status_suite_checks_the_build_record(self):
        (self.tmp / "build-info.json").write_text(json.dumps({"modules": {"a": "1", "b": "2"}}))
        self.assertEqual(self.main("-k", "text-round-trip", "--suite", "module-status"), 0)
        suite = self.report()["suites"][0]
        self.assertEqual((suite["name"], suite["status"]), ("module-status", "passed"))
        self.assertEqual(suite["detail"], "all 2 module(s) loaded, none refused")
        self.assertTrue((self.out / suite["log"]).is_file())

        with mock.patch.dict(os.environ, {"FAKE_MODULES": "1"}):
            self.assertEqual(self.main("-k", "text-round-trip", "--suite", "module-status"), 1)
        self.assertEqual(self.report()["suites"][0]["status"], "failed")

    def test_the_unit_tests_are_not_a_suite(self):
        # run_tests.sh runs them, and runs the battle as one of its phases.
        with mock.patch("sys.stderr"), self.assertRaises(SystemExit) as raised:
            self.main("-k", "text-round-trip", "--suite", "unit")
        self.assertEqual(raised.exception.code, 2)

    def test_stages_share_one_home_and_stop_at_the_first_failure(self):
        self.assertEqual(self.main("--tier", "full", "-k", "restart"), 0)
        result = self.report()["results"][0]
        self.assertEqual(result["status"], "passed")
        attempt = self.out / "runs" / "restart-gnupg" / "attempt-1"
        self.assertTrue((attempt / "stage-1" / "result.json").is_file())
        self.assertTrue((attempt / "stage-2" / "result.json").is_file())
        self.assertEqual(self.main("--tier", "full", "-k", "restart", "--retries", "0",
                                   plan={"restart-gnupg-stage-1": [7]}), 1)
        result = self.report()["results"][0]
        self.assertTrue(result["detail"].startswith("stage 1: "))
        self.assertFalse((attempt / "stage-2").exists())
    def test_a_pass_on_retry_is_flaky(self):
        rc = self.main("-k", "text-round-trip-gnupg", plan={"text-round-trip-gnupg": [7, 0]})
        self.assertEqual(rc, 1)
        result = self.report()["results"][0]
        self.assertEqual((result["status"], result["attempts"], result["reason"]),
                         ("flaky", 2, "check-failed"))
        self.assertTrue((self.out / "runs" / "text-round-trip-gnupg" / "attempt-1" / "window-1.png").is_file())
        self.assertEqual(self.main("-k", "text-round-trip-gnupg", "--allow-flaky",
                                   plan={"text-round-trip-gnupg": [7, 0]}), 0)

    def test_a_retry_runs_with_the_debug_log(self):
        self.main("-k", "text-round-trip-gnupg", plan={"text-round-trip-gnupg": [7, 0]})
        runs = self.out / "runs" / "text-round-trip-gnupg"
        first = (runs / "attempt-1" / "stderr.log").read_text().splitlines()[0]
        retry = (runs / "attempt-2" / "stderr.log").read_text().splitlines()[0]
        self.assertNotIn("--log-level", first)
        self.assertIn("--log-level debug", retry)

    def test_a_work_folder_that_cannot_be_prepared_fails_only_its_run(self):
        real = battle.BattleRunner.run

        def run(runner, job, *args, **kwargs):
            if job.name == "text-round-trip-gnupg":
                raise OSError(145, "The directory is not empty")
            return real(runner, job, *args, **kwargs)

        with mock.patch.object(battle.BattleRunner, "run", run):
            self.assertEqual(self.main("-k", "text-round-trip", "--retries", "0"), 1)
        report = self.report()
        self.assertIsNone(report["error"])
        results = {r["scenario"] + "-" + r["engine"]: r for r in report["results"]}
        failed = results["text-round-trip-gnupg"]
        self.assertEqual((failed["status"], failed["reason"]), ("failed", "work-folder"))
        self.assertIn("not empty", failed["detail"])
        self.assertEqual(results["text-round-trip-rpgp"]["status"], "passed")

    def test_a_failure_keeps_its_checks_and_stops_after_the_retries(self):
        rc = self.main("-k", "gnupg-only", "--retries", "2", plan={"gnupg-only-gnupg": [7]})
        self.assertEqual(rc, 1)
        result = self.report()["results"][0]
        self.assertEqual((result["status"], result["attempts"]), ("failed", 3))
        self.assertEqual(result["failed_checks"], ["decrypt-ok: status=2"])

    def test_a_usage_failure_is_not_retried(self):
        self.main("-k", "gnupg-only", plan={"gnupg-only-gnupg": [2]})
        result = self.report()["results"][0]
        self.assertEqual((result["reason"], result["attempts"]), ("usage-or-precondition", 1))

    def test_a_broken_selftest_stops_the_run(self):
        rc = self.main(plan={"battle-selftest-modal-gnupg": [0]})
        self.assertEqual(rc, 1)
        report = self.report()
        self.assertEqual(report["error"]["reason"], "harness-broken")
        self.assertIn("battle-selftest-modal", report["error"]["detail"])
        self.assertEqual(report["results"], [])

    def test_list_prints_the_runs_without_running(self):
        with mock.patch.dict(os.environ, self.env):
            with mock.patch("sys.stdout") as stdout:
                rc = battle.main(["--binary", str(self.binary), "--list", "--tier", "full",
                                  "--work-root", str(self.tmp / "w")])
        self.assertEqual(rc, 0)
        printed = "".join(call.args[0] for call in stdout.write.call_args_list)
        self.assertIn("key-expiry\trpgp\tfull", printed)
        self.assertFalse(self.counts.exists())

    def test_refuses_to_empty_a_folder_that_is_not_an_earlier_output(self):
        self.out.mkdir()
        (self.out / "precious").write_text("x")
        self.assertEqual(self.main(), 2)
        self.assertTrue((self.out / "precious").exists())


if __name__ == "__main__":
    unittest.main()
