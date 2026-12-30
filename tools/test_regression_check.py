#!/usr/bin/env python3
"""Tests for tools/regression_check.py on made-up reports; no game files needed.

    python3 tools/test_regression_check.py
"""

import contextlib
import hashlib
import io
import json
import os
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

import regression_check as RC


def fn(name="f", addr=0x80001000, pct=99.0, size=1000, credited=True, unit="game/a"):
    return dict(name=name, addr=addr, pct=pct, size=size, credited=credited, unit=unit)


def write(folder, *fns):
    """The two reports ninja would write for these functions."""
    units, wf = {}, {}
    for f in fns:
        rec = {"name": f["name"], "size": str(f["size"]), "fuzzy_match_percent": f["pct"], "metadata": {}}
        if f["addr"]:
            rec["metadata"]["virtual_address"] = str(f["addr"])
        units.setdefault(f["unit"], []).append(rec)
        if f["pct"] < 100 and f["credited"]:
            wf.setdefault(f["unit"], {})[f["name"]] = round(f["size"] * f["pct"] / 100, 3)
    full, code = [f["size"] for f in fns if f["pct"] >= 100], sum(f["size"] for f in fns)
    folder.mkdir(parents=True, exist_ok=True)
    (folder / "report_honest.json").write_text(json.dumps({
        "measures": {"matched_functions": len(full), "matched_code": str(sum(full)),
                     "total_functions": len(fns), "total_code": str(code)},
        "units": [{"name": u, "functions": f} for u, f in units.items()]}))
    (folder / "structural.json").write_text(json.dumps({
        "honest": {"functions": len(full), "code": sum(full)}, "total_functions": len(fns), "total_code": code,
        "weighted_fns": wf}))


