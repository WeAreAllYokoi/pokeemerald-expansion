#ifndef GUARD_WILD_ENCOUNTER_H
#define GUARD_WILD_ENCOUNTER_H

#include "rtc.h"
#include "admg_native.h"
#include "constants/wild_encounter.h"
#include "wild_encounter_ow.h"

#define HEADER_NONE 0xFFFFFFFF
#define MAX_WILD_MON_SLOTS 64
#define WILD_CHANCE_TOTAL 10000

enum WildPokemonArea {
    WILD_AREA_LAND,
    WILD_AREA_WATER,
    WILD_AREA_ROCKS,
    WILD_AREA_FISHING,
    WILD_AREA_HIDDEN
};

struct WildPokemon
{
    u8 minLevel;
    u8 maxLevel;
    enum Species species;
};

// A table of its own length has numSlots and chances. In the others numSlots is 0, and the area's NUM_*_ENCOUNTER_SLOTS and
// ENCOUNTER_CHANCE_* apply; read chances only when numSlots isn't 0.
struct WildPokemonInfo
{
    u8 encounterRate;
    u8 numSlots; // at most MAX_WILD_MON_SLOTS
    const struct WildPokemon *wildPokemon;
    const u16 *chances; // One for each slot, in hundredths of a percent. For fishing, each rod's slots follow the last one's and add up to WILD_CHANCE_TOTAL
};

struct WildEncounterTypes
{
    const struct WildPokemonInfo *landMonsInfo;
    const struct WildPokemonInfo *waterMonsInfo;
    const struct WildPokemonInfo *rockSmashMonsInfo;
    const struct WildPokemonInfo *fishingMonsInfo;
    const struct WildPokemonInfo *hiddenMonsInfo;
};

struct WildPokemonHeader
{
    MapId mapId;
    const struct WildEncounterTypes encounterTypes[TIMES_OF_DAY_COUNT];
};


extern const struct WildPokemonHeader gWildMonHeaders[];
extern const u8 gWildMonHeaderVersions[];
extern const struct WildPokemonHeader gBattlePikeWildMonHeaders[];
extern const struct WildPokemonHeader gBattlePyramidWildMonHeaders[];
extern const struct WildPokemon gWildFeebas;
extern const struct WildPokemonInfo gWildFeebasInfo;
extern bool8 gIsFishingEncounter;
extern bool8 gIsSurfingEncounter;
extern u8 gChainFishingDexNavStreak;

u32 GetWildMonSlotCount(const struct WildPokemonInfo *wildMonInfo, enum WildPokemonArea area);
u32 ChooseWildMonIndex(const struct WildPokemonInfo *wildMonInfo, enum WildPokemonArea area); // Not for fishing, which needs a rod
u8 ChooseWildMonLevel(const struct WildPokemonInfo *wildMonInfo, u8 wildMonIndex, enum WildPokemonArea area);
bool8 StandardWildEncounter(u16 curMetatileBehavior, u16 prevMetatileBehavior);
bool8 SweetScentWildEncounter(void);
bool8 DoesCurrentMapHaveFishingMons(void);
void FishingWildEncounter(u8 rod);
u32 GetLocalWildMon(bool8 *isWaterMon);
u32 GetLocalWaterMon(void);
bool8 UpdateRepelCounter(void);
bool8 IsWildLevelAllowedByRepel(u8 wildLevel);
bool8 IsAbilityAllowingEncounter(u8 level);
bool8 TryDoDoubleWildBattle(void);
u32 CalculateChainFishingShinyRolls(void);
void CreateWildMon(enum Species species, u8 level);
bool8 TryGenerateWildMon(const struct WildPokemonInfo *wildMonInfo, enum WildPokemonArea area, u8 flags);
bool8 AreLegendariesInSootopolisPreventingEncounters(void);
ADMG_NATIVE_ENTRY u32 GetCurrentMapWildMonHeaderId(void);
ADMG_NATIVE_ENTRY u32 ADMG_GetWildEncounterHeaderCount(void);
ADMG_NATIVE_ENTRY u32 ADMG_FindWildEncounterHeader(u32 mapId);
ADMG_NATIVE_ENTRY u32 ADMG_FindWildMonHeaderForMap(u32 mapId);
ADMG_NATIVE_ENTRY u32 ADMG_GetEffectiveEncounterTime(u32 headerId, u32 area);
ADMG_NATIVE_ENTRY const struct WildPokemonInfo *ADMG_GetEffectiveEncounterInfo(u32 headerId, u32 area);
ADMG_NATIVE_ENTRY u32 ADMG_GetWildEncounterSlotCount(u32 area);
ADMG_NATIVE_ENTRY u32 ADMG_GetTimeEncounterFallback(void);
ADMG_NATIVE_ENTRY u32 ADMG_GenerateEffectiveEncounter(u32 area, u32 rod);
bool8 CheckFeebasAtCoords(s16 x, s16 y);
u32 ChooseWildMonIndex_Land(void);
u32 ChooseWildMonIndex_Water(void);
u32 ChooseWildMonIndex_Rocks(void);
u32 ChooseHiddenMonIndex(void);
bool32 MapHasNoEncounterData(void);
enum TimeOfDay GetTimeOfDayForEncounters(u32 headerId, enum WildPokemonArea area);
const struct WildPokemonInfo *GetWildMonInfoAtTime(u32 headerId, enum TimeOfDay timeOfDay, enum WildPokemonArea area);

u32 ChooseWildMonIndexForMatchCall(const struct WildPokemonInfo *wildMonInfo, enum WildPokemonArea area);
u8 GetLandEncounterSlotForMatchCall(void);
u8 GetWaterEncounterSlotForMatchCall(void);

#endif // GUARD_WILD_ENCOUNTER_H
