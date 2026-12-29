# Building ADMG-101's Emerald Expansion

This fork is Emerald Expansion with ADMG-101's changes. Upstream makes features compile-time choices: you edit
`include/config/*.h` and rebuild. This fork makes them run-time choices in one built game, so that ADMG-101's mods can
select them. Every option is read through a run-time selector (`GetConfig`, `ADMG_GetFeaturePolicy`, the feature settings
and bindings), and data an option changes stays built, with its per-value differences measured. The tools here keep it
that way.

## Requirements

WSL or Linux with `make`, `gcc`, `arm-none-eabi-gcc` and binutils, and Python 3. The capacity audit also needs `clang` and
a Python with `pyelftools`.

## Build

```bash
make -j$(nproc)
```

This writes `pokeemerald.admgrom` and `pokeemerald.elf` at the root. A build reproduces exactly, and
`tools/admg101/rom-sha1.txt` has the SHA-1 the `.admgrom` must have. Check that before changing anything. A plain
`pokeemerald.gba` needs a change first (see "Building a `.gba`" below).

## Every function can be hooked

Mods hook, wrap and replace functions by name, which only works where the game calls the function. GCC's optimizer
normally copies small functions into their callers, or splits them and calls the pieces, and those calls then go past
any hook. `ADMG_ENTRY_POINT_FLAGS` in the `Makefile` turns those optimizations off and keeps the rest of `-O2`. Private
functions in different files can share a name; ADMG-101 tells them apart by file, as in `src_diploma_c__MainCB2`.

Helpers defined in headers are the other way a function gets several bodies: a `static inline` function has a copy in
every file that calls it. Those in `include/` are declared `SHARED_INLINE` (`include/gba/defines.h`) instead, and
`src/admg_shared_helpers.c` compiles the one copy they share. Such a helper can use only what every file can see: GCC
refuses one that uses a `static` function or variable.

After each link of the game, `tools/admg101/check_entry_points.py` checks the result and removes the ELF if it finds:

- a function GCC folded into a caller, which GCC reports in the `.folded` file it writes beside each object, or a C
  object without that file. The script lists the six functions that stay part of their callers, with the reasons;
- a function split into pieces (`.part`, `.isra` or `.constprop` in its name);
- a function defined as `static` in a header under `include/`, other than the test headers.

The script's own tests are `python3 -B tools/admg101/test_entry_points.py`.

## Room for content of your own

Species, moves, items and the other kinds that mods can add share one table with the game's own rows. Mods' rows start
at a fixed ID for each kind (`FIRST_ADDED_SPECIES` and the others in `include/admg_registry.h`), and the IDs below it
are room for yours. Players' saves keep working with the mods they use when you add rows there. Add a species before
`SPECIES_CUSTOM_END` and a move before `MOVES_COUNT`, where their headers say, and a row of any other kind after the
last one. Trainer pictures have room up to 512, because their back pictures take the sprite tags from there to the
start.

Species 1573 (`SPECIES_EGG_IN_SAVES`) stays empty, because saves write an egg as that number. If you released a
version with species of your own before `SPECIES_EGG_IN_SAVES` existed, keep their numbers:

1. Set `SPECIES_EGG_IN_SAVES` to the number `SPECIES_EGG` had in that version, and change it in `test/save.c` too.
2. Give your first species the number it had, such as `= 1573`.
3. Give the next species you add `= SPECIES_EGG_IN_SAVES + 1`. The egg's number stays empty.

Do this once. Later releases leave `SPECIES_EGG_IN_SAVES` alone.

A save records the IDs of mods' content, so once your hack is released, never change where they start. If your rows run
out of room, the build stops with an error in `src/admg_registry.c` that names the kind, such as
`builtInMovesReachFirstAddedMove`. Before the first release you can raise the start, which leaves mods fewer IDs: the
last one is the kind's `LAST_ADDED_` value, or 63 for Poké Balls. Raising it doesn't help with species. The palette tags
of reflections hold 2,048 built-in ones, and the build stops there too (`TooManySpeciesForReflectionPaletteTags`).

An item hidden on a map has to be one of the game's own. The map keeps its ID in 11 bits, and mods' items start at 2048.

## The symbol table in the ROM

The build ends by running `tools/admgsym` on the ROM. It writes the ELF's named symbols (functions, data objects and
labels, with names, addresses, sizes and ARM or Thumb, in ROM and RAM) into the 0xFF padding after the game as an
ADMGSYM1 table, with a footer in the ROM's last 16 bytes. In an extended ROM (`ADMG_ROMX`, below) it goes after the
file's last segment instead, with the footer still the file's last 16 bytes. ADMG-101's Ghidra loader (ThumbPrint) reads
it, and so do ADMG-101's recipe tools, so a recipe's symbols can be made without the ELF. The format is described at the
top of `tools/admgsym/admgsym.c`.

