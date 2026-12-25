# How to add maps, trainers, flags and regions

Add your own places, trainers and story flags to the game, or put your maps in a region of their own, such as Johto.
FireRed's Kanto stays in the game beside them. Build with the command in
[Building for ADMG-101](../../tools/admg101/BUILDING.md#build).

## Add a map

Make the map in [Porymap](https://github.com/huderlem/porymap). It writes the map, its layout and its scripts file, and
adds them to the game for you.

If you copy a map's folder by hand instead:

1. Change `id` and `name` in the new `map.json`. The name has to match the folder.
2. Give the labels in its `scripts.inc` names of their own, starting with the map's name.
3. Rename each `local_id` and `warp_id` in `map.json`, and where `scripts.inc` uses them. If two maps use the same
   one, a script can move the wrong character.
4. Add the map's name at the end of a group in `data/maps/map_groups.json`. A map in no group isn't in the game.
5. Include its `scripts.inc` in `data/event_scripts.s`.

You can edit, move and delete existing maps, layouts and tilesets too. See
[How to delete vanilla maps](how_to_delete_vanilla_maps.md).

## Put a map in another region

A map's region comes from its place on the region map, called its map section. To add a town in Johto:

1. Add a section at the end of `src/data/region_map/region_map_sections.json`:

   ```json
   {
     "id": "MAPSEC_NEW_BARK_TOWN",
     "name": "NEW BARK TOWN",
     "region": "REGION_JOHTO"
   }
   ```

2. In the map's `map.json`, set `"region_map_section": "MAPSEC_NEW_BARK_TOWN"` and `"region": "REGION_JOHTO"`. In
   Porymap, `region` is a custom field.

`include/constants/regions.h` lists the regions. The game now knows the player is in Johto there, for example when a
Pokémon evolves differently by region. The map's name shows as usual. The region map still shows Hoenn, because this
fork has no art for other regions.

There's room for about 800 more sections. The build stops if you add too many.

## Add a trainer

1. In `include/constants/opponents.h`, define the trainer with the next number and raise the count:

   ```c
   #define TRAINER_YOUR_RIVAL                  855

   #define TRAINERS_COUNT_EMERALD     856
   ```

2. Add the party to `src/data/trainers.party`, under `=== TRAINER_YOUR_RIVAL ===`.
3. Start the battle from a script, such as `trainerbattle_single TRAINER_YOUR_RIVAL, IntroText, DefeatText`.

There's room for 9 more trainers. For more, raise `MAX_TRAINERS_COUNT_EMERALD`, to 1022 at most. Don't use the name of a
Kanto trainer: the build stops and names it.

## Add a flag

Take an unused flag first. In `include/constants/flags.h`, rename a flag called `FLAG_UNUSED_0x` that comes before
`FLAG_UNUSED_0x91F`. Leave that one alone. The unused flags after it are daily flags, which the game clears every
day. A hidden item needs a flag from `0x1F4` up.

If you need more, add them after the daily flags and raise the count to match:

```c
#define FLAG_MET_YOUR_RIVAL (DAILY_FLAGS_END + 1)

#define FLAGS_COUNT (DAILY_FLAGS_END + 2)
```

Flags can go up to `0x1BFF`. Kanto's own start at `0x1C00`.

Give your flag a name that isn't in `flags.h` or `include/constants/flags_frlg.h` yet. If only Kanto has the name, the
build stops and tells you which flag it is.

You can use your flags in Kanto's maps too. In a Kanto map, a name that both regions have, such as `FLAG_BADGE01_GET`,
means Kanto's flag.

If a player starts Hoenn over, your flags and variables are cleared with Hoenn's, whichever region's maps use them. If
the player starts Kanto over, yours stay as they are.

## Before you release

Raising `FLAGS_COUNT` or `MAX_TRAINERS_COUNT_EMERALD` changes where the save keeps things, so a save made before the
change can load with the wrong flags and variables. Decide how much room you need before players start.

A save also keeps maps, layouts and map sections by their place in their lists. Once players have saves, add new ones
only at the end of a list, and don't remove or reorder the others.

## If the build stops

| The error says | What to do |
|---|---|
| `Cannot open file data/maps//` or `lists maps that have no map.json` | Fix the name in `map_groups.json`, or add the map |
| `its name must be` | Make `name` in `map.json` match the folder |
| `redeclaration of enumerator 'MAP_`, or `MAP_` ... `is already defined` | Give the copied map an `id` of its own |
| Another `symbol` ... `is already defined` | Rename the labels in the copied `scripts.inc`, or remove its second include |
| `has a region that include/constants/regions.h doesn't list` | Check the spelling of the region |
| `has more map sections than fit` | Remove some map sections |
| `trainers past TRAINERS_COUNT_EMERALD` | Raise the count to the number it gives |
| `more trainers than MAX_TRAINERS_COUNT_EMERALD` | Raise that number |
| `the names of Kanto trainers` | Rename your trainer |
| `gives a value to a name that belongs to Kanto` | Give your flag or variable another name |
| `which is 0 in flags.h` | Give the flag a number |
| `flags from FLAGS_COUNT` | Raise `FLAGS_COUNT` past the flag it names, which has to be below `0x1C00` |
| `the flags in flags.h run into` | You have more flags than fit. Remove some |
| `Hidden Item flag` ... `is too small` | Use a flag from `0x1F4` up |
