import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import compare_progress as cp  # noqa: E402


def checkout(root, functions, matching=("src/a.c",), code=100, structural=2):
    """functions: {address: (name, percent, struct class or None)}"""
    root.mkdir()
    (root / "build/G4SE01").mkdir(parents=True)
    rows = [{"name": n, "size": "16", "fuzzy_match_percent": p, "metadata": {"virtual_address": str(a)}}
            for a, (n, p, _) in functions.items()]
    matched = sum(p == 100.0 for _, p, _ in functions.values())
    (root / cp.REPORT).write_text(json.dumps({
        "measures": {"matched_functions": matched, "matched_code": str(code), "matched_data": "8"},
        "units": [{"name": "u/a", "functions": rows}]}))
    (root / cp.STRUCTURAL).write_text(json.dumps({
        "structural": {"functions": structural, "code": 200}, "weighted": {"code": 150.0},
        "struct_fns": {"u/a": {n: c for n, _, c in functions.values() if c}}}))
    (root / cp.OBJDIFF).write_text(json.dumps({
        "units": [{"name": s, "metadata": {"source_path": s, "complete": True}} for s in matching]}))
    return root


class Compare(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.tmp = Path(tmp.name).resolve()
        self.base = checkout(self.tmp / "base", {1: ("f", 100.0, None), 2: ("g", 95.0, "done"), 3: ("h", 50.0, None)})

    def result(self, *args, **kwargs):
        return cp.compare(cp.load(self.base), cp.load(checkout(self.tmp / "head", *args, **kwargs)))

    def test_a_rename_and_progress_are_clean(self):
        r = self.result({1: ("renamed", 100.0, None), 2: ("g", 100.0, None), 3: ("h", 60.0, None)}, code=120)
        self.assertEqual((r["regressions"], r["warnings"]), ([], []))
        self.assertEqual([x["name"] for x in r["functions"]["matched"]], ["g"])
        self.assertEqual([x["name"] for x in r["functions"]["improved"]], ["h"])
        self.assertIn("No regressions", cp.markdown(r))

    def test_a_loss_hidden_by_a_gain_is_a_regression(self):
        r = self.result({1: ("f", 99.99, "done"), 2: ("g", 100.0, None), 3: ("h", 50.0, None)})
        self.assertEqual(r["regressions"], ["1 function(s) no longer at 100 %"])

    def test_a_removed_function_and_unit_are_regressions(self):
        r = self.result({2: ("g", 95.0, "done")}, matching=(), code=0)
        self.assertEqual(len(r["regressions"]), 4)

    def test_partial_drops_are_warnings(self):
        r = self.result({1: ("f", 100.0, None), 2: ("g", 96.0, "close"), 3: ("h", 49.0, None)}, structural=1)
        self.assertEqual(r["regressions"], [])
        self.assertEqual(len(r["warnings"]), 3)

    def test_names_cannot_inject_markdown(self):
        self.assertEqual(cp.code("a`|\n@x"), "`a???@x`")

    def test_symlinks_are_refused(self):
        secret = self.tmp / "secret"
        secret.write_text("{}")
        head = checkout(self.tmp / "head", {})
        (head / cp.OBJDIFF).unlink()
        (head / cp.OBJDIFF).symlink_to(secret)
        with self.assertRaises(ValueError):
            cp.load(head)
        (head / "build").rename(self.tmp / "moved")
        (head / "build").symlink_to(self.tmp / "moved")
        with self.assertRaises(ValueError):
            cp.load(head)


if __name__ == "__main__":
    unittest.main()
