#!/usr/bin/env python3
"""What the generators do with a romhacker's edits: moving an NPC, and changing the maps, layouts, tilesets and trainers.
Run: python test_hack_edits.py (stdlib unittest; each case edits its own copy of the files the generators read)."""

import json
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
INPUTS = (
    "data/event_scripts.s",
    "data/layouts",
    "data/maps",
    "include/constants",
    "src/data/tilesets/headers.h",
    "tools/admg101",
    "tools/mapjson/required_map_defines.json",
)
OUTPUTS = (
    "src/data/admg_tileset_roots.h",
    "src/data/admg_object_roots.h",
    "data/maps/admg_roots.inc",
    "data/maps/admg_aux_headers.inc",
    "data/maps/admg_aux_connections.inc",
    "data/maps/admg_aux_events.inc",
    "data/maps/admg_aux_scripts.inc",
    "include/constants/admg_state_ids.h",
    "src/data/admg_state_routes.h",
    "tools/admg101/state-operands.json",
    "include/constants/admg_frlg_flag_aliases.h",
    "include/constants/admg_frlg_var_aliases.h",
    "include/constants/admg_trainer_ids.h",
    "tools/admg101/trainer-operands.json",
)
MAPJSON = ROOT / "tools/mapjson/mapjson"
ROOTS = ("generate_regional_roots.py",)
STATE = (
    "generate_state_namespace.py",
    "--registry",
    "tools/admg101/state-semantics.json",
    "--lock",
    "tools/admg101/namespace-lock.json",
    "--source",
    ".",
    "--emit-directory",
    ".",
)
TRAINERS = (
    "generate_trainer_namespace.py",
    "--lock",
    "tools/admg101/trainer-lock.json",
    "--source",
    ".",
    "--emit-directory",
    ".",
)


