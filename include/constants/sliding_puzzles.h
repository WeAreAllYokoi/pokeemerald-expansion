#ifndef GUARD_CONSTANTS_SLIDING_PUZZLES_H
#define GUARD_CONSTANTS_SLIDING_PUZZLES_H

#include "constants/global.h"

// The pictures are in src/data/sliding_puzzles.h
enum __attribute__((packed)) SlidingPuzzleId
{
    SLIDING_PUZZLE_KABUTO,
    SLIDING_PUZZLE_OMANYTE,
    SLIDING_PUZZLE_AERODACTYL,
    SLIDING_PUZZLE_HO_OH,
    SLIDING_PUZZLE_COUNT,
};

#endif // GUARD_CONSTANTS_SLIDING_PUZZLES_H
