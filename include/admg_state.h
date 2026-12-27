#ifndef ADMG_STATE_H
#define ADMG_STATE_H

#include "global.h"
#include "admg_native.h"
#include "constants/admg_regions.h"
#include "constants/admg_state_ids.h"
#include "constants/trainer_tower.h"

/* Checked interfaces retain a success channel independent of the stored value.
 * Producers must use the wide ID before narrowing. Zero flags are intentional
 * no-ops; variable literals require explicit permission from the operand type. */
ADMG_NATIVE_ENTRY bool8 ADMG_TryReadFlag(u32 id, bool8 *value);
ADMG_NATIVE_ENTRY bool8 ADMG_TryReadVar(u32 id, u32 *value, bool8 allowLiteral);
ADMG_NATIVE_ENTRY bool8 ADMG_TryReadVarIndex(u32 id, u32 count, u32 *value);
ADMG_NATIVE_ENTRY bool8 ADMG_IsMapIdValid(MapId mapId);
// A map whose header can be loaded: a base map, or an added map whose mod is present (a removed mod's maps keep
// their IDs but have no header). Unlike ADMG_IsMapIdValid it records nothing.
bool32 ADMG_IsMapLoadable(MapId mapId);
ADMG_NATIVE_ENTRY bool8 ADMG_TryGetObjectEventId(u32 localId, u8 *objectId);
ADMG_NATIVE_ENTRY bool8 ADMG_TryGetObjectEventFlagId(u32 localId, MapId mapId, u16 *flagId);
ADMG_NATIVE_ENTRY bool8 ADMG_TryReadObjectGraphicsVar(u32 slot, u32 *value);
ADMG_NATIVE_ENTRY bool8 ADMG_IsFlagIdValid(u32 id);
ADMG_NATIVE_ENTRY bool8 ADMG_IsFlagClear(u32 id);
ADMG_NATIVE_ENTRY bool8 ADMG_TryGetIndexedFlagId(u32 first, u32 index, u32 count, u32 stride, u16 *id);
ADMG_NATIVE_ENTRY bool8 ADMG_TryGetIndexedVarId(u32 first, u32 index, u32 count, u32 stride, u16 *id);
ADMG_NATIVE_ENTRY bool8 ADMG_TryGetFlagFromTable(const u16 *flags, u32 index, u32 count, u16 *id);
ADMG_NATIVE_ENTRY bool8 ADMG_TryReadLegacyTrainerFlag(u32 trainerId, bool8 *value);
ADMG_NATIVE_ENTRY bool8 ADMG_TryReadCurrentTrainerFlag(bool8 *value);
ADMG_NATIVE_ENTRY bool8 ADMG_TryReadTrainerFlagFromScript(const u8 *data, bool8 *value);
ADMG_NATIVE_ENTRY u32 *ADMG_GetVarSpan(u32 id, u32 words);
ADMG_NATIVE_ENTRY u8 *ADMG_GetRegionalFlagPointer(u16 id);
ADMG_NATIVE_ENTRY u32 *ADMG_GetRegionalVarPointer(u16 id);
ADMG_NATIVE_ENTRY bool8 ADMG_ReadHiddenItemFlag(u32 offset, bool8 *collected);
ADMG_NATIVE_ENTRY void ADMG_InitRegionalEventData(void);
// Clear Kanto's flags, vars and services; the rematches are ADMG_InitializeNativeRematchGameState's
void ADMG_ClearKantoProgress(void);
// Clear Hoenn's flags and vars, but for temporary ones, what Kanto shares, unused ones, and the record of the player's career
void ADMG_ClearHoennProgress(void);
// Clear what a save keeps for the region in a slot
void ADMG_ClearRegionProgress(u32 slot);
ADMG_NATIVE_ENTRY void ADMG_ClearRegionalDailyFlags(void);
ADMG_NATIVE_ENTRY void ADMG_StateAccessRejected(u32 id, const char *operation);
/* Native-special status remains independent of data. A generation snapshot
 * survives nested checks and abandoned calls without retaining stack pointers.
 * The counter saturates instead of wrapping into a false success. */
ADMG_NATIVE_ENTRY u64 ADMG_BeginStateAccessCheck(void);
ADMG_NATIVE_ENTRY bool8 ADMG_EndStateAccessCheck(u64 generation);

/* Guard the complete backing object before a production consumer dereferences
 * or passes it on. Void consumers omit the failure return value. */
#define ADMG_REQUIRE_VAR_SPAN(identifier, wordCount, ...) \
    ({ \
        u32 admg_span_id = (identifier); \
        u32 *admg_span = ADMG_GetVarSpan(admg_span_id, (wordCount)); \
        if (admg_span == NULL) \
        { \
            ADMG_StateAccessRejected(admg_span_id, __func__); \
            return __VA_ARGS__; \
        } \
        admg_span; \
    })

