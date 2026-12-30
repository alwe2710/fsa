"""What keeps an unchecked merge out of matching and grind2, for every tool that merges or pushes them.

One lock: one merge, publish or push at a time. And one record, MERGE-PENDING in g2-logs: written before a merge
changes anything and removed when the merge is verified or undone. A merge that was killed, or could not be undone,
leaves it behind, and then nothing merges or pushes until `python3 tools/grind.py recover` has undone that merge.
"""

import contextlib
import fcntl
import json
import os
import signal
import subprocess
import sys
from pathlib import Path

MAIN = Path(subprocess.run(["git", "rev-parse", "--path-format=absolute", "--git-common-dir"], cwd=Path(__file__).parent,
                           capture_output=True, text=True).stdout.strip()).parent
LOGS = MAIN.parent / "fsa-wt" / "g2-logs"


class Unfinished(Exception):
    """An earlier merge was neither verified nor undone. Nothing may go on from there."""


def _record():
    return LOGS / "MERGE-PENDING"


def begin(checkout, commit, branch):
    """Record what `checkout`, on `branch`, has to go back to. Raises when that can't be written: then don't merge."""
    new = _record().with_suffix(".new")
    new.write_text(json.dumps({"checkout": str(checkout), "commit": commit, "branch": branch}) + "\n")
    os.replace(new, _record())


def clear():
    _record().unlink()


def pending():
    """(checkout, commit, branch) of the merge that was neither verified nor undone, or None."""
    try:
        r = json.loads(_record().read_text())
    except FileNotFoundError:
        return None
    return Path(r["checkout"]), r["commit"], r.get("branch")


held = []  # the lock's file descriptor while this process has it


@contextlib.contextmanager
def locked(recovering=False, shared=False):
    """Pass `held` on to child processes (pass_fds): the lock then stays until the last of them is gone, so a build
    that outlives a killed grind.py keeps everyone else out of the checkout. `shared` is for reading the trees."""
    if held or not LOGS.is_dir():  # taken further up; or nothing here merges by itself (a contributor's clone)
        yield
        return
    mode = fcntl.LOCK_SH if shared else fcntl.LOCK_EX
    with open(LOGS / "merge.lock", "a") as lock:
        try:
            fcntl.flock(lock, mode | fcntl.LOCK_NB)
        except BlockingIOError:
            print("waiting for another merge or publish to finish", file=sys.stderr, flush=True)
            fcntl.flock(lock, mode)
        if _record().exists() and not recovering:
            raise Unfinished(f"an earlier merge was neither checked nor undone ({_record()}). `python3 tools/grind.py "
                             "recover` undoes it; it drops later commits in that checkout and sets uncommitted changes aside")
        held.append(lock.fileno())
        try:
            yield
        finally:
            held.clear()


@contextlib.contextmanager
def signals_held():
    """Ctrl-C and SIGTERM wait for the end of the block. Call what this yields where stopping early is fine."""
    got = []

    def hold(number, _):
        got.append(number)
        os.write(2, b"stopping once the merge is checked or undone\n")

    def stop():
        if got:
            raise KeyboardInterrupt if got[0] == signal.SIGINT else SystemExit(1)

    old = {s: signal.signal(s, hold) for s in (signal.SIGINT, signal.SIGTERM)}
    try:
        yield stop
    finally:
        for s, handler in old.items():
            signal.signal(s, handler)
        stop()
