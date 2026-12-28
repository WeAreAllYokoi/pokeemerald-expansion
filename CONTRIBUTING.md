# Contributing

Thanks for helping. This is a base that other people build their games on, so what you add has to be something they can
read, change and trust.

An issue or pull request here should fix something or support something, not add something to the game. New content and
features belong in a mod or in your own hack. [What belongs here](#what-belongs-here) says why.

You can use AI for your change. You're responsible for what you submit either way.

## The short version

1. Check that your change [belongs here](#what-belongs-here) and not in a mod.
2. One change per pull request. For anything large, open an issue first so we can agree on it before you do the work.
3. Write comments a person can read.
4. Have the change reviewed before you open the pull request.
5. Say which AI models wrote and reviewed it, or that none did.
6. Say what you tested and what you couldn't.
7. The automated checks have to pass.

## What belongs here

With upstream, adding something to the game means changing its source. We changed the source up front, so here a mod
can do most of it without touching the source:

- It can choose most of the game's options each time the game starts.
- It can hook the game's functions by name, to run its own code before, after or instead of them.
- It can add Pokémon, moves, items, trainers and maps, with its own pictures, music and sounds.

There's also room past 32 MiB, so a hack has space for its own content.

A mod reaches only the people who want it. Anything added here goes to everyone who builds on this fork, and they all have
to merge it. So there are two kinds of change we take:

- **Fix this.** Something in the game, this fork's tools or its documentation is wrong.
- **Support this.** A mod or a hack can't do something yet, and this fork has to change before it can. That might be a hook,
  a run-time option for something the game already does, or anything else the SDK needs from the game. Ask for it in an
  issue, or write it yourself and send it.

A new feature isn't support, even if it's off until someone turns it on. Tests and documentation for either kind are welcome.

If you want something in the game and a mod can add it, make the mod. If a mod can't, ask for the missing support, not for
the thing itself. Say you want a weather effect the game doesn't have, and the SDK has no call for adding one. Ask for that,
and your mod can bring the weather.

This is only about what goes into this repository. What you put in your own mod or hack is up to you, including art and
music made with AI.

To make a mod, start with [Your first mod](https://github.com/WeAreAllYokoi/eesdk/blob/main/wiki/Your-first-mod.md). The
SDK also has guides to [adding content](https://github.com/WeAreAllYokoi/eesdk/blob/main/wiki/Content.md),
[graphics](https://github.com/WeAreAllYokoi/eesdk/blob/main/wiki/Graphics.md),
[audio](https://github.com/WeAreAllYokoi/eesdk/blob/main/wiki/Audio.md) and
[maps](https://github.com/WeAreAllYokoi/eesdk/blob/main/wiki/Maps.md).

If you're not sure whether a mod can do something, ask in an
[issue](https://github.com/WeAreAllYokoi/pokeemerald-expansion/issues).

RHH's fixes and new features come in when we merge their whole project, so don't send copies of their changes. If you need
one soon, tell us in an issue.

## Comments and other writing

A comment has to help someone who has never seen the code. Say why the code does what it does, or what goes wrong if it's
changed. Leave out what the code already says.

[The writing guide](docs/WRITING.md) covers comments, commit messages, pull requests and documentation. If an AI writes for
you, have it follow the guide. [AGENTS.md](AGENTS.md) has instructions for coding agents.

Wrong comments are worse than none. Check each one against the code it describes.

If you don't fully understand what you're submitting, you can still submit it, but do these three things:

- Have your AI follow the writing guide and check every comment against the code.
- Have it look the code up with a language server instead of guessing from names. For this repository that's
  [clangd](https://clangd.llvm.org/), because the game is written in C.
- Tell us in the pull request which parts you're unsure of. We'll look harder there.

## Review it first

Every pull request needs a review before you open it, by a person or by an AI that didn't write it. A new session with only
the diff counts. The session that wrote the code doesn't.

Check each finding against the code before you act on it, and fix what's real. Our review comes after yours and doesn't
replace it.

## Say what AI you used

The pull request form asks which model wrote the change and which reviewed it. Give the name and version, such as "Claude
Opus 5.6". If you didn't use one, write "none". We won't turn a change down for the answer, but we may turn it down for a
false one.

## Code

- Follow the [style guide](docs/STYLEGUIDE.md).
- **Keep options changeable at run time.** Upstream fixes its settings when you compile. Here a mod or a game server can
  choose them as the game starts, so new code has to read them through the run-time selector.
  [Building for ADMG-101](tools/admg101/BUILDING.md) has the commands that check this.
- **Don't break saves.** If your change alters what's saved, say so and explain what happens to an older save.
- **Don't change more than you need to.** Every hack built on this fork has to merge your change.
- Never commit a ROM, an ELF, a save, a password or a key.

## Testing

- Build it, and run the checks in [Building for ADMG-101](tools/admg101/BUILDING.md) that apply to your change.
- Play the part you changed in ADMG-101. Include a picture or video of anything a player sees.
- Add tests where you can. The [testing tutorial](docs/tutorials/how_to_testing_system.md) shows how to write them. Its
  commands for running them use an emulator, which can't run this fork, so run them as
  [Building for ADMG-101](tools/admg101/BUILDING.md) describes under "Running upstream's tests".
- Say in the pull request what you tested and what you didn't.

If your change alters the ROM, put its new SHA-1 in `tools/admg101/rom-sha1.txt` in the same commit. The build check prints
it.

## Opening a pull request

Branch from `admg-101` and open the pull request against `admg-101`. Fill in the whole form. These checks run on it:

- **ADMG-101 build** compiles the game and compares it with `rom-sha1.txt`.
- **Pull request checks** runs [aislop](https://github.com/scanaislop/aislop), which looks for problems common in generated
  code, such as some comments that repeat the code. It skips problems that were already here, but can report one again if
  you rename the file or edit the line it's on. If that happens, or it's wrong about something, say so in the pull request.
  It also checks that you filled in the AI section and that `docs/SUMMARY.md` lists every page in `docs`.

Passing doesn't mean your comments are good. We read them too.

Answer review comments yourself. AI can help you write the answer, but we need to talk to someone who can make decisions
about the change. Don't let a bot open issues or pull requests here on its own.

Once a review has started, add commits instead of force-pushing, so we can see what changed.

## When we turn work down

We'll say why, and you're welcome to fix it and try again. Everyone gets things wrong.

If your pull requests keep getting rejected for the same reasons, such as comments nobody can read, work nobody checked or
careless AI output, we'll ask you to stop contributing. We'll do the same if you hide AI use or pass off someone else's
work as yours.

## Reporting a problem

Open an [issue](https://github.com/WeAreAllYokoi/pokeemerald-expansion/issues) with the build you're using, what you did,
what you expected and what happened. If an AI found the problem, reproduce it or point to the code that proves it before
you report it.

## This fork and RHH's project

RHH's `pokeemerald-expansion` has its own rules and doesn't accept work made with AI. Don't send them changes from this
fork, and don't report this fork's problems to them. The files in `docs/team_procedures` describe how RHH runs its project,
not this one.

## Credit and licensing

If you'd like to be listed in [CREDITS.md](CREDITS.md), add yourself in your pull request.

Files in `tools/admg101`, `tools/admgsym` and `tools/admgext` are under the licenses in those folders, and so is anything
you add there.

Submit only work you have the right to share. For anyone else's work, name the author, link the source and give its license.
Don't submit work whose license or author doesn't allow it.

Editing the game's own graphics to fix them is fine. Look at the result in the size and palette the game uses.