/* A valid stored word is not necessarily a valid index. Keep the named read
 * and its status separate; reject before a caller indexes or performs effects. */
#define ADMG_VAR_INDEX(identifier, count, ...) \
    ({ \
        u32 admg_index_value; \
        if (!ADMG_TryReadVarIndex((identifier), (count), &admg_index_value)) \
            return __VA_ARGS__; \
        admg_index_value; \
    })

/* Preflight a complete identifier range before a consumer produces output or
 * changes state. Reuse the wide, owner-aware indexed producer for every ID. */
#define ADMG_REQUIRE_FLAG_RANGE(first, count, stride, ...) \
    do { \
        u32 admg_flag_first = (first), admg_flag_count = (count), admg_flag_stride = (stride); \
        for (u32 admg_flag_index = 0; admg_flag_index < admg_flag_count; ++admg_flag_index) \
        { \
            u16 admg_flag_id; \
            if (!ADMG_TryGetIndexedFlagId(admg_flag_first, admg_flag_index, admg_flag_count, admg_flag_stride, &admg_flag_id)) \
                return __VA_ARGS__; \
        } \
    } while (0)

// Keep these banks outside the legacy save roots
// Of the banks declared here, native save slots include Kanto flags and vars,
// Union Room visibility, regional context, Kanto services and the added regions' state
// Scratch and feature-binding banks are not included; mod persistence is separate
extern u8 gADMG_KantoFlags[288];
extern u32 gADMG_KantoVars[224];
extern u8 gADMG_UnionVisibility[2];
extern u32 gADMG_RegionalContext[1];
extern u8 gADMG_NativeSpecialScratch[1];
extern u32 gADMG_TextColorScratch[2];
extern u8 gADMG_FeatureBindingFlags[(ADMG_STATE_FEATURE_BINDING_FLAGS_COUNT + 7) / 8];
extern u32 gADMG_FeatureBindingVars[ADMG_STATE_FEATURE_BINDING_VARS_COUNT];

// FireRed's per-run service state keeps its own saved section so SaveBlock1's
// layout stays the same in every build
struct ADMG_KantoServices
{
    u32 towerChallengeId;
    struct TrainerTower trainerTower[NUM_TOWER_CHALLENGE_TYPES];
    u8 rivalName[PLAYER_NAME_LENGTH + 1];
    struct DaycareMon route5DayCareMon;
    struct Roamer kantoRoamer;
};

extern struct ADMG_KantoServices gADMG_KantoServices;

// What a save keeps for a region a hack adds. Every slot is saved, used or not, so adding a region moves nothing
struct ADMG_RegionState
{
    u8 flags[ADMG_REGION_FLAGS / 8]; // Daily flags, the other story flags, then trainers' defeat flags
    u8 hiddenItemFlags[ADMG_REGION_HIDDEN_ITEM_FLAGS / 8];
    u32 vars[ADMG_REGION_VARS];
    // For the region's own scripts to set and print: {RIVAL} shows Hoenn's or Kanto's
    u8 rivalName[PLAYER_NAME_LENGTH + 1];
};

extern struct ADMG_RegionState gADMG_RegionStates[ADMG_REGION_SLOTS];

// A section of its own, so a save from before it still loads
extern struct Roamer gADMG_RegionRoamers[ADMG_REGION_SLOTS][ADMG_REGION_ROAMERS];

// FireRed builds keep this state inside SaveBlock1; every other build uses the saved section
#if IS_FRLG && FREE_TRAINER_TOWER == FALSE
#define ADMG_TOWER_CHALLENGE_ID (gSaveBlock1Ptr->towerChallengeId)
#define ADMG_TRAINER_TOWER (gSaveBlock1Ptr->trainerTower)
#else
#define ADMG_TOWER_CHALLENGE_ID (gADMG_KantoServices.towerChallengeId)
#define ADMG_TRAINER_TOWER (gADMG_KantoServices.trainerTower)
#endif
#if IS_FRLG
#define ADMG_RIVAL_NAME (gSaveBlock1Ptr->rivalName)
#define ADMG_ROUTE5_DAYCARE_MON (gSaveBlock1Ptr->route5DayCareMon)
#else
#define ADMG_RIVAL_NAME (gADMG_KantoServices.rivalName)
#define ADMG_ROUTE5_DAYCARE_MON (gADMG_KantoServices.route5DayCareMon)
#endif

struct ADMG_SaveRegion;
// Describe the ADMG_SAVE_REGIONAL_REGIONS sections included in native saves
u32 ADMG_GetRegionalSaveRegions(struct ADMG_SaveRegion *regions);

#endif