The build passes `admg-meta.txt` from the repository's root to admgsym when it exists (`ADMG_META` names another file):
the game's title, version, languages, authors, the SHA-1 of the ROM the hack was made from, the hack's id, and the
multiplayer it has. ADMG-101's launcher shows the title and version as the game's name. For the hack's lobbies it goes by
the multiplayer given here before that of the game the hack is made from. A hack has lobbies only while a server with
rooms for it is online, and this line doesn't turn dedicated servers on or off. Mods for the hack put its id in their
`mod.json` as `game_id`.
Without an id, a mod's `game_id` for the hack is `rom-` and the first 16 hexadecimal digits of the ROM's SHA-1, so any
change to the ROM makes it a different game to mods. Without the file, or with `ADMG_SYMBOLS=0`, the ROM has no metadata.
The fork ships no `admg-meta.txt`; a hack's author writes one.
`tools/admg101/admg-meta.example.txt` shows every key.

The table carries the tables mods can move too. `tools/admg101/relocatable-symbols.txt` lists them, in the order
ADMG-101 numbers them (ADMG-101's `tools/recipe/relocatable-symbols.txt` holds the same list); the Makefile passes it
as `--relocatable`. The table numbers each one from 1 and keeps the relocations ADMG-101's recompiler reads for them:
1,044 of the 218,526 R_ARM_ABS32 relocations the recompiler's symbol file carries for build 40. A name in the list has
to be exactly one data object with a size, and the list has to keep at least one relocation, or the build fails. Build 40's table takes 1.25 MiB of
its 2.52 MiB of padding.

The table also names the code the ELF calls but has no function symbol for: GCC's `bx Rm` call thunks (as
`_call_via_<register>_<address>`) and crt0's code labels. And it records coverage ranges: the parts of the ROM where its
functions are every function there is, worked out from the ELF's `$a`, `$t` and `$d` mapping symbols. The loader then
lets no guess start a function inside them. Multiboot images with a cartridge header and anything given with
`--not-covered <symbol>` stay outside coverage, as does any code the tool finds in no function (other than padding),
of which it prints the first ten stretches when it runs.

It is on by default from build 41, except with LTO (`RELEASE=1` turns that on), which removes at least one table it has
to find (`gADMG_AddedTrainers`). `ADMG_SYMBOLS=0` leaves it out, which changes the ROM's bytes. Changing the value
rebuilds the ROM. A `.gba` build fails, and the ROM is deleted, if the table doesn't fit in the padding or the padding
isn't all 0xFF. `admgsym sidecar [--relocatable <list>] [--meta <file>] <elf> <rom> <out.admgsym>` writes the same table to its own file
instead, with the ROM CRC-32 taken over the whole ROM, leaving the ROM as it is.

## Going past 32 MiB (ADMG-101 only)

A GBA cartridge holds at most 32 MiB. On ADMG-101 a hack can have more: data the linker puts in the extended ROM, a
region at `0x40000000` of up to 256 MiB that ADMG-101 maps when the game starts. The build then writes
`pokeemerald.admgrom` instead of `pokeemerald.gba`: the 32 MiB cartridge image, then the extended ROM's data. Only
ADMG-101 can run it: no GBA or emulator can. The test ELF moves the same data.

`ADMG_ROMX` names the groups of data to move. By default it names the four that hold the game's data, as if you had run:

```bash
make -j$(nproc) ADMG_ROMX="sound pokemon graphics maps"
```

| Group | What moves | MiB in build 40 |
|---|---|---|
| `sound` | `data/sound_data.o` (voice groups, samples, the song and music player tables) and the songs | 10.64 |
| `pokemon` | `src/pokemon.o`'s data: the species pictures and palettes, and the species tables | 7.04 |
| `graphics` | `src/graphics.o`, the overworld object graphics (`src/event_object_movement.o`), the fonts and the parts of created characters (`src/admg_character_draw.o`) | 2.09 |
| `maps` | Map layouts and headers (`data/maps.o`), map events, tilesets and animated tiles | 2.52 |
| `extended` | Nothing more: only the objects marked `EXTENDED_DATA`, which every `ADMG_ROMX` build moves | 0 |

