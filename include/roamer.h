#ifndef GUARD_ROAMER_H
#define GUARD_ROAMER_H

// ROAMER_COUNT records live in SaveBlock1. The Kanto roamer is one extra
// record, kept in gADMG_KantoServices, and is only met on Kanto maps.
#define ADMG_KANTO_ROAMER_INDEX ROAMER_COUNT
#define ADMG_TOTAL_ROAMER_COUNT (ROAMER_COUNT + 1)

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

extern u8 gEncounteredRoamerIndex;

#endif // GUARD_ROAMER_H
