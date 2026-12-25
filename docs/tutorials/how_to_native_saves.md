# How to add your own data to the native save

A hack built on this fork already has a native save: ADMG-101 keeps it instead of the cartridge, and when a player
installs your next version, their progress is copied to it. This page shows how to save your own data with it.

**Working on another game?**
[Give your game a native save](https://github.com/ADMG-101/romhacking-guide/blob/main/src/saves/native-save.md)
is the guide for any decompiled game. It also explains how a native save works.

## Add your own data

The game already saves `SaveBlock1`, `SaveBlock2` and `SaveBlock3`, so a field you add to one of them is saved too. But
if you add it anywhere except at the end, every field after it moves, and your players' older saves load wrong. Keep
your data in a part of its own instead, where that can't happen to the game's. A part is a piece of memory with a number,
which ADMG-101 saves and loads. Some other changes to the game move its saved data too: see
[Leave the game's own data in place](#leave-the-games-own-data-in-place).

`GetSaveSlotRegions` in `src/save.c` lists the parts, for saving and for loading. These steps add one to it. Say your
hack counts trophies:

1. Give your part a number, at the end of `enum ADMG_SaveSection` in `include/admg_native_save.h`. Use 64, the highest
   there is. If you need another part later, use 63, then 62. This fork counts up from 1, so the two won't meet.

   ```c
       ADMG_SAVE_SECTION_SAFARI = 19,                  // gADMG_SafariState, with no Safari in it unless saving there is on
       SAVE_SECTION_MY_HACK = 64,                      // gMyHack
   };
   ```

2. In the same file, make room for one more part. Find `ADMG_SAVE_MAX_REGIONS` and add 1 to its number, 10 here:

   ```c
   #define ADMG_SAVE_MAX_REGIONS (11 + ADMG_SAVE_REGIONAL_REGIONS)
   ```

3. Create `include/my_hack.h` with a struct for your data. Start it with a version number, which is 1 for now.
   [Change your save later](#change-your-save-later) shows what it's for.

   ```c
   #ifndef GUARD_MY_HACK_H
   #define GUARD_MY_HACK_H

   #define MY_HACK_VERSION 1

   struct MyHack
   {
       u8 version;
       u8 padding[3];
       u32 trophies;
   };

   extern struct MyHack gMyHack;

   void ResetMyHack(void);

   #endif // GUARD_MY_HACK_H
   ```

4. Create `src/my_hack.c`. `NATIVE_DATA` puts the variable in memory that ADMG-101 adds to the console's, so it doesn't
   use up any of the game's. `global.h` defines `NATIVE_DATA`, and the build finds the new file by itself.

   ```c
   #include "global.h"
   #include "my_hack.h"

   NATIVE_DATA struct MyHack gMyHack = {0};

   void ResetMyHack(void)
   {
       gMyHack = (struct MyHack){.version = MY_HACK_VERSION};
   }
   ```

5. In `src/save.c`, include `my_hack.h` and add your part just before `GetSaveSlotRegions` returns:

   ```c
       count += ADMG_GetRegionalSaveRegions(&regions[count]);
       regions[count++] = (struct ADMG_SaveRegion){SAVE_SECTION_MY_HACK, &gMyHack, sizeof(gMyHack)};
       return count;
   ```

6. In `src/new_game.c`, include `my_hack.h` and call `ResetMyHack();` in `NewGameInitData`, after
   `ADMG_ClearExtendedStores();`. Without it, a new game would start with the last player's trophies.

That's all. The game now saves and loads `gMyHack` with everything else. A save from before you added it still loads, and
all of `gMyHack` is zero then.

## Give your hack an ID and a version

This is how ADMG-101 knows that two ROMs are versions of one hack. Do it before your first release. Copy
`tools/admg101/admg-meta.example.txt` to the repository's root as `admg-meta.txt`, fill it in, and delete the lines you
don't need, such as the second author and language. The build puts it in the ROM:

```
title=Cinder Hollow
version=1.0
language=en
author=Sam Example
id=sam-example.cinder-hollow
```

- **Never change the ID.** Your players' saves are kept under it.
- **Raise the version in every release.** If you release 1.0 twice, players of the first don't get their save in the
  second. The version needs a number in it, and 1.10 is higher than 1.9.

When a player adds 1.1, ADMG-101 copies their newest save from 1.0 or any other lower version to it. That happens once:
from then on each version has its own save. They get the copy even if they've removed the older version from
their library, as long as they have a save from it on the same PC.

## Change your save later

**To add something,** put a new field at the end of your struct. A save from an older version has zeros there.

**To change what a field means,** raise your version number and convert the old value after loading. Say version 2
counts trophies in points, 10 for each:

```c
#define MY_HACK_VERSION 2

void UpdateMyHack(void)
{
    if (gMyHack.version < 2)
        gMyHack.trophies *= 10;
    gMyHack.version = MY_HACK_VERSION;
}
```

Declare it in `my_hack.h`, then call it in `LoadGameSave` in `src/save.c`, in the `SAVE_NORMAL` case, after
`ADMG_LoadSafari`:

```c
        status = ADMG_LoadSafari(status);
        if (status == SAVE_STATUS_OK)
            UpdateMyHack();
```

The converted value is saved the next time the player saves.

**To remove something,** stop using the field but leave it in the struct.

Never move a field, make the struct smaller, or give a number to a different part. ADMG-101 doesn't know what your bytes
mean, so it can't tell that a field moved. It refuses to load a part that got smaller.

### Leave the game's own data in place

Changes to the game can break older saves too, because ADMG-101 keeps the game's parts as bytes, like yours. After your
first release:

- **Don't change the settings that put fields in a save block or take them out.** They're the `FREE_...` settings in
  `include/config/save.h`, and `OW_USE_FAKE_RTC`, `FNPC_ENABLE_NPC_FOLLOWERS`, `OW_SHOW_ITEM_DESCRIPTIONS` and
  `USE_DEXNAV_SEARCH_LEVELS`.
- **Don't change how much the bag, the PC or the boxes hold.** Everything saved after them moves.
- **Don't renumber items, species, moves, flags, variables, trainers or maps.** The save has only their numbers, so an item
  put in the middle of the list turns every later one into another item. Add new ones at the end, or use a number that
  nothing uses.
- **Watch the room for Pokédex numbers and trainers.** The save has a bit for each. A few more fit, but when
  `NUM_DEX_FLAG_BYTES` or `MAX_TRAINERS_COUNT` has to go up, what comes after them moves. If you expect to add many, make
  the room before your first release.

You can have the build stop when a block changes size. Put these at the end of `src/my_hack.c`, and include
`pokemon_storage_system.h` there. The numbers are this fork's now, for Emerald:

```c
STATIC_ASSERT(sizeof(struct SaveBlock1) == 19476, SaveBlock1ChangedSize);
STATIC_ASSERT(sizeof(struct SaveBlock2) == 4664, SaveBlock2ChangedSize);
STATIC_ASSERT(sizeof(struct SaveBlock3) == 4, SaveBlock3ChangedSize);
STATIC_ASSERT(sizeof(struct PokemonStorage) == 59760, PokemonStorageChangedSize);
```

If your hack changed the blocks before its first release, use its own numbers. Build it without these four lines, and this
prints them:

```console
arm-none-eabi-nm -S --radix=d pokeemerald.elf | grep -E 'gSaveblock[123]$|gPokemonStorage$'
```

The second number on each line is the size. Take 128 off it, except for `gSaveblock3`. The game keeps that much spare
room after the others.

If the build stops after your first release, find what changed in that block and put it back. The check
can't see that something was renumbered, or that fields moved inside a block that stayed the same size.

Merging a newer version of this fork can change the save blocks too. After a merge, load a save from your last release,
as in [Test it](#test-it). If it doesn't load right, don't release that build.

If a save block got smaller, the game tells the player that the save file has been erased. Their older version still has
the save, but if they start a new game in the new one and save, that replaces the copy there. If data only moved, the
save loads without an error and what's in it is wrong.

## Test it

Before a release, play these with your own build:

1. Save, close the game, start it again and load.
2. If you've released a version before, save in that one, add the new one, and load. Check both the old progress and the
   new data.
3. Start a new game over an old one. Nothing of yours should be left from before.
4. Erase the save with the game's own command, close the game, and start again.

If something doesn't come back, the game's log shows what was saved and loaded.
[The guide](https://github.com/ADMG-101/romhacking-guide/blob/main/src/saves/native-save.md#test-it) says where the log is
and how to read it. Your part 64 is `game/extended-64` there.

## Release it

Release a patch, never a ROM or an `.admgrom`. `tools/admg101/make_bps.sh` makes a BPS patch from a retail ROM and
checks that it gives your build exactly. First put the SHA-1 of the ROM you built (`sha1sum pokeemerald.admgrom`) in
`tools/admg101/rom-sha1.txt`. Players add their own ROM and the patch to ADMG-101.
