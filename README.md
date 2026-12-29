# Emerald Expansion for ADMG-101

A base for building next-generation Pokémon ROM hacks. It's a fork of [RHH's `pokeemerald-expansion`](https://github.com/rh-hideout/pokeemerald-expansion)
whose games run as native PC programs on ADMG-101 instead of in an emulator. Like upstream, it isn't a finished game: it's
what you build yours on.

## What it adds

- **Room past 32 MiB.** Move graphics, sound, maps and Pokémon data out of the cartridge, and your hack gets 255 MiB more
  space. [How to make a hack bigger than 32 MiB](docs/tutorials/how_to_extended_rom.md) has the steps.
- **Saves that carry over.** Players keep their progress when they install your next version, and you can add your own data to
  the save. [How to add your own data to the native save](docs/tutorials/how_to_native_saves.md) has the steps.
- **Options that change without a rebuild.** Upstream's settings are fixed when you compile. Here a mod, or a game server
  through its mods, can choose most of them each time the game starts.
- **Mods in C#.** With the [Emerald Expansion SDK](https://github.com/WeAreAllYokoi/eesdk), a mod can add Pokémon, moves,
  items, maps, trainers and new features without touching the game's source.
- **Upstream's fixes.** We merge RHH's updates regularly.

Games built from this fork run only on ADMG-101. They won't work in an emulator or on a GBA.

## Two ways to build on it

| | Make a mod | Make your own hack |
|---|---|---|
| **You work in** | C#, with the SDK | This repository, in C, as with upstream |
| **Good for** | Adding to the game, or running a game server | A new game with its own story, region and rules |
| **Players get** | Your mod | A patch for their own Pokémon Emerald ROM |
| **Runs on** | Our numbered builds, and hacks that describe their build | ADMG-101, prepared from your hack's own symbol table |

## An SDK for your own hack

Mods made with the Emerald Expansion SDK load in your hack once its ROM describes its own build. They read the game's
structures, constants and functions while it runs, so they need to know where your build keeps them. [Describe the
build](https://github.com/ADMG-101/romhacking-guide/blob/main/src/hacks/get-your-hack-ready.md#3-describe-the-build)
has the command, which takes a minute or two.

If your hack no longer has something a mod lists as needed, ADMG-101 names the mod and what's missing, and the game
starts once the player turns that mod off. A mod that doesn't list what it needs may load and fail later, so try the
mods you recommend.

Our SDK doesn't know what your hack adds. To give modders the same help with your own features, make an SDK for them:

- **Adapt ours.** It's MIT licensed, so you can copy it and add to it. This suits a hack that keeps most of Emerald
  Expansion's code.
- **Build your own.** An SDK is a plugin for ADMG-101, written in C# against its MIT-licensed mod API. Yours can offer
  just what your hack's modders need.

## Build your own hack

You need WSL or Linux with the tools in [INSTALL.md](INSTALL.md).

```console
git clone https://github.com/WeAreAllYokoi/pokeemerald-expansion
cd pokeemerald-expansion
make -j$(nproc)
```

This writes `pokeemerald.admgrom`, the file ADMG-101 runs. Share a patch, never that file, because it holds Nintendo's
data. [Building for ADMG-101](tools/admg101/BUILDING.md) covers the rest.

Already have a hack on `pokeemerald-expansion`? [The same tutorial](docs/tutorials/how_to_extended_rom.md) shows how to
merge this fork into it.

## Work with a coding agent

This repository has a skill, a set of instructions that teaches coding agents to build a hack from it. Claude Code and
Codex find it when you open your hack's folder. Describe the change you want, then play it yourself to check what the
agent made.

On Windows, with ADMG-101 installed, the agent can also run your hack in a hidden window, press buttons and take
pictures. It uses a temporary copy, so your ADMG-101 library and saves stay as they are.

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

## What you start with

- **RHH's battle engine and features.** Moves, abilities, items and Pokémon up to Generation 9, trainer tools, day and
  night, followers, DexNav and much more. [FEATURES.md](FEATURES.md) has the list.
- **Hoenn and Kanto in one game.** FireRed's Kanto is built into the same game as Emerald's Hoenn. You don't compile a
  separate FireRed ROM, and `make firered` and `make leafgreen` don't work in this fork.
- **Character creation.** Players can put together their own character instead of playing as Brendan or May. It's off
  until your hack or a mod turns it on.

## Documentation

- [Building for ADMG-101](tools/admg101/BUILDING.md): the build, the extended ROM, the symbol table and release patches.
- [Tutorials](docs/tutorials): adding Pokémon, moves, trainers, maps and more. Most are RHH's. Where one tells you to run
  the game in an emulator, that part doesn't apply here.
- [RHH's documentation site](https://rh-hideout.github.io/pokeemerald-expansion/): the guides for upstream's version,
  which may not match this fork.

## Keep your hack up to date

Clone with git instead of using GitHub's "Download ZIP", which leaves out the history you need to merge updates. To take
our latest changes, commit your work, then run this in your hack:

```console
git pull --no-rebase https://github.com/WeAreAllYokoi/pokeemerald-expansion admg-101
```

To move to a numbered build instead, use its tag in place of `admg-101`, such as `build-50`.

Take RHH's updates from here, not straight from their repository. We fit each one to the options that change without a
rebuild, and you'd have to do that work again.

## Contributing

Ask us to fix something or to support something, not to add something to the game. New Pokémon, maps, art, music and
features belong in a mod or in your own hack. [CONTRIBUTING.md](CONTRIBUTING.md) says why, and what we ask of you.

Found a problem? Report it [here](https://github.com/WeAreAllYokoi/pokeemerald-expansion/issues), not to RHH. They don't
maintain this fork.

## Credit

This fork stands on the work of RHH (Rom Hacking Hideout), everyone who has contributed to `pokeemerald-expansion`, and
pret's [`pokeemerald`](https://github.com/pret/pokeemerald). [CREDITS.md](CREDITS.md) names the contributors.

If you build on this fork, credit RHH, and the contributors too if you can. RHH asks for a line like this:

```
Based off RHH's pokeemerald-expansion 1.18.0 https://github.com/rh-hideout/pokeemerald-expansion/
```