class RegressionCheck(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.a, self.b = Path(tmp.name) / "before", Path(tmp.name) / "after"

    def check(self, before, after, accept_loss=()):
        write(self.a, *before)
        write(self.b, *after)
        return RC.loss_problem(RC.credit_map(self.a), RC.credit_map(self.b), accept_loss)

    def refused(self, before, after, *text):
        why, lines, _ = self.check([before], [after] if after else [fn("other", 0x80009000)])
        self.assertTrue(why)
        for t in text:
            self.assertIn(t, why + lines[0])

    def ok(self, before, after):
        self.assertEqual(self.check([before], [after]), (None, [], []))

    def test_lost_credit_despite_higher_match(self):
        self.refused(fn(), fn(pct=99.9, credited=False), "0x80001000 f credit 990 -> 0 B")

    def test_renamed_function_losing_credit(self):
        self.refused(fn("f__Fb"), fn("f__FUc", pct=99.9, credited=False), "f__Fb credit 990 -> 0 B")

    def test_harmless_renames(self):
        self.ok(fn(), fn("g", unit="game/b"))
        self.ok(fn(pct=100), fn("g", pct=100, unit="game/b"))

    def test_disappearing_function(self):
        self.refused(fn(pct=100), None, "matched function(s) lost", "100 -> 0.00 %")
        self.refused(fn(), None, "credit 990 -> 0 B")
        self.refused(fn(credited=False), None, "99.00 -> 0.00 %")

    def test_no_address(self):
        self.ok(fn(addr=None), fn(addr=None))
        self.refused(fn(addr=None, pct=100), fn(addr=None), "f 100 -> 99.00 %")

    def test_small_lost_match(self):  # below both CREDIT_DROP and PCT_DROP
        self.refused(fn(pct=100, size=8), fn(size=8), "matched function(s) lost")

    def test_gain_elsewhere_does_not_hide_a_loss(self):
        why, lines, _ = self.check([fn(), fn("g", 0x80002000, 50.0, 90000)],
                                   [fn(credited=False), fn("g", 0x80002000, 100, 90000)])
        self.assertEqual((why, len(lines)), ("1 function(s) regressed", 1))

    def test_credit_threshold(self):
        # 32 bytes and 2 % of the size: a function has to lose more than both
        self.ok(fn(pct=80, size=40), fn(pct=80, size=40, credited=False))  # exactly 32 bytes
        self.refused(fn(pct=80, size=41), fn(pct=80, size=41, credited=False), "credit 33 -> 0 B")
        self.ok(fn(pct=99.0, size=10000), fn(pct=97.0, size=10000))
        self.refused(fn(pct=99.0, size=10000), fn(pct=96.99, size=10000), "credit")

    def test_match_threshold(self):
        self.ok(fn(pct=50.0, size=64, credited=False), fn(pct=48.0, size=64, credited=False))
        self.refused(fn(pct=50.0, size=64, credited=False), fn(pct=47.9, size=64, credited=False), "50.00 -> 47.90 %")
        self.ok(fn(pct=50.0, size=60, credited=False), fn(pct=10.0, size=60, credited=False))

    def test_accept_loss(self):
        before, after = [fn(pct=100), fn("g", 0x80002000, 100)], [fn(pct=90, credited=False), fn("g", 0x80002000, 100)]
        self.assertEqual(self.check(before, after, ("f",)), (None, [], ["f"]))
        self.assertEqual(self.check(before, after, ("0x80001000",)), (None, [], ["f"]))
        self.assertIn("lost", self.check(before, after, ("g",))[0])

    def cannot_compare(self, text):
        with self.assertRaisesRegex(RC.ReportError, text):
            RC.credit_map(self.a)

    def test_missing_or_broken_reports(self):
        self.cannot_compare("report_honest.json")
        write(self.a, fn())
        (self.a / "structural.json").unlink()
        self.cannot_compare("structural.json")
        (self.a / "structural.json").write_text("{")
        self.cannot_compare("not valid JSON")
        (self.a / "structural.json").write_text("{}")
        self.cannot_compare("unexpected report format")
        write(self.a)
        self.cannot_compare("no functions")

    def test_impossible_numbers(self):
        for pct in (float("nan"), float("inf"), 101, -1):
            write(self.a, fn(pct=pct, credited=False))
            self.cannot_compare("impossible numbers|unexpected report format|different builds")
        write(self.a, fn())
        path = self.a / "report_honest.json"
        path.write_text(path.read_text().replace('"total_code": "1000"', '"total_code": Infinity'))
        (self.a / "structural.json").touch()
        self.cannot_compare("unexpected report format")

    def test_a_structural_report_older_than_the_honest_one(self):
        # The same percentages, so only the times tell that the credit is out of date.
        reports = self.a / "build/G4SE01"
        write(reports, fn())
        (self.a / "configure.py").touch()
        for form in (self.a, reports):  # the checkout or the report folder
            self.assertEqual(self.run_main(form, form)[0], 0)
        os.utime(reports / "structural.json", ns=(0, 0))
        for form in (self.a, reports):
            self.assertEqual(self.run_main(form, form)[0], 2)
        with self.assertRaisesRegex(RC.ReportError, "older than report_honest.json"):
            RC.credit_map(reports)

    def test_a_structural_report_that_names_its_honest_report(self):
        write(self.a, fn())
        honest, path = self.a / "report_honest.json", self.a / "structural.json"
        named = {**json.loads(path.read_text()), "report_sha256": hashlib.sha256(honest.read_bytes()).hexdigest()}
        path.write_text(json.dumps(named))
        os.utime(path, ns=(0, 0))  # the name decides, not the time
        RC.credit_map(self.a)
        honest.write_text(honest.read_text() + " ")  # same numbers, another build
        path.touch()
        self.cannot_compare("made from another report_honest.json")

    def test_a_checkout_never_uses_reports_in_its_root(self):
        write(self.a, fn())
        (self.a / "configure.py").touch()
        with self.assertRaises(RC.ReportError):
            RC.credit_map(RC.located(self.a))

    def test_reports_from_different_builds(self):
        for other in ([fn(pct=100)], [fn(pct=98.0)], [fn("g")]):
            write(self.a, fn())
            write(self.b, *other)
            (self.b / "structural.json").replace(self.a / "structural.json")
            self.cannot_compare("different builds|doesn't have")

    def test_a_row_missing_from_the_honest_report(self):
        write(self.a, fn(), fn("g", 0x80002000, 100))
        path = self.a / "report_honest.json"
        report = json.loads(path.read_text())
        report["units"][0]["functions"].pop()
        path.write_text(json.dumps(report))
        (self.a / "structural.json").touch()
        self.cannot_compare("don't add up to its totals")

    def test_two_functions_at_one_address(self):
        write(self.a, fn(), fn("g"))
        self.cannot_compare("two functions at 0x80001000: f and g")

    def run_main(self, *args):
        with mock.patch.object(sys, "argv", ["x", *map(str, args)]), contextlib.redirect_stdout(io.StringIO()) as out, \
                contextlib.redirect_stderr(io.StringIO()):
            return RC.main(), out.getvalue()

    def test_command(self):
        write(self.a, fn())
        self.assertEqual(self.run_main(self.a, self.b)[0], 2)  # no AFTER reports
        write(self.b / "build/G4SE01", fn(credited=False))     # a checkout
        (self.b / "configure.py").touch()
        code, out = self.run_main(self.a, self.b)
        self.assertEqual(code, 1)
        self.assertIn("publish would refuse this: 1 function(s) regressed", out)
        self.assertEqual(self.run_main(self.a, self.b, "--accept-loss", "g")[0], 1)
        self.assertEqual(self.run_main(self.a, self.b, "--accept-loss", "f")[0], 0)
        code, out = self.run_main(self.a, self.a)
        self.assertEqual(code, 0)
        self.assertIn("was the change built?", out)

    def test_save(self):
        self.addCleanup(os.chdir, os.getcwd())
        write(self.a / "build/G4SE01", fn())
        os.chdir(self.a)
        self.assertEqual(self.run_main("--save", self.b)[0], 2)  # no objdiff.json: not configured
        Path("objdiff.json").write_text("{}")
        self.assertEqual(self.run_main("--save", self.b)[0], 0)
        self.assertTrue((self.b / "objdiff.json").exists())
        self.assertEqual(RC.credit_map(self.b), RC.credit_map(RC.built(self.a)))
        os.utime("build/G4SE01/structural.json", ns=(0, 0))
        self.assertEqual(self.run_main("--save", self.b / "stale")[0], 2)
        self.assertFalse((self.b / "stale").exists())


if __name__ == "__main__":
    unittest.main()
