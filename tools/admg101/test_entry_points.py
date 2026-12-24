"""Tests for check_entry_points.py: python3 -B tools/admg101/test_entry_points.py"""

import tempfile
import unittest
from pathlib import Path

from check_entry_points import c_objects, changed_copies, folded, header_copies, without_report


class EntryPointTest(unittest.TestCase):
    def test_folded_functions_are_reported_once_each(self):
        report = (
            "src/shop.c:10:5: optimized:  Inlined GetPrice/12 into Buy/13 which now has time 4.0 and size 9.\n"
            "src/shop.c:20:5: optimized:  Inlined GetPrice/12 into Sell/14 which now has time 4.0 and size 9.\n"
        )
        self.assertEqual(
            folded([report, ""]), ["src/shop.c: GetPrice is folded into Buy, so a hook on it misses that call"]
        )

    def test_functions_the_source_forces_into_callers_are_accepted(self):
        self.assertEqual(
            folded(["src/pokemon.c:9:1: optimized:   Inlining GetSubstruct0/8 into GetMon/9 (always_inline).\n"]), []
        )

    def test_a_c_object_without_a_report_is_reported(self):
        with tempfile.TemporaryDirectory() as folder:
            built, source = Path(folder, "build"), Path(folder, "src")
            files = [built / f for f in ("bag.o", "bag.folded", "menu/shop.o", "crt0.o")]
            files += [source / f for f in ("bag.c", "menu/shop.c", "crt0.s")]
            for file in files:
                file.parent.mkdir(parents=True, exist_ok=True)
                file.touch()
            problems = without_report(c_objects(built, source))
        self.assertEqual([p.split()[0] for p in problems], ["shop.c"])

    def test_changed_copies_are_reported(self):
        symbols = "080001 t GetSpeed.part.0\n080005 t Draw.isra.0\n080009 t Draw.constprop.1.isra.0\n08000d T Draw\n"
        self.assertEqual(
            [p.split()[0] for p in changed_copies(symbols)],
            ["Draw.constprop.1.isra.0", "Draw.isra.0", "GetSpeed.part.0"],
        )

    def test_static_data_and_local_labels_are_not_functions(self):
        self.assertEqual(changed_copies("080001 r sText.3\n080005 t .part.0\n"), [])

    def test_static_header_functions_are_reported_with_their_line(self):
        header = "struct A;\n\nstatic inline u32 GetA(struct A *a)\n{\n}\n"
        self.assertEqual(len(header_copies([("include/a.h", header)])), 1)
        self.assertTrue(header_copies([("include/a.h", header)])[0].startswith("include/a.h:3: GetA is static"))

    def test_other_ways_to_write_a_static_header_function_are_reported(self):
        for start in (
            "    static inline u32 GetA(void)",
            "inline static u32 GetA(void)",
            "__attribute__((unused)) static u32 GetA(void)",
            "static u32 GetA(void) // a; b",
        ):
            self.assertEqual(len(header_copies([("include/a.h", f"/* one\ntwo */\n{start}\n{{\n}}\n")])), 1, start)

    def test_shared_functions_and_declarations_are_accepted(self):
        header = "SHARED_INLINE u32 GetA(void)\n{\n}\nstatic u32 GetB(void);\nstatic const u8 sC[] = {1};\n"
        self.assertEqual(header_copies([("include/a.h", header)]), [])


if __name__ == "__main__":
    unittest.main()
