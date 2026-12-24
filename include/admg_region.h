#ifndef GUARD_ADMG_REGION_H
#define GUARD_ADMG_REGION_H

#include "admg_native.h"

// Queries for a map's region and FRLG layout, plus setting Kanto up and starting either region over
// Kanto story flags and vars use the separate banks declared in admg_state.h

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

// Initialize Kanto's retained story flags and vars once per save in an Emerald build
// EventScript_ResetAllMapFlagsFrlg uses the Kanto bank, leaving Hoenn flags and vars alone
// Refuse while CB2_NewGame is active or SaveBlock1 is unavailable
// Record completion in the saved gADMG_RegionalContext bits
ADMG_NATIVE_ENTRY ADMG_Word ADMG_InitRegionalContent(ADMG_Word region);

// Start a region over in the running save. The other region, the party, storage, bag, money and the player's position stay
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
// - flags and vars named UNUSED, where mods keep their own. One a hack has given a name is cleared with the story
// It refuses when ADMG_CanChangeBelongings is FALSE and during a contest
ADMG_NATIVE_ENTRY ADMG_Word ADMG_RestartRegionalContent(ADMG_Word region);

// Check the saved initialization bit; return FALSE for an out-of-range region
ADMG_NATIVE_ENTRY bool32 ADMG_IsRegionInitialized(ADMG_Word region);

#endif // GUARD_ADMG_REGION_H
