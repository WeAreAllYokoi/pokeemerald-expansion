// The pictures for the puzzle screen in src/sliding_puzzle.c. See docs/tutorials/how_to_sliding_puzzle.md

static const u32 sKabutoPuzzle_Gfx[] = INCGFX_U32("graphics/sliding_puzzle/puzzles/kabuto.png", ".4bpp.smol", "-mwidth 4 -mheight 4");
static const u32 sOmanytePuzzle_Gfx[] = INCGFX_U32("graphics/sliding_puzzle/puzzles/omanyte.png", ".4bpp.smol", "-mwidth 4 -mheight 4");
static const u32 sAerodactylPuzzle_Gfx[] = INCGFX_U32("graphics/sliding_puzzle/puzzles/aerodactyl.png", ".4bpp.smol", "-mwidth 4 -mheight 4");
static const u32 sHoOhPuzzle_Gfx[] = INCGFX_U32("graphics/sliding_puzzle/puzzles/ho_oh.png", ".4bpp.smol", "-mwidth 4 -mheight 4");

const struct SlidingPuzzle gSlidingPuzzles[SLIDING_PUZZLE_COUNT] =
{
    [SLIDING_PUZZLE_KABUTO] =
    {
        .gfx = sKabutoPuzzle_Gfx,
        .pieces =
        {
            {LOOSE(6, 90),  FIXED(1),  NO_PIECE,  FIXED(3),  FIXED(4),  NO_PIECE},
            {NO_PIECE,      FIXED(5),  NO_PIECE,  FIXED(7),  FIXED(8),  LOOSE(11, 180)},
            {NO_PIECE,      NO_PIECE,  FIXED(10), NO_PIECE,  FIXED(12), NO_PIECE},
            {LOOSE(2, 270), FIXED(13), FIXED(14), FIXED(15), FIXED(16), LOOSE(9, 90)},
        },
    },
    [SLIDING_PUZZLE_OMANYTE] =
    {
        .gfx = sOmanytePuzzle_Gfx,
        .pieces =
        {
            {LOOSE(9, 0),   NO_PIECE,      FIXED(2), FIXED(3),      FIXED(4),  LOOSE(11, 90)},
            {NO_PIECE,      FIXED(5),      FIXED(6), LOOSE(12, 90), NO_PIECE,  LOOSE(14, 180)},
            {LOOSE(8, 0),   NO_PIECE,      NO_PIECE, NO_PIECE,      NO_PIECE,  LOOSE(13, 270)},
            {LOOSE(1, 270), LOOSE(7, 180), NO_PIECE, FIXED(15),     FIXED(16), LOOSE(10, 0)},
        },
    },
    [SLIDING_PUZZLE_AERODACTYL] =
    {
        .gfx = sAerodactylPuzzle_Gfx,
        .pieces =
        {
            {LOOSE(14, 180), NO_PIECE,  NO_PIECE,       FIXED(3),  FIXED(4),  NO_PIECE},
            {NO_PIECE,       NO_PIECE,  LOOSE(10, 270), FIXED(7),  FIXED(8),  LOOSE(16, 270)},
            {LOOSE(2, 270),  FIXED(9),  NO_PIECE,       FIXED(11), FIXED(12), LOOSE(5, 90)},
            {LOOSE(1, 180),  FIXED(13), NO_PIECE,       FIXED(15), NO_PIECE,  LOOSE(6, 180)},
        },
    },
    [SLIDING_PUZZLE_HO_OH] =
    {
        .gfx = sHoOhPuzzle_Gfx,
        .pieces =
        {
            {LOOSE(15, 180), NO_PIECE, LOOSE(14, 90), FIXED(3), FIXED(4),  LOOSE(1, 270)},
            {LOOSE(13, 180), NO_PIECE, FIXED(6),      FIXED(7), NO_PIECE,  LOOSE(10, 270)},
            {LOOSE(2, 270),  NO_PIECE, NO_PIECE,      NO_PIECE, FIXED(12), LOOSE(9, 0)},
            {LOOSE(8, 90),   NO_PIECE, LOOSE(5, 180), NO_PIECE, FIXED(16), LOOSE(11, 270)},
        },
    },
};
