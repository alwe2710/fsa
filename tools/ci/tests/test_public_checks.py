import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import public_checks as checks  # noqa: E402


class Tree(unittest.TestCase):
    def test_game_data_links_and_build_output_are_refused(self):
        bad = [("120000", "src/link.c"), ("160000", "sub"), ("100644", "orig/sys/boot.bin"), ("100644", "Build/x.txt"),
               ("100644", "docs/main.DOL"), ("100644", "docs/renamed")]
        problems = list(checks.tree_problems(bad, lambda p: b"\x7fELF" if p == "docs/renamed" else b""))
        self.assertEqual(len(problems), len(bad))

    def test_ordinary_files_pass(self):
        self.assertEqual(list(checks.tree_problems([("100644", "src/game/a.cpp"), ("100755", "tools/build/x.py")])), [])


class Config(unittest.TestCase):
    def test_symbols(self):
        good = "main = .text:0x80021840; // type:function size:0x10 scope:global\n"
        self.assertEqual(list(checks.symbol_problems(good)), [])
        self.assertEqual(len(list(checks.symbol_problems(good + "<<<<<<< HEAD\n"))), 1)

    def test_splits(self):
        text = ("Sections:\n\t.text type:code align:32\n\n"
                "a.c:\n\t.text start:0x80000000 end:0x80000010\n\n"
                "b.c:\n\t.text start:0x8000000C end:0x80000020 align:32\n\t.data start:0x80000040 end:0x80000040\n\n"
                "a.c:\n\tgarbage\n")
        units, bad = checks.parse_splits(text)
        self.assertEqual(set(units), {"a.c", "b.c"})
        self.assertEqual(len(bad), 2)
        problems = " ".join(checks.split_problems(units))
        self.assertIn("b.c .text overlaps a.c", problems)
        self.assertIn(".data is empty", problems)

    def test_objects(self):
        objects = [("a.c", "src/a.c", True), ("b.c", "src/b.c", True), ("b.c", "src/b.c", False), ("c.c", "src/c.c", False)]
        problems = " ".join(checks.object_problems(objects, {"a.c": [], "d.c": []}, lambda p: p != "src/b.c"))
        for part in ("b.c is listed twice", "src/b.c doesn't exist", "b.c is Matching but has no stanza", "d.c is not in"):
            self.assertIn(part, problems)
        self.assertNotIn("c.c is Matching", problems)


class Generated(unittest.TestCase):
    def test_only_a_hand_edit_is_an_error(self):
        self.assertEqual([len(x) for x in checks.stale_verdict(["README.md"], ["README.md"])], [1, 0])
        self.assertEqual([len(x) for x in checks.stale_verdict(["README.md"], ["src/a.c"])], [0, 1])
        self.assertEqual([len(x) for x in checks.stale_verdict(["README.md"], ["README.md", "docs/roadmap.yml"])], [0, 1])


if __name__ == "__main__":
    unittest.main()
