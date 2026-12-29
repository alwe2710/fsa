#!/usr/bin/env python3
"""Build, gate and measure one reviewed commit on a private machine.

Usage:
  python3 tools/ci/trusted_build.py --sha SHA --pr N [--root DIR] [--out DIR]
  python3 tools/ci/trusted_build.py --sha SHA          # a commit already on matching

docs/CI.md describes the setup and the threat model. In short: this builds code
from a pull request next to the original main.dol, so a maintainer first reads
the diff and then names the exact commit. If the pull request has moved on since,
the run is refused.

ROOT holds what the maintainer provides, and what this script keeps:
  orig/sys/main.dol   the original, checked against config/G4SE01/build.sha1
  donors/             the donor checkouts of AGENTS.md, "Setup"
  cache/              a mirror of the repository and one finished build per base
  work/               the build in progress, deleted afterwards

What runs where:
  1. The base (where the pull request left matching) is built once and cached.
     Its tools are downloaded before the original is mounted; every later step
     runs without a network.
  2. The head is built in a copy of the base's checkout, so ninja only
     recompiles what changed. The head never sees the cache itself.
  3. The base's own gate.py judges the head, then this script compares the two
     reports outside the container, reading them as data.

Writes result.md and result.json (names, addresses, percentages) and the full
logs to --out. Exit status: 0 passed, 1 the gate failed or progress regressed,
2 the run itself couldn't be done.
"""

import argparse
import fcntl
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import uuid
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import compare_progress  # noqa: E402
from public_checks import tree_problems  # noqa: E402

REPO = "https://github.com/sh1ftmaker/fsa.git"
DONORS = """doldecomp__mkdd zeldaret__oot-gc projectPiki__pikmin2 zeldaret__tp zeldaret__tww doldecomp__sms
bfbbdecomp__bfbb doldecomp__dolsdk2001 doldecomp__dolsdk2004 doldecomp__melee doldecomp__kar""".split()
KEEP_BASES = 3
DOWNLOAD_TIMEOUT = 1200  # download_tool.py has none of its own
HEADER = re.compile(r"\.(h|hpp|hh|hxx|inc|inl|pch|mch)$", re.I)
# Ninja first brings its own build.ninja up to date, which needs the original. Under another
# name it doesn't, and .ninja_log still records the downloads for the builds that follow.
PREPARE = "python3 configure.py && cp build.ninja /tmp/tools.ninja && ninja -f /tmp/tools.ninja tools"
# The structural report isn't part of what gate.py builds. `ninja` alone ends in the SHA-1 check.
BUILD_BASE = "python3 configure.py && ninja && ninja build/G4SE01/structural.json"
BUILD_HEAD = "python3 configure.py && ninja build/G4SE01/report_honest.json build/G4SE01/structural.json"
# The base's gate.py and what it reads from its own checkout (tools/check_python.py since #100).
GATE = ("tools/gate.py", "tools/check_python.py", "pyproject.toml")
# Results of the base's build that must not be mistaken for the head's if its build stops early.
RESULTS = ("objdiff.json", "build/G4SE01/config.json", "build/G4SE01/report_honest.json",
           "build/G4SE01/structural.json", "build/G4SE01/fsa_game_code.dol", "build/G4SE01/ok")


class Refused(Exception):
    """The run can't be done, or must not be."""


def git(cwd, *args):
    env = {**os.environ, "GIT_TERMINAL_PROMPT": "0", "GIT_CONFIG_GLOBAL": os.devnull, "GIT_CONFIG_NOSYSTEM": "1"}
    out = subprocess.run(["git", "-c", "core.hooksPath=/dev/null", *args], cwd=cwd, env=env,
                         capture_output=True, text=True)
    if out.returncode:
        raise Refused(f"git {' '.join(args)} failed:\n{out.stderr.strip()}")
    return out.stdout


def remove(path):
    def retry(function, name, _):
        os.chmod(Path(name).parent, 0o700)
        function(name)
    if path.exists():
        shutil.rmtree(path, onerror=retry)


def reusable_objects(name_status):
    """Whether ninja can be trusted to find what to recompile. It follows each object's recorded
    headers, so it misses a new header that shadows one of them, and a changed tool."""
    for line in name_status.splitlines():
        status, _, path = line.partition("\t")
        if path.startswith("tools/") or (HEADER.search(path) and status != "M"):
            return False
    return True


