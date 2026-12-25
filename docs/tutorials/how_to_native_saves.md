# How to give a hack a native save

Normally a GBA game saves to a chip on the cartridge. The chip holds 128 KiB at most, and the save belongs to one ROM:
when you release a new version of your hack, players start over or have to move the save themselves.

On ADMG-101 a game can hand its save to ADMG-101 instead. That's a native save. It has room for whatever your hack adds,
ADMG-101 keeps a backup of every save, and when a player installs your next version, their progress is copied to it.

**Don't use one if your hack also has to run in an emulator or on a console.** Nothing takes the save there, so the
player's progress is gone when they close the game. ADMG-101 also runs hacks that save to the cartridge, but that kind
of save isn't copied to your next version.

- **Your hack is built on this fork?** It already has a native save. Start at
  [Emerald Expansion: add your own data](#emerald-expansion-add-your-own-data) and stop after [Release it](#release-it).
- **You have another decompiled game?** Read [How it works](#how-it-works), then start at [Set up the
  build](#another-decompiled-game-set-up-the-build). We did it for two games, with links to our commits:
  [Metroid: Zero Mission](https://github.com/WeAreAllYokoi/mzm) saves everything in one file, and [Fire Emblem: The
  Sacred Stones](https://github.com/WeAreAllYokoi/fireemblem8u) saves from many places and can't have anything in its
  ROM moved.

## How it works

The game has three functions that ADMG-101 replaces with its own when the game starts. It finds them by name.

```c
u8 ADMG_NativeSaveWrite(const struct ADMG_SaveRegion *regions, u32 count, u32 mode);
u8 ADMG_NativeSaveRead(const struct ADMG_SaveRegion *regions, u32 count);
void ADMG_NativeSaveErase(void);
```

A save is made of parts. For each part you give ADMG-101 its number, where it is in memory and its size:

```c
struct ADMG_SaveRegion
{
    u32 section; // The part's number
    void *data;
    u32 size;
};
```

`ADMG_NativeSaveWrite` takes a list of parts and saves them in one step, so the save has all of them or none. With
`mode` 0, parts you didn't list stay as they were saved before. `ADMG_NativeSaveRead` fills the listed parts from the
save.

Both return a status:

| Status | Meaning | What to do |
|---|---|---|
| 1, OK | It worked | |
| 0, empty | None of these parts was ever saved | Start with your defaults |
| 2, corrupt | There's a save, but these parts can't be read from it | Don't treat it as empty, and don't save over it |
| 0xFF, error | The save couldn't be written | Keep the data and try again |

If a read returns anything but OK, your variables are as they were before the call.

## Emerald Expansion: add your own data

The game already saves `SaveBlock1`, `SaveBlock2` and `SaveBlock3`, so a field you add to one of them is saved too. But
if you add it anywhere except at the end, every field after it moves, and your players' older saves load wrong. Keep
your data in a part of its own instead, where that can't happen to the game's. Some other changes to the game move its
saved data too: see [Leave the game's own data in place](#leave-the-games-own-data-in-place).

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

This is for hacks built on this fork. Changes to the game can break older saves too, because ADMG-101 keeps the game's
parts as bytes, like yours. After your first release:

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

If something doesn't come back, look in the game's log: the newest `host-` file in
`%LOCALAPPDATA%\ADMG101\games\<game>\logs`. A hack's `<game>` folder is `rom-` and the first 16 characters of its ROM's
SHA-1. The log has a line for every save, with a code for each part that changes whenever the part's contents do:

```
Native save committed: generation 9, game/extended-12 af671acded27a809, game/extended-19 67abdd721024f0ff.
```

Here `game/extended-19` is part 19, so your part 64 is `game/extended-64`. When you load, the lines with `Native save
read` have the same codes if everything came back. A part that you made longer since it was saved has a new code.

## Release it

Release a patch, never a ROM or an `.admgrom`. `tools/admg101/make_bps.sh` makes a BPS patch from a retail ROM and
checks that it gives your build exactly. First put the SHA-1 of the ROM you built (`sha1sum pokeemerald.admgrom`) in
`tools/admg101/rom-sha1.txt`. Players add their own ROM and the patch to ADMG-101.

## Another decompiled game: set up the build

From here on it's about games that aren't based on this fork. Both of ours start with the same four steps, and their
original build still works as before. Step 1 has its own commits. Steps 2 to 4 are in the commits that replaced the save
([Zero Mission](https://github.com/WeAreAllYokoi/mzm/commit/3bf80e4ea02b6c40efccbff26fba9a676acb02d2),
[Fire Emblem](https://github.com/WeAreAllYokoi/fireemblem8u/commit/c8ef9258f8109a3ad5b0852b821036249adbf882)).

**1. Copy the two tools** from this fork, `tools/admgsym` and `tools/admgext`. `admgsym` writes the symbol table, which
ADMG-101 prepares the game from. `admgext` writes the `.admgrom`.
([Zero Mission](https://github.com/WeAreAllYokoi/mzm/commit/6b9d76119eef0950d790383133d97d81d62b715b),
[Fire Emblem](https://github.com/WeAreAllYokoi/fireemblem8u/commit/eb5ab27be44f98defe22c3418d7092a11daa3f97))

**2. Add the three functions** in a file of their own, so the compiler can't copy them into the code that calls them.
ADMG-101 would have nothing to replace then. Without ADMG-101 they save nothing:

```c
u8 ADMG_NativeSaveWrite(const struct ADMG_SaveRegion* regions, u32 count, u32 mode)
{
    return ADMG_SAVE_STATUS_ERROR;
}

u8 ADMG_NativeSaveRead(const struct ADMG_SaveRegion* regions, u32 count)
{
    return ADMG_SAVE_STATUS_EMPTY;
}

void ADMG_NativeSaveErase(void)
{
}
```

The [header](https://github.com/WeAreAllYokoi/mzm/blob/build-1/include/admg_native_save.h) has the struct, the statuses
and the number of each part. Number yours from 8 to 64. ADMG-101 treats 1 to 7 as a Pokémon game's save blocks.

**3. Add two sections to the linker script.** One is the extra memory, which ADMG-101 finds by the two symbols. The
other is the extended ROM, which every `.admgrom` has. Put any one of your constants in it, because `admgext` stops when
it's empty. The forks use the list of their save's parts.

```
.native (NOLOAD) : ALIGN(16)
{
    __native_start = .;
    *(.native_bss);
    . = ALIGN(16);
    __native_end = .;
} > native

.romx : ALIGN(4)
{
    *(.romx);
} > romx
```

They go in two memory regions, which you add under `MEMORY`:

```
native (rw) : ORIGIN = 0x10000000, LENGTH = 768M
romx   (r)  : ORIGIN = 0x40000000, LENGTH = 256M
```

To put something in one of them, mark it with one of these:

```c
#define NATIVE_DATA __attribute__((section(".native_bss")))
#define EXTENDED_DATA __attribute__((section(".romx")))
```

A `NATIVE_DATA` variable is zero when the game starts, even if you give it another value where you define it.
`EXTENDED_DATA` is for constants, so they have to be `const`.

**4. Add a target that builds it:** link the ELF, copy the cartridge out of it without `.romx`, then run both tools.

```console
arm-none-eabi-objcopy -O binary --gap-fill 0xff -R .romx game.elf game.gba
tools/admgext/admgext game.elf game.gba game.admgrom
tools/admgsym/admgsym embed --meta admg-meta.txt game.elf game.admgrom
```

If the game's own build runs `gbafix`, run it on the cartridge before `admgext`. The whole target is in
[Zero Mission's `admg.mk`](https://github.com/WeAreAllYokoi/mzm/blob/build-1/admg/admg.mk) and
[Fire Emblem's](https://github.com/WeAreAllYokoi/fireemblem8u/blob/build-1/admg/admg.mk).

## Metroid: Zero Mission: replace one file

Look for the code that writes to the save chip. In Zero Mission nearly all of it is in `src/sram_misc.c`. The game keeps a
copy of the whole chip in RAM, changes the copy, then asks for one part of it to be written. The rest is a test of the
chip when the game starts, in `src/save_file.c`. It saves nothing of the player's, so we left it as it is.

So the ADMG-101 build leaves `src/sram_misc.c` out and links
[one of its own](https://github.com/WeAreAllYokoi/mzm/blob/build-1/admg/sram_misc.c) with the same functions
([the commit](https://github.com/WeAreAllYokoi/mzm/commit/3bf80e4ea02b6c40efccbff26fba9a676acb02d2)). The rest of the game
doesn't know the difference.

- **Each part the game writes became one of ours:** the options, each file, the language, the time attack records and so
  on.
- **The game's second copies aren't saved.** It keeps two of most parts in case one is damaged. ADMG-101 has backups, so
  the second copy is filled in when the save is loaded.
- **A part that hasn't changed isn't written.** The game writes its empty files at every start, and ADMG-101 would keep
  a backup each time.

**Version 2 adds a new part.** The difficulty menu now starts on the player's last choice, which is saved as part 19
([the commit](https://github.com/WeAreAllYokoi/mzm/commit/521f8fca2e13ca9a00b78d4b0c14dc8a96eaaf93)). A save from version 1
has no part 19, so the read says it's empty and the menu starts on Normal, as it always did.

[Everything the fork changes](https://github.com/metroidret/mzm/compare/main...WeAreAllYokoi:mzm:admg-101) ·
[What version 2 changes](https://github.com/WeAreAllYokoi/mzm/compare/build-1...build-2) ·
[Its build guide](https://github.com/WeAreAllYokoi/mzm/blob/admg-101/tools/admg101/BUILDING.md)

## Fire Emblem: put a layer in between

Fire Emblem writes its chip in small pieces from many places and reads it back the same way. A file and its checksum are
even in different parts of the chip. Changing every place that saves would take a long time and break with each update
from upstream.

But every piece goes through the few functions in `src/agb_sram.c`. The ADMG-101 build has
[its own version of them](https://github.com/WeAreAllYokoi/fireemblem8u/blob/build-1/admg/agb_sram.c)
([the commit](https://github.com/WeAreAllYokoi/fireemblem8u/commit/c8ef9258f8109a3ad5b0852b821036249adbf882)):

- **The chip is now 32 KiB of extra memory.** Reads and writes go there.
- **One line in the main loop saves it.** At the end of a frame that changed the chip, all 13 parts go to ADMG-101
  together, so a file is never saved without its checksum.

### When nothing in the ROM may move

Fire Emblem's data has places in the ROM written as plain numbers. If one function grew, everything after it would move
and those numbers would point at the wrong thing. Zero Mission has no such problem, and its code moves freely.

If nothing may move in your game either, do what this fork does:

- **Put new code after the end of the original ROM,** and leave the old file's room where it was.
- **If the game calls a function directly, keep the function in the old room.** A direct call reaches 4 MiB. When the
  function is farther away, the linker adds a jump next to the caller, in the middle of the ROM, and everything after
  that jump moves.
- **Change a pointer where you can.** Many of the game's screens run from a table of functions, and naming another
  function there changes no sizes at all.
- **Check it at every build.** [`check_layout.py`](https://github.com/WeAreAllYokoi/fireemblem8u/blob/build-1/admg/check_layout.py)
  compares every symbol with the original's, and stops the build if one moved.

**Version 2 makes a part longer.** It's the same change to the difficulty menu, but the choice is saved at the end of part
19, which was already there ([the commit](https://github.com/WeAreAllYokoi/fireemblem8u/commit/18186e95153d91baf7d86bdf8b0f3d4b7192fa7c)).
A save from version 1 has zeros in the new bytes, so the version number there reads as 0 and the menu starts on Easy.

[Everything the fork changes](https://github.com/FireEmblemUniverse/fireemblem8u/compare/master...WeAreAllYokoi:fireemblem8u:admg-101) ·
[What version 2 changes](https://github.com/WeAreAllYokoi/fireemblem8u/compare/build-1...build-2) ·
[Its build guide](https://github.com/WeAreAllYokoi/fireemblem8u/blob/admg-101/tools/admg101/BUILDING.md)

## What an older save gives your own code

Your own save code decides what an older save gives you. If you read all the parts in one call, one that the save
doesn't have is filled with zeros. If you read it in a call of its own, the read returns empty and changes nothing. Both
forks read each part separately and fill an empty one with 0xFF, like a blank chip. A part that got longer has zeros in
its new bytes either way.

The advice in [Give your hack an ID and a version](#give-your-hack-an-id-and-a-version),
[Change your save later](#change-your-save-later) and [Test it](#test-it) holds for any game. To release yours, take the
`tools/admg101/make_bps.sh` of either fork and change the retail ROM's SHA-1 in it.

## What went wrong for us

All of this happened while we made the two forks.

- **One failed write could have erased everything.** The first Zero Mission version sent only the part that had just
  changed. If the options failed to save once, they weren't sent again, and at the next start the game found no options,
  decided its chip was damaged and erased it. A failed part now stays marked and goes with the next write.
- **A save that couldn't be read looked empty.** Both games erase a chip they can't make sense of, so an unreadable save
  would have been wiped. Both already had a way to run with a broken save chip. They now use it when a read returns
  corrupt or error: the game runs, saves nothing, and the save stays as it was. The game's own erase screen still works.
- **A new checksum was saved without its file.** Our first Fire Emblem version sent only the parts that changed. On a
  game server a write can fail after the game was told it worked, and the next save would then have stored a checksum
  that matched nothing. Sending all the parts every time fixed it.
- **The extra memory wasn't declared.** Without `__native_start` and `__native_end` the game stops with
  `NativeMemoryFaultException` the first time it touches that memory.
- **The compiler undid our work.** To keep that extra jump out of Fire Emblem's ROM, we called far functions through a
  pointer. The compiler saw that the pointer never changes and made it a direct call again. The layout check caught it,
  and making the pointer `volatile` stopped it.
- **Changing a header rebuilt nothing.** Part of the game was then built with the old size of a struct and part with the
  new one. If your decomp's Makefile doesn't follow headers, run `make clean` before a release.
