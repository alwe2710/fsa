#!/usr/bin/env python3
"""Try merging pull request branches, in order, without touching any branch or the working tree.

    git fetch origin
    python3 tools/merge_check.py origin/review/one origin/review/two     # a stack, first to merge first
    python3 tools/merge_check.py --independent <ref> <ref>...            # not a stack: each branched off matching
    python3 tools/merge_check.py --parent <merged ref> <ref>...          # stacked on a branch that is already merged

Each ref is merged into the result of the ones before it. Problems (exit status 1):
  * a conflict;
  * in a stack, a stale parent: the ref doesn't contain the current version of the ref before it;
  * an unexpected file: the merge changes a file the ref itself doesn't change next to the ref before it
    (with --independent: next to where it branched off).
    After a squash merge or a review fix on matching, that is how an old version comes back unnoticed.
It lists files outside the sources and unit config for the reviewer to look at, and ends with a commit
to build and measure. It compiles nothing: a clean result says nothing about matches, the gate or the link.
"""

import argparse
import os
import subprocess
import sys

UNIT_FILES = ("src/", "include/", "libs/", "config/G4SE01/symbols.txt", "config/G4SE01/splits.txt", "configure.py")
IDENTITY = {f"GIT_{who}_{what}": value for who in ("AUTHOR", "COMMITTER")
            for what, value in (("NAME", "merge_check"), ("EMAIL", "merge_check@localhost"))}


def git(*args, ok=(0,)):
    r = subprocess.run(["git", *args], capture_output=True, text=True, env={**os.environ, **IDENTITY})
    if r.returncode not in ok:
        sys.exit(f"git {' '.join(args)} failed: {r.stderr.strip()}")
    return r.returncode, r.stdout.strip()


def commit(ref):
    return git("rev-parse", "--verify", f"{ref}^{{commit}}")[1]


def changed(*revs):
    return set(git("diff", "--name-only", "--no-renames", *revs)[1].splitlines())


def merge(onto, ref):
    """(tree, merge commit or None, conflicting files). The commit is in no branch; git gc removes it."""
    code, out = git("merge-tree", "--write-tree", "--name-only", "--no-messages", onto, ref, ok=(0, 1))
    tree, *conflicts = out.splitlines()
    if code:
        return tree, None, conflicts
    return tree, git("commit-tree", tree, "-p", onto, "-p", ref, "-m", f"merge_check: {ref}")[1], []


def check(onto, refs, parent=None, stacked=True):
    """(problems, files to look at, merge commit or None), one per ref; stops at a conflict."""
    at, parent = commit(onto), parent and commit(parent)
    for ref in refs:
        head, problems = commit(ref), []
        if parent and git("merge-base", "--is-ancestor", parent, head, ok=(0, 1))[0]:
            problems.append("stale parent: it doesn't contain the current version of the ref before it (not a stack? use --independent)")
        tree, merged, conflicts = merge(at, head)
        files = changed(at, tree)
        problems += [f"conflict: {f}" for f in conflicts]
        problems += [f"unexpected file: {f}" for f in sorted(files - changed(f"{parent or at}...{head}"))]
        yield problems, sorted(f for f in files if not f.startswith(UNIT_FILES)), merged
        if not merged:
            return
        at, parent = merged, head if stacked else None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("refs", nargs="+", metavar="ref")
    ap.add_argument("--onto", default="origin/matching")
    how = ap.add_mutually_exclusive_group()
    how.add_argument("--parent", help="the merged branch the first ref was stacked on")
    how.add_argument("--independent", action="store_true", help="the refs are not stacked on each other")
    args = ap.parse_args()
    bad = False
    for ref, (problems, look, merged) in zip(args.refs, check(args.onto, args.refs, args.parent, not args.independent)):
        print(f"{ref}: {'PROBLEM' if problems else 'ok'}")
        for line in problems + [f"look at: {f}" for f in look]:
            print("  " + line)
        bad |= bool(problems)
    if merged:
        print(f"to build it: git worktree add --detach <folder> {merged}")
    return int(bad)


if __name__ == "__main__":
    sys.exit(main())
