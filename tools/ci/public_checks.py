#!/usr/bin/env python3
"""The checks a public runner can do: everything that needs no game data.

Usage: python3 tools/ci/public_checks.py [--base REF]

Without --base it checks the whole tree. With --base it also runs the parts of
tools/gate.py that only read the diff against REF. .github/workflows/ci.yml runs
it on every pull request; docs/CI.md says what it covers. It does not replace
tools/gate.py: nothing here compiles, measures or links.

It runs configure.py and tools/readme_refresh.py, which rewrite build.ninja and
the generated README parts, so run it in a clean checkout.
"""

import argparse
import os
import re
import runpy
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT), str(ROOT / "tools")]

SYMBOLS = "config/G4SE01/symbols.txt"
SPLITS = "config/G4SE01/splits.txt"
GAME_DATA = re.compile(r"\.(dol|rel|iso|gcm|rvz|wbfs|ciso|gcz|wia|elf|o|a|arc|szs|bmg|bfn|thp)$", re.I)
SYMBOL = re.compile(r"^\S+ = (?:\S+:)?0x[0-9A-F]{8}; // .*\btype:(?:function|object|label)\b")
SPLIT = re.compile(r"^\s+(\S+)\s+start:(0x[0-9A-Fa-f]+) end:(0x[0-9A-Fa-f]+)(?:\s+\S+)*$")
GENERATED = ("README.md", "site/badges", "site/data")
GENERATORS = {"docs/roadmap.yml", "tools/readme_assets.py", "tools/readme_refresh.py", "tools/site_data.py"}


def git(*args):
    return subprocess.run(["git", *args], capture_output=True, text=True, check=True).stdout


def tree_problems(entries, head=lambda path: b""):
    """entries: (mode, path) of tracked files; head(path): a file's first bytes."""
    for mode, path in entries:
        parts = path.casefold().split("/")
        if mode in ("120000", "160000"):
            yield f"{path}: tracked symlink or submodule"
        elif parts[0] in ("orig", "build"):
            yield f"{path}: orig/ and build/ are never committed"
        elif GAME_DATA.search(path) or head(path) == b"\x7fELF":
            yield f"{path}: looks like game data or a build output"


def check_tree():
    entries = []
    for line in git("ls-files", "-s", "-z").split("\0"):
        if line:
            info, path = line.split("\t", 1)
            entries.append((info.split()[0], path))

    def head(path):
        with open(path, "rb") as f:
            return f.read(4)

    return list(tree_problems(entries, head))


def symbol_problems(text):
    for n, line in enumerate(text.splitlines(), 1):
        if line.strip() and not line.startswith("//") and not SYMBOL.match(line):
            yield f"{SYMBOLS}:{n}: not a symbol line: {line[:120]}"


def parse_splits(text):
    """({unit: [(section, start, end, line)]}, problems)"""
    units, problems, unit = {}, [], None
    for n, line in enumerate(text.splitlines(), 1):
        if not line.strip() or line.startswith("//"):
            continue
        if not line[0].isspace():
            unit = line.split(":", 1)[0]
            if unit in units:
                problems.append(f"{SPLITS}:{n}: second stanza for {unit}")
            units.setdefault(unit, [])
        elif unit != "Sections":
            m = SPLIT.match(line)
            if not m or unit is None:
                problems.append(f"{SPLITS}:{n}: not a split line: {line.strip()[:120]}")
                continue
            units[unit].append((m[1], int(m[2], 16), int(m[3], 16), n))
    units.pop("Sections", None)
    return units, problems


def split_problems(units):
    sections = {}
    for unit, ranges in units.items():
        for section, start, end, n in ranges:
            if start >= end:
                yield f"{SPLITS}:{n}: {unit} {section} is empty or reversed"
            sections.setdefault(section, []).append((start, end, unit, n))
    for section, ranges in sections.items():
        ranges.sort()
        for (_, end, first, _), (start, _, second, n) in zip(ranges, ranges[1:]):
            if start < end:
                yield f"{SPLITS}:{n}: {second} {section} overlaps {first}"


