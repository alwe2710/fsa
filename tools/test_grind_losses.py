"""What grind.py's integrate and publish keep, undo and push. Git is real, in a temporary repository with a worktree
and an origin; the build, the gate, the site data and the notifications are stand-ins.

    python3 tools/test_grind_losses.py
"""

import json
import os
import signal
import subprocess
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest import mock

import coord
import grind
import merge_guard
import merge_unit
import order_check
import regression_check
from test_regression_check import fn, write

GOOD, WORSE, MATCHED, LOST = [fn()], [fn(pct=99.9, credited=False)], [fn(pct=100)], [fn(pct=90)]
IDENTITY = {f"GIT_{who}_{k}": v for who in ("AUTHOR", "COMMITTER") for k, v in (("NAME", "t"), ("EMAIL", "t@example.invalid"))}
real_sh = grind.sh


def git(cwd, *args):
    return real_sh(["git", *args], cwd, check=True).stdout.strip()


class Merges(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.tmp = Path(tmp.name).resolve()
        self.main, self.integ, self.logs = self.tmp / "fsa", self.tmp / "fsa-wt/g2", self.tmp / "fsa-wt/g2-logs"
        self.worker, self.origin = self.tmp / "fsa-wt/g2-w1", self.tmp / "origin.git"
        self.logs.mkdir(parents=True)
        self.calls, self.notes, self.fake = [], [], {}
        for patch in (mock.patch.dict(os.environ, {**IDENTITY, "GIT_CONFIG_GLOBAL": os.devnull, "GIT_CONFIG_NOSYSTEM": "1"}),
                      mock.patch.multiple(grind, MAIN=self.main, INTEG=self.integ, LOGS=self.logs, HALT=self.logs / "HALT",
                                          UNSENT=self.logs / "PUBLISH-PENDING", sh=self.sh,
                                          notify=lambda title, body="": self.notes.append(title),
                                          progress_numbers=lambda _: (1, 1.0, 1.0, 1.0)),
                      mock.patch.multiple(merge_guard, MAIN=self.main, LOGS=self.logs)):
            patch.start()
            self.addCleanup(patch.stop)
        git(self.tmp, "init", "-q", "--bare", "-b", "matching", str(self.origin))
        git(self.tmp, "init", "-q", "-b", "matching", str(self.main))
        (self.main / ".gitignore").write_text("build/\n")
        self.commit(self.main, GOOD)
        git(self.main, "remote", "add", "origin", str(self.origin))
        git(self.main, "push", "-q", "origin", "matching")
        git(self.main, "worktree", "add", "-q", "-b", "grind2", str(self.integ))
        git(self.main, "worktree", "add", "-q", "-b", "grind2-w1", str(self.worker))

    def sh(self, cmd, cwd=None, **kw):
        """Real git; everything else stands in. self.fake: part of a command -> what to do instead of it."""
        text = cmd if isinstance(cmd, str) else " ".join(cmd)
        self.calls.append(text)
        for part, action in self.fake.items():
            if part in text:
                result = action(cwd)
                if result is not None:
                    if kw.get("check") and result.returncode:
                        raise RuntimeError(result.stderr)
                    return result
        if cmd[0] == "git":
            return real_sh(cmd, cwd, **kw)
        if "ninja" in text:
            write(cwd / "build/G4SE01", *json.loads((cwd / "functions.json").read_text()))
        if "site_data.py" in text:
            (cwd / "site.txt").write_text(git(cwd, "rev-parse", "HEAD"))
            git(cwd, "add", "site.txt")
        return self.done("gate: ok\norder_check: 0 unit(s) out of order")

    @staticmethod
    def done(stdout="", code=0, stderr=""):
        return SimpleNamespace(stdout=stdout, stderr=stderr, returncode=code)

    def fails(self, *parts):
        self.fake = {p: lambda _: self.done(code=1, stderr="made to fail") for p in parts}

    def commit(self, wt, functions, name="functions.json"):
        (wt / name).write_text(json.dumps(functions))
        git(wt, "add", "-A")
        git(wt, "commit", "-q", "--allow-empty", "-m", f"change {name}")
        return git(wt, "rev-parse", "HEAD")

    def head(self, wt):
        return git(wt, "rev-parse", "HEAD")

    def at_origin(self):
        return git(self.origin, "rev-parse", "matching")

    def ran(self, text):
        return any(text in c for c in self.calls)

    def integrate(self, functions=None):
        if functions:
            git(self.worker, "reset", "-q", "--hard", "grind2")
            self.commit(self.worker, functions)
        self.calls.clear()
        return grind.integrate(self.worker, "grind2-w1", "game/a.cpp")

    def publish(self, functions=None, accept_loss=()):
        if functions:
            self.commit(self.integ, functions)
        self.calls.clear()
        return grind.publish_once(accept_loss)

    def both(self):
        """(run, checkout it merges into) for integrate and publish."""
        return (self.integrate, self.integ), (self.publish, self.main)

    def restored(self, wt, commit):
        self.assertEqual(self.head(wt), commit)
        self.assertEqual(git(wt, "status", "--porcelain"), "")
        self.assertIsNone(merge_guard.pending())

    def refuses(self, run, wt, functions, text):
        before, origin = self.head(wt), self.at_origin()
        self.assertIn(text, run(functions))
        self.assertTrue(self.ran("git merge -q"))
        self.restored(wt, before)
        self.assertEqual(self.at_origin(), origin)
        for part in ("site_data.py", "git commit", "git push"):
            self.assertFalse(self.ran(part), part)

    # ---- what is kept

    def test_a_clean_change_is_kept_and_pushed(self):
        self.assertEqual(self.integrate(MATCHED), "merged")
        self.assertEqual(self.head(self.integ), self.head(self.worker))
        self.assertIn("published", self.publish())
        self.assertEqual({self.head(self.main), self.at_origin()}, {self.head(self.integ)})
        self.assertEqual(self.publish(), "nothing new")
        self.assertEqual({p.name for p in self.logs.iterdir()}, {"merge.lock", "publish.tsv"})  # nothing pending

    def test_accept_loss(self):
        self.commit(self.main, MATCHED)
        git(self.main, "push", "-q", "origin", "matching")
        git(self.integ, "merge", "-q", "matching")
        self.assertIn("FAILED", self.publish(LOST, ("g",)))
        self.assertIn("published", self.publish(accept_loss=("f",)))

    # ---- what is undone

    def test_a_loss_is_undone(self):
        self.refuses(self.integrate, self.integ, WORSE, "rejected: 1 function(s) regressed")
        self.refuses(self.publish, self.main, WORSE, "FAILED: 1 function(s) regressed")

    def test_fewer_matched_functions_are_refused(self):  # too small for the credit and match % limits
        small = lambda pct: [fn(size=8, pct=pct, credited=False)]
        self.commit(self.main, small(100))
        git(self.integ, "merge", "-q", "matching")
        self.refuses(self.integrate, self.integ, small(99), "matched functions 1 -> 0")

    def test_a_failed_check_is_undone(self):
        gate = lambda _: self.done("gate: checking\nFAIL tools/gen_game.py --check failed:\n  fn_1 edited\ngate: 1 problem(s)", 1)
        for run, wt in self.both():
            self.fake = {"gate.py": gate}
            self.refuses(run, wt, MATCHED, "gate: FAIL tools/gen_game.py --check failed: fn_1 edited")
            for guard in ("credit_map", "gate_problem"):
                self.fake, real, n = {}, getattr(grind, guard), iter((0, 1) if guard == "credit_map" else (1,))
                once = lambda *a: real(*a) if next(n) == 0 else {}["measures"]
                with mock.patch.object(grind, guard, once):
                    self.refuses(run, wt, [fn(pct=100, name=guard)], "KeyError: 'measures'")

    def test_a_failed_site_commit_is_undone_and_can_be_retried(self):
        before = self.head(self.main)
        self.fails("git commit")
        self.assertIn("FAILED", self.publish(MATCHED))
        self.restored(self.main, before)
        self.fake = {}
        self.assertIn("published", self.publish())
        self.assertEqual(self.at_origin(), self.head(self.main))

    def test_a_failed_order_scan_is_not_a_clean_one(self):
        scans = []
        def scan(_):
            scans.append(1)
            return self.done(code=len(scans) > ok and 1, stdout="" if len(scans) > ok else "order_check: 0 unit(s)", stderr="boom")
        self.fake, ok = {"order_check.py": scan}, 0
        before = self.head(self.main)
        self.assertIn("order_check.py failed: boom", self.publish(MATCHED))
        self.assertFalse(self.ran("git merge -q"))
        scans.clear()
        ok = 1
        self.assertIn("order_check.py failed: boom", self.publish())
        self.restored(self.main, before)

    def test_a_conflict_leaves_nothing_behind(self):
        self.commit(self.integ, MATCHED)
        self.commit(self.worker, LOST)
        before = self.head(self.integ)
        self.assertEqual(self.integrate(), "merge conflict")
        self.restored(self.integ, before)
        self.fails("git reset -q --hard")
        with self.assertRaises(merge_guard.Unfinished):
            self.integrate()

    # ---- interrupted, or impossible to undo

    def test_an_interrupted_merge_is_undone(self):
        for run, wt in self.both():
            for number, error in ((signal.SIGINT, KeyboardInterrupt), (signal.SIGTERM, SystemExit)):
                before = self.head(wt)
                handlers = signal.getsignal(signal.SIGINT), signal.getsignal(signal.SIGTERM)
                def interrupt(cwd):  # during the build of the merged tree, and again while that is undone
                    if self.head(cwd) != before or self.ran("git reset -q --hard"):
                        os.kill(os.getpid(), number)
                self.fake = {"ninja": interrupt, "git reset -q --hard": interrupt}
                with mock.patch("os.write"), self.assertRaises(error):
                    run(MATCHED if number == signal.SIGINT else [fn(pct=100, name="g")])
                self.restored(wt, before)
                self.assertEqual((signal.getsignal(signal.SIGINT), signal.getsignal(signal.SIGTERM)), handlers)
                self.fake = {}
            self.assertRegex(run(), "^merged|^published")

    def test_a_failed_undo_stops_every_merge(self):
        def launch(_):
            raise OSError("cannot start git")
        no_op = lambda _: self.done()
        failed = lambda _: self.done(code=1, stderr="index.lock")
        for run, wt in self.both():
            for undo in (failed, launch, no_op):
                before = self.head(wt)
                self.fake = {"git reset -q --hard": undo}
                with self.assertRaises(merge_guard.Unfinished):
                    run(WORSE)
                self.assertTrue(grind.HALT.exists())
                self.assertNotEqual(self.head(wt), before)
                self.fake = {}
                for later in (self.integrate, self.publish):
                    with self.assertRaisesRegex(merge_guard.Unfinished, "grind.py recover"):
                        later()
                    self.assertFalse(self.ran("git merge"))
                for every in (0, 5):
                    with mock.patch("time.sleep", side_effect=AssertionError("retried")), self.assertRaises(SystemExit) as stop:
                        grind.cmd_publish(SimpleNamespace(every=every, accept_loss=None))
                    self.assertIn("FAILED", stop.exception.code)
                with mock.patch("builtins.print"):
                    grind.cmd_recover(None)
                self.restored(wt, before)
                grind.HALT.unlink()

    def test_an_unreadable_head_after_the_undo(self):
        reset = []
        self.fake = {"git reset -q --hard": lambda _: reset.append(1), "git rev-parse HEAD": lambda _: self.done(code=1) if reset else None}
        with self.assertRaises(merge_guard.Unfinished):
            self.integrate(WORSE)
        self.assertEqual(merge_guard.pending()[0], self.integ)

    def test_a_killed_merge_is_found_by_the_next_one(self):
        for run, wt in self.both():
            before = self.head(wt)
            pid = os.fork()
            if not pid:  # a process that dies without any handler or finally
                self.fake = {"ninja": lambda cwd: os._exit(0) if self.head(cwd) != before else None}
                run(MATCHED)
                os._exit(1)
            self.assertEqual(os.waitpid(pid, 0)[1], 0)
            self.assertNotEqual(self.head(wt), before)
            with self.assertRaises(merge_guard.Unfinished):
                run()
            with mock.patch("builtins.print"):
                grind.cmd_recover(None)
            self.restored(wt, before)

    def test_no_merge_without_the_record(self):
        for run, wt in self.both():
            before = self.head(wt)
            with mock.patch.object(merge_guard, "begin", side_effect=OSError("disk full")):
                self.assertIn("disk full", run(MATCHED))
            self.assertFalse(self.ran("git merge -q"))
            self.assertEqual(self.head(wt), before)

    def test_the_other_merge_tools_stop_too(self):
        merge_guard.begin(self.main, self.head(self.main))
        with mock.patch.object(coord, "run") as run, self.assertRaises(merge_guard.Unfinished):
            coord.cmd_promote(SimpleNamespace(apply=True))
        run.assert_not_called()
        with mock.patch.object(coord, "with_claims", lambda *_: {"u": {"state": "accept", "worktree": "w"}}), \
                mock.patch("subprocess.run"), mock.patch.object(coord, "run") as run, self.assertRaises(merge_guard.Unfinished):
            coord.cmd_merge(SimpleNamespace(unit="u", message="m"))
        run.assert_not_called()
        with mock.patch.object(merge_unit, "main") as main, self.assertRaisesRegex(SystemExit, "not merged"):
            merge_unit.guarded()
        main.assert_not_called()

    # ---- the tree the change is compared with

    def test_the_baseline_is_built_from_the_current_commit(self):
        for run, wt in self.both():
            write(wt / "build/G4SE01", *WORSE)  # reports of another commit, consistent and recent
            self.refuses(run, wt, WORSE, "regressed")
        self.fails("ninja")
        for run, _ in self.both():
            self.assertIn("does not build before the merge", run(MATCHED))
            self.assertFalse(self.ran("git merge -q"))

    def test_refused_reports_do_not_survive_a_failed_rebuild(self):
        def build(cwd):
            if self.ran("git reset -q --hard"):
                return self.done(code=1)
        self.fake = {"ninja": build}
        self.assertIn("rejected", self.integrate(WORSE))
        self.assertIn("FSA grind: build failed", self.notes)
        self.assertFalse((self.integ / "build/G4SE01/report_honest.json").exists())

    def test_local_changes_are_not_destroyed(self):
        for run, wt in self.both():
            (wt / ".gitignore").write_text("mine")
            self.assertIn("local changes", run(MATCHED if wt == self.main else None))
            self.assertEqual((wt / ".gitignore").read_text(), "mine")
            git(wt, "checkout", "-q", "--", ".")

    # ---- delivery

    def test_a_push_that_fails_is_tried_again(self):
        def timeout(_):
            raise subprocess.TimeoutExpired("git push", 300)
        for undelivered in (lambda _: self.done(code=1, stderr="rejected"), timeout):
            self.fake = {"git push": undelivered}
            self.assertRegex(self.publish([fn(pct=100, name=str(id(undelivered)))]), "^FAILED: .* on matching, but not pushed")
            commit = self.head(self.main)
            self.assertRegex(self.publish(), "^FAILED")
            self.fake = {}
            self.assertRegex(self.publish(), f"^published {commit[:9]}")
            self.assertEqual(self.at_origin(), commit)
            self.assertEqual(self.publish(), "nothing new")

    def test_a_push_that_arrived_after_all(self):
        def lost_answer(cwd):
            git(cwd, "push", "-q", "origin", "matching")
            raise subprocess.TimeoutExpired("git push", 300)
        self.fake = {"git push": lost_answer}
        self.assertRegex(self.publish(MATCHED), "^FAILED")
        other = self.tmp / "other"
        git(self.tmp, "clone", "-q", str(self.origin), str(other))
        self.commit(other, [], "x")
        git(other, "push", "-q", "origin", "matching")  # origin moved on, so pushing again is rejected
        self.fake = {}
        self.assertRegex(self.publish(), "^published")

    def test_grind2_catches_up(self):
        self.fake = {"git merge -q --ff-only": lambda cwd: self.done(code=1) if cwd == self.integ else None}
        self.assertRegex(self.publish(MATCHED), "^FAILED: .*grind2 can't be fast-forwarded")
        self.assertEqual(self.at_origin(), self.head(self.main))
        before = self.head(self.integ)
        self.assertIn("does not have the last published commit", self.integrate([fn(pct=100, name="g")]))
        self.assertEqual(self.head(self.integ), before)
        self.fake = {}
        self.assertRegex(self.integrate(), "^merge")
        self.assertTrue(grind.contains(self.integ, self.head(self.main)))
        self.assertRegex(self.publish(), "^published|^nothing new")

    def test_the_exit_status_of_publish(self):
        for result, status in (("published 123", 0), ("nothing new", 0), ("FAILED: x", 1), ("main checkout has local changes", 1)):
            with mock.patch.object(grind, "publish_once", lambda _: result), mock.patch("builtins.print"), \
                    self.assertRaises(SystemExit) as stop:
                grind.cmd_publish(SimpleNamespace(every=0, accept_loss=None))
            self.assertEqual(stop.exception.code, status)

    def test_a_changed_tool_restarts_the_publisher(self):
        self.assertFalse(grind.tools_changed())
        self.assertIn(regression_check.__file__, grind.LOADED)
        with mock.patch.dict(grind.LOADED, {regression_check.__file__: 0}), \
                mock.patch("os.execv", side_effect=SystemExit) as execv, self.assertRaises(SystemExit):
            self.publish(MATCHED)
        execv.assert_called_once()
        self.assertFalse(self.ran("git merge"))


class MergeUnit(unittest.TestCase):
    def test_a_gain_does_not_hide_a_lost_match(self):
        before = {"0x1": (8, 100.0, 8, "f"), "0x2": (0, 90.0, 8, "g"), "0x3": (8, 100.0, 8, "h")}
        after = {"0x1": (0, 99.0, 8, "f"), "0x2": (8, 100.0, 8, "g"), "0x3": (8, 100.0, 8, "renamed")}
        self.assertEqual(merge_unit.lost_matches(before, after), ["f 100 -> 99.00 %"])
        self.assertEqual(merge_unit.lost_matches(before, before), [])


class OrderCheck(unittest.TestCase):
    def test_nm_failing(self):
        with tempfile.TemporaryDirectory() as tmp, mock.patch.object(order_check, "ROOT", Path(tmp)), mock.patch("sys.stderr"):
            obj = Path(tmp, "build/G4SE01/src/game/a.o")
            obj.parent.mkdir(parents=True)
            obj.touch()
            for nm in ("false", "/nonexistent/nm"):
                with mock.patch.object(order_check, "NM", nm), self.assertRaises(SystemExit) as stop:
                    order_check.check("game/a.cpp", {}, [])
                self.assertEqual(stop.exception.code, 2)


if __name__ == "__main__":
    unittest.main()
