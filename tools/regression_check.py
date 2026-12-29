#!/usr/bin/env python3
"""Would tools/grind.py publish refuse this change because a function got worse?

    mkdir -p build/before && cp build/G4SE01/{report_honest,structural}.json build/before/   # on the parent, after ninja
    python3 tools/regression_check.py build/before          # on your change, after ninja

    python3 tools/regression_check.py BEFORE [AFTER]        # each a checkout or a folder with the two reports

grind.py publish calls the same loss_problem(), so on the same reports both give the same answer. It covers
only that one check: not the build, the SHA-1, matched data, tools/gate.py or the review. The reports don't
say which source they were built from: run ninja on each side first.

Exit status 0 when nothing would be refused, 1 when something would, 2 when the reports can't be compared.
"""

import argparse
import json
import sys
from pathlib import Path


class ReportError(Exception):
    """The reports are missing, unreadable, or not from the same build: there is nothing to decide on."""


def _read(path):
    try:
        return json.loads(path.read_text())
    except OSError as e:
        raise ReportError(f"{path}: {e.strerror or e} (run ninja)")
    except ValueError as e:
        raise ReportError(f"{path}: not valid JSON ({e})")


def credit_map(wt):
    """{address: (credited bytes, match %, size, name)}, or (unit, name) as the key where the report has no
    address: a 100 % function's credit is its size, a structurally matched one's its partial credit
    (structural.json weighted_fns), else 0. `wt` is a checkout or a folder holding the two reports."""
    out_dir = Path(wt) / "build/G4SE01"
    if not out_dir.is_dir():
        out_dir = Path(wt)
    rep, st = _read(out_dir / "report_honest.json"), _read(out_dir / "structural.json")
    try:
        return _credits(rep, st)
    except ReportError as e:
        raise ReportError(f"{out_dir}: {e}")
    except (AttributeError, KeyError, TypeError, ValueError) as e:
        raise ReportError(f"{out_dir}: unexpected report format ({type(e).__name__}: {e})")


def _credits(rep, st):
    m, wf = rep["measures"], st["weighted_fns"]
    if (int(m.get("matched_functions", 0)), int(m.get("matched_code", 0)), int(m["total_functions"]), int(m["total_code"])) != \
            (st["honest"]["functions"], st["honest"]["code"], st["total_functions"], st["total_code"]):
        raise ReportError("report_honest.json and structural.json are from different builds (totals differ; run ninja)")
    out, credited = {}, 0
    for u in rep["units"]:
        for f in u.get("functions", []):
            pct, size = float(f.get("fuzzy_match_percent") or 0), int(f.get("size") or 0)
            partial = wf.get(u["name"], {}).get(f["name"])
            if partial is not None:
                credited += 1
                if abs(partial - size * pct / 100) > 0.002:  # structural.py: size * fuzzy %, rounded to 3 places
                    raise ReportError(f"report_honest.json and structural.json are from different builds ({f['name']}; run ninja)")
            va = (f.get("metadata") or {}).get("virtual_address")
            key = hex(int(va)) if va else (u["name"], f["name"])  # by address alone: function and unit renames are not losses
            if key in out:
                raise ReportError(f"two functions at {key}: {out[key][3]} and {f['name']}")
            out[key] = (size if pct >= 100 else float(partial or 0), pct, size, f["name"])
    if not out:
        raise ReportError("report_honest.json lists no functions")
    if credited != sum(map(len, wf.values())):
        raise ReportError("structural.json credits functions report_honest.json doesn't have (run ninja)")
    return out


# A merge or publish is refused when a function loses this much: its structural credit (the weighted
# metric; 2026-11-22 ten merges raised fuzzy % but lost credit, weighted fell 0.08) or its match % (an open
# function fell 98.55 -> 61.65 % through the 100 %-only gate on 2026-11-15).
CREDIT_DROP = (32, 0.02)   # bytes and fraction of the function's size: both exceeded = regression
PCT_DROP = 2.0             # points of match %, for a function of 64 bytes or more


def label(key):
    return key if isinstance(key, str) else key[1]


def regressions(before, after, allow=()):
    bad = []
    for k, (c0, p0, size, name) in before.items():
        c1, p1 = after.get(k, (0.0, 0.0))[:2]
        if name in allow or label(k) in allow:
            continue
        if c0 - c1 > CREDIT_DROP[0] and c0 - c1 > CREDIT_DROP[1] * size:
            bad.append(f"{label(k)} {name} credit {c0:.0f} -> {c1:.0f} B")
        elif size >= 64 and p0 - p1 > PCT_DROP:
            bad.append(f"{label(k)} {name} {p0:.2f} -> {p1:.2f} %")
    return bad


def loss_problem(before, after, accept_loss=()):
    """(why publish refuses or None, one line per function, names of the losses accept_loss allowed), from
    two credit_map()s: first any function no longer at 100 %, then regressions()."""
    lost = [k for k, v in before.items() if v[1] >= 100 and after.get(k, (0, 0))[1] < 100]
    name = lambda k: after[k][3] if k in after else label(k)
    # accept_loss: the owner named these functions; any other loss is still a problem.
    unexpected = [k for k in lost if label(k) not in accept_loss and name(k) not in accept_loss]
    if unexpected:
        return (f"{len(unexpected)} matched function(s) lost",
                [f"{label(k)} {before[k][3]} 100 -> {after.get(k, (0, 0))[1]:.2f} %" for k in unexpected], [])
    accepted = [name(k) for k in lost]
    bad = regressions(before, after, allow=set(accept_loss) | set(accepted))
    return f"{len(bad)} function(s) regressed" if bad else None, bad, accepted


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("before", type=Path)
    ap.add_argument("after", type=Path, nargs="?", default=Path("."))
    args = ap.parse_args()
    try:
        before, after = credit_map(args.before), credit_map(args.after)
    except ReportError as e:
        print(f"regression check: can't compare: {e}", file=sys.stderr)
        return 2
    if before == after:
        print("note: both sides have the same results; was the change built?")
    why, lines, _ = loss_problem(before, after)
    print(f"regression check: publish would refuse this: {why}" if why else "regression check: ok")
    for line in lines:
        print("  " + line)
    return 1 if why else 0


if __name__ == "__main__":
    sys.exit(main())
