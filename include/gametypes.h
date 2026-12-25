#ifndef GUARD_GAMETYPES_H
#define GUARD_GAMETYPES_H

#include "gba/types.h"

//
// This header includes typedefs for fields that commonly appear throughout
// the codebase, and which ROM hacks might benefit from being able to widen.
//
// These typedefs were given the underlying type in their name for two reasons:
//
//  - Game Freak wasn't fully consistent about field widths throughout
//    their codebase. For example, when Region Map Sections are persistently
//    stored in savedata, they're stored as 8-bit values; but much of the
//    codebase handles them as 16-bit values.
//
//  - Although Pokemon Emerald doesn't come close to maxing out RAM, it *does*
//    use nearly all of its EEPROM. That is: the vanilla game uses 96% of the
//    flash memory available for storing players' save files, leaving 2172
//    bytes to spare within each of the game's two save files (primary and
//    backup). These spare bytes are not contiguous: SaveBlock1 can only grow
//    by 84 bytes, and SaveBlock2 can only grow by 120 bytes, with the rest
//    of the free space located after the player's PC-boxed Pokemon.
//
//    With so little flash memory to spare, keeping track of how much space
//    you're using is vital -- and so is arranging struct members to minimize
//    compiler-inserted padding. It's easier to deal with this when you can
//    see these types' widths at a glance.
//
// Accordingly, this file generally doesn't contain just single types, but
// rather families of types. For example, the original game saved Region
// Map Sections as u8s, but sometimes handled them as u16s or even s16s and
// ints; and so there are multiple typedefs for Map Sections corresponding
// to each of these types, and each typedef has a name which indicates the
// type the original game used.
//
// A name keeps the width the original game used there. The Map Section
// types below are all 32 bits wide now, whatever their names say.
//

// Map Sections are named areas that can appear in the region map. Each
// individual map can be assigned to a Map Section as appropriate. The
// possible values are in constants/region_map_sections.h.
//
// Met Locations (below) are based on Map Sections, so changing the width of
// mapsec_u8_t changes theirs too.
typedef u32 mapsec_u8_t;
typedef u32 mapsec_u16_t;
typedef s32 mapsec_s16_t;
typedef s32 mapsec_s32_t;

// Met Locations for caught Pokemon use the same values as Map Sections,
// except for the METLOC_ values in constants/region_map_sections.h, which
// have special meanings.
//
// This value appears inside every Pokemon's data, which keeps all 32 bits.
typedef mapsec_u8_t metloc_u8_t;

// Keep nature IDs 32-bit, like species and move IDs
typedef u32 nature_t;

// Map identities are full-width: MAP_ID(group, num); see constants/maps.h.
typedef u32 MapId;

// Trainer IDs (TRAINER_* in constants/opponents.h, Kanto trainers, partners and the special IDs of other battle
// kinds) are content IDs too. The enum only gives them a 32-bit type of their own, so a narrowing is visible.
enum TrainerId
{
    TRAINER_ID_MAX = 0xFFFFFFFF,
};

#endif //GUARD_GAMETYPES_H
