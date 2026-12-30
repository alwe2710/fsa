"""Tests for tools/pr_numbers.py on made-up reports. Run with python3 tools/test_pr_numbers.py."""
import contextlib
import io
import json
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

import pr_numbers as PN


def fn(name="f", addr=0x80001000, pct=99.0, cls="regalloc-only", size=1000, kind=None):
    kind = kind if kind is not None else "done" if cls == "regalloc-only" else ""
    return dict(name=name, addr=addr, pct=pct, cls=cls, size=size, kind=kind)


def write(folder, functions, data=(100, 100), matching=()):
    """One unit, game/a, whose .data and .rodata match by `data` percent."""
    full = [f["size"] for f in functions if f["pct"] >= 100]
    open_ = [f for f in functions if f["pct"] < 100]
    total = {"total_functions": len(functions), "total_code": sum(f["size"] for f in functions)}
    folder.mkdir(parents=True, exist_ok=True)
    (folder / "report_honest.json").write_text(json.dumps({
        "measures": {"matched_functions": len(full), "matched_code": sum(full), "matched_code_percent": 50.0,
                     "matched_data": sum(data), **total},
        "units": [{"name": "dol/game/a", "sections": [
            {"name": n, "fuzzy_match_percent": p} for n, p in ((".data", data[0]), (".rodata", data[1]), (".text", data[0] - 1))], "functions": [
            {"name": f["name"], "size": str(f["size"]), "fuzzy_match_percent": f["pct"],
             "metadata": {"virtual_address": str(f["addr"])}} for f in functions]}]}))
    (folder / "structural.json").write_text(json.dumps({
        "honest": {"functions": len(full), "code": sum(full)}, "structural": {"functions": 1}, "weighted": {"percent": 90.0}, **total,
        "weighted_fns": {"dol/game/a": {f["name"]: round(f["size"] * f["pct"] / 100, 3) for f in open_ if f["kind"]}},
        "struct_fns": {"dol/game/a": {f["name"]: f["kind"] for f in open_ if f["kind"]}},
        "units": {"dol/game/a": {f["name"]: [f["pct"], f["size"], f["cls"]] for f in open_}}}))
    if matching is not None:
        (folder / "objdiff.json").write_text(json.dumps({"units": [{"name": "dol/game/a", "metadata": {"complete": "game/a" in matching}}]}))


class Numbers(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.a, self.b = Path(tmp.name) / "a", Path(tmp.name) / "b"

    def run_main(self):
        with mock.patch.object(sys, "argv", ["x", str(self.a), str(self.b)]), \
                contextlib.redirect_stdout(io.StringIO()) as out, contextlib.redirect_stderr(io.StringIO()):
            code = PN.main()
        return code, out.getvalue()

    def numbers(self, before, after, **after_kw):
        write(self.a, before)
        write(self.b, after, **after_kw)
        code, out = self.run_main()
        self.assertEqual(code, 0)
        worse, better = out.split("**Better or different**")
        return worse, better

    def test_a_gain(self):
        worse, better = self.numbers([fn()], [fn(pct=100)], matching=("game/a",))
        self.assertIn("**Worse**: nothing", worse)
        self.assertIn("Now `Matching`: `game/a`", worse)
        self.assertIn("| Matching units | 0 | 1 |", worse)
        self.assertIn("| `game/a` | `f` | 99.00 %, regalloc-only (structural match) | 100 % |", better)

    def test_a_lost_structural_match_despite_a_higher_percentage(self):
        worse, better = self.numbers([fn()], [fn(pct=99.9, cls="operands")])
        self.assertIn("**refused, 1 function(s) regressed**", worse)
        self.assertIn("| 99.00 %, regalloc-only (structural match) | 99.90 %, operands |", worse)
        self.assertIn(": nothing", better)

    def test_a_drop_too_small_to_be_refused_is_still_listed(self):
        worse, _ = self.numbers([fn()], [fn(pct=98.9)])
        self.assertIn("`regression_check.py`: ok", worse)
        self.assertIn("| 98.90 %, regalloc-only (structural match) |", worse)

    def test_lost_data_hidden_by_a_gain(self):
        write(self.a, [fn()], data=(100, 50))
        write(self.b, [fn(pct=100)], data=(50, 100))
        worse = self.run_main()[1].split("**Better or different**")[0]
        self.assertIn("| `game/a` | `.data` | 100.00 % | 50.00 % |", worse)
        self.assertNotIn(".rodata", worse)
        self.assertNotIn(".text", worse)

    def test_a_structural_match_that_is_only_close_now(self):
        worse, _ = self.numbers([fn()], [fn(pct=99.5, cls="missing/extra", kind="close")])
        self.assertIn("`regression_check.py`: ok", worse)
        self.assertIn("(structural match) | 99.50 %, missing/extra (close) |", worse)

    def test_lost_credit_at_the_same_percentage_and_class(self):
        worse, _ = self.numbers([fn(cls="missing/extra", kind="close")], [fn(cls="missing/extra")])
        self.assertIn("**refused", worse)
        self.assertIn("| 99.00 %, missing/extra (close) | 99.00 %, missing/extra |", worse)

    def test_a_rename_is_no_change_and_a_missing_function_is(self):
        self.assertIn(": nothing", self.numbers([fn()], [fn("g")])[1])
        worse, _ = self.numbers([fn(), fn("g", 0x80002000)], [fn()])
        self.assertIn("| `game/a` | `g` | 99.00 %, regalloc-only (structural match) | not there |", worse)

    def test_almost_100_does_not_read_as_100(self):
        self.assertIn("99.99 %", self.numbers([fn()], [fn(pct=99.9999)])[1])

    def test_a_long_table_is_folded(self):
        many = lambda pct: [fn(f"f{i}", 0x80001000 + 16 * i, pct) for i in range(PN.FOLD + 1)]
        self.assertIn(f"<summary>{PN.FOLD + 1} functions</summary>", self.numbers(many(99), many(100))[1])

    def test_without_objdiff_json(self):
        write(self.a, [fn()], matching=None)
        write(self.b, [fn()])
        (self.b / "objdiff.json").unlink(missing_ok=True)
        self.assertIn("`Matching` units: not compared", self.run_main()[1])

    def test_reports_that_do_not_belong_together(self):
        write(self.a, [fn()])
        write(self.b, [fn(pct=100)])
        (self.a / "structural.json").replace(self.b / "structural.json")
        self.assertEqual(self.run_main(), (2, ""))


if __name__ == "__main__":
    unittest.main()