class Engine:
    """docker or podman, with everything a build doesn't need switched off."""

    def __init__(self, name):
        self.name = name

    def image(self, workspace):
        """The environment for this checkout: tagged by its content, built when missing."""
        files = [HERE / "Containerfile", HERE / "install_python_env.sh"]
        pyproject = workspace / "pyproject.toml"
        if pyproject.is_file() and not pyproject.is_symlink():
            files.append(pyproject)
        digest = hashlib.sha256(b"\0".join(f.read_bytes() for f in files)).hexdigest()[:16]
        tag = f"fsa-ci:{digest}"
        if subprocess.run([self.name, "image", "inspect", tag], capture_output=True).returncode:
            with tempfile.TemporaryDirectory() as context:
                for f in files:
                    shutil.copy(f, context)
                out = subprocess.run([self.name, "build", "--platform", "linux/amd64", "-t", tag,
                                      "-f", str(Path(context) / "Containerfile"), context], stdout=sys.stderr)
            if out.returncode:
                raise Refused("the container image didn't build")
        return tag

    def command(self, image, name, workspace, script, mounts=(), network=False):
        """mounts: (host path, container path), all read-only."""
        cmd = [self.name, "run", "--rm", "--name", name, "--platform", "linux/amd64",
               "--read-only", "--cap-drop", "ALL", "--security-opt", "no-new-privileges",
               "--pids-limit", "4096", "--user", f"{os.getuid()}:{os.getgid()}", "--tmpfs", "/tmp:exec,mode=1777",
               "-e", "GIT_CONFIG_COUNT=1", "-e", "GIT_CONFIG_KEY_0=safe.directory", "-e", "GIT_CONFIG_VALUE_0=*"]
        if self.name == "podman":
            cmd.append("--userns=keep-id")
        if not network:
            cmd += ["--network", "none"]
        cmd += ["--mount", f"type=bind,src={workspace},dst=/work/fsa",
                "--mount", f"type=bind,src={workspace / '.git'},dst=/work/fsa/.git,readonly"]
        for source, target in mounts:
            cmd += ["--mount", f"type=bind,src={source},dst={target},readonly"]
        return [*cmd, image, "bash", "-c", script]

    def run(self, image, workspace, script, log, timeout, **options):
        name = f"fsa-ci-{uuid.uuid4().hex[:12]}"
        with open(log, "ab") as out:
            try:
                return subprocess.run(self.command(image, name, workspace, script, **options), stdin=subprocess.DEVNULL,
                                      stdout=out, stderr=subprocess.STDOUT, timeout=timeout).returncode
            except subprocess.TimeoutExpired:
                out.write(f"\nstopped after {timeout} s\n".encode())
                return 124
            finally:  # the client can die without its container
                subprocess.run([self.name, "rm", "-f", name], capture_output=True)


