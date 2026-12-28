import io
import json
import math
import re
import sys

MAX_SLOTS = 64
CHANCE_TOTAL = 10000  # 100%, in hundredths
RODS = ["old_rod", "good_rod", "super_rod"]


class EncounterError(Exception):
    pass


def OwnChances(where, mon_type, mons):
    """The Pokémon and chances of a table that has its own, or None for a table with the standard ones."""
    if not any("chance" in mon or "rod" in mon for mon in mons):
        return None

    # Porymap fills short tables up with these
    mons = [mon for mon in mons if mon["species"] != "SPECIES_NONE" or "chance" in mon]
    if len(mons) > MAX_SLOTS:
        raise EncounterError(f"{where} has {len(mons)} Pokémon. A list holds at most {MAX_SLOTS}.")

    is_fishing = mon_type == "fishing_mons"
    chances = []
    for mon in mons:
        species = mon["species"]
        chance = mon.get("chance")
        if species == "SPECIES_NONE":
            raise EncounterError(f"{where}: SPECIES_NONE has a \"chance\". Give it a Pokémon, or take it out.")
        if chance is None:
            raise EncounterError(f"{where}: {species} has no \"chance\". When one Pokémon in a list has one, they all need one.")
        if isinstance(chance, bool) or not isinstance(chance, (int, float)) or not math.isfinite(chance):
            raise EncounterError(f"{where}: the chance of {species} is {json.dumps(chance)}, which isn't a number.")
        # Porymap saves 0.05 as 0.050000000000000003
        hundredths = round(chance * 100)
        if abs(chance * 100 - hundredths) > 1e-6:
            raise EncounterError(f"{where}: the chance of {species} is {chance}. Chances have at most two decimals.")
        if hundredths < 1:
            raise EncounterError(f"{where}: the chance of {species} is {chance}. The lowest is 0.01.")
        if is_fishing and mon.get("rod") not in RODS:
            raise EncounterError(f"{where}: {species} needs a \"rod\": \"old_rod\", \"good_rod\" or \"super_rod\".")
        if not is_fishing and "rod" in mon:
            raise EncounterError(f"{where}: {species} has a \"rod\", which only fishing_mons use.")
        chances.append(hundredths)

    slots = []
    for rod in RODS if is_fishing else [None]:
        part = [(mon, chance) for mon, chance in zip(mons, chances) if mon.get("rod") == rod]
        total = sum(chance for _, chance in part)
        if total != CHANCE_TOTAL:
            name = f"{where}, {rod}," if rod else where
            raise EncounterError(f"{name} has chances that add up to {total / 100:g}. They have to add up to 100.")
        # Common to rare, which is the order a Lure expects
        slots += sorted(part, key=lambda slot: -slot[1])
    return slots

