#ifndef GUARD_CONSTANTS_ADMG_REGIONS_H
#define GUARD_CONSTANTS_ADMG_REGIONS_H

// Numbers for the regions a hack adds beside Hoenn and Kanto. Each takes a slot, with flags, variables and trainers of
// its own, which are saved, cleared and started over apart from every other region's. gADMG_Regions says which region a
// slot has. The tests use slot 3. Saves keep a slot's state by its number, so don't move a region to another slot once
// players have saves

#define ADMG_REGION_SLOT_JOHTO  0
#define ADMG_REGION_SLOT_ALOLA  1
#define ADMG_REGION_SLOTS       4
#define ADMG_REGION_ROAMERS     2 // Pokémon that can roam each of them at once

// The game clears the first flags of a slot every day
#define ADMG_REGION_DAILY_FLAGS         64
#define ADMG_REGION_STORY_FLAGS         1024 // With the daily ones
#define ADMG_REGION_TRAINERS            512  // Each has a defeat flag, after the story flags. The first number is no trainer
#define ADMG_REGION_FLAGS               1536
#define ADMG_REGION_HIDDEN_ITEM_FLAGS   128
#define ADMG_REGION_VARS                128

// A map stores a hidden item's flag in 13 bits, so these are apart from the others, below Kanto's flags
#define ADMG_REGION_HIDDEN_ITEM_FLAGS_FIRST 0x1A00
#define ADMG_REGION_FLAGS_FIRST             0x2600
#define ADMG_REGION_VARS_FIRST              0x4200
#define ADMG_REGION_TRAINERS_FIRST          0x800

#define ADMG_REGION_HIDDEN_ITEM_FLAGS_LAST  (ADMG_REGION_HIDDEN_ITEM_FLAGS_FIRST + ADMG_REGION_SLOTS * ADMG_REGION_HIDDEN_ITEM_FLAGS - 1)
#define ADMG_REGION_FLAGS_LAST              (ADMG_REGION_FLAGS_FIRST + ADMG_REGION_SLOTS * ADMG_REGION_FLAGS - 1)
#define ADMG_REGION_VARS_LAST               (ADMG_REGION_VARS_FIRST + ADMG_REGION_SLOTS * ADMG_REGION_VARS - 1)
#define ADMG_REGION_TRAINERS_LAST           (ADMG_REGION_TRAINERS_FIRST + ADMG_REGION_SLOTS * ADMG_REGION_TRAINERS - 1)

// Define a region's names with these, counting from 0 in each
#define ADMG_REGION_DAILY_FLAG(slot, n)       (ADMG_REGION_FLAGS_FIRST + (slot) * ADMG_REGION_FLAGS + (n))
#define ADMG_REGION_FLAG(slot, n)             (ADMG_REGION_DAILY_FLAG(slot, n) + ADMG_REGION_DAILY_FLAGS)
#define ADMG_REGION_HIDDEN_ITEM_FLAG(slot, n) (ADMG_REGION_HIDDEN_ITEM_FLAGS_FIRST + (slot) * ADMG_REGION_HIDDEN_ITEM_FLAGS + (n))
#define ADMG_REGION_VAR(slot, n)              (ADMG_REGION_VARS_FIRST + (slot) * ADMG_REGION_VARS + (n))
#define ADMG_REGION_TRAINER(slot, n)          (ADMG_REGION_TRAINERS_FIRST + (slot) * ADMG_REGION_TRAINERS + (n) + 1)

// A trainer's row in its region's table
#define ADMG_REGION_TRAINER_INDEX(trainer)    (((trainer) - ADMG_REGION_TRAINERS_FIRST) % ADMG_REGION_TRAINERS)

// Whose storage system the PCs name
#define ADMG_PC_OWNER_SOMEONE   0
#define ADMG_PC_OWNER_LANETTE   1
#define ADMG_PC_OWNER_BILL      2

// Include each region's own header, from constants/regions/, here
#include "constants/regions/johto.h"

#endif // GUARD_CONSTANTS_ADMG_REGIONS_H