class Builder:
    def __init__(self, root, repo, engine, out, timeout):
        self.root, self.repo, self.engine, self.out, self.timeout = root, repo, engine, out, timeout
        self.mirror = root / "cache/repo.git"
        self.bases = root / "cache/base"
        self.work = root / "work" / uuid.uuid4().hex[:12]

    def check_inputs(self):
        want = (HERE.parents[1] / "config/G4SE01/build.sha1").read_text().split()[0]
        dol = self.root / "orig/sys/main.dol"
        if not dol.is_file():
            raise Refused(f"{dol} is missing")
        if hashlib.sha1(dol.read_bytes()).hexdigest() != want:
            raise Refused(f"{dol} isn't the original build.sha1 names")
        missing = [d for d in DONORS if not (self.root / "donors" / d).is_dir()]
        if missing:
            raise Refused(f"donors missing, so gate.py's provenance check would pass unseen: {', '.join(missing)}")

    def private(self):
        return [(self.root / "orig", "/work/fsa/orig"), (self.root / "donors", "/work/donors")]

    def fetch(self, sha, pr):
        """Update the mirror; return the commit the head branched from."""
        if not self.mirror.exists():
            self.mirror.mkdir(parents=True)
            git(self.mirror, "init", "-q", "--bare")
        refs = ["+refs/heads/matching:refs/heads/matching"]
        if pr:
            refs.append(f"+refs/pull/{pr}/head:refs/heads/pr")
        git(self.mirror, "fetch", "-q", "--no-tags", self.repo, *refs)
        if pr:
            now = git(self.mirror, "rev-parse", "refs/heads/pr").strip()
            if now != sha:
                raise Refused(f"PR #{pr} is now at {now}, not the reviewed {sha}; review it again")
        elif sha not in git(self.mirror, "rev-list", "refs/heads/matching").split():
            raise Refused(f"{sha} isn't on matching; name its pull request with --pr")
        base = git(self.mirror, "merge-base", "refs/heads/matching", sha).strip()
        if base == sha:  # already merged: measure it against the commit before it
            base = git(self.mirror, "rev-parse", f"{sha}^1").strip()
        return base

    def checkout(self, workspace, sha):
        git(workspace, "fetch", "-q", "--no-tags", str(self.mirror), "+refs/heads/*:refs/ci/*")
        entries = []
        for line in git(workspace, "ls-tree", "-r", "-z", sha).split("\0"):
            if line:
                info, path = line.split("\t", 1)
                entries.append((info.split()[0], path))
        problems = list(tree_problems(entries))
        if problems:
            raise Refused("refused before running anything:\n" + "\n".join(problems[:20]))
        git(workspace, "checkout", "-q", "--force", "--detach", sha)

    def base(self, sha):
        """The finished build of a commit on matching, from the cache or made now."""
        done = self.bases / sha
        if (done / "complete").exists():
            os.utime(done)
            print(f"base {sha[:9]}: cached", flush=True)
            return done / "fsa"
        print(f"base {sha[:9]}: building", flush=True)
        workspace = self.work / "base/fsa"
        (workspace / "orig").mkdir(parents=True)
        git(workspace, "init", "-q")
        self.checkout(workspace, sha)
        image = self.engine.image(workspace)
        log = self.out / "base.log"
        if self.engine.run(image, workspace, PREPARE, log, min(self.timeout, DOWNLOAD_TIMEOUT), network=True):
            raise Refused(f"the base's tools didn't download (see {log})")
        if self.engine.run(image, workspace, BUILD_BASE, log, self.timeout, mounts=self.private()):
            raise Refused(f"the base doesn't build to the original's SHA-1 (see {log})")
        compare_progress.load(workspace)  # readable, or it isn't worth keeping
        (workspace.parent / "complete").touch()
        remove(done)
        self.bases.mkdir(parents=True, exist_ok=True)
        workspace.parent.rename(done)
        for old in sorted(self.bases.iterdir(), key=lambda p: p.stat().st_mtime, reverse=True)[KEEP_BASES:]:
            remove(old)
        return done / "fsa"

    def head(self, sha, base_sha, base, clean):
        """Build the head and run the base's gate on it: (checkout, build ok, gate ok, notes)."""
        workspace = self.work / "head/fsa"
        workspace.parent.mkdir(parents=True)
        # --reflink shares blocks copy-on-write where the filesystem can; never hard links.
        reflink = ["--reflink=auto"] if sys.platform == "linux" else []
        subprocess.run(["cp", "-a", *reflink, str(base), str(workspace)], check=True)
        # The copy's files have new inodes. Until git has compared them again, `checkout --force`
        # rewrites every one, and ninja then rebuilds everything, tools included.
        git(workspace, "status", "--porcelain")
        self.checkout(workspace, sha)
        diff = git(workspace, "diff", "--name-status", "--no-renames", base_sha, sha)
        notes = []
        if clean or not reusable_objects(diff):
            for path in (workspace / "build/G4SE01").iterdir():
                remove(path) if path.is_dir() and not path.is_symlink() else path.unlink()
            notes.append("Recompiled everything (a header or tool was added, removed or changed, or --clean).")
        for name in RESULTS:
            (workspace / name).unlink(missing_ok=True)
        measuring = [l.split("\t")[1] for l in diff.splitlines() if l.split("\t")[1].startswith("tools/")]
        if measuring:
            notes.append(f"The pull request changes {len(measuring)} file(s) in tools/: its own numbers may not be "
                         "comparable with the base's. Read those changes before trusting this result.")
        trusted = self.work / "trusted"
        (trusted / "tools").mkdir(parents=True)
        for name in git(workspace, "ls-tree", "--name-only", base_sha, "--", *GATE).split():
            (trusted / name).write_text(git(workspace, "show", f"{base_sha}:{name}"))
        image = self.engine.image(workspace)
        built = self.engine.run(image, workspace, BUILD_HEAD, self.out / "head.log", self.timeout,
                                mounts=self.private()) == 0
        gated = self.engine.run(image, workspace, f"python3 /trusted/tools/gate.py --base {base_sha}", self.out / "gate.log",
                                self.timeout, mounts=[*self.private(), (trusted, "/trusted")]) == 0
        return workspace, built, gated, notes

    def run(self, sha, pr, clean):
        self.check_inputs()
        base_sha = self.fetch(sha, pr)
        base = self.base(base_sha)
        workspace, built, gated, notes = self.head(sha, base_sha, base, clean)
        comparison = None
        if built:
            try:
                comparison = compare_progress.compare(compare_progress.load(base), compare_progress.load(workspace))
            except (OSError, ValueError, KeyError, TypeError, AttributeError) as err:
                notes.append(f"The head's reports can't be read ({type(err).__name__}).")
        passed = built and gated and comparison is not None and not comparison["regressions"]
        result = {"passed": passed, "pr": pr, "sha": sha, "base": base_sha, "built": built, "gate": gated,
                  "notes": notes, "comparison": comparison}
        (self.out / "result.json").write_text(json.dumps(result, indent=1) + "\n")
        (self.out / "result.md").write_text(summary(result))
        return passed