Each group is a file of linker input-section rules in `tools/admg101/romx-groups/`, which the Makefile hands to the
`.romx` section of `ld_script_modern.ld` and `ld_script_test.ld`. The rules name objects as wildcard patterns
(`src/pokemon[.]o`), because a plain file name made ld link the named objects first: with patterns, moving data leaves
every function and RAM variable where the same build without `ADMG_ROMX` has it. A group moves an object's `.rodata`
whole, because the build doesn't compile with `-fdata-sections`. That's also why `ADMG_ROMX` can't be used with LTO,
which `RELEASE=1` turns on: LTO compiles with `-fdata-sections` and links objects of its own, so the groups' rules would
match nothing. String literals and compound strings stay in the cartridge: GCC puts string literals in `.rodata.str*`
when it merges constants, which every build here does (the Makefile passes `-fmerge-constants`, so `-O0` builds do too).
They have to stay, because the heap records where a block was allocated as a 25-bit offset from the start of the
cartridge (`include/malloc.h`), and those locations are string literals.

`pokemon` moves `gSpeciesInfo`, one of ADMG-101's relocatable tables, with the pictures, so it is its own group.
Event scripts (`data/event_scripts.o`) and all code stay in the cartridge. For data a group doesn't cover, mark the
object `EXTENDED_DATA` (`include/gba/defines.h`), as `NATIVE_DATA` marks native memory. The extended ROM is read-only,
so the object must be `const`. A build whose ELF has extended ROM data can't make a `.gba`, so it fails unless
`ADMG_ROMX` is set: `ADMG_ROMX=extended` moves only the marked objects.

`tools/admgext` writes the `.admgrom` and refuses code in the extended ROM (an executable section, a function or an
`$a`/`$t` mapping symbol there) and writable data. Its refusals and the format are described at the top of
`tools/admgext/admgext.c`. Unless `ADMG_SYMBOLS=0`, `admgsym` appends the symbol table to the
`.admgrom`, after its last segment, without changing the extended ROM's own header or segments.

### Building a `.gba`

A build that doesn't move data has to fit in 32 MiB, and with uncompressed overworld graphics it doesn't. Set
`OW_GFX_COMPRESS` to `OGC_SMALL` in `include/config/overworld.h`. Then:

```bash
make clean
make -j$(nproc) ADMG_ROMX=
```

The build's tools read `OW_GFX_COMPRESS` too, and only `make clean` makes sure they're built again. `RELEASE=1` needs the
same change: it turns on LTO, so it always builds a `.gba` unless `USE_LTO_ON_RELEASE` is 0 in `config.mk`.

## When you change code that reads a configuration option

A read outside the selector keeps the compiled value, so selecting the option would apply only partly. After any change:

```bash
python3 -B tools/admg101/audit_r38_config_reads.py . --check
python3 -B tools/admg101/route_r38_config_extra.py --check .
```

Route a read the audit lists through the selector, as the rest of the source does. If the set of options read outside
`GetConfig` changed, regenerate the two committed headers, `include/constants/admg_config_catalog.h` and
`include/constants/admg_config_extra.h`, and commit them:

```bash
python3 -B tools/admg101/audit_r38_config_reads.py . --emit
python3 -B tools/admg101/route_r38_config_extra.py .
```

The checks' own tests: `test_config_read_detection.py`, `test_config_variants_cache.py` and
`test_route_config_extra.py`.

## When you add an option of your own

An option that's only defined in `include/config/` works, but mods can't change it, and the two checks in the section
before this one don't notice. To let mods change it as the game starts:

1. Define it in a header in `include/config/`, with its default:

   ```c
   #define OW_DOUBLE_BERRIES FALSE // If TRUE, the player picks twice the berries
   ```

2. Add its name and the highest value it can have (1 for TRUE or FALSE) at the end of `OPTIONS` in
   `tools/admg101/route_r38_config_extra.py`:

   ```python
   ('OW_DOUBLE_BERRIES', '1'),
   ```

