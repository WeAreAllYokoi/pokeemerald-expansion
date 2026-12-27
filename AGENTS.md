# Instructions for coding agents

This is Emerald Expansion for ADMG-101, a base for Pokémon ROM hacks, written in C. Follow
[CONTRIBUTING.md](CONTRIBUTING.md).

- If you're working on someone's own hack, use the `emerald-expansion-hack` skill in `.claude/skills` or `.agents/skills`.
- Before starting a change meant for this repository, check that it fixes something or supports something mods or hacks
  can't do yet. If it adds content, art, music or a feature to the game, tell the person you're working for that it belongs
  in a mod or their own hack. This doesn't apply to work on their own hack.
- Read [docs/WRITING.md](docs/WRITING.md) before writing a comment, commit message, pull request or documentation. Check
  every comment against the code it describes, and remove any you can't confirm.
- Read [docs/STYLEGUIDE.md](docs/STYLEGUIDE.md) before writing code.
- Read [tools/admg101/BUILDING.md](tools/admg101/BUILDING.md) before building or changing how a setting is read. Settings
  are chosen at run time here, so don't copy upstream's compile-time checks.
- Look code up with clangd, or read it. Don't guess what a function does from its name.
- Never commit ROMs, ELFs, saves or secrets.
- Don't open an issue or pull request, or answer a review, until the person you're working for has read what you wrote.

When the work is done, tell that person:

- which model wrote it, by name and version, for the pull request form
- that a person or a separate session has to review it before they submit it
- what you tested, what you didn't and what you're unsure of
