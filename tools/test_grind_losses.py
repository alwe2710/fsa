"""What grind.py publish and integrate do with regression_check's answer; git, ninja and the push are stand-ins.

    python3 tools/test_grind_losses.py
"""

import shutil
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest import mock

import grind
from test_regression_check import fn, write

GOOD, WORSE = [fn()], [fn(pct=99.9, credited=False)]
LOST = [fn(pct=90)]
MATCHED = [fn(pct=100)]


class Losses(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.tmp = Path(tmp.name)
        (self.tmp / "logs").mkdir()
        self.calls, self.builds = [], []
        for name, value in dict(MAIN=self.tmp / "main", INTEG=self.tmp / "integ", LOGS=self.tmp / "logs", sh=self.sh,
                                head=lambda wt: wt.name, notify=lambda *_: None, progress_numbers=lambda _: None).items():
            patch = mock.patch.object(grind, name, value)
            patch.start()
            self.addCleanup(patch.stop)

    def sh(self, cmd, cwd=None, **_):
        """Every command succeeds; each build writes the next set of reports."""
        cmd = cmd if isinstance(cmd, str) else " ".join(cmd)
        self.calls.append(cmd)
        if "ninja" in cmd and self.builds:
            self.reports(Path(cwd), self.builds.pop(0))
        out = {"--abbrev-ref": "matching", "--show-current": "branch", "gen_game": "check: ok", "gate.py": "gate: ok"}
        return SimpleNamespace(stdout=next((v for k, v in out.items() if k in cmd), ""), stderr="",
                               returncode=int("--is-ancestor" in cmd))

    def reports(self, checkout, functions):
        shutil.rmtree(checkout / "build", ignore_errors=True)
        if functions is not None:
            write(checkout / "build/G4SE01", *functions)

    def ran(self, text):
        return any(text in c for c in self.calls)

    def publish(self, before, after, accept_loss=()):
        self.reports(grind.MAIN, before)
        self.builds = [after]
        return grind.publish_once(accept_loss)

    def integrate(self, before, *builds):
        self.reports(grind.INTEG, before)
        self.builds = list(builds)
        return grind.integrate(self.tmp, "branch", "game/a.cpp")

    def test_publish_pushes_a_clean_change(self):
        self.assertIn("published", self.publish(GOOD, MATCHED))
        self.assertTrue(self.ran("git push"))

    def test_publish_undoes_a_loss(self):
        for before, after in ((GOOD, WORSE), (MATCHED, LOST), (GOOD, None)):
            self.calls.clear()
            self.assertIn("FAILED", self.publish(before, after))
            self.assertTrue(self.ran("git reset -q --hard main"))
            self.assertFalse(self.ran("git push"))

    def test_publish_needs_a_baseline(self):
        self.assertIn("run ninja", self.publish(None, GOOD))
        self.assertFalse(self.ran("git merge -q"))

    def test_publish_passes_accept_loss_on(self):
        self.assertIn("published", self.publish(MATCHED, LOST, ("f",)))
        self.assertIn("FAILED", self.publish(MATCHED, LOST, ("g",)))

    def test_integrate(self):
        self.assertEqual(self.integrate(GOOD, MATCHED), "merged")
        self.assertFalse(self.ran("git reset"))
        self.assertIn("rejected: 1 function(s) regressed", self.integrate(GOOD, WORSE))
        self.assertTrue(self.ran("git reset -q --hard integ"))

    def test_integrate_builds_a_missing_baseline(self):
        self.assertEqual(self.integrate(None, GOOD, MATCHED), "merged")
        self.assertIn("rejected", self.integrate(None, GOOD, WORSE))
        self.calls.clear()
        self.assertIn("not merged", self.integrate(None, None))
        self.assertFalse(self.ran("git merge -q"))


if __name__ == "__main__":
    unittest.main()
