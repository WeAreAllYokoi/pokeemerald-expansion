#!/usr/bin/env python3
"""What the generators do with a romhacker's edits: maps, layouts, tilesets, trainers, flags and regions. Also that the
pictures kept for mods are left out with their families.
Run: python test_hack_edits.py (stdlib unittest; each case edits its own copy of the files the generators read)."""

import json
import re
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
    "src/data/region_map/region_map_sections.json",
    "src/data/region_map/region_map_sections.json.txt",
    "src/data/region_map/region_map_sections.constants.json.txt",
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
JSONPROC = ROOT / "tools/jsonproc/jsonproc"
# mapjson reads it, and only a build makes it
MAP_GROUPS = ROOT / "include/constants/map_groups.h"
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


def conditions(path, pattern):
    """The #if lines around each name that pattern finds in a header."""
    found, stack = {}, []
    for line in (ROOT / path).read_text(encoding="utf-8").splitlines():
        words = line.split("//")[0].split(None, 1)
        if words and words[0].startswith("#if"):
            stack.append(" ".join(words))
        elif words and words[0] == "#endif":
            stack.pop()
        elif words and words[0] in ("#else", "#elif"):
            raise ValueError(f"{path}: conditions() doesn't read {words[0]}")
        elif match := re.search(pattern, line):
            found[match.group(1)] = tuple(stack)
    return found


def grouped_maps():
    groups = json.loads((ROOT / "data/maps/map_groups.json").read_text(encoding="utf-8"))
    return [name for group in groups["group_order"] for name in groups[group]]


def find_hoenn_maps():
    """Two maps with people in them that aren't in another region, for the cases to edit, copy and remove."""
    found = []
    for name in grouped_maps():
        data = json.loads((ROOT / "data/maps" / name / "map.json").read_text(encoding="utf-8"))
        if data.get("region", "REGION_HOENN") == "REGION_HOENN" and data.get("object_events"):
            found.append(name)
        if len(found) == 2:
            break
    return found


def find_unused_map():
    """A map that is kept in the source but is in no group, or None."""
    grouped = set(grouped_maps())
    folders = sorted(path.parent.name for path in (ROOT / "data/maps").glob("*/map.json"))
    return next((name for name in folders if name not in grouped), None)


def names_in(path, pattern):
    return re.findall(pattern, (ROOT / path).read_text(encoding="utf-8"), re.MULTILINE)


