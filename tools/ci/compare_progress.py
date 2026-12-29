#!/usr/bin/env python3
"""Compare the measured progress of two built checkouts and flag regressions.

Usage: python3 tools/ci/compare_progress.py BASE_CHECKOUT HEAD_CHECKOUT [--markdown FILE] [--json FILE]

Reads from each checkout (after `ninja` and `ninja build/G4SE01/structural.json`):
  build/G4SE01/report_honest.json   matched functions, code and data
  build/G4SE01/structural.json      structurally matched functions, weighted coverage
  objdiff.json                      which units are Matching

Functions are paired by address, so a rename isn't a loss. Regressions (exit 1):
a function that was at 100 % and no longer is, a unit that is no longer
Matching, a lower total of matched functions or matched code. Warnings, for a
reviewer to judge (AGENTS.md accepts a lower percentage when the behaviour got
better): a function below 100 % that dropped, one that is no longer
structurally matched, lower structural, weighted or data totals.

The reports are only parsed, never executed, and a symlink is refused: the head
checkout may have been written by code this process doesn't trust.
"""

import argparse
import json
import os
import re
import stat
import sys
from pathlib import Path

REPORT = "build/G4SE01/report_honest.json"
STRUCTURAL = "build/G4SE01/structural.json"
OBJDIFF = "objdiff.json"
MAX_BYTES = 256 * 1024 * 1024
MAX_ROWS = 40


def read_json(checkout, name):
    root = Path(checkout).resolve()
    path = root / name
    if path.resolve() != path:
        raise ValueError(f"{name}: goes through a symlink")
    # O_NONBLOCK: opening a FIFO must not hang before the regular-file check.
    fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK)
    with os.fdopen(fd, "rb") as f:
        info = os.fstat(f.fileno())
        if not stat.S_ISREG(info.st_mode) or info.st_size > MAX_BYTES:
            raise ValueError(f"{name}: not a regular file of a sane size")
        return json.loads(f.read())


def load(checkout):
    """The totals, functions by address and Matching units of one checkout."""
    report, structural, objdiff = (read_json(checkout, n) for n in (REPORT, STRUCTURAL, OBJDIFF))
    m = report["measures"]
    functions = {}
    for unit in report["units"]:
        kinds = structural["struct_fns"].get(unit["name"], {})
        for f in unit.get("functions", []):
            if f["name"].startswith("pad_"):  # dtk's alignment fill, not a function
                continue
            functions[int(f["metadata"]["virtual_address"])] = {
                "name": f["metadata"].get("demangled_name") or f["name"],
                "unit": unit["name"],
                "percent": float(f.get("fuzzy_match_percent", 0.0)),
                "done": kinds.get(f["name"]) == "done",
            }
    matching = {(u.get("metadata") or {}).get("source_path") or u["name"]
                for u in objdiff["units"] if (u.get("metadata") or {}).get("complete")}
    return {
        "totals": {
            "matched_functions": int(m.get("matched_functions", 0)),
            "matched_code": int(m.get("matched_code", 0)),
            "matched_data": int(m.get("matched_data", 0)),
            "matching_units": len(matching),
            "structural_functions": int(structural["structural"]["functions"]),
            "structural_code": int(structural["structural"]["code"]),
            "weighted_code": round(float(structural["weighted"]["code"]), 1),
        },
        "functions": functions,
        "matching": matching,
    }


