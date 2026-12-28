#!/usr/bin/env python3
"""Checks that route_r38_config_extra.py refuses a policy or binding that mods couldn't turn on.

Usage: python3 -B tools/admg101/test_route_config_extra.py
"""

import tempfile
import unittest
from pathlib import Path

import route_r38_config_extra as router

SOURCE = Path(__file__).resolve().parents[2]
POLICIES = "include/admg_feature_policies.h"
BINDINGS = "include/constants/admg_state_ids.h"


class PoliciesAndBindings(unittest.TestCase):
    def check(self, path=None, line=None, before=None):
        """Run the check on a copy of the two headers, with one line added to one of them."""
        with tempfile.TemporaryDirectory() as folder:
            for name in (POLICIES, BINDINGS):
                text = (SOURCE / name).read_text(encoding="utf-8")
                if name == path:
                    self.assertIn(before, text)
                    text = text.replace(before, line + before, 1)
                target = Path(folder) / name
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_text(text, encoding="utf-8")
            router.check_policies_and_bindings(Path(folder))

    def test_the_source_passes(self):
        self.check()

    def test_an_added_policy_is_refused_by_name(self):
        for value in ("", " = 28", " = (28)", " = ADMG_POLICY_BATTLE_INFO + 1"):
            with self.subTest(value=value), self.assertRaisesRegex(SystemExit, "ADMG_POLICY_DOUBLE_BERRIES.*OPTIONS"):
                self.check(
                    POLICIES,
                    f"    ADMG_POLICY_DOUBLE_BERRIES{value},\n",
                    "    ADMG_POLICY_FISHING_CHAIN",
                )

    def test_an_added_binding_is_refused_by_name(self):
        with self.assertRaisesRegex(SystemExit, "ADMG_BINDING_B_FLAG_MINE.*OPTIONS"):
            self.check(
                BINDINGS,
                "#define ADMG_BINDING_B_FLAG_MINE 0x2530\n",
                "#define ADMG_BINDING_B_FLAG_BXPY",
            )


if __name__ == "__main__":
    unittest.main()