class Config:
    def __init__(self, config_file_name, rtc_constants_file_name, encounters_json_data):
        self.times_of_day = None
        self.mon_types = None
        self.time_encounters = None
        self.disable_time_fallback = None
        self.time_fallback = None

        self.ParseTimeEnum(rtc_constants_file_name)
        if self.times_of_day == None:
            raise Exception(f"Failed to parse 'enum TimeOfDay' in '{rtc_constants_file_name}'")

        self.ParseMonTypes(encounters_json_data)
        if self.mon_types == None:
            raise Exception("No fields defined in 'wild_encounters.json'")

        with open(config_file_name, 'r') as config_file:
            lines = config_file.readlines()
            for line in lines:
                self.ParseTimeConfig(line)
        
        if self.time_encounters == None:
            raise Exception("OW_TIME_OF_DAY_ENCOUNTERS not defined.")
        if self.disable_time_fallback == None:
            raise Exception("OW_TIME_OF_DAY_DISABLE_FALLBACK not defined.")
        if self.time_fallback == None:
            raise Exception("OW_TIME_OF_DAY_FALLBACK not defined.")
    
    def ParseTimeEnum(self, rtc_constants_file_name):
        with open(rtc_constants_file_name, 'r') as rtc_constants_file:
            DEFAULT_TIME_PAT = re.compile(r"enum\s+TimeOfDay\s*\{(?P<rtc_val>[\s*\w+,\=\d*]+)\s*\}\s*\;")
            file = rtc_constants_file.read()

            m = DEFAULT_TIME_PAT.search(file)
            if m:
                txt = m.group('rtc_val')
                values = re.findall(r'TIME_\w+', txt)
                self.times_of_day = {}
                for value in values:
                    self.times_of_day[value] = value.title().replace("Time_", "").replace("_", "")

    def ParseMonTypes(self, encounters_json_data):
        for group in encounters_json_data["wild_encounter_groups"]:
            if "fields" in group:
                for field in group["fields"]:
                    field_type = field["type"]
                    if not self.mon_types:
                        self.mon_types = []
                    self.mon_types.append(field_type)

    def ParseTimeConfig(self, line):
        m = re.search(r'#define OW_TIME_OF_DAY_ENCOUNTERS\s+(\w+)', line)
        if m:
            self.time_encounters = m.group(1) == "TRUE"

        m = re.search(r'#define OW_TIME_OF_DAY_DISABLE_FALLBACK\s+(\w+)', line)
        if m:
            self.disable_time_fallback = m.group(1) == "TRUE"

        m = re.search(r'#define OW_TIME_OF_DAY_FALLBACK\s+(\w+)', line)
        if m:
            self.time_fallback = m.group(1)