def object_problems(objects, units, exists):
    """objects: (name, source path, completed) from configure.py."""
    seen = set()
    for name, source, completed in objects:
        if name in seen:
            yield f"configure.py: {name} is listed twice"
        seen.add(name)
        if completed and not exists(source):
            yield f"configure.py: {name} is Matching but {source} doesn't exist"
        if completed and name not in units:
            yield f"configure.py: {name} is Matching but has no stanza in {SPLITS}"
    for unit in units:
        if unit not in seen:
            yield f"{SPLITS}: {unit} is not in configure.py"


def configured_objects():
    """Run configure.py in this process and read the objects it declares."""
    argv, sys.argv = sys.argv, ["configure.py"]
    try:
        config = runpy.run_path("configure.py", run_name="__main__")["config"]
    finally:
        sys.argv = argv
    for lib in config.libs:
        for obj in lib["objects"]:
            src_dir = obj.options["src_dir"] or lib.get("src_dir") or config.src_dir
            yield obj.name, Path(src_dir) / obj.options["source"], obj.completed


def check_config():
    problems = list(symbol_problems(Path(SYMBOLS).read_text()))
    units, bad = parse_splits(Path(SPLITS).read_text())
    objects = list(configured_objects())
    first = Path("build.ninja").read_bytes()
    subprocess.run([sys.executable, "configure.py"], check=True)
    if Path("build.ninja").read_bytes() != first:
        problems.append("configure.py: a second run writes a different build.ninja")
    if subprocess.run(["ninja", "-t", "targets", "all"], stdout=subprocess.DEVNULL).returncode:
        problems.append("build.ninja: ninja can't read it")
    return problems + bad + list(split_problems(units)) + list(object_problems(objects, units, Path.exists))


def check_gate(base):
    """gate.py's checks that need no build. (errors, warnings)"""
    import gate

    # Needs dtk's split of the original; the full gate checks it.
    gate._blob_relocations = lambda blob: None
    errors, warnings = [], []
    gate.check_blobs(errors)
    if base:
        changed = sorted(git("diff", "--name-only", "--no-renames", f"{base}...HEAD").splitlines())
        gate.check_symbols(base, changed, errors)
        gate.check_byte_arrays(base, changed, errors)
        # Without donors, a construct copied from a donor's own source is reported
        # too, and tools do change on purpose: both are for the reviewer to judge.
        gate.check_sources(base, changed, warnings)
        gate.check_protected(base, changed, warnings)
    return errors, warnings


def stale_verdict(stale, changed):
    """Stale generated files as (errors, warnings). Pages redraws them after a merge,
    so only a hand edit of the output itself is an error."""
    if not changed or GENERATORS & set(changed):
        changed = []
    errors = [f"{p}: generated content edited by hand (AGENTS.md, \"Files you may change\")" for p in stale if p in changed]
    warnings = [f"{p}: generated content is out of date; Pages redraws it after the merge" for p in stale if p not in changed]
    return errors, warnings


def check_generated(base):
    if git("status", "--porcelain", "--", *GENERATED).strip():
        return ["README.md or site/ has uncommitted changes; run this in a clean checkout"], []
    subprocess.run([sys.executable, "tools/readme_refresh.py"], check=True)
    stale = git("diff", "--name-only", "--", *GENERATED).splitlines()
    new = git("ls-files", "--others", "--exclude-standard", "--", *GENERATED).splitlines()
    changed = git("diff", "--name-only", f"{base}...HEAD").splitlines() if base else []
    return stale_verdict(stale + new, changed)


def annotate(level, message):
    if os.environ.get("GITHUB_ACTIONS"):
        message = message.replace("%", "%25").replace("\r", "%0D").replace("\n", "%0A")
        print(f"::{level}::{message}")
    else:
        print(f"{level}: {message}")


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--base", help="also check the diff against this commit")
    args = ap.parse_args()
    os.chdir(ROOT)
    errors, warnings = check_tree() + check_config(), []
    for bad, unsure in (check_gate(args.base), check_generated(args.base)):
        errors += bad
        warnings += unsure
    for message in warnings:
        annotate("warning", message)
    for message in errors:
        annotate("error", message)
    print(f"public checks: {len(errors)} error(s), {len(warnings)} warning(s)")
    sys.exit(1 if errors else 0)


if __name__ == "__main__":
    main()
