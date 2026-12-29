#!/usr/bin/env python3
"""Differences a good score hides: unpaired integer conversions and compares, and wrong branch targets.

    python3 tools/hidden_diffs.py <unit> [function]             # the source as it stands
    python3 tools/hidden_diffs.py <unit> [function] --src FILE  # is FILE's better score a real one?
    python3 tools/hidden_diffs.py --all                         # every open game function (minutes)

- An unpaired `clrlwi` / `extsb` / `extsh`, or `cmpw` against `cmplw`, means a local, parameter or
  return value has another type than in the original. A type change that scores better but adds one
  of these is wrong: more than half of the better scores of a sweep over all integer types were.
- objdiff charges a branch to the wrong place 1-2 points, so "registers only" can hide a wrong
  if / else. Only branches in well aligned code are listed; run it again after a fix, better
  alignment shows more.

With --src a missing function or a new kind of unpaired conversion is SUSPECT even if the
score is unchanged. Exit status 1 if any is suspect.
"""

import argparse
import json
import sys
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import scratch  # noqa: E402

CLASS = {"cmpw": "signed compare", "cmpwi": "signed compare", "cmplw": "unsigned compare", "cmplwi": "unsigned compare",
         "clrlwi": "clrlwi", "clrlwi.": "clrlwi", "extsh": "extsh", "extsh.": "extsh", "extsb": "extsb", "extsb.": "extsb"}
REPORT = Path("build/G4SE01/report_honest.json")


def conversions(fn):
    """Rows where only one side converts or compares that way: (our line, original opcode, our opcode)."""
    out, moves = [], defaultdict(list)
    for kind, a, b, line, *_ in fn.rows:
        if not kind or CLASS.get(a[0] if a else None) == CLASS.get(b[0] if b else None):
            continue
        # Objdiff can represent a rescheduled instruction as a deletion and an insertion.
        # Pair only identical instructions, including operands, once each.
        if not a or not b:
            insn = a or b
            key = (insn[0], tuple(insn[1]))
            if moves[key, bool(b)]:
                out[moves[key, bool(b)].pop()] = None
                continue
            moves[key, bool(a)].append(len(out))
        out.append((line, a[0] if a else "-", b[0] if b else "-"))
    return [row for row in out if row is not None]


def conversion_counts(fn):
    return Counter((CLASS.get(a), CLASS.get(b)) for _, a, b in conversions(fn))


def target(insn):
    """The offset a branch goes to, or None."""
    if not insn or insn[0][0] != "b" or not insn[1] or not str(insn[1][-1]).startswith("@"):
        return None
    try:
        return int(insn[1][-1][1:], 16)
    except ValueError:
        return None


def branches(fn):
    """Branches whose target is not the counterpart of the original's: (our line, opcode, the line the
    original goes to, the line ours goes to)."""
    pos, ours, t_line, o_line, a, b = [], {}, {}, {}, 0, 0
    for i, (_, x, y, line, *_) in enumerate(fn.rows):
        pos.append((a, b))
        if x:
            t_line[a] = line
            if y:
                ours[a] = (b, i)
        if y and line:
            o_line.setdefault(b, line)
        a, b = a + 4 * bool(x), b + 4 * bool(y)

    def aligned(i):
        near = fn.rows[max(0, i - 3):i + 4]
        return sum(1 for r in near if r[1] and r[2] and r[1][0] == r[2][0]) >= len(near) - 1

    out = []
    for i, (_, x, y, line, *_) in enumerate(fn.rows):
        t, o = target(x), target(y)
        if t is None or o is None or x[0] != y[0] or t not in ours:
            continue
        want, row = ours[t]
        if want != o and aligned(i) and aligned(row):
            out.append((line, x[0], t_line.get(t), o_line.get(o)))
    return out


def show(unit, fn, text):
    lines, conv, br = text.split("\n"), conversions(fn), branches(fn)
    if not conv and not br:
        return []
    src = lambda n: lines[n - 1].strip()[:70] if n and n <= len(lines) else ""  # noqa: E731
    out = [f"{unit} {fn.name} {fn.pct:.2f} % (score {fn.score})"]
    out += [f"  line {n or chr(63)}: original {a}, ours {b} | {src(n)}" for n, a, b in conv]
    out += [f"  line {n or chr(63)}: {op} goes to line {t or chr(63)} in the original, {o or chr(63)} in ours | {src(n)}" for n, op, t, o in br]
    return out


def check(unit, want=None):
    u = scratch.Unit(unit)
    text = u.source()
    d = u.build(text, sym=True)
    fns = [d.find(want)] if want else [f for f in d.fn.values() if f.score and f.rows]
    return [l for f in fns for l in show(unit, f, text)]


def compare(unit, want, path):
    u = scratch.Unit(unit)
    a = u.build(sym=True)
    b = u.build(Path(path).read_text(errors="surrogateescape"), sym=True)
    bad = 0
    for n in ([a.find(want).name] if want else a.fn):
        x, y = a.fn[n], b.fn.get(n)
        if y is None or y.cls == "missing":
            if want or x.cls != "missing":
                print(f"SUSPECT {n}: missing from candidate")
                bad += 1
            continue
        cx, cy = conversion_counts(x), conversion_counts(y)
        added = cy - cx
        if not added and x.score == y.score:
            continue
        bad += bool(added)
        print(f"{'SUSPECT' if added else 'ok':8}{n}: score {x.score} -> {y.score}, "
              f"unpaired conversions {cx.total()} -> {cy.total()}")
    return bad


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("unit", nargs="?")
    ap.add_argument("function", nargs="?")
    ap.add_argument("--src", help="another text of the unit's source, compared with the source as it stands")
    ap.add_argument("--all", action="store_true", help="every game unit with an open function")
    ap.add_argument("--jobs", type=int, default=6)
    a = ap.parse_args()
    if a.all:
        units = [u["name"].split("/", 1)[1] for u in json.loads(REPORT.read_text())["units"]
                 if "/game/" in u["name"] and any(f.get("fuzzy_match_percent", 0) < 100 for f in u.get("functions", []))]

        def one(n):
            try:
                return check(n + ".cpp")
            except (scratch.CompileError, KeyError) as e:
                return [f"{n}: skipped, {str(e).splitlines()[-1][:100]}"]
        with ThreadPoolExecutor(a.jobs) as ex:
            for lines in ex.map(one, units):
                for l in lines:
                    print(l, flush=True)
        return 0
    if not a.unit:
        ap.error("name a unit or use --all")
    if a.src:
        return 1 if compare(a.unit, a.function, a.src) else 0
    print("\n".join(check(a.unit, a.function)) or "no unpaired conversions or misdirected branches")
    return 0


if __name__ == "__main__":
    sys.exit(main())