def compare(base, head):
    b, h = base["functions"], head["functions"]
    rows = {"matched": [], "improved": [], "lost": [], "worse": [], "unstructured": []}
    for addr in sorted(b.keys() | h.keys()):
        old, new = b.get(addr), h.get(addr)
        before = old["percent"] if old else None
        after = new["percent"] if new else None
        row = {"address": f"0x{addr:08X}", "unit": (new or old)["unit"], "name": (new or old)["name"],
               "before": before, "after": after}
        if after == 100.0 and before != 100.0:
            rows["matched"].append(row)
        elif before == 100.0 and after != 100.0:
            rows["lost"].append(row)
        elif old and new and after != before:
            rows["improved" if after > before else "worse"].append(row)
        if old and old["done"] and not (new and (new["done"] or after == 100.0)):
            rows["unstructured"].append(row)
    totals = {k: {"base": v, "head": head["totals"][k]} for k, v in base["totals"].items()}
    lost_units = sorted(base["matching"] - head["matching"])

    def down(key):
        return totals[key]["head"] < totals[key]["base"]

    regressions, warnings = [], []
    if rows["lost"]:
        regressions.append(f"{len(rows['lost'])} function(s) no longer at 100 %")
    if lost_units:
        regressions.append(f"{len(lost_units)} unit(s) no longer Matching")
    regressions += [f"{LABELS[k]} went down" for k in ("matched_functions", "matched_code") if down(k)]
    if rows["worse"]:
        warnings.append(f"{len(rows['worse'])} function(s) below 100 % dropped")
    if rows["unstructured"]:
        warnings.append(f"{len(rows['unstructured'])} function(s) no longer structurally matched")
    warnings += [f"{LABELS[k]} went down"
                 for k in ("matched_data", "structural_functions", "structural_code", "weighted_code") if down(k)]
    return {"totals": totals, "regressions": regressions, "warnings": warnings, "functions": rows,
            "new_units": sorted(head["matching"] - base["matching"]), "lost_units": lost_units}


LABELS = {
    "matched_functions": "Matched functions (honest)",
    "matched_code": "Matched code bytes (honest)",
    "matched_data": "Matched data bytes (honest)",
    "matching_units": "Matching units",
    "structural_functions": "Matched + structurally matched functions",
    "structural_code": "Matched + structurally matched code bytes",
    "weighted_code": "Weighted code bytes",
}


def code(text):
    """A name from the build as inert Markdown: printable ASCII in a code span."""
    return "`" + re.sub(r"[^ -~]|[`|]", "?", str(text))[:140] + "`"


def percent(value):
    return "-" if value is None else f"{value:.2f}"


def markdown(result):
    out = []
    for item in result["regressions"]:
        out.append(f"- **Regression:** {item}")
    for item in result["warnings"]:
        out.append(f"- Check: {item}")
    if not out:
        out.append("- No regressions")
    out += ["", "| Total | Base | Head | Change |", "|---|---:|---:|---:|"]
    for key, t in result["totals"].items():
        out.append(f"| {LABELS[key]} | {t['base']:,} | {t['head']:,} | {round(t['head'] - t['base'], 1):+,} |")
    for title, units in (("Units no longer Matching", result["lost_units"]), ("New Matching units", result["new_units"])):
        if units:
            more = f" and {len(units) - MAX_ROWS} more" if len(units) > MAX_ROWS else ""
            out += ["", f"{title}: " + ", ".join(code(u) for u in units[:MAX_ROWS]) + more]
    for title, key in (("No longer at 100 %", "lost"), ("Dropped below 100 %", "worse"),
                       ("No longer structurally matched", "unstructured"),
                       ("Newly at 100 %", "matched"), ("Improved below 100 %", "improved")):
        rows = result["functions"][key]
        if not rows:
            continue
        out += ["", f"<details><summary>{title}: {len(rows)}</summary>", "",
                "| Address | Unit | Function | Base % | Head % |", "|---|---|---|---:|---:|"]
        out += [f"| {r['address']} | {code(r['unit'])} | {code(r['name'])} | {percent(r['before'])} | {percent(r['after'])} |"
                for r in rows[:MAX_ROWS]]
        if len(rows) > MAX_ROWS:
            out += ["", f"{len(rows) - MAX_ROWS} more not shown."]
        out += ["", "</details>"]
    return "\n".join(out) + "\n"


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("base", type=Path)
    ap.add_argument("head", type=Path)
    ap.add_argument("--markdown", type=Path, help="write the summary here instead of printing it")
    ap.add_argument("--json", type=Path, help="write the full comparison here")
    args = ap.parse_args()
    result = compare(load(args.base), load(args.head))
    if args.json:
        args.json.write_text(json.dumps(result, indent=1) + "\n")
    if args.markdown:
        args.markdown.write_text(markdown(result))
    else:
        print(markdown(result), end="")
    sys.exit(1 if result["regressions"] else 0)


if __name__ == "__main__":
    main()
