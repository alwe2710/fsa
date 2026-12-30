#!/usr/bin/env python3
"""Try merging pull request branches, in order, without touching any branch or the working tree.

    git fetch origin
    python3 tools/merge_check.py origin/review/one origin/review/two     # a stack, first to merge first
    python3 tools/merge_check.py --independent <ref> <ref>...            # not a stack: each branched off matching
    python3 tools/merge_check.py --parent <merged ref> <ref>...          # stacked on a branch that is already merged
    python3 tools/merge_check.py --squash <ref>...                       # as tools/merge_unit.py merges

Each ref is merged into the result of the ones before it, with a merge commit unless --squash. After a squash git
no longer knows that a stacked ref's parent is in, so the next one can conflict. (merge_unit.py settles some
conflicts in configure.py and symbols.txt by itself; this doesn't.) Problems (exit status 1):
  * a conflict;
  * in a stack, a stale parent: the ref doesn't contain the current version of the ref before it;
  * a file that doesn't end up as the ref's own change makes it. After a squash merge or a review fix on
    matching, that is how an old version comes back, or a change gets lost, unnoticed. This needs to know the
    ref's parent: it can't be checked for the first ref without --parent, nor with --independent.
It lists files outside the sources and unit config for the reviewer to look at, and ends with a commit
to build and measure. It compiles nothing: a clean result says nothing about matches, the gate or the link.
"""

import argparse
import os
import subprocess
import sys

SOURCES = ("src/", "include/", "libs/")
UNIT_FILES = ("config/G4SE01/symbols.txt", "config/G4SE01/splits.txt", "configure.py")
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
    return set(git("diff", "--name-only", "--no-renames", "--no-relative", *revs)[1].splitlines())


def merge_tree(onto, ref, base=None):
    """(tree, conflicts) of merging `ref` into `onto`, by default from where the two branched off."""
    code, out = git("merge-tree", "--write-tree", "--name-only", "--no-messages", *([f"--merge-base={base}"] if base else []),
                    onto, ref, ok=(0, 1))
    tree, *files = out.splitlines()
    return tree, files or (["(git names no file)"] if code else [])


def check(onto, refs, parent=None, stacked=True, squash=False):
    """(problems, files to look at, merge commit or None), one per ref; stops at a conflict. The commits are in
    no branch; git gc removes them."""
    at, parent = commit(onto), None if parent is None else commit(parent)
    for ref in refs:
        head, problems = commit(ref), []
        if parent and git("merge-base", "--is-ancestor", parent, head, ok=(0, 1))[0]:
            problems.append("stale parent: it doesn't contain the current version of the ref before it (not a stack? use --independent)")
        tree, conflicts = merge_tree(at, head)
        problems += [f"conflict: {f}" for f in conflicts]
        if parent and not conflicts:  # what the ref changes next to its parent, put on top of `at`
            own = merge_tree(at, head, parent)[0]
            problems += [f"not as this ref changes it: {f} (an old version comes back, or a change is lost)" for f in sorted(changed(own, tree))]
        look = sorted(f for f in changed(at, tree) if f not in UNIT_FILES and not f.startswith(SOURCES))
        if conflicts:
            yield problems, look, None
            return
        at = git("commit-tree", tree, "-p", at, *([] if squash else ["-p", head]), "-m", f"merge_check: {ref}")[1]
        yield problems, look, at
        parent = head if stacked else None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("refs", nargs="+", metavar="ref")
    ap.add_argument("--onto", default="origin/matching")
    ap.add_argument("--squash", action="store_true", help="try squash merges instead of merge commits")
    how = ap.add_mutually_exclusive_group()
    how.add_argument("--parent", help="the merged branch the first ref was stacked on")
    how.add_argument("--independent", action="store_true", help="the refs are not stacked on each other")
    args = ap.parse_args()
    bad, done = False, 0
    for ref, (problems, look, merged) in zip(args.refs, check(args.onto, args.refs, args.parent, not args.independent, args.squash)):
        done += 1
        print(f"{ref}: {'PROBLEM' if problems else 'ok'}")
        for line in problems + [f"look at: {f}" for f in look]:
            print("  " + line)
        bad |= bool(problems)
    if args.refs[done:]:
        print(f"not checked, because of the conflict: {', '.join(args.refs[done:])}")
    if merged:
        print(f"to build it: git worktree add --detach <folder> {merged}")
    return int(bad)


if __name__ == "__main__":
    sys.exit(main())
