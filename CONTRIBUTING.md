# Contributing

Thanks for helping. This is a base that other people build their games on, so what you add has to be something they can
read, change and trust.

You can use AI for any of it: code, comments, documentation, art, music. You're responsible for what you submit either way.

## The short version

1. One change per pull request. For anything large, open an issue first so we can agree on it before you do the work.
2. Write comments a person can read.
3. Have the change reviewed before you open the pull request.
4. Say which AI models wrote and reviewed it, or that none did.
5. Say what you tested and what you couldn't.
6. The automated checks have to pass.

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

## Art, music and sound

- AI-generated work is welcome. Say so in the pull request, and name the tool.
- For anyone else's work, name the author, link the source and give its license. Don't submit work whose license or author
  doesn't allow it.
- Editing or drawing over the game's own graphics is normal ROM hacking, and fine here.
- Look at graphics in the size and palette the game uses, and include a picture.

## Code

- Follow the [style guide](docs/STYLEGUIDE.md).
- **Keep options changeable at run time.** Upstream fixes its settings when you compile. Here a mod or a game server can
  choose them as the game starts, so new code has to read them through the run-time selector.
  [Building for ADMG-101](tools/admg101/BUILDING.md) has the commands that check this.
- **Don't break saves.** If your change alters what's saved, say so and explain what happens to an older save.
- **Don't change more than you need to.** Every hack built on this fork has to merge your change.
- Never commit a ROM, an ELF, a save, a password or a key.

Something that suits one game better than every game probably belongs in a mod or in your own hack. If you're not sure, ask
in an issue.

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

Files in `tools/admg101` are under the license in that folder, and so is anything you add there. Submit only work you have
the right to share.
