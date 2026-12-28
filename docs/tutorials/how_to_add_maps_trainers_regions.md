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

A map's region comes from its place on the region map, called its map section. To add a town in Sinnoh:

1. Add a section at the end of `src/data/region_map/region_map_sections.json`:

   ```json
   {
     "id": "MAPSEC_TWINLEAF_TOWN",
     "name": "TWINLEAF TOWN",
     "region": "REGION_SINNOH"
   }
   ```

2. In the map's `map.json`, set `"region_map_section": "MAPSEC_TWINLEAF_TOWN"` and `"region": "REGION_SINNOH"`. In
   Porymap, `region` is a custom field.

`include/constants/regions.h` lists the regions. The game now knows the player is in Sinnoh there, for example when a
Pokémon evolves differently by region. The map's name shows as usual. The region map shows Hoenn until you
[give the region its own](#give-a-region-badges-a-pokédex-and-a-map).

Give a section in Hoenn or Kanto a region too, `"REGION_HOENN"` or `"REGION_KANTO"`. Sections with a region are numbered
apart from the game's own and from those that mods add, so a new one doesn't move the others. There's room for more than
12,000, and for only 43 more without a region. The build stops if you add too many. In Emerald's own style, the sign that
shows the map's name is always the wooden one for these sections.

## Give a region a story of its own

A region can have flags, variables and trainers of its own, as Kanto has. The player can then start that region over
without losing anything in the others. There's room for four regions beside Hoenn and Kanto. Johto and Alola have the
first two slots, 0 and 1. This example gives Sinnoh slot 2. The tests use slot 3 for a sample Paldea: before you use
either for a region, delete `test/region.c` and both `#if TESTING` parts of `src/data/admg_regions.h`.

1. Create the folder `include/constants/regions`, if it isn't there, and name the region's flags, variables and
   trainers in `sinnoh.h` inside it. Each kind counts from 0:

   ```c
   #ifndef GUARD_CONSTANTS_REGIONS_SINNOH_H
   #define GUARD_CONSTANTS_REGIONS_SINNOH_H

   #define FLAG_SINNOH_HIDE_RIVAL       ADMG_REGION_FLAG(2, 0)
   #define FLAG_SINNOH_BERRY_TODAY      ADMG_REGION_DAILY_FLAG(2, 0)
   #define FLAG_SINNOH_HIDDEN_POTION    ADMG_REGION_HIDDEN_ITEM_FLAG(2, 0)
   #define VAR_SINNOH_STORY             ADMG_REGION_VAR(2, 0)
   #define TRAINER_SINNOH_RIVAL         ADMG_REGION_TRAINER(2, 0)

   #define SINNOH_TRAINERS_COUNT        2 // One more than the region has

   #endif
   ```

2. Include that file at the end of `include/constants/admg_regions.h`:

   ```c
   #include "constants/regions/sinnoh.h"
   ```

3. Create the folder `src/data/region_trainers`, if it isn't there, and write the trainers' parties in `sinnoh.party`
   inside it, the same way as in `src/data/trainers.party`.
4. Write a script that sets the flags the story starts with, such as those that hide characters until later. Put it in a
   file that `data/event_scripts.s` includes:

   ```
   Sinnoh_EventScript_ResetFlags::
   	setflag FLAG_SINNOH_HIDE_RIVAL
   	end
   ```

5. Add the region to `src/data/admg_regions.h`, and leave what's there for the tests. `.plotItems` lists the items the
   story gives again, so that starting over takes the old ones away. List only items no other region's story gives,
   because the regions share the bag, and leave it out if there are none:

   ```c
   extern const u8 Sinnoh_EventScript_ResetFlags[];

   static const struct Trainer sSinnohTrainers[DIFFICULTY_COUNT][SINNOH_TRAINERS_COUNT] =
   {
   #include "region_trainers/sinnoh.h"
   };

   static const enum Item sSinnohPlotItems[] = {ITEM_SINNOH_PARCEL}; // An item you added

   const struct ADMG_RegionContent gADMG_Regions[ADMG_REGION_SLOTS] =
   {
       [2] =
       {
           .region = REGION_SINNOH,
           .resetScript = Sinnoh_EventScript_ResetFlags,
           .plotItems = sSinnohPlotItems,
           .plotItemsCount = ARRAY_COUNT(sSinnohPlotItems),
           ADMG_REGION_TRAINER_TABLE(sSinnohTrainers),
           .rivalName = COMPOUND_STRING("BARRY"),
       },
   };
   ```

   Leave out `.rivalName` if the player doesn't name a rival. With it, up to 7 letters, `special NameRegionRival` in a
   script opens the naming screen, and `{RIVAL}` in the region's text is the name the player chose. A trainer whose name
   is `{RIVAL}` has it in battle too. The screen shows Kanto's rival unless `.rivalIcon` and `.rivalIconPalette` give
   another, as Johto's do.

6. Add two functions that scripts can call. Put them in a `.c` file that includes `global.h` and `admg_region.h`:

   ```c
   void InitSinnoh(void)
   {
       ADMG_InitRegionalContent(REGION_SINNOH);
   }

   void RestartSinnoh(void)
   {
       ADMG_RestartRegionalContent(REGION_SINNOH);
   }
   ```

7. Call the first one in the script that sends the player to the region, before the warp:

   ```
   	callnative InitSinnoh
   ```

`InitSinnoh` runs your reset script the first time in each save and does nothing after that. `RestartSinnoh` starts the
region over: it clears everything in its slot and runs the reset script again. If the player is in the region, warp them
afterwards, because the map keeps the people and items it had. Call both from a script the player starts, such as a
sign's or a character's. A map script, such as `ON_TRANSITION`, would end early.

| Each region has | Room for |
|---|---|
| Flags (`ADMG_REGION_FLAG`) | 960 |
| Flags the game clears every day (`ADMG_REGION_DAILY_FLAG`) | 64 |
| Flags for hidden items (`ADMG_REGION_HIDDEN_ITEM_FLAG`) | 128 |
| Variables (`ADMG_REGION_VAR`) | 128 |
| Trainers (`ADMG_REGION_TRAINER`) | 511 |

The build stops and names a flag, variable or trainer that goes past the room, repeats a number, or has a name Hoenn or
Kanto uses. The regions share the party, bag, money, Day Care, clock and National Pokédex. A region's trainers don't ask
for rematches.

## Give a region badges, a Pokédex and a map

Add these to the region's row in `src/data/admg_regions.h`. Badges, Pokédex and map are each optional, and the region
uses Hoenn's for any you leave out. `src/data/admg_region_johto.h` has all of Johto's to copy from.

| Field | What it's for |
|---|---|
| `.name` | The region's name in capitals, for the PokéNav's menu, the Town Map, the Pokédex's search and the label beside its counts, and `{REGION}` in text. The label has room for 32 pixels: a longer name gets narrower letters, and what still doesn't fit is cut off |
| `.pcOwner` | Whose PC it is: `ADMG_PC_OWNER_SOMEONE`, `ADMG_PC_OWNER_LANETTE` or `ADMG_PC_OWNER_BILL`. Without it, it's SOMEONE'S PC |

**Badges.** Give the eight badges flags that follow each other, and set each one when its Gym Leader loses. Badges decide
which Pokémon obey, how hard Pokémon are to catch and how much money the player loses with their last Pokémon. Level and
EV caps, badge boosts and `ShopCriteriaByBadgeCount` follow them too, if your game uses those. Every region's badges
count together for all of these. If only your region's should count there, set `OW_BADGE_REGIONS` in
`include/config/overworld.h` to `BADGE_REGIONS_LOCAL`. The caps' last step still comes from Hoenn's `FLAG_IS_CHAMPION`.

Which moves work outside battle in the region depends on its own badges. Set `OW_REGION_HM_BADGES` in the same file if
Hoenn's should allow them too.

| Field | What it's for |
|---|---|
| `.badgeFlag` | The first badge's flag |
| `.fieldMoveBadges` | The badge from 1 to 8 that each move needs, by `enum FieldMove` |
| `.badgeGfx`, `.badgePalette` | The badges on the Trainer Card, laid out like `graphics/trainer_card/badges.png` |

In the region, the Trainer Card shows its badges in place of Hoenn's. If you bind `OW_FLAG_CLUSTER_TRAINER_CARD` to a
flag and set it, the card has a row for each region with badges, up to three, wherever the player is. The region they're
in always has one. With `OW_MENU_REGIONS` on `MENU_REGIONS_HOENN`, the card leaves your region's badges out.

Two functions in `src/admg_trainer_card.c` decide what the card shows. `ADMG_TrainerCardHomeRegion` says whose badges come
first: `ADMG_TRAINER_CARD_REGION_ADDED(slot)` for your region, with its slot in `gADMG_Regions`.
`ADMG_TrainerCardBadgeRegions` says which regions to show: `ADMG_TRAINER_CARD_BADGES(region)` for each, joined with `|`.
Give your badges the 16 colours of `graphics/trainer_card/badges.png` if mods let players choose a look, because a third row
has the first row's colours while they choose.

**Pokédex.** The player sees the region's list while they're there, once a script sets its flag.

| Field | What it's for |
|---|---|
| `.pokedexFlag` | The flag that says the player has this Pokédex |
| `.pokedexOrder`, `.pokedexCount` | The Pokémon in order, by National Pokédex number, and how many there are |

**Map.** The PokéNav, the Town Map, Fly and the Pokédex's area page all show it. Fill in the first two fields and the Fly
places together: without them the map has no places on it, or Fly has nowhere to go.

| Field | What it's for |
|---|---|
| `.regionMap` | The map's pictures, tilemaps and palettes, one set for the PokéNav and one for the Pokédex |
| `.regionMapSections` | The place on each square: 15 rows of 28 map sections, with `MAPSEC_NONE` where there's nothing |
| `.regionMapHeader`, `.regionMapOption` | The map's title, with FULL VIEW and ZOOM VIEW under it, and its button in the PokéNav's menu. Copy the layout of `hoenn_map.png` in `graphics/pokenav/left_headers` and `graphics/pokenav/options` |
| `.flyPlaces`, `.flyPlacesCount` | Each place Fly can reach: its map section, the flag set on a first visit and its heal location |

Give each map section in `region_map_sections.json` its `x`, `y`, `width` and `height` in squares, counted from 0 at the
map's top left, so they match `.regionMapSections`. The player's icon and the Pokédex's area marks use them.

## Give a region music, day and night Pokémon and berry trees

These go in the region's row too, and each is optional.

**Battle music.** `.songs` is a list by `enum ADMG_RegionSong`: the battles with wild Pokémon, trainers, Gym Leaders
(`TRAINER_CLASS_LEADER`), rivals (`TRAINER_CLASS_RIVAL`) and a villain team (Team Aqua's, Team Magma's and Team Rocket's
classes), and the fanfares after beating wild Pokémon, trainers and Gym Leaders. Rivals and the team have the trainers'
fanfare. A song you leave out is Hoenn's, except that Team Rocket's battles without one have the region's trainers'
song.

**Wild Pokémon by time of day.** With `.hasTimeEncounters = TRUE`, the region's wild Pokémon change with the time even
when `OW_TIME_OF_DAY_ENCOUNTERS` is off for the rest of the game. End the names of a map's lists in
`wild_encounters.json` with `_Morning`, `_Day`, `_Evening` or `_Night`, as
[Time-Based Encounters Tutorial](how_to_time_of_day_encounters.md) shows. `_Morning` is also the list for any time
that has none of its own, so `_Morning` and `_Night` are enough for a map with a day and a night list. The Pokédex's
area page then shows a Pokémon wherever it lives, whatever the time. With `OW_TIME_OF_DAY_ENCOUNTERS` on, it shows one
time of day at a time. To have the region follow `OW_TIME_OF_DAY_ENCOUNTERS`, so that both are on or off together, set
`OW_REGION_TIME_ENCOUNTERS` to `REGION_TIME_ENCOUNTERS_FOLLOW`.

**Berry trees.** Give the region its own numbers, from 90 to 127 and clear of Johto's in
`include/constants/regions/johto.h`, and put the first and how many in `.firstBerryTree` and `.berryTreesCount`. Plant
them in the region's reset script with `setberrytree`. Starting Hoenn's story over then leaves them alone.

**Legendary battles.** `.getLegendarySong` is a function that gets a species and returns the song for a battle that
`BattleSetup_StartLegendaryBattle` starts in the region, or 0 for the game's own. It's asked only about Pokémon without
music of their own in that function, so not about Groudon, Kyogre, Rayquaza, Deoxys or Mew. Declare it above your region's
row, such as `u32 GetSinnohLegendarySong(enum Species species);`. Johto's `GetJohtoLegendarySong` gives Ho-Oh, Lugia and
Celebi theirs.

**Music the story changes.** `.getStorySong` is a function that gets a map and returns the song it should have right now,
or 0 for the map's own. Johto's plays Team Rocket's song in Goldenrod City while they hold the Radio Tower.

## Give a region roaming Pokémon

Two Pokémon can roam each region at once. They move from map to map, and the player meets them in the grass.

1. List the maps they visit in `.roamerRoutes` and the number of rows in `.roamerRoutesCount`. Each row starts with a map
   and then has the ones the Pokémon can go to from there. Every map in a row needs a row of its own, and each row needs
   at least three maps. `sJohtoRoamerRoutes` in `src/data/admg_region_johto.h` is a whole example.
2. When the story lets one loose, call `ADMG_AddRegionRoamer(REGION_SINNOH, SPECIES_CRESSELIA, 50)`. It returns `FALSE`
   if two are already roaming there. `ReleaseJohtoBeasts` in `src/region_johto.c` does it from a script.

They stay in the save file, and `ADMG_RemoveRegionRoamers` takes them away.

## Give a region an ending

When the player beats the region's Champion, the script special `GameClear` saves their team in the Hall of Fame and
rolls the credits. The regions share the Hall of Fame. Without these fields, the region has Hoenn's ending.
With `OW_REGION_CREDITS` set to `REGION_CREDITS_EMERALD`, every added region has Emerald's credits.

| Field | What it's for |
|---|---|
| `.gameClearFlag` | The flag set when the player becomes Champion |
| `.homeHealLocation` | The heal location where the player continues afterwards |
| `.creditsPages`, `.creditsPagesCount` | The credits, five lines to a page and at least nine pages. `src/data/credits_johto.h` is a whole example |

`.songs` has the ending's three songs too: `ADMG_REGION_SONG_HALL_OF_FAME`, `ADMG_REGION_SONG_CREDITS` and
`ADMG_REGION_SONG_THE_END`.

## Give a region a fossil lab

Rustboro City's lab works on one fossil at a time, and starting Hoenn over clears it. Give your region's lab two region
variables of its own, one for the stage and one for the Pokémon. Players can then have a fossil in each lab at once.
`data/maps/RuinsOfAlph_Lab_hns/scripts.inc` is a whole example. Its menu lists only the fossils the player has.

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

You can also keep the old name and define yours with the same number. Starting Hoenn over then clears the flag with
Hoenn's. It leaves a flag with only its `FLAG_UNUSED_0x` name alone, because a mod may use it. So give every flag you
use its own name, not only the first and last of a range. Don't start the name of a count with `FLAG_`, because its
value would be taken for a flag's number. The same goes for variables and `VAR_`.

If you need more, add them after the daily flags and raise the count to match:

```c
#define FLAG_MET_YOUR_RIVAL (DAILY_FLAGS_END + 1)

#define FLAGS_COUNT (DAILY_FLAGS_END + 2)
```

Flags can go up to `0x19FF`. The hidden items of added regions start at `0x1A00`.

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
only at the end of a list, and don't remove or reorder the others. Give each new map section a `"region"`.

It keeps the graphics of every character on the player's map by number as well. In `include/constants/event_objects.h`, add
new ones right before `NUM_OBJ_EVENT_GFX`.

## If the build stops

| The error says | What to do |
|---|---|
| `Cannot open file data/maps//` or `lists maps that have no map.json` | Fix the name in `map_groups.json`, or add the map |
| `its name must be` | Make `name` in `map.json` match the folder |
| `redeclaration of enumerator 'MAP_`, or `MAP_` ... `is already defined` | Give the copied map an `id` of its own |
| Another `symbol` ... `is already defined` | Rename the labels in the copied `scripts.inc`, or remove its second include |
| `has a region that include/constants/regions.h doesn't list` | Check the spelling of the region |
| `has more map sections without a region than fit` | Give the ones you added a `"region"` |
| `has more map sections with a region than fit` | Remove some map sections |
| `objectGraphicsReachDynamicGraphics` | Move the graphics you added to right before `NUM_OBJ_EVENT_GFX` |
| `trainers past TRAINERS_COUNT_EMERALD` | Raise the count to the number it gives |
| `more trainers than MAX_TRAINERS_COUNT_EMERALD` | Raise that number |
| `the names of Kanto trainers` | Rename your trainer |
| `gives a value to a name that belongs to Kanto` | Give your flag or variable another name |
| `which is 0 in flags.h` | Give the flag a number |
| `flags from FLAGS_COUNT` | Raise `FLAGS_COUNT` past the flag it names, which has to be below `0x1A00` |
| `the last ADMG_REGION_` or `the last slot is` | Use a number the region has room for |
| `with the number of` | Two names of a region have the same number. Change one |
| `move it to its region's header` | Define the name in the region's file in `include/constants/regions` |
| `which this check can't read` | Write the define the way it shows |
| `array index in initializer exceeds array bounds`, in a `.party` file | Raise the region's trainers count |
| `a name Hoenn or Kanto has` | Give the region's flag, variable or trainer another name |
| `the flags in flags.h run into` | You have more flags than fit. Remove some |
| `Hidden Item flag` ... `is too small` | Use a flag from `0x1F4` up |