def summary(result):
    title = f"PR #{result['pr']}" if result["pr"] else "matching"
    lines = [f"### Full build of {title}: {'passed' if result['passed'] else 'FAILED'}", "",
             f"Commit {result['sha']}, compared with {result['base']}.", "",
             f"- Compile and reports: {'ok' if result['built'] else 'FAILED'}",
             f"- `gate.py`, link and SHA-1 included: {'ok' if result['gate'] else 'FAILED'}"]
    lines += [f"- {note}" for note in result["notes"]]
    text = "\n".join(lines) + "\n"
    if result["comparison"]:
        text += compare_progress.markdown(result["comparison"])
    return text


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--sha", required=True, help="the full commit id that was reviewed")
    ap.add_argument("--pr", type=int, help="its pull request number")
    ap.add_argument("--root", type=Path, default=Path("/srv/fsa-ci"))
    ap.add_argument("--out", type=Path, help="where results and logs go (default: ROOT/results/SHA)")
    ap.add_argument("--repo", default=REPO)
    ap.add_argument("--engine", choices=("podman", "docker"), default="podman")
    ap.add_argument("--timeout", type=int, default=3600, help="seconds per container (default: 3600)")
    ap.add_argument("--clean", action="store_true", help="recompile every unit of the head")
    args = ap.parse_args()
    if not re.fullmatch(r"[0-9a-f]{40}", args.sha):
        ap.error("--sha must be a full 40-digit commit id")
    if args.pr is not None and args.pr <= 0:
        ap.error("--pr must be a pull request number")
    if os.getuid() == 0:
        ap.error("run this as an ordinary user, not root")
    root = args.root.resolve()
    out = (args.out or root / "results" / args.sha).resolve()
    out.mkdir(parents=True, exist_ok=True)
    for name in ("base.log", "head.log", "gate.log", "result.json", "result.md"):
        (out / name).unlink(missing_ok=True)
    builder = Builder(root, args.repo, Engine(args.engine), out, args.timeout)
    try:
        with open(root / "lock", "w") as lock:
            fcntl.flock(lock, fcntl.LOCK_EX)
            try:
                passed = builder.run(args.sha, args.pr, args.clean)
            finally:
                remove(builder.work)
    except (Refused, OSError, subprocess.SubprocessError) as err:
        print(f"trusted build: {err}", file=sys.stderr)
        sys.exit(2)
    print((out / "result.md").read_text(), end="")
    print(f"logs: {out}")
    sys.exit(0 if passed else 1)


if __name__ == "__main__":
    main()
