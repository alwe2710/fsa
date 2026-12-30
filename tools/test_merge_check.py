"""Tests for tools/merge_check.py in a throwaway repository. Run with python3 tools/test_merge_check.py."""
import contextlib
import io
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

import merge_check as MC


class MergeCheck(unittest.TestCase):
    """matching <- one (src/a.c) <- two (src/b.c)"""

    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.addCleanup(os.chdir, os.getcwd())
        os.chdir(tmp.name)
        self.git("init", "-q", "-b", "matching")
        self.commit({"src/a.c": "a\n", "src/b.c": "b\n"})
        self.git("switch", "-q", "-c", "one")
        self.commit({"src/a.c": "a from one\n"})
        self.git("switch", "-q", "-c", "two")
        self.commit({"src/b.c": "b from two\n"})

    def git(self, *args):
        subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@localhost", *args], check=True, capture_output=True)

    def commit(self, files, *flags):
        for path, text in files.items():
            Path(path).parent.mkdir(parents=True, exist_ok=True)
            Path(path).write_text(text)
        self.git("add", "-A")
        self.git("commit", "-q", "-m", "x", *flags)

    def run_check(self, *args):
        before = MC.git("for-each-ref")[1], MC.git("status", "--porcelain")[1]
        with mock.patch.object(sys, "argv", ["x", "--onto", "matching", *args]), \
                contextlib.redirect_stdout(io.StringIO()) as out:
            code = MC.main()
        self.assertEqual(before, (MC.git("for-each-ref")[1], MC.git("status", "--porcelain")[1]))
        return code, out.getvalue()

    def test_a_clean_stack(self):
        code, out = self.run_check("one", "two")
        self.assertEqual((code, out.count(": ok")), (0, 2))
        built = out.split()[-1]
        self.assertEqual(MC.git("show", f"{built}:src/b.c")[1], "b from two")

    def test_a_stale_parent(self):
        self.git("switch", "-q", "one")
        self.commit({"src/c.c": "added after two branched\n"})
        code, out = self.run_check("one", "two")
        self.assertEqual(code, 1)
        self.assertIn("two: PROBLEM\n  stale parent", out)

    def test_independent_branches(self):
        self.git("switch", "-q", "-c", "three", "matching")
        self.commit({"src/c.c": "c\n"})
        self.assertIn("three: PROBLEM\n  stale parent", self.run_check("one", "three")[1])
        code, out = self.run_check("--independent", "one", "three")
        self.assertEqual((code, out.count(": ok")), (0, 2))
        self.git("switch", "-q", "-c", "four", "matching")
        self.commit({"src/a.c": "a from four\n"})
        self.assertIn("four: PROBLEM\n  conflict: src/a.c", self.run_check("--independent", "one", "three", "four")[1])

    def test_a_conflict(self):
        self.git("switch", "-q", "matching")
        self.commit({"src/a.c": "a from matching\n"})
        code, out = self.run_check("one", "two")
        self.assertEqual(code, 1)
        self.assertIn("conflict: src/a.c", out)
        self.assertNotIn("two:", out)
        self.assertNotIn("to build it", out)

    def test_a_version_the_review_took_back(self):
        # `one` was squash-merged, but the review kept the old a.c: merging `two` would bring one's back.
        self.git("switch", "-q", "matching")
        self.commit({"src/c.c": "the rest of one\n"})
        code, out = self.run_check("--parent", "one", "two")
        self.assertEqual(code, 1)
        self.assertIn("unexpected file: src/a.c", out)
        self.assertNotIn("src/b.c", out)

    def test_other_files_are_pointed_out(self):
        self.commit({"tools/gate.py": "x\n"})
        code, out = self.run_check("one", "two")
        self.assertEqual(code, 0)
        self.assertIn("look at: tools/gate.py", out)


if __name__ == "__main__":
    unittest.main()
