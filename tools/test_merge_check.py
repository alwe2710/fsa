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
        # GIT_DIR and the like would send all this to a real repository; a developer's config may sign or run hooks
        env = {k: v for k, v in os.environ.items() if not k.startswith("GIT_")}
        patch = mock.patch.dict(os.environ, {**env, "GIT_CONFIG_GLOBAL": os.devnull, "GIT_CONFIG_NOSYSTEM": "1"}, clear=True)
        patch.start()
        self.addCleanup(patch.stop)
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
        def state():
            files = {f: f.read_bytes() for f in Path().rglob("*") if f.is_file() and ".git" not in f.parts}
            return [MC.git(*c)[1] for c in (("for-each-ref",), ("symbolic-ref", "HEAD"), ("status", "--porcelain"), ("diff", "--cached"))], files
        before = state()
        with mock.patch.object(sys, "argv", ["x", "--onto", "matching", *args]), \
                contextlib.redirect_stdout(io.StringIO()) as out:
            code = MC.main()
        self.assertEqual(before, state())
        return code, out.getvalue()

    def advance(self, files):
        self.git("switch", "-q", "matching")
        self.commit(files)

    def built(self, out):
        """{file: text} of the commit it says to build."""
        commit = out.split()[-1]
        return {f: MC.git("show", f"{commit}:{f}")[1] for f in MC.git("ls-tree", "-r", "--name-only", commit)[1].split()}

    def test_a_clean_stack(self):
        self.advance({"src/new.c": "new on matching\n"})
        Path("src/a.c").write_text("staged\n")
        self.git("add", "-A")
        Path("src/a.c").write_text("not staged\n")
        Path("untracked").write_text("x\n")
        for how in ((), ("--squash",)):
            code, out = self.run_check(*how, "one", "two")
            self.assertEqual((code, out.count(": ok")), (0, 2))
            self.assertEqual(self.built(out), {"src/a.c": "a from one", "src/b.c": "b from two", "src/new.c": "new on matching"})

    def test_a_squashed_parent_that_the_child_changes_again(self):
        self.commit({"src/a.c": "a from two\n"})
        self.assertEqual(self.run_check("one", "two")[0], 0)
        code, out = self.run_check("--squash", "one", "two")
        self.assertEqual(code, 1)
        self.assertIn("conflict: src/a.c", out)

    def test_a_revert_that_a_squash_loses(self):
        self.commit({"src/a.c": "a\n"})
        code, out = self.run_check("one", "two")
        self.assertEqual((code, self.built(out)["src/a.c"]), (0, "a"))
        code, out = self.run_check("--squash", "one", "two")
        self.assertEqual(code, 1)
        self.assertIn("not as this ref changes it: src/a.c", out)

    def test_an_old_version_in_a_file_the_child_changes_too(self):
        # `one` renamed x and changed y; the review took x back; `two` changes z in the same file.
        table = lambda x, y, z: "\n".join([x, *"1234567", y, *"1234567", z, ""])
        self.advance({"config/G4SE01/symbols.txt": table("x", "y", "z")})
        self.git("switch", "-q", "-c", "one2")
        self.commit({"config/G4SE01/symbols.txt": table("guess", "good", "z")})
        self.git("switch", "-q", "-c", "two2")
        self.commit({"config/G4SE01/symbols.txt": table("guess", "good", "zz")})
        self.advance({"config/G4SE01/symbols.txt": table("x", "good", "z")})
        code, out = self.run_check("--parent", "one2", "two2")
        self.assertEqual(code, 1)
        self.assertIn("not as this ref changes it: config/G4SE01/symbols.txt", out)

    def test_a_conflict_without_files(self):
        real = MC.git
        tree = real("rev-parse", "one^{tree}")[1]
        fake = lambda *a, **k: (1, tree) if a[0] == "merge-tree" else real(*a, **k)
        with mock.patch.object(MC, "git", fake):
            code, out = self.run_check("one", "two")
        self.assertEqual(code, 1)
        self.assertIn("conflict: (git names no file)\nnot checked, because of the conflict: two", out)

    def test_an_empty_parent(self):
        with self.assertRaisesRegex(SystemExit, "failed"):
            self.run_check("--parent", "", "two")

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
        self.advance({"src/new.c": "new on matching\n"})
        code, out = self.run_check("--independent", "one", "three")
        self.assertEqual((code, out.count(": ok")), (0, 2))
        self.assertEqual(self.built(out), {"src/a.c": "a from one", "src/b.c": "b", "src/c.c": "c", "src/new.c": "new on matching"})
        self.git("switch", "-q", "-c", "four", "matching")
        self.commit({"src/a.c": "a from four\n"})
        self.assertIn("four: PROBLEM\n  conflict: src/a.c", self.run_check("--independent", "one", "three", "four")[1])

    def test_a_conflict(self):
        self.git("switch", "-q", "matching")
        self.commit({"src/a.c": "a from matching\n"})
        code, out = self.run_check("one", "two")
        self.assertEqual(code, 1)
        self.assertIn("conflict: src/a.c", out)
        self.assertIn("not checked, because of the conflict: two", out)
        self.assertNotIn("to build it", out)

    def test_a_version_the_review_took_back(self):
        # `one` was squash-merged, but the review kept the old a.c: merging `two` would bring one's back.
        self.git("switch", "-q", "matching")
        self.commit({"src/c.c": "the rest of one\n"})
        code, out = self.run_check("--parent", "one", "two")
        self.assertEqual(code, 1)
        self.assertIn("not as this ref changes it: src/a.c", out)
        self.assertNotIn("src/b.c", out)
        self.git("config", "diff.relative", "true")
        os.mkdir("elsewhere")  # with diff.relative, git diff shows nothing from here
        os.chdir("elsewhere")
        self.addCleanup(os.chdir, "..")
        with mock.patch.object(sys, "argv", ["x", "--onto", "matching", "--parent", "one", "two"]), contextlib.redirect_stdout(io.StringIO()):
            self.assertEqual(MC.main(), 1)

    def test_other_files_are_pointed_out(self):
        self.commit({"tools/gate.py": "x\n", "configure.py.bak": "x\n", "configure.py": "x\n"})
        code, out = self.run_check("one", "two")
        self.assertEqual(code, 0)
        self.assertIn("look at: tools/gate.py", out)
        self.assertIn("look at: configure.py.bak", out)
        self.assertNotIn("look at: configure.py\n", out)


if __name__ == "__main__":
    unittest.main()
