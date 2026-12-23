#ifndef GUARD_ADMG_REGION_H
#define GUARD_ADMG_REGION_H

#include "admg_native.h"

// Queries for a map's region and FRLG layout, plus setting Kanto up and starting it over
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
    ADMG_REGION_INITIALIZED,         // The Kanto reset ran now
    ADMG_REGION_ALREADY_INITIALIZED, // Already initialized in this save; nothing changed
    ADMG_REGION_INIT_REFUSED,        // Not Kanto, an FRLG build, no SaveBlock1, or CB2_NewGame is active
};

// Initialize Kanto's retained story flags and vars once per save in an Emerald build
// EventScript_ResetAllMapFlagsFrlg uses the Kanto bank, leaving Hoenn flags and vars alone
// Refuse while CB2_NewGame is active or SaveBlock1 is unavailable
// Record completion in the saved gADMG_RegionalContext bits
ADMG_NATIVE_ENTRY ADMG_Word ADMG_InitRegionalContent(ADMG_Word region);

// Start Kanto over in the running save: clear its flags, vars, rematches and services, then initialize it again
// Hoenn, the party, storage, bag, money and the player's position stay; a Pokémon in the Route 5 Day Care is lost
// Warp the player afterwards if they're in Kanto: the loaded map keeps the people and items it had
// Not for a map script, which it would end early, nor during a battle or a Kanto Safari Game, which it doesn't end
// Return ADMG_REGION_INITIALIZED, or refuse as ADMG_InitRegionalContent does
ADMG_NATIVE_ENTRY ADMG_Word ADMG_RestartRegionalContent(ADMG_Word region);

// Check the saved initialization bit; return FALSE for an out-of-range region
ADMG_NATIVE_ENTRY bool32 ADMG_IsRegionInitialized(ADMG_Word region);

#endif // GUARD_ADMG_REGION_H
