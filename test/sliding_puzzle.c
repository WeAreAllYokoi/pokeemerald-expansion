#include "global.h"
#include "sliding_puzzle.h"
#include "test/test.h"

TEST("Every sliding puzzle has each piece once, and starts with some out of place")
{
    u32 puzzleId = 0;
    u32 found = 0;
    u32 loose = 0;

    for (u32 i = 0; i < SLIDING_PUZZLE_COUNT; i++)
        PARAMETRIZE { puzzleId = i; }

    EXPECT(gSlidingPuzzles[puzzleId].gfx != NULL);
    for (u32 row = 0; row < SLIDING_PUZZLE_ROWS; row++)
    {
        for (u32 col = 0; col < SLIDING_PUZZLE_COLS; col++)
        {
            u32 start = gSlidingPuzzles[puzzleId].pieces[row][col];
            u32 piece = start & PUZZLE_PIECE_MASK;

            if (piece == NO_PIECE)
                continue;
            EXPECT_LE(piece, SLIDING_PUZZLE_PIECES);
            EXPECT_EQ(found & (1 << piece), 0);
            found |= 1 << piece;
            if (start & PUZZLE_PIECE_FIXED)
            {
                EXPECT_EQ(piece, GetSlidingPuzzlePieceForSpace(row, col));
                EXPECT_EQ(PUZZLE_TURNS(start), 0);
            }
            else if (piece != GetSlidingPuzzlePieceForSpace(row, col) || PUZZLE_TURNS(start) != 0)
            {
                loose++;
            }
        }
    }
    EXPECT_EQ(found, ((1 << SLIDING_PUZZLE_PIECES) - 1) << 1);
    EXPECT_GT(loose, 0);
}