3. Run `python3 -B tools/admg101/route_r38_config_extra.py .`. It rewrites your definition and adds the option to
   the list that mods choose from by name. Mods read that list through
   [an SDK for your own hack](../../README.md#an-sdk-for-your-own-hack).
4. Read it in ordinary C code, as in `if (OW_DOUBLE_BERRIES)`. The build stops if you use it in an `#if` or in a table.

Don't add a policy (`ADMG_POLICY_`) or a binding (`ADMG_BINDING_`) for it: the SDK knows those by name and can't see a
new one. The script stops at it and says so.

## When you change a map, layout, tileset, trainer or flag generator

`python3 -B tools/admg101/test_hack_edits.py` edits maps, layouts, tilesets, trainers, flags and regions on copies of
the source, and checks what `generate_regional_roots.py`, `generate_state_namespace.py`,
`generate_trainer_namespace.py` and `rewrite_state_operands.py` do with each edit. After a build, some cases also run
`mapjson` and `jsonproc`. It doesn't build the game.

Run it too when you add or move a GBA-style picture (`_Gba`) in `src/data/graphics/pokemon.h`. It checks that
`src/data/pokemon/admg_gba_style_aliases.h` keeps the same pictures, under the same `#if`s.

## When you change a script macro or a script command's arguments

Content IDs (abilities, species, moves, items, map IDs) are 32 bits here. A macro that writes one at another width than
its command reads makes every command after it read the wrong bytes. `make check` runs this first; by itself:

```bash
make check-script-widths
```

A case it can't decide, like a command whose reads sit behind flags, goes in `tools/admg101/script-widths-reviewed.json`
with the reason it is correct (see [UPSTREAM-MERGE.md](UPSTREAM-MERGE.md), section 6).

## Running upstream's tests

Upstream's test suite runs natively here, not in mGBA: this fork keeps its heap, parties and save blocks at
`0x10000000`, where mGBA has no memory. `native-tests/native_tests.py` recompiles the test ELF with ADMG-101's
recompiler and runs it in ADMG-101's runtime. It needs an ADMG-101 checkout, the .NET 10 SDK, and the newest recipe's
recompiler config with the ELF that recipe was made from:

```bash
make -j$(nproc) pokeemerald-test.elf
python3 tools/admg101/native-tests/native_tests.py prepare --admg <ADMG-101 checkout> \
    --template <ADMG-101 checkout>/target-recipes/<newest build>/<recipe>.toml \
    --template-elf <that build's pokeemerald.elf> --elf pokeemerald-test.elf \
    --add-thumb MoveEndMoveBlock --add-thumb ShouldApplyProtectLikeEffects
python3 tools/admg101/native-tests/native_tests.py run
```

`prepare` takes several minutes, most of it compiling the recompiled code; run it again after every rebuild of the
test ELF. That compile needs about 20 GB of memory, so a second `prepare` waits for the first one's to finish. Windows
and WSL don't wait for each other, so don't prepare in both at once. If you kill a `prepare`, stop its compile too: the
next one no longer waits for it.

`run` takes the test files to run, such as `test/battle/weather/rain.c`, or runs them all. It lists each file that
didn't finish cleanly and where its output is.

Tests can't change the options in `include/constants/admg_config_extra.h` while they run. To test
`P_NATIONAL_DEX_FROM_START` or `I_USE_EVO_HELD_ITEMS_FROM_BAG` turned on, set its `ADMG_DEFAULT_` line to `TRUE`, build the
test ELF, and run `test/bag.c`, `test/region.c` and `test/kanto/menus.c`.

If a file stops with "the recompiled code can't follow it there", the function it names has a jump table the recipe
doesn't list. Prepare again with `--add-thumb <function>` (`--add` for ARM code). `test/test_test_runner.c` always
stops at its crash test (see [UPSTREAM-MERGE.md](UPSTREAM-MERGE.md), "Known limitation: crash recovery"). A test stuck
in a loop stops its file at the time limit (`--seconds`, 600 by default), so the tests after it don't run.

## For a new build

ADMG-101 recompiles each build into a native game. It needs these from the build, made with the tools here:

| What | Tool |
|---|---|
| Symbols and relocations | `export_symbols_v2.py --elf pokeemerald.elf --output symbols.json` |
| Each fixed option's data per value | `extract_r38_config_variants.py <source> <API descriptor> <output>` (the descriptor comes from ADMG-101) |
| Layout changes of assembly-emitted structs | `asm_layout_probe.sh <previous build's tree> <new tree>` |
| Content IDs narrowed below 32 bits | `audit/run_audit.sh` (see `audit/README.md`), for a new content category |
| Computed jumps the recompiler couldn't follow | `check_r38_dispatch.py <coverage-r1.json> pokeemerald.admgrom`, after ADMG-101 recompiles |

ADMG-101 does the rest (the recipe, the API descriptor, the target profile) with its own tools.

## The release patch

A build is released as a BPS patch from the retail Pokémon Emerald (USA, Europe) ROM, attached to the build's GitHub
release (tag `build-N`). Never the ROM or the ELF. Make it after building, from your own retail ROM:

```bash
bash tools/admg101/make_bps.sh <retail Emerald ROM> pokeemerald.admgrom emerald-expansion-build-N.bps
```

`rom-sha1.txt` holds the `.admgrom`'s SHA-1, and the build workflow below builds with the same `ADMG_ROMX`, so change
them together.

It refuses a retail ROM or build with the wrong SHA-1, builds Floating IPS from its source at a pinned commit, and checks
that the patch applied to the retail ROM gives the build exactly. `tools/admg101/rom-sha1.txt` is the build's SHA-1; the
ADMG-101 build workflow (`.github/workflows/admg101-build.yml`) checks every push still builds it, in the Ubuntu 26.04 image
with the toolchain packages pinned. Update `rom-sha1.txt` in the same commit as any change that alters the ROM.

## Merging upstream

See [UPSTREAM-MERGE.md](UPSTREAM-MERGE.md).
