#ifndef GUARD_ROAMER_H
#define GUARD_ROAMER_H

#include "constants/admg_regions.h"

// ROAMER_COUNT records live in SaveBlock1. The Kanto roamer is one extra
// record, kept in gADMG_KantoServices, and is only met on Kanto maps.
// Those of the regions a hack adds follow, by slot, in gADMG_RegionRoamers.
#define ADMG_KANTO_ROAMER_INDEX ROAMER_COUNT
#define ADMG_REGION_ROAMERS_FIRST (ADMG_KANTO_ROAMER_INDEX + 1)
#define ADMG_TOTAL_ROAMER_COUNT (ADMG_REGION_ROAMERS_FIRST + ADMG_REGION_SLOTS * ADMG_REGION_ROAMERS)

// A row of a region's roamerRoutes: a map, then where a roamer there can go next. MAP_UNDEFINED fills the row
#define ADMG_ROAMER_ROUTE_MAPS 7

void DeactivateAllRoamers(void);
void InitRoamer(void);
void UpdateLocationHistoryForRoamer(void);
void RoamerMoveToOtherLocationSet(u32 roamerIndex);
void RoamerMove(u32 roamerIndex);
bool8 IsRoamerAt(u32 roamerIndex, MapId mapId);
void CreateRoamerMonInstance(u32 roamerIndex);
bool8 TryStartRoamerEncounter(void);
void UpdateRoamerHPStatus(struct Pokemon *mon);
void SetRoamerInactive(u32 roamerIndex);
void GetRoamerLocation(u32 roamerIndex, MapId *mapId);
bool8 TryAddRoamer(enum Species species, u8 level);
void MoveAllRoamersToOtherLocationSets(void);
void MoveAllRoamers(void);
struct Roamer *GetRoamer(u32 roamerIndex);
// Lets a Pokémon loose in a region a hack adds. FALSE if the region has no roamerRoutes or no room for another
bool32 ADMG_AddRegionRoamer(enum Region region, enum Species species, u32 level);
void ADMG_RemoveRegionRoamers(enum Region region);

extern u8 gEncounteredRoamerIndex;

#endif // GUARD_ROAMER_H
