# Emerald Expansion for ADMG-101

A base for building next-generation Pokémon ROM hacks. It's a fork of [RHH's `pokeemerald-expansion`](https://github.com/rh-hideout/pokeemerald-expansion)
whose games run as native PC programs on ADMG-101 instead of in an emulator. Like upstream, it isn't a finished game: it's
what you build yours on.

## What it adds

- **Room past 32 MiB.** Move graphics, sound, maps and Pokémon data out of the cartridge, and your hack gets 255 MiB more
  space. [How to make a hack bigger than 32 MiB](docs/tutorials/how_to_extended_rom.md) has the steps.
- **Options that change without a rebuild.** Upstream's settings are fixed when you compile. Here a mod, or a game server
  through its mods, can choose most of them each time the game starts.
- **Mods in C#.** With the [Emerald Expansion SDK](https://github.com/WeAreAllYokoi/eesdk), a mod can add Pokémon, moves,
  items, maps, trainers and new features without touching the game's source.
- **Upstream's fixes.** We merge RHH's updates regularly.

Games built from this fork run only on ADMG-101. They won't work in an emulator or on a GBA.

**ADMG-101 isn't public yet.** You can build a hack from this fork today, but you can't run it until ADMG-101 is released.
You can read the SDK's source now, but the packages it builds against aren't public yet either.

## Two ways to build on it

| | Make a mod | Make your own hack |
|---|---|---|
| **You work in** | C#, with the SDK | This repository, in C, as with upstream |
| **Good for** | Adding to the game, or running a game server | A new game with its own story, region and rules |
| **Players get** | Your mod | A patch for their own Pokémon Emerald ROM |
| **Runs on** | Our numbered builds, such as build 47 | ADMG-101, prepared from your hack's own symbol table |

## An SDK for your own hack

Your hack is its own game, so it gets its own SDK. The Emerald Expansion SDK is made for our numbered builds, and mods
made for it won't load in your hack. You have two choices:

- **Adapt ours.** It's MIT licensed, so you can copy it and change it to fit your hack. It needs a description of your
  build: its structures, constants and functions. ADMG-101 has those only for our numbered builds, so your copy has to
  bring its own. This suits a hack that keeps most of Emerald Expansion's code.
- **Build your own.** An SDK is a plugin for ADMG-101, written in C# against its MIT-licensed mod API. Yours can offer
  just what your hack's modders need.

Either way, other people can then make mods for your hack.

## Build your own hack

You need WSL or Linux with the tools in [INSTALL.md](INSTALL.md).

```console
git clone https://github.com/WeAreAllYokoi/pokeemerald-expansion
cd pokeemerald-expansion
make -j$(nproc) ADMG_ROMX="sound pokemon graphics maps"
```

This writes `pokeemerald.admgrom`, the file ADMG-101 runs. Share a patch, never that file, because it holds Nintendo's
data. [Building for ADMG-101](tools/admg101/BUILDING.md) covers the rest.

Already have a hack on `pokeemerald-expansion`? [The same tutorial](docs/tutorials/how_to_extended_rom.md) shows how to
merge this fork into it.

## Working examples

We build these to show what's possible and to find what the SDK is missing. Use them, change them, or take them apart to
build your own. All are MIT licensed except Hoenn Hydro GP, which is CC BY-NC-SA 3.0: noncommercial, and what you build
from it keeps the same license.

| Example | What it shows |
|---|---|
| [Expansion Cosmetics](https://github.com/WeAreAllYokoi/expansion-cosmetics) | Outfits, vehicles and a garage, unlocked as you play |
| [Nuzlocke Mode](https://github.com/WeAreAllYokoi/expansion-nuzlocke) | Challenge rules a game server enforces |
| [Hoenn Standard Time](https://github.com/WeAreAllYokoi/hoenn-standard-time) | One time of day for everyone on a server |
| [Hoenn Chrome](https://github.com/WeAreAllYokoi/hoenn-chrome) | ADMG-101's menus in the game's own style |
| [Trainer Companion](https://github.com/WeAreAllYokoi/trainer-companion) | A help tab that answers players' questions from the game's own data, using a language model the server's owner runs |
| [Hoenn Hydro GP](https://github.com/WeAreAllYokoi/hoenn-hydro-gp) (prototype) | A 3D boat race across Hoenn's sea |

## Credit

This fork stands on the work of RHH and everyone who has contributed to `pokeemerald-expansion`, and of pret's
`pokeemerald`. If you build on it, please credit RHH as they ask below.

Found a problem in this fork? Report it [here](https://github.com/WeAreAllYokoi/pokeemerald-expansion/issues), not to RHH.
The community and contribution links below are theirs, for their project.

*Everything from here down is upstream's README.*

---

# About `pokeemerald-expansion`

![Gif that shows debugging functionality that is unique to pokeemerald-expansion such as rerolling Trainer ID, Cheat Start, PC from Debug Menu, Debug PC Fill, Pokémon Sprite Visualizer, Debug Warp to Map, and Battle Debug Menu](https://github.com/user-attachments/assets/cf9dfbee-4c6b-4bca-8e0a-07f116ef891c) ![Gif that shows overworld functionality that is unique to pokeemerald-expansion such as indoor running, BW2 style map popups, overworld followers, DNA Splicers, Gen 1 style fishing, OW Item descriptions, Quick Run from Battle, Use Last Ball, Wild Double Battles, and Catch from EXP](https://github.com/user-attachments/assets/383af243-0904-4d41-bced-721492fbc48e) ![Gif that shows off a number of modern Pokémon battle mechanics happening in the pokeemerald-expansion engine: 2 vs 1 battles, modern Pokémon, items, moves, abilities, fully customizable opponents and partners, Trainer Slides, and generational gimmicks](https://github.com/user-attachments/assets/50c576bc-415e-4d66-a38f-ad712f3316be)

<!-- If you want to re-record or change these gifs, here are some notes that I used: https://files.catbox.moe/05001g.md -->

**`pokeemerald-expansion`** is a GBA ROM hack base that equips developers with a comprehensive toolkit for creating Pokémon ROM hacks. **`pokeemerald-expansion`** is built on top of [pret's `pokeemerald`](https://github.com/pret/pokeemerald) decompilation project. **It is not a playable Pokémon game on its own.**

# [Features](FEATURES.md)

**`pokeemerald-expansion`** offers hundreds of features from various [core series Pokémon games](https://bulbapedia.bulbagarden.net/wiki/Core_series), along with popular quality-of-life enhancements designed to streamline development and improve the player experience. A full list of those features can be found in [`FEATURES.md`](FEATURES.md).

# [Credits](CREDITS.md)

 [![](https://img.shields.io/github/all-contributors/rh-hideout/pokeemerald-expansion/upcoming)](CREDITS.md)

If you use **`pokeemerald-expansion`**, please credit **RHH (Rom Hacking Hideout)**. Optionally, include the version number for clarity.

```
Based off RHH's pokeemerald-expansion 1.17.2 https://github.com/rh-hideout/pokeemerald-expansion/
```

Please consider [crediting all contributors](CREDITS.md) involved in the project!

# Choosing `pokeemerald` or **`pokeemerald-expansion`**

- **`pokeemerald-expansion`** supports multiplayer functionality with other games built on **`pokeemerald-expansion`**. It is not compatible with official Pokémon games.
- If compatibility with official games is important, use [`pokeemerald`](https://github.com/pret/pokeemerald). Otherwise, we recommend using **`pokeemerald-expansion`**.
- **`pokeemerald-expansion`** incorporates regular updates from `pokeemerald`, including bug fixes and documentation improvements.

# [Getting Started](INSTALL.md)

❗❗ **Important**: Do not use GitHub's "Download Zip" option as it will not include commit history. This is necessary if you want to update or merge other feature branches.

If you're new to git and GitHub, [Team Aqua's Asset Repo](https://github.com/Pawkkie/Team-Aquas-Asset-Repo/) has a [guide to forking and cloning the repository](https://github.com/Pawkkie/Team-Aquas-Asset-Repo/wiki/The-Basics-of-GitHub). Then you can follow one of the following guides:

## 📥 [Installing **`pokeemerald-expansion`**](INSTALL.md)
## 🏗️ [Building **`pokeemerald-expansion`**](INSTALL.md#Building-pokeemerald-expansion)
## 🚚 [Migrating from **`pokeemerald`**](INSTALL.md#Migrating-from-pokeemerald)
## 🚀 [Updating **`pokeemerald-expansion`**](INSTALL.md#Updating-pokeemerald-expansion)

# [Documentation](https://rh-hideout.github.io/pokeemerald-expansion/)

For detailed documentation, visit the [pokeemerald-expansion documentation page](https://rh-hideout.github.io/pokeemerald-expansion/).

# [Contributions](CONTRIBUTING.md)
If you are looking to [report a bug](CONTRIBUTING.md#Bug-Report), [open a pull request](CONTRIBUTING.md#Pull-Requests), or [request a feature](CONTRIBUTING.md#Feature-Request), our [`CONTRIBUTING.md`](CONTRIBUTING.md) has guides for each.

# [Community](https://discord.gg/6CzjAG6GZk)

[![](https://dcbadge.limes.pink/api/server/6CzjAG6GZk)](https://discord.gg/6CzjAG6GZk)

Our community uses the [ROM Hacking Hideout (RHH) Discord server](https://discord.gg/6CzjAG6GZk) to communicate and organize. Most of our discussions take place there, and we welcome anybody to join us!
