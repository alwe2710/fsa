#!/usr/bin/env python3
"""Merge one reviewed unit branch into the current branch (matching).

Usage: python3 tools/merge_unit.py <unit source path> "<commit message>"

Steps: squash-merge unit/<slug>; merge symbols.txt per address (three-way
against the branch point, so independent renames on both sides combine);
drop generated files; reconfigure, re-split and rebuild; run the full
`ninja` (link + SHA-1 check against build.sha1) and refuse if it fails; run
the gate; refuse if a matched function was lost or the honest progress
total went down; commit; release the
claim.
Only run it after the unit's adversarial review says ACCEPT.
"""

import re
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import check_python  # noqa: F401  (stops on a wrong Python)
import merge_guard  # noqa: E402
import regression_check  # noqa: E402

SYMBOLS = "config/G4SE01/symbols.txt"
OBJECT = re.compile(r'Object\((Matching|NonMatching|Equivalent)(, "[^"]+")')
LINE = re.compile(r"^(\S+) = (\S+):(0x[0-9A-Fa-f]+);")
PINNED = ("config/G4SE01/build.sha1", "config/G4SE01/config.yml")
TRAILER = "\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>"


def run(*cmd, check=True):
    out = subprocess.run(cmd, capture_output=True, text=True)
    if check and out.returncode != 0:
        sys.exit(f"{' '.join(cmd)} failed:\n{out.stdout}{out.stderr}")
    return out.stdout


def keyed(text):
    """Key each line by (section, address, n): several symbols can share an address."""
    lines, order, seen = {}, [], {}
    for line in text.splitlines():
        m = LINE.match(line)
        place = (m.group(2), int(m.group(3), 16)) if m else ("#", line)
        n = seen.get(place, 0)
        seen[place] = n + 1
        key = (*place, n)
        order.append(key)
        lines[key] = line
    return lines, order


def merge_symbols(base, ours, theirs):
    """Per address: take the side that changed; if both changed differently, fail."""
    b, _ = keyed(base)
    o, order = keyed(ours)
    t, t_order = keyed(theirs)
    # Ours' order, with each line only the branch added placed after the
    # line that precedes it on the branch (dtk keeps the file sorted).
    after = {}
    previous = None
    for key in t_order:
        if key not in o and key not in b:
            after.setdefault(previous, []).append(key)
        else:
            previous = key
    sequence = after.get(None, [])
    for key in order:
        sequence.append(key)
        sequence.extend(after.get(key, []))
    out = []
    seen = set()
    for key in sequence:
        if key in seen:
            continue
        seen.add(key)
        bo, oo, to = b.get(key), o.get(key), t.get(key)
        if to == bo:
            line = oo
        elif oo == bo or oo == to:
            line = to
        elif oo and to and oo.split(" = ")[0] == to.split(" = ")[0] and \
                oo.split(";")[0] == to.split(";")[0] and (set(oo.split()) <= set(to.split()) or set(to.split()) <= set(oo.split())):
            line = max(oo, to, key=len)  # same symbol named on both sides; keep the fuller attributes
        else:
            sys.exit(f"symbols.txt: both sides changed {key}: {oo!r} vs {to!r}")
        if line is not None:
            out.append(line)
    return "\n".join(out) + "\n"


def merge_configure(base, ours, theirs, unit):
    """Apply the branch's Matching/NonMatching flips to ours; anything else must be identical,
    except the unit's own Object line (its extra_cflags), which the review has judged."""
    flips = {}
    base_flags = {m.group(2): m.group(1) for m in OBJECT.finditer(base)}
    for m in OBJECT.finditer(theirs):
        if base_flags.get(m.group(2)) != m.group(1):
            flips[m.group(2)] = m.group(1)
    own = re.compile(r'^.*Object\(\w+, "' + re.escape(unit) + r'".*$', re.M)
    if own.sub("", OBJECT.sub(r"Object(X\2", base)) != own.sub("", OBJECT.sub(r"Object(X\2", theirs)):
        sys.exit("configure.py: the branch changed more than its unit's line and flags; merge by hand")
    merged = OBJECT.sub(lambda m: f"Object({flips.get(m.group(2), m.group(1))}{m.group(2)}", ours)
    line = own.search(theirs)
    return own.sub(lambda _: line.group(0), merged) if line else merged


def progress_total():
    first = run("python3", "tools/progress.py").splitlines()[0]
    return int(first.split()[1])


