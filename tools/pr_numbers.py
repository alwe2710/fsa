#!/usr/bin/env python3
"""The "Numbers" section of a pull request, as Markdown, from the reports before and after the change.

    python3 tools/regression_check.py --save build/before       # on the parent, after ninja
    python3 tools/pr_numbers.py build/before                    # on your change, after ninja

    python3 tools/pr_numbers.py BEFORE [AFTER]        # each a checkout or a folder with those files

Without objdiff.json on both sides it can't tell which units are now Matching, and says so.

The parent is the commit your branch starts from; for a stacked pull request, the branch below it. Everything
that got worse is listed first, matched data included. Functions are paired by address, so a rename isn't a change.
Exit status 2 when the reports can't be compared.
"""

import argparse
import json
import sys
from pathlib import Path

import regression_check
from regression_check import ReportError, loss_problem

FOLD = 15  # a longer table is folded
CODE = (".text", ".init")  # the other sections are data
KIND = {"done": " (structural match)", "close": " (close)", "": ""}


def matching_units(path):
    """The units flagged Matching, or None without an objdiff.json."""
    try:
        units = json.loads((path / "objdiff.json").read_text())["units"]
        return {u["name"].split("/", 1)[-1] for u in units if (u.get("metadata") or {}).get("complete")}
    except FileNotFoundError:
        return None
    except (AttributeError, KeyError, TypeError, ValueError) as e:
        raise ReportError(f"{path}/objdiff.json: unexpected format ({type(e).__name__}: {e})")


def load(path):
    folder = path / "build/G4SE01" if (path / "configure.py").is_file() else path
    functions, rep, st = regression_check.load(folder)  # checks that the two reports belong together
    try:
        classes = {(u, f): v[2] for u, fns in st["units"].items() for f, v in fns.items()}
        kinds = {(u, f): k for u, fns in st["struct_fns"].items() for f, k in fns.items()}  # "done" or "close"
        info, data = {}, {}
        for u in rep["units"]:
            short = u["name"].split("/", 1)[-1]
            for f in u.get("functions", []):
                m = f.get("metadata") or {}
                va = m.get("virtual_address")
                key = hex(int(va)) if va else (u["name"], f["name"])
                at = (u["name"], f["name"])
                cls, kind = ("", "done") if functions[key][1] >= 100 else (classes.get(at, ""), kinds.get(at, ""))
                info[key] = (short, m.get("demangled_name") or f["name"], cls, kind)
            for s in u.get("sections", []):
                if s["name"] not in CODE:
                    data[short, s["name"]] = float(s.get("fuzzy_match_percent") or 0)
        m = rep["measures"]
        totals = [("Matched functions", int(m["matched_functions"]), "{:,}"),
                  ("Matched code", float(m["matched_code_percent"]), "{:.3f} %"),
                  ("Matched or structurally matched functions", int(st["structural"]["functions"]), "{:,}"),
                  ("Weighted code", float(st["weighted"]["percent"]), "{:.3f} %"),
                  ("Matched data bytes", int(m.get("matched_data", 0)), "{:,}")]
    except (AttributeError, IndexError, KeyError, TypeError, ValueError) as e:
        raise ReportError(f"{folder}: unexpected report format ({type(e).__name__}: {e})")
    return functions, info, data, totals, matching_units(path)


def table(head, rows):
    cell = lambda x: str(x).replace("|", "\\|")
    return ["| " + " | ".join(head) + " |", "|" + " --- |" * len(head)] + ["| " + " | ".join(map(cell, r)) + " |" for r in rows]


def state(functions, info, key):
    if key not in functions:
        return "not there"
    pct, (_, _, cls, kind) = functions[key][1], info[key]
    # below 100 % it must not read as 100.00
    return "100 %" if pct >= 100 else f"{min(pct, 99.99):.2f} %" + (f", {cls}" if cls else "") + KIND[kind]


def numbers(before, after):
    (f0, i0, d0, t0, c0), (f1, i1, d1, t1, c1) = before, after
    known = c0 is not None and c1 is not None
    if known:
        t0, t1 = t0 + [("Matching units", len(c0), "{:,}")], t1 + [("Matching units", len(c1), "{:,}")]
    out = table(["", "Before", "After"], [(n, form.format(a), form.format(b)) for (n, a, form), (_, b, _) in zip(t0, t1)])
    worse, rows = [], []
    for key in sorted(f0.keys() | f1.keys(), key=lambda k: (i1.get(k) or i0[k])[:2]):
        (credit0, pct0), (credit1, pct1) = f0.get(key, (0, 0))[:2], f1.get(key, (0, 0))[:2]
        a, b = state(f0, i0, key), state(f1, i1, key)
        if key in f0 and key in f1 and pct0 == pct1 and a == b:
            continue
        unit, name = (i1.get(key) or i0[key])[:2]
        done0, done1 = (i[key][3] == "done" if key in i else False for i in (i0, i1))
        (worse if pct1 < pct0 or credit1 < credit0 or done0 and not done1 else rows).append((f"`{unit}`", f"`{name}`", a, b))
    # by section: a gain in another section must not hide a loss
    lost = [(f"`{k[0]}`", f"`{k[1]}`", f"{d0[k]:.2f} %", f"{d1.get(k, 0):.2f} %") for k in sorted(d0) if d1.get(k, 0) < d0[k]]

    why = loss_problem(f0, f1)[0]
    out += ["", f"`regression_check.py`: {'**refused, ' + why + '**' if why else 'ok'}"]
    if not known:
        out += ["", "`Matching` units: not compared (no objdiff.json)"]
    for title, units in (("Now `Matching`", c1 - c0), ("**No longer `Matching`**", c0 - c1)) if known else ():
        if units:
            out += ["", f"{title}: " + ", ".join(f"`{u}`" for u in sorted(units))]
    out += ["", "**Worse**" + ("" if worse or lost else ": nothing")]
    head = ["Unit", "Function", "Before", "After"]
    if worse:
        out += ["", "A lower percentage, or a structural match lost. Say why for each.", ""] + table(head, worse)
    if lost:
        out += ["", "Data that matches less. Say why for each.", ""] + table(["Unit", "Section", "Before", "After"], lost)
    out += ["", "**Better or different**" + ("" if rows else ": nothing")]
    if len(rows) > FOLD:
        out += ["", f"<details><summary>{len(rows)} functions</summary>", ""] + table(head, rows) + ["", "</details>"]
    elif rows:
        out += [""] + table(head, rows)
    return "\n".join(out)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("before", type=Path)
    ap.add_argument("after", type=Path, nargs="?", default=Path("."))
    args = ap.parse_args()
    try:
        before, after = load(args.before), load(args.after)
    except ReportError as e:
        print(f"pr numbers: can't compare: {e}", file=sys.stderr)
        return 2
    if before == after:
        print("note: both sides have the same results; was the change built?", file=sys.stderr)
    print(numbers(before, after))
    return 0


if __name__ == "__main__":
    sys.exit(main())
