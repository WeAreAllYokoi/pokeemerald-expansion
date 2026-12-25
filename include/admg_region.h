#ifndef GUARD_ADMG_REGION_H
#define GUARD_ADMG_REGION_H

#include "admg_native.h"
#include "constants/admg_regions.h"
#include "constants/items.h"
#include "constants/regions.h"

// Queries for a map's region and FRLG layout, plus setting a region up and starting it over
// Kanto story flags and vars use the separate banks declared in admg_state.h

struct Trainer;

// A region a hack adds beside Hoenn and Kanto
struct ADMG_RegionContent
{
    enum Region region; // REGION_NONE: the slot is free
    const u8 *resetScript; // Sets the flags the region's story starts with, or NULL
    const enum Item *plotItems; // Items its story gives again, which starting it over takes away
    u32 plotItemsCount;
    const struct Trainer *trainers; // trainersCount rows for each difficulty. The first of each is no trainer
    u32 trainersCount;
    const u8 *rivalName; // The name the script special NameRegionRival offers, up to 7 letters
    const u16 *rivalIcon; // The rival on that naming screen, like graphics/naming_screen/rival.png. NULL shows Kanto's
    const u16 *rivalIconPalette;
};

// Fills trainers and trainersCount from a table like Trainer sJohtoTrainers[DIFFICULTY_COUNT][JOHTO_TRAINERS_COUNT]
#define ADMG_REGION_TRAINER_TABLE(table) \
    .trainers = &(table)[0][0], \
    .trainersCount = ARRAY_COUNT((table)[0]) + 0 * sizeof(char[ARRAY_COUNT((table)[0]) <= ADMG_REGION_TRAINERS ? 1 : -1])

extern const struct ADMG_RegionContent gADMG_Regions[ADMG_REGION_SLOTS];

// The slot of a region a hack adds, or ADMG_REGION_SLOTS for any other
ADMG_NATIVE_ENTRY ADMG_Word ADMG_GetRegionSlot(ADMG_Word region);

// TRUE while the player is in a region a hack adds, where Hoenn's and Kanto's progress mustn't change
bool32 ADMG_IsInAddedRegion(void);

// The rival's name in the region the player is in, or NULL if it isn't one a hack adds
u8 *ADMG_GetRegionRivalName(void);

// TRUE in an FRLG build, or when the loaded map has an FRLG layout
ADMG_NATIVE_ENTRY bool32 ADMG_IsFrlgContext(void);

// Script-facing wrapper for ADMG_IsFrlgContext, which specials call through a u16 ABI
u16 ADMG_ScriptIsFrlgContext(void);

// Get a map's region from its map section, including added sections
// Return REGION_NONE if the map cannot be loaded
ADMG_NATIVE_ENTRY ADMG_Word ADMG_GetMapRegion(ADMG_Word mapId);

// A named entry for GetCurrentRegion, which is otherwise inline
ADMG_NATIVE_ENTRY ADMG_Word ADMG_GetCurrentRegion(void);

enum ADMG_RegionInitResult
{
    ADMG_REGION_INITIALIZED,         // The region's reset ran now
    ADMG_REGION_ALREADY_INITIALIZED, // Already initialized in this save; nothing changed
    ADMG_REGION_INIT_REFUSED,        // Another region, an FRLG build, no SaveBlock1, CB2_NewGame, or a moment below
};

// Set up Kanto, or a region a hack adds, once per save in an Emerald build
// Its reset script uses the region's own flags and vars, leaving the other regions' alone
// Not from a map script, which it would end early
// Refuse while CB2_NewGame is active or SaveBlock1 is unavailable
// Record completion in the saved gADMG_RegionalContext bits
ADMG_NATIVE_ENTRY ADMG_Word ADMG_InitRegionalContent(ADMG_Word region);

// Start a region over in the running save. The other regions, the party, storage, bag, money and the player's position
// stay
// Warp the player afterwards if they're in the region: the loaded map keeps the people and items it had
// Not for a map script, which it would end early
// Return ADMG_REGION_INITIALIZED, or refuse as described here
//
// Kanto: clear its flags, vars, rematches and services, then initialize it again. A Pokémon in the Route 5 Day Care is
// lost. It refuses as ADMG_InitRegionalContent does; don't call it in a battle or a Kanto Safari Game, which it doesn't end
//
// Hoenn: clear its flags, vars, rematches, roamers, TV shows, the player's secret base and room decorations, and replant
// its berries, as a new game does. The plot items its story gives again leave the bag and the PC, except METEORITE and
// SS_TICKET, which Kanto's has too. The story begins only from MAP_INSIDE_OF_TRUCK: send the player there. These stay:
// - what Kanto shares: the Day Care, clock, Running Shoes, National Pokédex, Mystery Gift, ribbons and daily counters
// - the player's career: Hall of Fame, Battle Frontier, museum paintings, game statistics, the Cycling Road record, and the
//   ferries tickets have opened
// - owned decorations, and secret bases from record mixing
// - the PokéNav, once a region a hack adds is set up, because its story may have given it
// - flags and vars named UNUSED, where mods keep their own. One a hack has given a name is cleared with the story
// It refuses when ADMG_CanChangeBelongings is FALSE and during a contest
//
// A region a hack adds: clear its slot, take its plot items from the bag and the PC, then initialize it again. It
// refuses as ADMG_InitRegionalContent does, and when ADMG_CanChangeBelongings is FALSE
ADMG_NATIVE_ENTRY ADMG_Word ADMG_RestartRegionalContent(ADMG_Word region);

// Check the saved initialization bit; return FALSE for an out-of-range region
ADMG_NATIVE_ENTRY bool32 ADMG_IsRegionInitialized(ADMG_Word region);

#endif // GUARD_ADMG_REGION_H
