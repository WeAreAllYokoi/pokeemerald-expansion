# How to make a hack bigger than 32 MiB

A GBA cartridge holds 32 MiB. If your hack needs more, you can move some of its data into an extended ROM, an `.admgrom`
file, which has room for 255 MiB on top of the cartridge. Only ADMG-101 can run it; no GBA or emulator can.

You need WSL or Linux with the tools [INSTALL.md](https://github.com/WeAreAllYokoi/pokeemerald-expansion/blob/admg-101/INSTALL.md)
lists for your system, and this fork. Plain `pokeemerald-expansion` can't build an `.admgrom`.

For a new hack, clone the fork:

```console
git clone https://github.com/WeAreAllYokoi/pokeemerald-expansion
cd pokeemerald-expansion
```

If your hack is already built on `pokeemerald-expansion`, update it to 1.18 first, then merge the fork into it.
Expect some merge conflicts to resolve.

```console
git pull --no-rebase https://github.com/WeAreAllYokoi/pokeemerald-expansion admg-101
```

## 1. Build it

```console
make -j$(nproc)
```

This writes `pokeemerald.admgrom`. With `ADMG_ROMX=`, the build puts everything in the cartridge and writes
`pokeemerald.gba`. That needs [a change to your graphics setting](../../tools/admg101/BUILDING.md#building-a-gba), and
fails if you've used `EXTENDED_DATA` (step 4).

## 2. Keep the symbol table

The build ends by adding an ADMGSYM1 symbol table to the file: the names and addresses of your hack's functions and data.
ADMG-101 uses it to turn the hack into a native game. It's on by default. Don't turn it off with `ADMG_SYMBOLS=0`.

To check that a file has one, run this. It prints `ADMGSYMF` if it does, and random characters if it doesn't:

```console
tail -c 16 pokeemerald.admgrom | head -c 8
```

## 3. Check your space

Each time it links the game, the build prints how full each part is. Look for these two lines: `ROM` is the cartridge and
`ROMX` is the extra space.

```console
Memory region         Used Size  Region Size  %age Used
             ROM:     7669440 B        32 MB     22.86%
            ROMX:    22399068 B       256 MB      8.34%
```

## 4. Move more data

The build moves these four groups:

| Group | What it moves |
|---|---|
| `sound` | Songs, samples and instruments |
| `pokemon` | Pokémon pictures, palettes and species data |
| `graphics` | Most other graphics: trainers, move animations, items, menus, battle backgrounds, overworld objects and the fonts |
| `maps` | Map layouts, events, tilesets and animated tiles |

If `ROM` fills up, move more out of it. To move one piece of data, put `EXTENDED_DATA` in front of it. It must be `const`.

```c
EXTENDED_DATA const u32 gMyPicture[] = INCGFX_U32("graphics/my_hack/picture.png", ".4bpp.smol");
```

To move all the constant data in `src/my_file.c`, create `tools/admg101/romx-groups/myhack.ld` containing this line,
brackets included:

```
src/my_file[.]o(.rodata)
```

Then build with the four groups and yours. The list you give replaces the default one:

```bash
make -j$(nproc) ADMG_ROMX="sound pokemon graphics maps myhack"
```

## Limits

| | Limit |
|---|---|
| Cartridge | 32 MiB. All code, event scripts and string literals stay here. |
| Extra space | 255 MiB of read-only data. The build allows 256 MiB, but ADMG-101 refuses a file that full. |
| LTO | Can't be used with `ADMG_ROMX`. `RELEASE=1` turns it on unless `config.mk` sets `USE_LTO_ON_RELEASE` to 0. |
