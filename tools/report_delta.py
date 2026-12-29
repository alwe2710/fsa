#!/usr/bin/env python3
"""What changed between two honest reports, function by function, and in matched data.

    cp build/G4SE01/report_honest.json build/report_before.json    # before you start
    python3 tools/report_delta.py build/report_before.json [AFTER.json]

Exit status 1 if a function or a unit's matched data got worse. A better score in a scratch build can
still lower the honest report or lose matched data, so compare after every ninja.
"""

import json
import sys
from pathlib import Path

NOW = "build/G4SE01/report_honest.json"


def load(path):
    units = json.loads(Path(path).read_text())["units"]
    functions = {}
    for u in units:
        for f in u.get("functions", []):
            # A recovered name or signature can change while the target stays at the same address.
            addr = int((f.get("metadata") or {}).get("virtual_address") or 0)
            key = (u["name"], hex(addr) if addr else f["name"])
            functions[key] = (f["name"], f.get("fuzzy_match_percent", 0))
    return functions, {u["name"]: int(u["measures"].get("matched_data", 0)) for u in units}


def delta(before, after):
    """(lines, whether anything got worse) for two results of load()."""
    (f0, d0), (f1, d1), out, worse = before, after, [], False
    for k in sorted(f0.keys() | f1.keys()):
        old, a = f0.get(k, (None, 0))
        name, b = f1.get(k, (old, 0))
        if a != b:
            worse |= b < a
            out.append(f"{'WORSE' if b < a else 'MATCH' if b == 100 else 'up':6}{k[0].split('/')[-1]} {name} {a:.2f} -> {b:.2f}")
    for n in sorted(d0.keys() | d1.keys()):
        a, b = d0.get(n, 0), d1.get(n, 0)
        if a != b:
            worse |= b < a
            out.append(f"{'WORSE' if b < a else 'up':6}{n.split('/')[-1]} matched data {a} -> {b}")
    full = [sum(v == 100 for _, v in f.values()) for f in (f0, f1)]
    out.append(f"functions {full[0]} -> {full[1]}, matched data {sum(d0.values())} -> {sum(d1.values())}")
    return out, worse


if __name__ == "__main__":
    if len(sys.argv) not in (2, 3) or sys.argv[1] in ("-h", "--help"):
        sys.exit(__doc__)
    lines, bad = delta(load(sys.argv[1]), load(sys.argv[2] if len(sys.argv) == 3 else NOW))
    print("\n".join(lines))
    sys.exit(bad)