# The cases edit what the source has, so they also run on a hack that has replaced the game's own maps and trainers
TOWN, HOUSE = find_hoenn_maps()
UNUSED_MAP = find_unused_map()
TILESET = names_in("src/data/tilesets/headers.h", r"^const struct Tileset (gTileset_\w+)")[0]
UNUSED_FLAG = next(iter(names_in("include/constants/flags.h", r"^#define (FLAG_UNUSED_\w+) ")), None)
# The first one is TRAINER_NONE
TRAINER_NAMES = names_in("include/constants/opponents.h", r"^#define (TRAINER_\w+) +[1-9]\d*\b")
# A number, or a sum such as 855 + 1
TRAINER_COUNT_LINE = r"^#define TRAINERS_COUNT_EMERALD +([\d +()]+)"
TRAINER_COUNT = sum(map(int, re.findall(r"\d+", names_in("include/constants/opponents.h", TRAINER_COUNT_LINE)[0])))
KANTO_MAP = "PalletTown_Frlg"
needs_kanto = unittest.skipUnless((ROOT / "data/maps" / KANTO_MAP).is_dir(), "this source has no Kanto")
needs_unused_map = unittest.skipIf(UNUSED_MAP is None, "every map of this source is in a group")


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

    def add_trainer(self, count):
        """Add a trainer with the first number that is free, and set the count to the given text."""
        path = self.tree / "include/constants/opponents.h"
        text = path.read_text(encoding="utf-8")
        new = f"#define TRAINER_NEW {TRAINER_COUNT}\n#define TRAINERS_COUNT_EMERALD {count}"
        text, changed = re.subn(TRAINER_COUNT_LINE, new, text, flags=re.MULTILINE)
        self.assertEqual(changed, 1)
        path.write_text(text, encoding="utf-8")

    def add_flags(self, lines):
        """Put lines before FLAGS_COUNT and raise it by one. LAST_FLAG in them becomes the source's own last flag."""
        path = self.tree / "include/constants/flags.h"
        text = path.read_text(encoding="utf-8")
        count = re.search(r"^#define FLAGS_COUNT \((\w+) \+ 1\)\n", text, re.MULTILINE)
        self.assertIsNotNone(count, "flags.h has no FLAGS_COUNT of the form (LAST_FLAG + 1)")
        lines = lines.replace("LAST_FLAG", count[1])
        text = text.replace(count[0], f"{lines}\n#define FLAGS_COUNT ({count[1]} + 2)\n")
        path.write_text(text, encoding="utf-8")

    def add_map(self, name):
        maps = self.tree / "data/maps"
        shutil.copytree(maps / HOUSE, maps / name)
        self.edit_json(f"data/maps/{name}/map.json", lambda data: data.update(id="MAP_NEW_HOUSE", name=name))

    def test_a_family_left_out_takes_its_kept_pictures_with_it(self):
        pictures = conditions("src/data/graphics/pokemon.h", r"\b(gMon\w+_Gba)\[\]")
        kept = conditions("src/data/pokemon/admg_gba_style_aliases.h", r"^ADMG_RETAIN_DATA\((\w+)\)")
        self.assertTrue(kept)
        self.assertEqual(pictures.items() ^ kept.items(), set())

    def test_every_policy_and_binding_is_one_mods_can_use(self):
        command = [sys.executable, "-B", "tools/admg101/route_r38_config_extra.py", "--check", "."]
        result = subprocess.run(command, cwd=ROOT, capture_output=True, text=True)
        self.assertEqual(result.stderr, "")

    def test_unedited_source_generates_the_committed_files(self):
        for name in OUTPUTS:
            (self.tree / name).unlink(missing_ok=True)
        self.generate_all()
        committed = [name for name in OUTPUTS if (ROOT / name).exists()]
        self.assertIn("tools/admg101/state-operands.json", committed)
        for name in committed:
            current = (ROOT / name).read_text(encoding="utf-8")
            self.assertTrue(self.text(name) == current, f"{name} is out of date: run the generators and commit it")

    def test_moving_an_npc_leaves_the_state_catalog_alone(self):
        self.generate_all()
        catalog = self.tree / "tools/admg101/state-operands.json"
        before = catalog.stat().st_mtime_ns
        self.edit_json(f"data/maps/{TOWN}/map.json", lambda data: data["object_events"][0].update(x=9))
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

    @needs_unused_map
    def test_putting_a_kept_unused_map_in_a_group(self):
        self.edit_json("data/maps/map_groups.json", lambda data: data[data["group_order"][0]].append(UNUSED_MAP))
        self.generate_all()
        self.assertNotIn(UNUSED_MAP, self.text("data/maps/admg_aux_headers.inc"))

    @needs_unused_map
    def test_removing_a_kept_unused_map(self):
        shutil.rmtree(self.tree / "data/maps" / UNUSED_MAP)
        self.generate_all()
        self.assertNotIn(UNUSED_MAP, self.text("data/maps/admg_roots.inc"))

    def test_removing_a_map_in_a_group(self):
        name = HOUSE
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
        self.edit_json("data/maps/NewHouse/map.json", lambda data: data.update(name=HOUSE))
        self.assert_refused(ROOTS, "data/maps/NewHouse/map.json", "must be NewHouse")

    def test_a_map_in_another_region(self):
        self.edit_json(f"data/maps/{TOWN}/map.json", lambda data: data.update(region="REGION_JOTHO"))
        self.assert_refused(STATE, TOWN, "REGION_JOTHO")
        regions = self.tree / "include/constants/regions.h"
        text = regions.read_text(encoding="utf-8")
        regions.write_text(
            text.replace("    REGIONS_COUNT,", "    REGION_NEW /* ours */ = 11, // new\n    REGIONS_COUNT,"),
            encoding="utf-8",
        )
        for region in ("REGION_NEW", "REGION_JOHTO"):
            self.edit_json(f"data/maps/{TOWN}/map.json", lambda data: data.update(region=region))
            self.generate_all()
        if not (MAPJSON.exists() and MAP_GROUPS.exists()):
            self.skipTest("the game isn't built, so mapjson is unchecked")
        result = self.map_events(TOWN, "FLAG_BADGE01_GET")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn(", FLAG_BADGE01_GET", self.text(f"data/maps/{TOWN}/events.inc"))

    @unittest.skipUnless(JSONPROC.exists(), "jsonproc isn't built")
    def test_a_map_section_in_another_region(self):
        folder = "src/data/region_map"
        section = {"id": "MAPSEC_NEW", "name": "NEW", "region": "REGION_JOHTO"}
        self.edit_json(f"{folder}/region_map_sections.json", lambda data: data["map_sections"].append(section))
        names = [f"{folder}/region_map_sections.json", f"{folder}/region_map_sections.json.txt", "entries.h"]
        subprocess.run([str(JSONPROC), *names], cwd=self.tree, check=True)
        regions = self.text("entries.h").split("gRegionMapSectionRegions[REGION_MAPSECS_COUNT]")[1].split("};")[0]
        listed = [line.strip() for line in regions.splitlines() if "[" in line]
        self.assertEqual(listed.count("[MAPSEC_NEW - FIRST_REGION_MAPSEC] = REGION_JOHTO,"), 1)
        # Hoenn's and Kanto's sections have no region of their own in the file, so they aren't listed
        self.assertFalse([line for line in listed if "MAPSEC_LITTLEROOT_TOWN" in line or "MAPSEC_PALLET_TOWN" in line])

    @unittest.skipUnless(JSONPROC.exists(), "jsonproc isn't built")
    def test_a_new_map_section_moves_no_other(self):
        before = self.section_lists()
        added = [
            {"id": f"MAPSEC_NEW_{number}", "name": f"NEW {number}", "region": "REGION_HOENN"} for number in range(300)
        ]
        path = "src/data/region_map/region_map_sections.json"
        # Between two of the game's own sections, where one without a region would move all the sections after it
        self.edit_json(path, lambda data: data["map_sections"].insert(1, added[0]))
        self.assertEqual(self.section_lists()[0], before[0])
        self.edit_json(path, lambda data: data["map_sections"].pop(1))
        self.edit_json(path, lambda data: data["map_sections"].extend(added))
        base, regions = self.section_lists()
        self.assertEqual(base, before[0])
        self.assertEqual(regions[: len(before[1])], before[1])
        self.assertEqual(regions[len(before[1]) :], [section["id"] for section in added])

    @unittest.skipUnless(JSONPROC.exists(), "jsonproc isn't built")
    def test_the_games_own_map_sections_keep_their_numbers(self):
        base = self.section_lists()[0]
        if base[0] != "MAPSEC_LITTLEROOT_TOWN":
            self.skipTest("this source has replaced the game's own map sections")
        self.assertEqual((base[208], base.index("MAPSEC_NONE")), ("MAPSEC_TRAINER_HILL", 209))

    def section_lists(self):
        """The map sections of the generated header in order: the game's own with MAPSEC_NONE, then the regions'."""
        folder = "src/data/region_map"
        names = [f"{folder}/region_map_sections.json", f"{folder}/region_map_sections.constants.json.txt", "sections.h"]
        subprocess.run([str(JSONPROC), *names], cwd=self.tree, check=True)
        sections = re.findall(r"^    (MAPSEC_\w+),$", self.text("sections.h"), re.MULTILINE)
        count = sections.index("MAPSEC_COUNT")
        return sections[:count], sections[count + 1 :]

    def rewrite_pallet_town(self, line):
        script = "tools/admg101/rewrite_state_operands.py"
        source = f"data/maps/{KANTO_MAP}/scripts.inc"
        return subprocess.run(
            [sys.executable, "-B", script, "--source", source],
            cwd=self.tree,
            capture_output=True,
            text=True,
            input=line,
        )

    def map_events(self, name, flag):
        folder = f"data/maps/{name}"
        self.edit_json(f"{folder}/map.json", lambda data: data["object_events"][0].update(flag=flag))
        arguments = ["map", "emerald", f"{folder}/map.json", "data/layouts/layouts.json", folder]
        return subprocess.run(
            [str(MAPJSON), *arguments, "--state-catalog=tools/admg101/state-operands.json"],
            cwd=self.tree,
            capture_output=True,
            text=True,
        )

    @needs_kanto
    def test_a_kanto_map_with_the_hacks_own_flag(self):
        self.add_flags("#define FLAG_NEW (LAST_FLAG + 1)\n#define FLAG_UNNUMBERED (0)")
        self.generate_all()
        result = self.rewrite_pallet_town("\tsetflag FLAG_NEW\n\tsetflag FLAG_BADGE01_GET\n")
        self.assertEqual(result.stdout, "\tsetflag FLAG_NEW\n\tsetflag ADMG_KANTO_FLAG_BADGE01_GET\n", result.stderr)
        result = self.rewrite_pallet_town("\tsetflag FLAG_UNNUMBERED\n")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("FLAG_UNNUMBERED, which is 0 in flags.h", result.stderr)
        if not (MAPJSON.exists() and MAP_GROUPS.exists()):
            self.skipTest("the game isn't built, so a flag in map.json is unchecked")
        result = self.map_events(KANTO_MAP, "FLAG_NEW")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("FLAG_NEW", self.text(f"data/maps/{KANTO_MAP}/events.inc"))
        self.assertIn("FLAG_UNNUMBERED, which is 0 in flags.h", self.map_events(KANTO_MAP, "FLAG_UNNUMBERED").stderr)

    def test_a_flag_past_the_count_is_refused_by_name(self):
        self.add_flags("#define FLAG_NEW (LAST_FLAG + 2)")
        self.assert_refused(STATE, "FLAG_NEW", "Raise FLAGS_COUNT")

    def test_an_added_regions_names(self):
        header = self.tree / "include/constants/regions/sinnoh.h"
        # Start without the regions the tree has, whose numbers would repeat these
        shutil.rmtree(header.parent, ignore_errors=True)
        header.parent.mkdir()
        names = (
            "#define FLAG_SINNOH_MET_RIVAL ADMG_REGION_FLAG(2, 959)\n"
            "#define VAR_SINNOH_STORY ADMG_REGION_VAR(2, 127)\n"
            "#define TRAINER_SINNOH_RIVAL ADMG_REGION_TRAINER(2, 0)\n"
        )
        header.write_text(names, encoding="utf-8")
        self.generate_all()
        kanto_names = []
        if (ROOT / "data/maps" / KANTO_MAP).is_dir():
            name = names_in("include/constants/admg_trainer_ids.h", r"^#define (TRAINER_YOUNGSTER_\w+) ")[0]
            kanto_names = [(f"{name} ADMG_REGION_TRAINER(2, 1)", (f"{name}, a name Hoenn or Kanto has",))]
        for line, words in (
            ("FLAG_NEW ADMG_REGION_FLAG(2, 960)", ("FLAG_NEW with number 960", "is 959")),
            ("FLAG_NEW ADMG_REGION_DAILY_FLAG(2, 64)", ("FLAG_NEW with number 64", "is 63")),
            ("TRAINER_NEW ADMG_REGION_TRAINER(2, 511)", ("TRAINER_NEW with number 511", "is 510")),
            ("VAR_NEW ADMG_REGION_VAR(4, 0)", ("VAR_NEW in slot 4", "last slot is 3")),
            ("VAR_NEW ADMG_REGION_VAR(2, 127)", ("VAR_NEW with the number of VAR_SINNOH_STORY",)),
            ("VAR_NEW ADMG_REGION_VAR(2, 126 + 1)", ("VAR_NEW with the number of VAR_SINNOH_STORY",)),
            ("FLAG_NEW (ADMG_REGION_FLAG( 2 , 959 + 1))", ("FLAG_NEW with number 960",)),
            ("FLAG_NEW ADMG_REGION_FLAG(2, (959 + 1))", ("FLAG_NEW with number 960",)),
            ("FLAG_NEW ADMG_REGION_FLAG(2, 0) + 1", ("FLAG_NEW as", "can't read")),
            ("FLAG_NEW ADMG_REGION_FLAG(2, 0) + (1)", ("FLAG_NEW as", "can't read")),
            ("SINNOH_FLAG(n) ADMG_REGION_FLAG(2, n)", ("SINNOH_FLAG(n)", "can't read")),
            ("FLAG_BADGE01_GET ADMG_REGION_FLAG(2, 0)", ("FLAG_BADGE01_GET, a name Hoenn or Kanto has",)),
            (f"{TRAINER_NAMES[0]} ADMG_REGION_TRAINER(2, 1)", (f"{TRAINER_NAMES[0]}, a name Hoenn or Kanto has",)),
            *kanto_names,
        ):
            header.write_text(names + f"#define {line}\n", encoding="utf-8")
            self.assert_refused(STATE, *words)
        own_macro = "#define SLOT 2 // Sinnoh\n#define FLAG_NEW ADMG_REGION_FLAG(SLOT, 0)\n"
        header.write_text(names + own_macro, encoding="utf-8")
        self.generate_all()
        self.add_flags("#define FLAG_NEWER ADMG_REGION_FLAG(2, 1)")
        self.assert_refused(STATE, "flags.h defines FLAG_NEWER", "include/constants/regions")

    @needs_kanto
    def test_giving_a_kanto_flag_or_variable_a_value_is_refused(self):
        flags = self.tree / "include/constants/flags.h"
        original = flags.read_text(encoding="utf-8")
        for name in ("FLAG_HIDE_BULBASAUR_BALL", "FLAG_SYS_VS_SEEKER_CHARGING"):
            flags.write_text(original + f"\n#undef {name}\n# define {name} 0x20\n", encoding="utf-8")
            self.assert_refused(STATE, name)
        # Renaming an unused flag leaves the 0 that flags.h gives the first two names later
        for name in ("FLAG_HIDE_BULBASAUR_BALL", "FLAG_HIDE_UNION_ROOM_PLAYER_1", "FLAG_SPECIAL_FLAG_UNUSED_0x4002"):
            text = original.replace(f"#define {UNUSED_FLAG} ", f"#define {name} ")
            self.assertNotEqual(text, original, "flags.h has no unused flag to rename")
            flags.write_text(text, encoding="utf-8")
            self.assert_refused(STATE, "belongs to Kanto", name)
        flags.write_text(original, encoding="utf-8")
        variables = self.tree / "include/constants/vars.h"
        original = variables.read_text(encoding="utf-8")
        for value in ("0x40F0", "0"):
            variables.write_text(original + f"\n#define VAR_MAP_SCENE_VIRIDIAN_CITY_MART {value}\n", encoding="utf-8")
            self.assert_refused(STATE, "VAR_MAP_SCENE_VIRIDIAN_CITY_MART")

    @needs_kanto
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

    @unittest.skipUnless(MAPJSON.exists(), "mapjson isn't built")
    def test_a_map_left_out_of_the_build_keeps_its_place_in_the_group(self):
        self.edit_json(f"data/maps/{TOWN}/map.json", lambda data: data.update(region="REGION_KANTO"))
        shutil.copy2(ROOT / "src/data/heal_locations.json", self.tree / "src/data/heal_locations.json")
        maps = [f"data/maps/{name}/map.json" for name in grouped_maps()]
        command = [str(MAPJSON), "groups", "emerald", "--content-regions=selected", "--heal-output=heal.json"]
        command += ["--map-count-output=map_group_count.h", "data/maps/map_groups.json", *maps]
        subprocess.run([*command, "data/maps", "include/constants"], cwd=self.tree, check=True)
        groups = json.loads(self.text("data/maps/map_groups.json"))
        name = next(group for group in groups["group_order"] if TOWN in groups[group])
        table = self.text("data/maps/groups.inc").split(f"{name}::\n")[1].split("\n\n")[0].split()[1::2]
        self.assertEqual(len(table), len(groups[name]))
        self.assertEqual(table[groups[name].index(TOWN)], "NULL")

    def test_adding_and_removing_a_tileset(self):
        headers = self.tree / "src/data/tilesets/headers.h"
        text = headers.read_text(encoding="utf-8")
        removed = text.index(f"const struct Tileset {TILESET} ")
        end = text.index("};", removed) + 2
        text = text[:removed] + text[end:] + "\nconst struct Tileset gTileset_New =\n{\n};\n"
        headers.write_text(text, encoding="utf-8")
        self.generate_all()
        roots = self.text("src/data/admg_tileset_roots.h")
        self.assertIn("ADMG_RETAIN_DATA(gTileset_New);", roots)
        self.assertNotIn(f"ADMG_RETAIN_DATA({TILESET});", roots)

    def test_adding_renaming_and_removing_trainers_leaves_kanto_ids_alone(self):
        self.generate_all()
        before = self.text("include/constants/admg_trainer_ids.h")
        self.add_trainer(str(TRAINER_COUNT + 1))
        renamed, removed = TRAINER_NAMES[:2]
        self.edit_trainers(f"#define {renamed} ", "#define TRAINER_RENAMED ")
        self.edit_trainers(f"#define {removed} ", f"// #define {removed} ")
        self.generate_all()
        self.assertEqual(self.text("include/constants/admg_trainer_ids.h"), before)

    def test_a_trainer_past_the_count_is_refused_by_name(self):
        self.add_trainer(str(TRAINER_COUNT))
        self.assert_refused(TRAINERS, "TRAINER_NEW", f"raise it to {TRAINER_COUNT + 1}")

    @needs_kanto
    def test_a_trainer_with_a_kanto_name_is_refused_by_name(self):
        path = self.tree / "include/constants/opponents.h"
        original = path.read_text(encoding="utf-8")
        for value in ("1", "(1)", TRAINER_NAMES[0]):
            path.write_text(original + f"\n#define TRAINER_LEADER_BROCK {value}\n", encoding="utf-8")
            self.assert_refused(TRAINERS, "TRAINER_LEADER_BROCK")
        path.write_text(original + "\n// #define TRAINER_LEADER_BROCK 1\n", encoding="utf-8")
        self.generate_all()

    @needs_kanto
    def test_flags_shared_with_kanto_go_by_name(self):
        self.generate_all()
        ids = self.text("include/constants/admg_state_ids.h")
        self.assertIn("#define ADMG_KANTO_FLAG_SYS_B_DASH FLAG_SYS_B_DASH\n", ids)
        self.assertIn("#define ADMG_KANTO_VAR_DAYS_FRLG VAR_DAYS\n", ids)
        self.assertIn("#define VAR_DAYS_FRLG VAR_DAYS\n", self.text("include/constants/admg_frlg_var_aliases.h"))
        routes = self.text("src/data/admg_state_routes.h")
        shared = next(line for line in routes.splitlines() if "sADMG_SharedFlags" in line)
        self.assertIn(" FLAG_SYS_B_DASH,", shared)
        self.assertNotIn("0x", shared)

    def test_an_unused_flag_or_var_with_a_second_name_is_not_a_mods(self):
        for header, old, new, table in (
            ("flags.h", "FLAG_UNUSED_0x021", "FLAG_YOUR_ITEM", "sADMG_UnusedFlags"),
            ("vars.h", "VAR_UNUSED_0x404E", "VAR_YOUR_STORY", "sADMG_UnusedVars"),
        ):
            number = f"0x{int(old[-4:].lstrip('x'), 16):04X}"
            self.generate_all()
            before = next(line for line in self.text("src/data/admg_state_routes.h").splitlines() if table in line)
            self.assertIn(number, before)
            path = self.tree / "include/constants" / header
            path.write_text(path.read_text(encoding="utf-8") + f"\n#define {new} {old}\n", encoding="utf-8")
            self.generate_all()
            after = next(line for line in self.text("src/data/admg_state_routes.h").splitlines() if table in line)
            self.assertNotIn(number, after)

    def test_a_count_written_as_a_sum_is_accepted(self):
        self.add_trainer(f"{TRAINER_COUNT} + 1")
        self.generate_all()


if __name__ == "__main__":
    unittest.main()