def lost_matches(before, after):
    """Functions at 100 % before and not after, by address. A gain elsewhere doesn't make up for one."""
    return [f"{v[3]} 100 -> {after.get(k, (0, 0))[1]:.2f} %" for k, v in before.items() if v[1] >= 100 and after.get(k, (0, 0))[1] < 100]


def credits():
    try:
        return regression_check.credit_map(regression_check.built("."))
    except regression_check.ReportError as e:
        sys.exit(f"can't read the reports: {e}")


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    merge(*sys.argv[1:])
    run("python3", "tools/claim.py", "release", sys.argv[1])


def merge(unit, message):
    """Runs in the checkout's root. The claim is the caller's to release."""
    slug = re.sub(r"\.[^.]*$", "", unit).replace("/", "__")
    branch = f"unit/{slug}"
    if run("git", "status", "--porcelain", "--untracked-files=no").strip():
        sys.exit("working tree not clean; commit or restore first")
    run("python3", "configure.py")
    run("timeout", "1800", "ninja", "build/G4SE01/report_honest.json", "build/G4SE01/structural.json")
    before, matched = progress_total(), credits()
    base = run("git", "merge-base", "HEAD", branch).strip()
    pinned = [f for f in PINNED if run("git", "diff", "--name-only", f"{base}...{branch}", "--", f).strip()]
    if pinned:
        sys.exit(f"{branch} changes {', '.join(pinned)} (the SHA-1 and DOL hash the link is checked against); refused")
    sym_base = run("git", "show", f"{base}:{SYMBOLS}")
    sym_ours = Path(SYMBOLS).read_text()
    sym_theirs = run("git", "show", f"{branch}:{SYMBOLS}")
    cfg = [run("git", "show", f"{rev}:configure.py") for rev in (base, "HEAD", branch)]

    try:  # before touching the tree, so a refusal leaves it clean
        merged_symbols = merge_symbols(sym_base, sym_ours, sym_theirs)
        merged_configure = merge_configure(*cfg, unit)
    except SystemExit as stop:
        sys.exit(f"{stop}\nnothing changed; fix the branch (keep the fuller or matching's line) and rerun")
    subprocess.run(["git", "merge", "--squash", branch], capture_output=True, text=True)
    Path(SYMBOLS).write_text(merged_symbols)
    run("git", "add", SYMBOLS)
    Path("configure.py").write_text(merged_configure)
    run("git", "add", "configure.py")
    for generated in ("objdiff.json",):
        run("git", "checkout", "HEAD", "--", generated, check=False)
    conflicts = run("git", "diff", "--name-only", "--diff-filter=U").split()
    if conflicts:
        sys.exit(f"unresolved conflicts: {conflicts} (resolve, then rerun the checks by hand)")

    run("python3", "configure.py")
    Path("build/G4SE01/config.json").unlink(missing_ok=True)
    link = subprocess.run(["timeout", "1800", "ninja"], capture_output=True, text=True)
    if link.returncode != 0:
        print((link.stdout + link.stderr)[-3000:])
        sys.exit("ninja (link + SHA-1 check) failed; run python3 tools/link_check.py to find the unit; "
                 "merge left staged for inspection")
    gate = subprocess.run(["python3", "tools/gate.py", "--base", "HEAD"], capture_output=True, text=True)
    print(gate.stdout.strip())
    if gate.returncode != 0:
        sys.exit("gate failed; merge left staged for inspection")
    after = progress_total()
    print(f"progress: {before} -> {after} functions")
    # the gate rebuilds the honest report alone; structural.json has to follow it
    run("timeout", "1800", "ninja", "build/G4SE01/structural.json")
    lost = lost_matches(matched, credits())
    if lost:
        sys.exit(f"{len(lost)} matched function(s) lost: {'; '.join(lost[:5])}; merge left staged for inspection")
    if after < before:
        sys.exit("progress went down; merge left staged for inspection")
    run("git", "add", SYMBOLS)  # dtk rewrites symbols.txt on every split; keep its form
    run("python3", "tools/site_data.py", "--subject", message.splitlines()[0], "--stage")  # site data, README visuals, README
    run("git", "commit", "-q", "-m", message + TRAILER)
    print(run("git", "log", "--oneline", "-1").strip())


def guarded():
    try:
        with merge_guard.locked():  # not on top of a merge that was never checked, nor during a publish
            main()
    except merge_guard.Unfinished as e:
        sys.exit(f"not merged: {e}")


if __name__ == "__main__":
    guarded()
