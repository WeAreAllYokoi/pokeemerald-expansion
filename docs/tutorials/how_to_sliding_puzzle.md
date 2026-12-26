# How to add a picture puzzle

The puzzle screen shows a picture cut into 16 pieces. The player picks up the loose ones, turns them and puts them where
they belong. The four in the Ruins of Alph work this way.

## Draw the picture

Make a 128×128 indexed PNG with the 16 colors in `graphics/sliding_puzzle/cursor_tiles.pal`, in that order, and save it
as `graphics/sliding_puzzle/puzzles/my_picture.png`. The game uses each pixel's color number and that file's colors, not
the PNG's own. The first color is transparent, and the fourth glows when the player solves the puzzle. The screen cuts
the picture into 4 rows of 4 pieces, each 32×32.

## Add it to the table

Add a constant above `SLIDING_PUZZLE_COUNT` in `include/constants/sliding_puzzles.h`:

```diff
     SLIDING_PUZZLE_HO_OH,
+    SLIDING_PUZZLE_MY_PICTURE,
     SLIDING_PUZZLE_COUNT,
```

Then add the picture and where its pieces start to `src/data/sliding_puzzles.h`:

```c
static const u32 sMyPicturePuzzle_Gfx[] = INCGFX_U32("graphics/sliding_puzzle/puzzles/my_picture.png", ".4bpp.smol", "-mwidth 4 -mheight 4");
```

```c
    [SLIDING_PUZZLE_MY_PICTURE] =
    {
        .gfx = sMyPicturePuzzle_Gfx,
        .pieces =
        {
            {LOOSE(6, 90),  FIXED(1),  NO_PIECE,  FIXED(3),  FIXED(4),  NO_PIECE},
            {NO_PIECE,      FIXED(5),  NO_PIECE,  FIXED(7),  FIXED(8),  LOOSE(11, 180)},
            {NO_PIECE,      NO_PIECE,  FIXED(10), NO_PIECE,  FIXED(12), NO_PIECE},
            {LOOSE(2, 270), FIXED(13), FIXED(14), FIXED(15), FIXED(16), LOOSE(9, 90)},
        },
    },
```

The picture fills the middle four columns. The first and last columns are for loose pieces.

| Write | For |
|---|---|
| `FIXED(n)` | A piece that's in its place from the start. The player can't move it |
| `LOOSE(n, degrees)` | A piece the player can move, turned clockwise by 0, 90, 180 or 270 degrees |
| `NO_PIECE` | An empty space |

Pieces are numbered from 1 to 16, left to right and then down. Use each number once. `test/sliding_puzzle.c` checks every
puzzle in the table.

## Show it from a script

```
	slidingpuzzle SLIDING_PUZZLE_MY_PICTURE
	goto_if_eq VAR_RESULT, FALSE, MyTown_EventScript_PuzzleQuit
```

`VAR_RESULT` is `TRUE` if the player solved it and `FALSE` if they quit. The puzzle starts over each time, so set a flag
when it's solved. To show the finished picture afterwards, add `TRUE`:

```
	slidingpuzzle SLIDING_PUZZLE_MY_PICTURE, TRUE
```

`data/maps/RuinsOfAlph_PuzzleAndRewardChambers_hns/scripts.inc` has four whole examples.
