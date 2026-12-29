"""Regression tests for the review tools. Run with python3 tools/test_review_tools.py."""
import io
import json
import struct
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch

import dol_diff
import hidden_diffs
import permute
import report_delta
import scratch


def instruction(op):
    return (op, ("r3", "r4"), None, None)


def function(*rows, score=10, cls="different"):
    return SimpleNamespace(name="foo", cls=cls, rows=rows, score=score)


class ReviewTools(unittest.TestCase):
    def test_header_only_difference(self):
        with tempfile.TemporaryDirectory() as tmp:
            orig = Path(tmp) / "original"
            orig.write_bytes(bytes(256))
            for field in (0xd8, 0xdc, 0xe0, None):
                candidate = bytearray(256)
                if field is not None:
                    struct.pack_into(">I", candidate, field, 32)

                def convert(args, check):
                    Path(args[-1]).write_bytes(candidate)

                with patch.object(dol_diff, "ORIG", orig), patch.object(dol_diff, "SYMBOLS", orig), \
                        patch.object(dol_diff.subprocess, "run", convert), patch("sys.argv", ["diff", "file"]), \
                        redirect_stdout(io.StringIO()):
                    self.assertEqual(dol_diff.main(), field is not None)

    def test_rename_preserves_score_but_detects_regression(self):
        with tempfile.TemporaryDirectory() as tmp:
            def report(name, score, addr):
                f = dict(name=name, fuzzy_match_percent=score, metadata=dict(virtual_address=addr))
                path = Path(tmp) / "report.json"
                path.write_text(json.dumps(dict(units=[dict(name="game/unit", functions=[f], measures={})])))
                return report_delta.load(path)
            old = report("fn_80000000", 100, "2147483648")
            self.assertFalse(report_delta.delta(old, report("real", 100, 2147483648))[1])
            self.assertTrue(report_delta.delta(old, report("real", 99, 2147483648))[1])
            self.assertTrue(report_delta.delta(old, report("real", 100, 2147483652))[1])

    def compare(self, before, after):
        def diff(fn):
            return SimpleNamespace(fn={"foo": fn} if fn else {}, find=lambda _: fn)
        with patch.object(scratch, "Unit") as unit, redirect_stdout(io.StringIO()):
            unit.return_value.build.side_effect = [diff(before), diff(after)]
            return hidden_diffs.compare("unit", "foo", __file__)

    def test_missing_function(self):
        for candidate in (None, function(score=10000, cls="missing")):
            self.assertEqual(self.compare(function(), candidate), 1)

    def test_changed_conversion_at_equal_score(self):
        old = function(("delete", instruction("extsh"), None, None))
        new = function(("replace", instruction("cmpwi"), instruction("cmplwi"), 5))
        self.assertEqual(self.compare(old, new), 1)
        self.assertEqual(self.compare(old, old), 0)

    def test_rescheduled_conversion(self):
        op = instruction("clrlwi")
        rows = [("insert", None, op, 1), ("delete", op, None, None)]
        self.assertEqual(hidden_diffs.conversions(function(*rows)), [])
        self.assertEqual(len(hidden_diffs.conversions(function(*rows, rows[0]))), 1)

    def test_nearby_wrong_branch(self):
        nop = instruction("nop")
        branch = ("arg", ("beq", ("@4",)), ("beq", ("@8",)), 1)
        fn = function(branch, (None, nop, nop, 2), (None, nop, nop, 3))
        self.assertEqual(hidden_diffs.branches(fn), [(1, "beq", 2, 3)])

    def test_retry_preserves_original_job_ids(self):
        with tempfile.TemporaryDirectory() as tmp, patch.object(scratch, "fnscore_bin", return_value="farm"), \
                patch.object(scratch.time, "sleep"), patch.object(scratch.subprocess, "run") as run:
            unit = SimpleNamespace(root=Path(tmp), slug="unit", target="a.o", src="a.cpp", _argv=lambda *_: [])
            run.side_effect = [SimpleNamespace(returncode=0, stdout=b"N foo\nR 0 11\nE 1 FormatMessageA\n"),
                               SimpleNamespace(returncode=0, stdout=b"N foo\nR 1 22\n")]
            self.assertEqual(scratch.farm(unit, ["a", "b"], keep=True), (["foo"], [[11], [22]]))
            self.assertEqual(run.call_args.kwargs["input"], b"C 1 1\nb")

    def test_constparam_preserves_reference_overload(self):
        unit = SimpleNamespace(root=Path.cwd(), src="example.cpp", command=lambda: [])
        code = b"int pick(int&); int pick(const int&); int f(int x, int y) { return pick(x) + y; }"
        parsed = permute.Parsed(unit, code)
        ctx = permute.Ctx(parsed, parsed.functions()[0])
        self.assertTrue(permute.by_reference(ctx, ctx.uses(ctx.fn.get_arguments()[0])[0]))
        self.assertEqual(len(list(permute.gen_constparam(ctx))), 1)


if __name__ == "__main__":
    unittest.main()
