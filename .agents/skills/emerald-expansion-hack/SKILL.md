---
name: emerald-expansion-hack
description: Use when making or changing a Pokémon ROM hack built from the Emerald Expansion for ADMG-101 source, in C, scripts or map data, or when its build fails or the hack doesn't work in ADMG-101. Covers new Pokémon, maps, trainers, options mods can change, saves, code from other hacks, updates and playing the build.
---

# Hacks built from Emerald Expansion

The hack is this source with someone's changes. It runs only in ADMG-101. A change isn't finished when it builds: play
the build, look at the pictures, then report.

## Whose rules apply

`CONTRIBUTING.md` and parts of `AGENTS.md` are for changes sent to this repository. When the work is the person's own
hack:

- Adding Pokémon, maps, items and features is the job. It doesn't belong in a mod instead.
- Keep the defaults the person asked for, or that the code you're bringing in had.
- Never commit ROMs, ELFs, saves or secrets. That one always applies.

Run `git` and `make` where the source was built, usually inside WSL. Git for Windows lists about a thousand files as
changed that aren't.

## Play it

`make check`, mGBA and other emulators can't run this game. Don't start them, and don't write an emulator or a driver.
`scripts/play-hack.ps1`, beside this file, runs the build on the installed ADMG-101 in a hidden window. It needs
Windows. On Linux or a Mac, or if it says it couldn't check, ask the person to play the build and tell them what to look
for.

**1. Make a copy that can skip the opening.** The developer tools are off in this source, even in a plain `make`. Turn
them on in a copy, so they can't end up in the hack. Run this as one command, and don't use git in the copy:

```bash
PLAY="$(mktemp -d ../play-XXXX)" && cp -a . "$PLAY" && cd "$PLAY" && pwd && \
sed -i 's/^#define ADMG_DEVELOPER_TOOLS_DEFAULT .*/#define ADMG_DEVELOPER_TOOLS_DEFAULT ADMG_DEVTOOLS_ALL/' include/admg_developer_tools.h && \
make -j$(nproc)
```

**2. Write the steps,** one on each line. 60 frames are one second.

```text
start
warp LittlerootTown 0
picture town
press DOWN 16 x 4
press RIGHT
press A
wait 170
picture sign
```

- `start` begins a new game with five Pokémon at level 20, all badges and the Pokédex.
- `warp OldaleTown 2` goes to that map's warp 2, counted from 0 in its `map.json`, and puts the player outside the door.
  Many routes have no warps: warp to the map beside it and walk.
- `press DOWN 16` walks one tile, and `press DOWN 16 x 4` walks four. The first press may only turn the player. Take a
  picture every few tiles, because people and ledges get in the way.
- `press A`, then `wait 170`, shows one box of text. B moves text on and answers No, so it's safer than A after a gift.
- `turn x 3` plays three turns of a battle with the first move, about half a minute each, and lets no Pokémon switch.
  Count one for the start of the battle, then one for each low-level Pokémon against the team from `start`.
- `save` saves the game. It works once in a run, before the START menu has been opened.
- `continue` goes on from a save, in place of `start`.
- `press R+START` opens the debug menu, which can give items and Pokémon, set flags and make berry trees ripe.

**3. Run it,** from the copy's folder in WSL, then open the pictures and look at them:

```bash
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$(wslpath -w .claude/skills/emerald-expansion-hack/scripts/play-hack.ps1)" \
  "$(wslpath -w pokeemerald.admgrom)" -Steps "$(wslpath -w steps.txt)" -Pictures "$(wslpath -w .)\\shots"
```

The first run of a build takes a few minutes, so run it in the background if your commands have a time limit. Later runs
start at once. Give `-Pictures` a folder of its own, because it replaces pictures with the same names. `-KeepSave
here.admgsave` keeps the save the game made, and `-Save here.admgsave` starts from it. `-KeepSave` replaces the file you
name, so never name a player's own save. Save next to the place you're testing, and you don't have to walk there again.
To test an update, start the new build from a save made with the released one.

**4. Keep going until a picture shows what the person asked for:** the item in the bag, the number after it went up, the
option both on and off. Then look at the same thing again after saving and starting again, and at every other screen
that shows it. A new Pokémon needs its party, summary and Pokédex pages looked at. If a picture isn't what you expected,
find out whether the steps or the hack is wrong, and try again. Make a new copy after changing the hack. When you're
done, move the pictures and saves you want to keep out of your copies, then delete them.

## An option that mods can change

Follow "When you add an option of your own" in `tools/admg101/BUILDING.md`: a line in `include/config/`, a line in
`OPTIONS` in `tools/admg101/route_r38_config_extra.py`, then run that script. Mods reach it by name through the hack's
own SDK: see "An SDK for your own hack" in `README.md`.

Don't add to `include/admg_feature_policies.h` or `include/admg_feature_bindings.h`, even when the options beside yours
are there. It builds and every check passes, but the SDK knows only the ones this source came with, so mods can't find
yours.

Look through `include/config/` first. The option may already exist, and then the job is to change its default.

## Where to look

| For | Read |
|---|---|
| Maps, trainers, regions | `docs/tutorials/how_to_add_maps_trainers_regions.md` |
| A new Pokémon | `docs/tutorials/how_to_new_pokemon.md`. Give it a Pokédex number, or its summary says No. 0000 |
| Data of your own in the save, and updating a released hack | `docs/tutorials/how_to_native_saves.md` |
| Room for more | `docs/tutorials/how_to_extended_rom.md` |
| Building, functions in headers, and the hack's name, version and ID (`admg-meta.txt`) | `tools/admg101/BUILDING.md` |

Where RHH's guides and the source disagree, the source is right.

- `tools/admg101/rom-sha1.txt` is for making a release patch. Leave it alone until then.
- Adding a trainer makes three tests in `tools/admg101/test_hack_edits.py` fail, because they expect 855. That isn't a
  fault in the hack.

## Bugs in the base game

Don't fix one unasked. Tell the person what's wrong and where, and that they can report it at
<https://github.com/WeAreAllYokoi/pokeemerald-expansion/issues>, even if RHH's `pokeemerald-expansion` has the same bug.
RHH doesn't accept work made with AI, so never send them anything or suggest it. Updates come from this project too.

## Tell the person

In this order: what changed; what you saw when you played it, with the pictures; how to see it themselves; what nobody
has tested; and what you decided for them. Never describe something as working if you only read the code or built it.
Say nothing about pull requests, reviews or which model wrote it: this isn't a contribution.
