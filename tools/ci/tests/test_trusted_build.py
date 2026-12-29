import hashlib
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import trusted_build as tb  # noqa: E402


def git(cwd, *args):
    return subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@example.invalid", *args], cwd=cwd,
                          check=True, capture_output=True, text=True).stdout.strip()


class FakeEngine(tb.Engine):
    """Records each container instead of starting it; `build` stands in for its effect."""

    def __init__(self, build):
        super().__init__("docker")
        self.calls, self.build = [], build

    def image(self, workspace):
        return "image"

    def run(self, image, workspace, script, log, timeout, **options):
        self.calls.append((script, workspace, options))
        return self.build(script, workspace)


class TrustedBuild(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.tmp = Path(tmp.name).resolve()
        self.public, self.root, out = self.tmp / "public", self.tmp / "root", self.tmp / "out"
        for path in (self.public / "tools", self.root / "orig/sys", out):
            path.mkdir(parents=True)
        git(self.public, "init", "-q", "-b", "matching")
        self.commit("tracked.txt", "x")
        self.base = self.commit("tools/gate.py", "base gate")
        git(self.public, "checkout", "-q", "-b", "pr")
        self.sha = self.commit("a.c", "head")
        self.publish()
        self.engine = FakeEngine(self.build)
        self.failing = set()
        self.builder = tb.Builder(self.root, str(self.public), self.engine, out, 1)
        loads = mock.patch.object(tb.compare_progress, "load", side_effect=lambda w: (w / tb.compare_progress.REPORT).read_text())
        self.compared = []
        compares = mock.patch.object(tb.compare_progress, "compare", side_effect=self.compare)
        for patch in (loads, compares, mock.patch.object(self.builder, "check_inputs")):
            patch.start()
            self.addCleanup(patch.stop)
        self.regressions = []

    def commit(self, name, text):
        (self.public / name).write_text(text)
        git(self.public, "add", "-A")
        git(self.public, "commit", "-q", "-m", name)
        return git(self.public, "rev-parse", "HEAD")

    def publish(self):
        git(self.public, "update-ref", "refs/pull/7/head", "pr")

    def compare(self, base, head):
        self.compared.append((base, head))
        return {"regressions": self.regressions, "warnings": [], "totals": {}, "lost_units": [], "new_units": [],
                "functions": dict.fromkeys(("matched", "improved", "lost", "worse", "unstructured"), [])}

    def build(self, script, workspace):
        if any(part in script for part in self.failing):
            return 1
        report = workspace / tb.compare_progress.REPORT
        if script in (tb.BUILD_BASE, tb.BUILD_HEAD):
            self.assertFalse(report.exists(), "a stale report would pass for this build's")
            report.parent.mkdir(parents=True, exist_ok=True)
            report.write_text("base" if script == tb.BUILD_BASE else "head")
        return 0

    def test_passes_and_reuses_the_base(self):
        self.assertTrue(self.builder.run(self.sha, 7, False))
        self.assertEqual([c[0] for c in self.engine.calls[:3]], [tb.PREPARE, tb.BUILD_BASE, tb.BUILD_HEAD])
        self.assertEqual(self.compared, [("base", "head")])
        self.assertEqual((self.root / "cache/base" / self.base / "fsa" / tb.compare_progress.REPORT).read_text(), "base")
        self.engine.calls.clear()
        tb.remove(self.builder.work)
        self.assertTrue(self.builder.run(self.sha, 7, False))
        self.assertEqual(len(self.engine.calls), 2)

    def test_unchanged_files_keep_their_times(self):
        times = []

        def build(script, workspace):
            times.append((workspace / "tools/gate.py").stat().st_mtime_ns)
            if script == tb.BUILD_BASE:
                (workspace / "tracked.txt").write_text("rewritten by the build, like symbols.txt")
            return self.build(script, workspace)

        self.engine.build = build
        self.builder.run(self.sha, 7, False)
        self.assertEqual(len(set(times)), 1)

    def test_the_network_and_the_original_never_meet(self):
        self.builder.run(self.sha, 7, False)
        for script, workspace, options in self.engine.calls:
            self.assertEqual(options.get("network", False), script == tb.PREPARE)
            self.assertEqual("mounts" in options, script != tb.PREPARE)
            self.assertFalse(workspace.is_relative_to(self.root / "cache"))

    def test_the_gate_comes_from_the_base(self):
        git(self.public, "checkout", "-q", "pr")
        self.sha = self.commit("tools/gate.py", "print('gate: ok')")
        self.publish()
        seen = []

        def build(script, workspace):
            if "gate.py" in script:
                seen.append((self.builder.work / "trusted/tools/gate.py").read_text())
            return self.build(script, workspace)

        self.engine.build = build
        self.builder.run(self.sha, 7, False)
        self.assertEqual(seen, ["base gate"])
        self.assertFalse((self.builder.work / "trusted/pyproject.toml").exists())  # this base has none
        self.assertIn("changes 1 file(s) in tools/", (self.builder.out / "result.md").read_text())

    def test_the_gate_gets_the_files_it_reads(self):
        git(self.public, "checkout", "-q", "matching")
        self.commit("tools/check_python.py", "base check")
        self.commit("pyproject.toml", "base pins")
        git(self.public, "checkout", "-q", "-b", "later")
        self.sha = self.commit("pyproject.toml", "head pins")
        git(self.public, "update-ref", "refs/pull/7/head", "later")
        self.builder.run(self.sha, 7, False)
        trusted = self.builder.work / "trusted"
        self.assertEqual((trusted / "tools/check_python.py").read_text(), "base check")
        self.assertEqual((trusted / "pyproject.toml").read_text(), "base pins")

    def test_a_moved_pull_request_is_refused(self):
        self.commit("a.c", "pushed after the review")
        self.publish()
        with self.assertRaisesRegex(tb.Refused, "review it again"):
            self.builder.run(self.sha, 7, False)
        self.assertEqual(self.engine.calls, [])

    def test_a_commit_off_matching_needs_its_pull_request(self):
        with self.assertRaisesRegex(tb.Refused, "isn't on matching"):
            self.builder.run(self.sha, None, False)

    def test_a_head_that_tracks_links_never_runs(self):
        (self.public / "link").symlink_to("/etc/passwd")
        self.sha = self.commit("b.c", "x")
        self.publish()
        with self.assertRaisesRegex(tb.Refused, "symlink"):
            self.builder.run(self.sha, 7, False)
        self.assertNotIn(tb.BUILD_HEAD, [c[0] for c in self.engine.calls])

    def test_failures(self):
        for failing, regressions in ((tb.BUILD_HEAD, []), ("/trusted/tools/gate.py", []), (None, ["lost"])):
            with self.subTest(failing=failing):
                self.failing, self.regressions = {failing} if failing else set(), regressions
                self.assertFalse(self.builder.run(self.sha, 7, False))
                self.assertIn("FAILED", (self.builder.out / "result.md").read_text())
                tb.remove(self.builder.work)

    def test_a_broken_base_is_not_cached(self):
        self.failing = {tb.BUILD_BASE}
        with self.assertRaisesRegex(tb.Refused, "base doesn't build"):
            self.builder.run(self.sha, 7, False)
        self.assertFalse((self.root / "cache/base" / self.base).exists())


class Parts(unittest.TestCase):
    def test_reusable_objects(self):
        self.assertTrue(tb.reusable_objects("M\tinclude/a.h\nA\tsrc/b.cpp\nM\tconfigure.py"))
        for diff in ("A\tinclude/a.h", "D\tinclude/a.inc", "M\ttools/project.py"):
            self.assertFalse(tb.reusable_objects(diff))

    def test_container_command(self):
        cmd = tb.Engine("podman").command("image", "n", Path("/w"), "true", mounts=[(Path("/o"), "/work/fsa/orig")])
        text = " ".join(cmd)
        for part in ("--network none", "--read-only", "--cap-drop ALL", "--userns=keep-id",
                     "src=/w/.git,dst=/work/fsa/.git,readonly", "src=/o,dst=/work/fsa/orig,readonly"):
            self.assertIn(part, text)
        self.assertNotIn("--network", tb.Engine("docker").command("i", "n", Path("/w"), "true", network=True))

    def test_the_original_must_be_the_original(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "orig/sys").mkdir(parents=True)
            builder = tb.Builder(root, "", None, root, 1)
            (root / "orig/sys/main.dol").write_bytes(b"other")
            with self.assertRaisesRegex(tb.Refused, "isn't the original"):
                builder.check_inputs()
            want = (tb.HERE.parents[1] / "config/G4SE01/build.sha1").read_text().split()[0]
            with mock.patch.object(hashlib, "sha1", return_value=mock.Mock(hexdigest=lambda: want)):
                with self.assertRaisesRegex(tb.Refused, "donors missing"):
                    builder.check_inputs()


if __name__ == "__main__":
    unittest.main()