class HackEdits(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.tree = Path(folder.name)
        for name in INPUTS:
            source, target = ROOT / name, self.tree / name
            target.parent.mkdir(parents=True, exist_ok=True)
            if source.is_dir():
                shutil.copytree(source, target, ignore=shutil.ignore_patterns("__pycache__"))
            else:
                shutil.copy2(source, target)

    def generate(self, command):
        script = str(Path("tools/admg101") / command[0])
        return subprocess.run(
            [sys.executable, "-B", script, *command[1:]], cwd=self.tree, capture_output=True, text=True
        )

    def generate_all(self):
        for command in (ROOTS, STATE, TRAINERS):
            result = self.generate(command)
            self.assertEqual(result.returncode, 0, result.stderr)

    def assert_refused(self, command, *words):
        result = self.generate(command)
        self.assertNotEqual(result.returncode, 0)
        for word in words:
            self.assertIn(word, result.stderr)

    def text(self, name):
        return (self.tree / name).read_text(encoding="utf-8")

    def edit_json(self, name, change):
        data = json.loads(self.text(name))
        change(data)
        (self.tree / name).write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")

    def edit_trainers(self, old, new):
        path = self.tree / "include/constants/opponents.h"
        text = path.read_text(encoding="utf-8")
        self.assertIn(old, text)
        path.write_text(text.replace(old, new), encoding="utf-8")

    def add_map(self, name):
        maps = self.tree / "data/maps"
        shutil.copytree(maps / "LittlerootTown_BrendansHouse_1F", maps / name)
        self.edit_json(f"data/maps/{name}/map.json", lambda data: data.update(id="MAP_NEW_HOUSE", name=name))

    def test_unedited_source_generates_the_committed_files(self):
        for name in OUTPUTS:
            (self.tree / name).unlink(missing_ok=True)
        self.generate_all()
        committed = [name for name in OUTPUTS if (ROOT / name).exists()]
        self.assertIn("tools/admg101/state-operands.json", committed)
        for name in committed:
            self.assertEqual(self.text(name), (ROOT / name).read_text(encoding="utf-8"), name)

    def test_moving_an_npc_leaves_the_state_catalog_alone(self):
        catalog = self.tree / "tools/admg101/state-operands.json"
        before = catalog.stat().st_mtime_ns
        self.edit_json("data/maps/LittlerootTown/map.json", lambda data: data["object_events"][0].update(x=9))
        self.generate_all()
        self.assertEqual(catalog.stat().st_mtime_ns, before)

    def test_adding_a_map(self):
        self.add_map("NewHouse")
        self.edit_json("data/maps/map_groups.json", lambda data: data[data["group_order"][1]].append("NewHouse"))
        self.generate_all()
        owners = json.loads(self.text("tools/admg101/state-operands.json"))["map_owners"]
        self.assertEqual(owners["NewHouse"], {"owner": "hoenn"})

    def test_a_map_in_no_group_stays_out_of_the_game(self):
        self.add_map("NewHouse")
        self.generate_all()
        self.assertNotIn("NewHouse", self.text("data/maps/admg_roots.inc"))

    def test_putting_a_kept_unused_map_in_a_group(self):
        self.edit_json(
            "data/maps/map_groups.json", lambda data: data[data["group_order"][0]].append("Route23_UnusedHouse")
        )
        self.generate_all()
        self.assertNotIn("Route23_UnusedHouse", self.text("data/maps/admg_aux_headers.inc"))

    def test_removing_a_kept_unused_map(self):
        shutil.rmtree(self.tree / "data/maps/Route23_UnusedHouse")
        self.generate_all()
        self.assertNotIn("Route23_UnusedHouse", self.text("data/maps/admg_roots.inc"))

    def test_removing_a_map_in_a_group(self):
        name = "LittlerootTown_BrendansHouse_1F"
        shutil.rmtree(self.tree / "data/maps" / name)

        def change(data):
            for group in data["group_order"]:
                data[group] = [entry for entry in data[group] if entry != name]

        self.edit_json("data/maps/map_groups.json", change)
        self.generate_all()
        self.assertNotIn(name, json.loads(self.text("tools/admg101/state-operands.json"))["map_owners"])

    def test_a_group_naming_a_missing_map_is_refused_by_name(self):
        self.edit_json("data/maps/map_groups.json", lambda data: data[data["group_order"][0]].append("Nowhere"))
        self.assert_refused(ROOTS, "no map.json", "Nowhere")

    def test_a_copied_map_that_kept_its_old_name_is_refused(self):
        self.add_map("NewHouse")
        self.edit_json("data/maps/NewHouse/map.json", lambda data: data.update(name="LittlerootTown_BrendansHouse_1F"))
        self.assert_refused(ROOTS, "data/maps/NewHouse/map.json", "must be NewHouse")

    def test_a_map_in_another_region_is_refused(self):
        self.edit_json("data/maps/LittlerootTown/map.json", lambda data: data.update(region="REGION_JOHTO"))
        self.assert_refused(STATE, "LittlerootTown")

    def test_giving_a_kanto_flag_or_variable_a_value_is_refused(self):
        flags = self.tree / "include/constants/flags.h"
        original = flags.read_text(encoding="utf-8")
        for name in ("FLAG_HIDE_BULBASAUR_BALL", "FLAG_SYS_VS_SEEKER_CHARGING"):
            flags.write_text(original + f"\n#undef {name}\n# define {name} 0x20\n", encoding="utf-8")
            self.assert_refused(STATE, name)
        flags.write_text(original, encoding="utf-8")
        variables = self.tree / "include/constants/vars.h"
        original = variables.read_text(encoding="utf-8")
        for value in ("0x40F0", "0"):
            variables.write_text(original + f"\n#define VAR_MAP_SCENE_VIRIDIAN_CITY_MART {value}\n", encoding="utf-8")
            self.assert_refused(STATE, "VAR_MAP_SCENE_VIRIDIAN_CITY_MART")

    def test_a_comment_or_a_space_changes_no_kanto_name(self):
        aliases = ("include/constants/admg_frlg_flag_aliases.h", "include/constants/admg_frlg_var_aliases.h")
        self.generate_all()
        before = [self.text(name) for name in aliases]
        flags = self.tree / "include/constants/flags.h"
        text = flags.read_text(encoding="utf-8")
        text = text.replace("#define FLAG_HIDE_BULBASAUR_BALL ", "# define FLAG_HIDE_BULBASAUR_BALL ")
        flags.write_text(text + "\n// #define FLAG_HIDE_BULBASAUR_BALL 0x20\n", encoding="utf-8")
        with (self.tree / "include/constants/vars.h").open("a", encoding="utf-8") as file:
            file.write("\n// #define VAR_RENEWABLE_ITEM_STEP_COUNTER 0x40F0\n")
        self.generate_all()
        self.assertEqual([self.text(name) for name in aliases], before)
        self.assertIn("#define VAR_RENEWABLE_ITEM_STEP_COUNTER ", before[1])

    def test_editing_adding_and_deleting_layouts(self):
        def change(data):
            data["layouts"][0].update(width=data["layouts"][0]["width"] + 1)
            data["layouts"].append(dict(data["layouts"][0], id="LAYOUT_NEW", name="New_Layout"))
            data["layouts"][5] = {}

        before = json.loads(self.text("data/layouts/layouts.json"))["layouts"]
        self.edit_json("data/layouts/layouts.json", change)
        self.generate_all()
        if not MAPJSON.exists():
            self.skipTest("mapjson isn't built, so the deleted layout's empty slot is unchecked")
        command = [str(MAPJSON), "layouts", "emerald", "--content-regions=all", "data/layouts/layouts.json"]
        subprocess.run([*command, "data/layouts", "include/constants"], cwd=self.tree, check=True)
        table = [
            line.split()[1] for line in self.text("data/layouts/layouts_table.inc").splitlines() if ".4byte" in line
        ]
        self.assertEqual((table[5], table[-1], len(table)), ("NULL", "New_Layout", len(before) + 1))
        constants = self.text("include/constants/layouts.h")
        self.assertNotIn(f"#define {before[5]['id']} 6\n", constants)
        self.assertIn(f"#define {before[6]['id']} 7\n", constants)

    def test_adding_and_removing_a_tileset(self):
        headers = self.tree / "src/data/tilesets/headers.h"
        text = headers.read_text(encoding="utf-8")
        removed = text.index("const struct Tileset gTileset_Petalburg")
        end = text.index("};", removed) + 2
        text = text[:removed] + text[end:] + "\nconst struct Tileset gTileset_New =\n{\n};\n"
        headers.write_text(text, encoding="utf-8")
        self.generate_all()
        roots = self.text("src/data/admg_tileset_roots.h")
        self.assertIn("ADMG_RETAIN_DATA(gTileset_New);", roots)
        self.assertNotIn("ADMG_RETAIN_DATA(gTileset_Petalburg);", roots)

    def test_adding_renaming_and_removing_trainers_leaves_kanto_ids_alone(self):
        self.generate_all()
        before = self.text("include/constants/admg_trainer_ids.h")
        self.edit_trainers(
            "#define TRAINERS_COUNT_EMERALD     855", "#define TRAINER_NEW 855\n#define TRAINERS_COUNT_EMERALD 856"
        )
        self.edit_trainers("TRAINER_SAWYER_1 ", "TRAINER_RENAMED ")
        self.edit_trainers("#define TRAINER_ALVARO ", "// #define TRAINER_ALVARO ")
        self.generate_all()
        self.assertEqual(self.text("include/constants/admg_trainer_ids.h"), before)

    def test_a_trainer_past_the_count_is_refused_by_name(self):
        self.edit_trainers(
            "#define TRAINERS_COUNT_EMERALD ", "#define TRAINER_NEW 855\n#define TRAINERS_COUNT_EMERALD "
        )
        self.assert_refused(TRAINERS, "TRAINER_NEW", "raise it to 856")

    def test_a_trainer_with_a_kanto_name_is_refused_by_name(self):
        path = self.tree / "include/constants/opponents.h"
        original = path.read_text(encoding="utf-8")
        for value in ("1", "(1)", "TRAINER_SAWYER_1"):
            path.write_text(original + f"\n#define TRAINER_LEADER_BROCK {value}\n", encoding="utf-8")
            self.assert_refused(TRAINERS, "TRAINER_LEADER_BROCK")
        path.write_text(original + "\n// #define TRAINER_LEADER_BROCK 1\n", encoding="utf-8")
        self.generate_all()

    def test_flags_shared_with_kanto_go_by_name(self):
        self.generate_all()
        ids = self.text("include/constants/admg_state_ids.h")
        self.assertIn("#define ADMG_KANTO_FLAG_SYS_B_DASH FLAG_SYS_B_DASH\n", ids)
        routes = self.text("src/data/admg_state_routes.h")
        shared = next(line for line in routes.splitlines() if "sADMG_SharedFlags" in line)
        self.assertIn(" FLAG_SYS_B_DASH,", shared)
        self.assertNotIn("0x", shared)

    def test_a_count_written_as_a_sum_is_accepted(self):
        self.edit_trainers(
            "#define TRAINERS_COUNT_EMERALD     855",
            "#define TRAINER_NEW 855\n#define TRAINERS_COUNT_EMERALD 855 + 1",
        )
        self.generate_all()


if __name__ == "__main__":
    unittest.main()
