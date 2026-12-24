# Writing guide

For comments, commit messages, pull requests and documentation, whoever or whatever writes them. The
[style guide](STYLEGUIDE.md) covers how comments are formatted.

## Write for the next person

Picture someone fixing a bug here a year from now. They know C, but they don't know this code and never saw the
conversation that produced it.

- Use plain words and short sentences. Name the function, value or event you mean.
- Say it once. Cut anything the reader wouldn't miss.
- Don't sell the change. Leave out words like "robust", "seamless" and "comprehensive".
- Don't write about how the work was done: no "as requested", "Phase 2" or "now fixed".

## Comments

Write one when the code can't explain itself: a reason, a limit, an order that matters, or a bug that would come back. Good
names do the rest.

```c
// Bad: repeats the code.
// Return FALSE if the party count is zero.
if (partyCount == 0)
    return FALSE;

// Bad: sounds careful, says nothing.
// Robustly handle the edge case to ensure proper behavior.
if (partyCount == 0)
    return FALSE;

// Good: gives the reason.
// A new game can reach this menu before the player has a Pokémon.
if (partyCount == 0)
    return FALSE;
```

Then check it against the code:

- **Is it true?** Read the whole function, not only its name. If the comment says a value is checked, find the check.
- **Is it exact?** "When the player enters a new map" is better than "when the map changes".
- **Is it true now?** Describe what the code does today, not what a later change will do.
- **Does it cover what it sits above?** A comment over a block should fit the whole block.

When you change code, update its comments. When you rewrite a comment, keep the facts that are still true.

## Commit messages and pull requests

The title says what changed. The text says why, and what someone needs to know before they build on it.

> **Bad:** Fix various issues and improve code quality
>
> **Good:** Stop the debug menu crashing on a switch with no name

Describe what the change does for the game or the person reading the code. "Makes the check pass" isn't a reason.

If you didn't test something, say so.

## Documentation

Say what the reader will be able to do, then give the steps in order. Try every command before you write it down. Link to a
fuller explanation instead of repeating it.

## Before you submit

Read it as if someone else wrote it. If you have to read a sentence twice, rewrite it.
