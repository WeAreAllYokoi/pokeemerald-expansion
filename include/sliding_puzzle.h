#ifndef GUARD_SLIDING_PUZZLE_H
#define GUARD_SLIDING_PUZZLE_H

#include "constants/sliding_puzzles.h"

// The picture fills the middle 4 columns. The first and last columns hold loose pieces
#define SLIDING_PUZZLE_ROWS   4
#define SLIDING_PUZZLE_COLS   6
#define SLIDING_PUZZLE_PIECES 16

// What's in a space when the puzzle starts. Pieces are numbered from 1, left to right and then down
#define PUZZLE_PIECE_MASK     0x1F
#define PUZZLE_PIECE_FIXED    0x80
#define PUZZLE_TURNS_SHIFT    5
#define PUZZLE_TURNS(piece)   (((piece) >> PUZZLE_TURNS_SHIFT) & 3)
#define NO_PIECE              0
#define FIXED(n)              ((n) | PUZZLE_PIECE_FIXED)                       // Can't be moved. It's in its own place
#define LOOSE(n, degrees)     ((n) | ((degrees) / 90) << PUZZLE_TURNS_SHIFT) // Turned clockwise by 0, 90, 180 or 270

struct SlidingPuzzle
{
    const u32 *gfx;
    u8 pieces[SLIDING_PUZZLE_ROWS][SLIDING_PUZZLE_COLS];
};

extern const struct SlidingPuzzle gSlidingPuzzles[SLIDING_PUZZLE_COUNT];

u32 GetSlidingPuzzlePieceForSpace(u32 row, u32 col);

#endif // GUARD_SLIDING_PUZZLE_H