class WildEncounterAssembler:
    def __init__(self, output_file, json_data, config):
        self.output_file = output_file
        self.json_data = json_data
        self.config = config
    
    def WriteLine(self, line="", indents = 0):
        self.output_file.write(4 * indents * " " + line + "\n")

    def WriteHeader(self):
        self.WriteLine("//")
        self.WriteLine("// DO NOT MODIFY THIS FILE! It is auto-generated by tools/wild_encounters/wild_encounters_to_header.py")
        self.WriteLine("//")
        self.WriteLine('#include "admg_retention.h"')
        self.output_file.write("\n\n")

    def WriteMacro(self, macro, value):
        self.output_file.write("#define " + macro + " " + value + "\n")

    def WriteMacros(self):
        wild_encounter_groups = self.json_data["wild_encounter_groups"]
        for wild_encounter_group in wild_encounter_groups:
            if "fields" in wild_encounter_group:
                fields = wild_encounter_group["fields"]
                for field in fields:
                    field_type = field["type"]
                    macro_base = "ENCOUNTER_CHANCE_" + field_type.upper()
                    previous_group = None
                    previous_macro = None
                    encounter_rates = field["encounter_rates"]

                    group_name_mapping = len(encounter_rates) * [""]
                    if "groups" in field:
                        groups = field["groups"]
                        for group_name, indices in groups.items():
                            for index in indices:
                                group_name_mapping[index] = "_" + group_name.upper()
                    
                    for idx, rate in enumerate(encounter_rates):
                        macro_name = macro_base + group_name_mapping[idx] + "_SLOT_" + str(idx)
                        macro_value = str(rate)
                        if previous_group == group_name_mapping[idx]:
                            macro_value = "(" + previous_macro + " + " + macro_value + ")"
                        elif idx > 0:
                            macro_total_name = macro_base + group_name_mapping[idx - 1] + "_TOTAL"
                            self.WriteMacro(macro_total_name, "(" + previous_macro + ")")
                        self.WriteMacro(macro_name, macro_value)
                        previous_group = group_name_mapping[idx]
                        previous_macro = macro_name
                        if idx == len(encounter_rates) - 1:
                            macro_total_name = macro_base + group_name_mapping[idx] + "_TOTAL"
                            self.WriteMacro(macro_total_name, "(" + previous_macro + ")")
                    macro_total_name = macro_base + group_name_mapping[-1] + "_TOTAL"
                    self.WriteLine()
    
    def WriteMonInfos(self, name, mons, encounter_rate, own_chances):
        info_name = name + "Info"
        if own_chances:
            mons = [mon for mon, _ in own_chances]
        self.WriteLine(f"const struct WildPokemon {name}[] =")
        self.WriteLine("{")
        for mon in mons:
            species = mon["species"]
            min_level = 2 if "min_level" not in mon else mon["min_level"]
            max_level = 100 if "max_level" not in mon else mon["max_level"]
            self.WriteLine(f"{{ {min_level}, {max_level}, {species} }},", 1)

        self.WriteLine("};")
        self.WriteLine()
        fields = f".encounterRate = {encounter_rate}, .wildPokemon = {name}"
        if own_chances:
            chances = ", ".join(str(chance) for _, chance in own_chances)
            self.WriteLine(f"const u16 {name}Chances[] = {{ {chances} }};")
            self.WriteLine()
            fields += f", .numSlots = {len(own_chances)}, .chances = {name}Chances"
        self.WriteLine(f"const struct WildPokemonInfo {info_name} = {{ {fields} }};")
        self.WriteLine(f"ADMG_RETAIN_DATA({info_name});")
        self.WriteLine()
    
    def WriteTerminator(self):
        self.WriteLine("{", 1)
        self.WriteLine(".mapId = MAP_UNDEFINED,", 2)
        self.WriteLine(".encounterTypes =", 2)
        self.WriteLine("{", 2)
        for time in self.config.times_of_day:
            if not self.config.time_encounters and time != self.config.time_fallback:
                continue
            self.WriteLine(f"[{time}] =", 3)
            self.WriteLine("{", 3)
            for mon_type in self.config.mon_types:
                member_name = mon_type.title().replace("_", "")
                member_name = member_name[0].lower() + member_name[1:] + "Info"
                self.WriteLine(f".{member_name} = NULL,", 4)
            self.WriteLine("},", 3)
        self.WriteLine("},", 2)
        self.WriteLine("},", 1)

    def VersionCondition(self, version):
        if version == "FIRERED":
            return "#if defined(EMERALD) || defined(FIRERED)"
        if version == "LEAFGREEN":
            return "#if defined(EMERALD) || defined(LEAFGREEN)"
        return "#ifdef EMERALD"

    def VersionNumber(self, version):
        if version == "FIRERED":
            return 1  # KANTO_VERSION_FIRERED + 1
        if version == "LEAFGREEN":
            return 2  # KANTO_VERSION_LEAFGREEN + 1
        return 0

    def WritePokemonHeaders(self, headers):
        label = headers["label"]
        header_versions = []
        self.WriteLine(f"const struct WildPokemonHeader {label}[] =")
        self.WriteLine("{")
        for shared_label in headers["data"]:
            self.WriteLine()
            map_data = headers["data"][shared_label]
            encounter_data = map_data
            map_group = map_data["mapGroup"]
            map_num = map_data["mapNum"]
            version = "EMERALD"
            if "FireRed" in shared_label:
                version = "FIRERED"
            elif "LeafGreen" in shared_label:
                version = "LEAFGREEN"

            self.WriteLine(self.VersionCondition(version))
            header_versions.append((self.VersionCondition(version), self.VersionNumber(version)))

            self.WriteLine("{", 1)
            self.WriteLine(f".mapId = MAP_ID({map_group}, {map_num}),", 2)
            self.WriteLine(".encounterTypes =", 2)
            self.WriteLine("{", 2)
            for time in self.config.times_of_day:
                # Without OW_TIME_OF_DAY_ENCOUNTERS, a region's own setting or a mod can still turn a map's lists on
                if not self.config.time_encounters and time != self.config.time_fallback and time not in encounter_data:
                    continue
                self.WriteLine(f"[{time}] =", 4)
                self.WriteLine("{", 4)
                for mon_type in self.config.mon_types:
                    member_name = mon_type.title().replace("_", "")
                    member_name = member_name[0].lower() + member_name[1:] + "Info"
                    value = "NULL"
                    if time in encounter_data and mon_type in encounter_data[time]:
                        value = encounter_data[time][mon_type]
                    if value != "NULL":
                        value = "&" + value
                    self.WriteLine(f".{member_name} = {value},", 5)

                self.WriteLine("},", 3)

            self.WriteLine("},", 2)
            self.WriteLine("},", 1)
            self.WriteLine(f"#endif")
        self.WriteTerminator()
        self.WriteLine("};")

        if label == "gWildMonHeaders":
            self.WriteLine()
            self.WriteLine("const u8 gWildMonHeaderVersions[] =")
            self.WriteLine("{")
            for condition, value in header_versions:
                self.WriteLine(condition)
                self.WriteLine(f"{value},", 1)
                self.WriteLine("#endif")
            self.WriteLine("0,", 1)
            self.WriteLine("};")
            self.WriteLine("ADMG_RETAIN_DATA(gWildMonHeaderVersions);")


    def WriteEncounters(self):
        wild_encounter_groups = self.json_data["wild_encounter_groups"]
        for wild_encounter_group in wild_encounter_groups:
            headers = {}
            headers["label"] = wild_encounter_group["label"]
            headers["data"] = {}
            for_maps = False
            map_num_counter = 1
            if "for_maps" in wild_encounter_group:
                for_maps = wild_encounter_group["for_maps"]
            encounters = wild_encounter_group["encounters"]

            for map_encounters in encounters:
                map_group = "0"
                map_num = str(map_num_counter)
                if for_maps:
                    map_name = map_encounters["map"]
                    map_group = f"MAP_GROUP({map_name})"
                    map_num = f"MAP_NUM({map_name})"
                map_num_counter += 1
                base_label = map_encounters["base_label"]
                shared_label = base_label
                time = self.config.time_fallback

                for time_ident in self.config.times_of_day:
                    if self.config.times_of_day[time_ident] in base_label:
                        time = time_ident
                        shared_label = shared_label.replace('_' + self.config.times_of_day[time_ident], '')

                if shared_label not in headers["data"]:
                    headers["data"][shared_label] = {}
                if time not in headers["data"][shared_label]:
                    headers["data"][shared_label][time] = {}
                headers["data"][shared_label]["mapGroup"] = map_group
                headers["data"][shared_label]["mapNum"] = map_num

                version = "EMERALD"
                if "FireRed" in shared_label:
                    version = "FIRERED"
                elif "LeafGreen" in shared_label:
                    version = "LEAFGREEN"
                # Dataset labels already distinguish regional variants. Retain each definition.
                for mon_type in self.config.mon_types:
                    if mon_type not in map_encounters:
                        headers["data"][shared_label][mon_type] = "NULL"
                        continue
                    
                    mons_entry = map_encounters[mon_type]
                    encounter_rate = mons_entry["encounter_rate"]
                    mons = mons_entry["mons"]

                    mon_array_name = base_label + "_" + mon_type.title().replace("_", "")
                    where = f"{map_encounters.get('map', base_label)} ({base_label}), {mon_type}"
                    self.WriteMonInfos(mon_array_name, mons, encounter_rate, OwnChances(where, mon_type, mons))
                    headers["data"][shared_label][time][mon_type] = mon_array_name + "Info"

            self.WritePokemonHeaders(headers)


def ConvertToHeaderFile(json_data):
    config = Config('include/config/overworld.h', 'include/constants/rtc.h', json_data)
    output = io.StringIO()
    assembler = WildEncounterAssembler(output, json_data, config)
    assembler.WriteHeader()
    assembler.WriteMacros()
    assembler.WriteEncounters()
    # Written last, so a mistake in the tables leaves no half-made file that looks up to date
    with open('src/data/wild_encounters.h', 'w') as output_file:
        output_file.write(output.getvalue())

def main():
    with open('src/data/wild_encounters.json', 'r') as json_file:
        json_data = json.load(json_file)
        try:
            ConvertToHeaderFile(json_data)
        except EncounterError as error:
            sys.exit(f"src/data/wild_encounters.json: {error}")


if __name__ == '__main__':
    main()
