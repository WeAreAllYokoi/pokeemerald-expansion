#include "global.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "admg_state.h"
#include "admg_native_save.h"
#include "admg_rematch_state.h"
#include "overworld.h"
#include "data/admg_state_routes.h"
#include "constants/characters.h"
#include "constants/map_groups.h"
#include "data/map_group_count.h"

_Static_assert(ARRAY_COUNT(MAP_GROUP_COUNT) == MAP_GROUPS_COUNT + 1, "map counts must match the generated map groups");

EWRAM_DATA u8 gADMG_KantoFlags[288] = {0};
// Kanto's per-run service state (Trainer Tower, rival name, Route 5 day care, roamer)
EWRAM_DATA struct ADMG_KantoServices gADMG_KantoServices = {0};
EWRAM_DATA u32 gADMG_KantoVars[224] = {0};
EWRAM_DATA u8 gADMG_UnionVisibility[2] = {0};
EWRAM_DATA u8 gADMG_NativeSpecialScratch[1] = {0};
EWRAM_DATA u32 gADMG_TextColorScratch[2] = {0};
EWRAM_DATA u8 gADMG_FeatureBindingFlags[(ADMG_STATE_FEATURE_BINDING_FLAGS_COUNT + 7) / 8] = {0};
EWRAM_DATA u32 gADMG_FeatureBindingVars[ADMG_STATE_FEATURE_BINDING_VARS_COUNT] = {0};
EWRAM_DATA struct ADMG_RegionState gADMG_RegionStates[ADMG_REGION_SLOTS] = {0};
EWRAM_DATA struct Roamer gADMG_RegionRoamers[ADMG_REGION_SLOTS][ADMG_REGION_ROAMERS] = {0};
// Saved bits reserved for regional content initialization
EWRAM_DATA u32 gADMG_RegionalContext[1] = {0};
_Static_assert(ADMG_REGION_STORY_FLAGS + ADMG_REGION_TRAINERS == ADMG_REGION_FLAGS, "a region's flags are its story flags and its trainers' defeat flags");
_Static_assert(ADMG_REGION_HIDDEN_ITEM_FLAGS_LAST < ADMG_STATE_KANTO_NATIVE_FLAGS_FIRST, "the added regions' hidden item flags run into Kanto's flags");
_Static_assert(ADMG_REGION_FLAGS_FIRST > ADMG_STATE_FEATURE_BINDING_FLAGS_LAST && ADMG_REGION_FLAGS_LAST < SPECIAL_FLAGS_START, "the added regions' flags run into other flags");
_Static_assert(ADMG_REGION_VARS_FIRST > ADMG_STATE_FEATURE_BINDING_VARS_LAST && ADMG_REGION_VARS_LAST < SPECIAL_VARS_START, "the added regions' variables run into other variables");

static EWRAM_DATA u64 sADMG_StateRejectionGeneration = 0;
static EWRAM_DATA bool8 sADMG_StateRejectionExhausted = FALSE;

u64 ADMG_BeginStateAccessCheck(void)
{
    return sADMG_StateRejectionGeneration;
}

bool8 ADMG_EndStateAccessCheck(u64 generation)
{
    return !sADMG_StateRejectionExhausted && generation == sADMG_StateRejectionGeneration;
}

static void RecordStateRejection(void)
{
    if (sADMG_StateRejectionGeneration == ~(u64)0)
        sADMG_StateRejectionExhausted = TRUE;
    else
        ++sADMG_StateRejectionGeneration;
}

static bool8 IsListed(u16 id, const u16 *list, u32 count)
{
    u32 i;
    for (i = 0; i < count; ++i)
        if (list[i] == id)
            return TRUE;
    return FALSE;
}

u8 *ADMG_GetRegionalFlagPointer(u16 id)
{
    if (id >= ADMG_REGION_FLAGS_FIRST && id <= ADMG_REGION_FLAGS_LAST)
    {
        u32 ordinal = id - ADMG_REGION_FLAGS_FIRST;
        return &gADMG_RegionStates[ordinal / ADMG_REGION_FLAGS].flags[ordinal % ADMG_REGION_FLAGS / 8];
    }
    if (id >= ADMG_REGION_HIDDEN_ITEM_FLAGS_FIRST && id <= ADMG_REGION_HIDDEN_ITEM_FLAGS_LAST)
    {
        u32 ordinal = id - ADMG_REGION_HIDDEN_ITEM_FLAGS_FIRST;
        return &gADMG_RegionStates[ordinal / ADMG_REGION_HIDDEN_ITEM_FLAGS].hiddenItemFlags[ordinal % ADMG_REGION_HIDDEN_ITEM_FLAGS / 8];
    }
    if (id >= ADMG_STATE_KANTO_NATIVE_FLAGS_FIRST && id <= ADMG_STATE_KANTO_NATIVE_FLAGS_LAST)
    {
        u16 ordinal = id - ADMG_STATE_KANTO_NATIVE_FLAGS_FIRST;
        if (IsListed(ordinal, sADMG_ReservedFlagMirrors, ARRAY_COUNT(sADMG_ReservedFlagMirrors)))
            return NULL;
        if (ordinal >= ADMG_UNION_NATIVE_FIRST && ordinal <= ADMG_UNION_NATIVE_LAST)
            return &gADMG_UnionVisibility[ordinal / 8 - ADMG_UNION_NATIVE_FIRST / 8];
        return &gADMG_KantoFlags[ordinal / 8];
    }
    if (id == ADMG_KANTO_FLAG_SPECIAL_FLAG_UNUSED_0x4002 || id == ADMG_KANTO_FLAG_SPECIAL_FLAG_UNUSED_0x4004)
        return &gADMG_NativeSpecialScratch[0];
    if (id >= ADMG_STATE_FEATURE_BINDING_FLAGS_FIRST && id < ADMG_STATE_FEATURE_BINDING_FLAGS_FIRST + ADMG_STATE_FEATURE_BINDING_FLAGS_COUNT)
        return &gADMG_FeatureBindingFlags[(id - ADMG_STATE_FEATURE_BINDING_FLAGS_FIRST) / 8];
    return NULL;
}

u32 *ADMG_GetRegionalVarPointer(u16 id)
{
    if (id >= ADMG_REGION_VARS_FIRST && id <= ADMG_REGION_VARS_LAST)
    {
        u32 ordinal = id - ADMG_REGION_VARS_FIRST;
        return &gADMG_RegionStates[ordinal / ADMG_REGION_VARS].vars[ordinal % ADMG_REGION_VARS];
    }
    if (id >= ADMG_STATE_KANTO_NATIVE_VARS_FIRST && id <= ADMG_STATE_KANTO_NATIVE_VARS_LAST)
    {
        u16 ordinal = id - ADMG_STATE_KANTO_NATIVE_VARS_FIRST;
        if (IsListed(ordinal, sADMG_ReservedVarMirrors, ARRAY_COUNT(sADMG_ReservedVarMirrors)))
            return NULL;
        return &gADMG_KantoVars[ordinal];
    }
    if (id >= ADMG_STATE_TEXT_COLOR_SCRATCH_FIRST && id <= ADMG_STATE_TEXT_COLOR_SCRATCH_LAST)
        return &gADMG_TextColorScratch[id - ADMG_STATE_TEXT_COLOR_SCRATCH_FIRST];
    if (id >= ADMG_STATE_FEATURE_BINDING_VARS_FIRST && id <= ADMG_STATE_FEATURE_BINDING_VARS_LAST)
        return &gADMG_FeatureBindingVars[id - ADMG_STATE_FEATURE_BINDING_VARS_FIRST];
    return NULL;
}

void ADMG_StateAccessRejected(u32 id, const char *operation)
{
    RecordStateRejection();
    /* Reuse the existing format/severity/control path. S2-F must qualify its
     * ordinary native delivery; this scope does not introduce a transport. */
    DebugPrintfLevel(MGBA_LOG_WARN, "ADMG state access rejected: %s id=0x%lx (%s)", operation, (unsigned long)id, __FILE__);
}

bool8 ADMG_IsFlagIdValid(u32 id)
{
    return id == 0 || GetFlagPointer(id) != NULL;
}

bool8 ADMG_TryReadFlag(u32 id, bool8 *value)
{
    if (value == NULL || !ADMG_IsFlagIdValid(id))
    {
        ADMG_StateAccessRejected(id, "flag read");
        return FALSE;
    }
    *value = FlagGet(id);
    return TRUE;
}

bool8 ADMG_IsFlagClear(u32 id)
{
    bool8 value;
    /* A rejected read cannot become permission to spawn or advance state. */
    return ADMG_TryReadFlag(id, &value) && !value;
}

static bool8 TryGetIndexedStateId(u32 first, u32 index, u32 count, u32 stride, u16 *id, bool8 isFlag)
{
    u32 candidate;
    /* Validate the producer in a wide type before multiplication, addition or
     * narrowing. Count/stride are supplied by the owning immutable domain. */
    if (id == NULL || stride == 0 || first > 0xFFFF || index >= count
     || (index != 0 && (index > 0xFFFF || stride > 0xFFFF)))
    {
        RecordStateRejection();
        DebugPrintfLevel(MGBA_LOG_WARN,
            "ADMG indexed %s rejected: first=0x%lx index=0x%lx count=%lu stride=%lu (%s)",
            isFlag ? "flag" : "variable", (unsigned long)first, (unsigned long)index, (unsigned long)count,
            (unsigned long)stride, __FILE__);
        return FALSE;
    }
    /* Either index is zero or both factors fit u16, so this product cannot
     * overflow u32. Then constrain the sum before forming/narrowing the ID. */
    candidate = index * stride;
    if (candidate > 0xFFFF - first)
    {
        ADMG_StateAccessRejected(index, isFlag ? "indexed flag offset" : "indexed variable offset");
        return FALSE;
    }
    candidate += first;
    if (isFlag ? !ADMG_IsFlagIdValid(candidate) : ADMG_GetVarSpan(candidate, 1) == NULL)
    {
        ADMG_StateAccessRejected(candidate, isFlag ? "indexed flag" : "indexed variable");
        return FALSE;
    }
    *id = (u16)candidate;
    return TRUE;
}

bool8 ADMG_TryGetIndexedFlagId(u32 first, u32 index, u32 count, u32 stride, u16 *id)
{
    return TryGetIndexedStateId(first, index, count, stride, id, TRUE);
}

bool8 ADMG_TryGetIndexedVarId(u32 first, u32 index, u32 count, u32 stride, u16 *id)
{
    return TryGetIndexedStateId(first, index, count, stride, id, FALSE);
}

bool8 ADMG_TryGetFlagFromTable(const u16 *flags, u32 index, u32 count, u16 *id)
{
    /* The caller supplies the actual immutable table extent. Selecting named
     * bindings preserves independent zero entries instead of adding an index
     * to an unbound base and reaching unrelated state. */
    if (flags == NULL || id == NULL || index >= count)
    {
        ADMG_StateAccessRejected(index, "flag table index");
        return FALSE;
    }
    if (!ADMG_IsFlagIdValid(flags[index]))
    {
        ADMG_StateAccessRejected(flags[index], "flag table binding");
        return FALSE;
    }
    *id = flags[index];
    return TRUE;
}

bool8 ADMG_TryReadVar(u32 id, u32 *value, bool8 allowLiteral)
{
    u32 *ptr;
    if (value != NULL && id < VARS_START && allowLiteral)
    {
        *value = VarGet((u16)id);
        return TRUE;
    }
    ptr = id <= 0xFFFF ? GetVarPointer((u16)id) : NULL;
    if (value == NULL || ptr == NULL)
    {
        ADMG_StateAccessRejected(id, "variable read");
        return FALSE;
    }
    /* Keep the existing named read wrapper/hook on successful reads. The
     * pointer establishes validity; the scalar value is never the status. */
    *value = VarGet((u16)id);
    return TRUE;
}

bool8 ADMG_TryReadObjectGraphicsVar(u32 slot, u32 *value)
{
    /* Keep the slot wide until its complete native domain is validated. A
     * successful stored 65535 remains data, independent of this status. */
    if (value == NULL || slot >= 16 || GetVarPointer(VAR_OBJ_GFX_ID_0 + slot) == NULL)
    {
        ADMG_StateAccessRejected(slot, "object graphics variable");
        return FALSE;
    }
    *value = VarGetObjectEventGraphicsId((u8)slot);
    return TRUE;
}

bool32 ADMG_IsMapLoadable(MapId mapId)
{
    // An added map is a checked index into the registered rows; a removed mod's rows are NULL
    if (mapId >= FIRST_ADDED_MAP)
        return mapId - FIRST_ADDED_MAP < RUNTIME_ADDED_MAPS_COUNT && gADMG_AddedMaps[mapId - FIRST_ADDED_MAP] != NULL;
    // MAP_GROUP_COUNT also counts the maps that the build leaves out. Those have no group or no entry in it
    return MAP_GROUP(mapId) < MAP_GROUPS_COUNT && MAP_NUM(mapId) < MAP_GROUP_COUNT[MAP_GROUP(mapId)]
        && gMapGroups[MAP_GROUP(mapId)] != NULL && gMapGroups[MAP_GROUP(mapId)][MAP_NUM(mapId)] != NULL;
}

bool8 ADMG_IsMapIdValid(MapId mapId)
{
    // A base map is in gMapGroups; an added map (FIRST_ADDED_MAP and up) is a registered row.
    if (mapId >= FIRST_ADDED_MAP
        ? mapId - FIRST_ADDED_MAP < RUNTIME_ADDED_MAPS_COUNT
        : MAP_GROUP(mapId) < MAP_GROUPS_COUNT && MAP_NUM(mapId) < MAP_GROUP_COUNT[MAP_GROUP(mapId)])
        return TRUE;
    ADMG_StateAccessRejected(mapId, "map identifier");
    return FALSE;
}

bool8 ADMG_TryGetObjectEventId(u32 localId, u8 *objectId)
{
    u8 candidate;
    if (objectId == NULL || localId > 0xFF)
    {
        ADMG_StateAccessRejected(localId, "object local identifier");
        return FALSE;
    }
    candidate = GetObjectEventIdByLocalId(localId);
    if (candidate >= OBJECT_EVENTS_COUNT)
    {
        ADMG_StateAccessRejected(localId, "object lookup");
        return FALSE;
    }
    *objectId = candidate;
    return TRUE;
}

bool8 ADMG_TryGetObjectEventFlagId(u32 localId, MapId mapId, u16 *flagId)
{
    u16 candidate;
    if (flagId == NULL || localId > 0xFF || !ADMG_IsMapIdValid(mapId)
     || GetObjectEventTemplateByLocalIdAndMap(localId, mapId) == NULL)
    {
        ADMG_StateAccessRejected(localId, "object flag binding");
        return FALSE;
    }
    candidate = GetObjectEventFlagIdByLocalIdAndMap(localId, mapId);
    if (!ADMG_IsFlagIdValid(candidate))
    {
        ADMG_StateAccessRejected(candidate, "object flag identifier");
        return FALSE;
    }
    *flagId = candidate;
    return TRUE;
}

bool8 ADMG_TryReadVarIndex(u32 id, u32 count, u32 *value)
{
    u32 candidate;
    if (value == NULL || count == 0)
    {
        ADMG_StateAccessRejected(id, "variable index domain");
        return FALSE;
    }
    if (!ADMG_TryReadVar(id, &candidate, FALSE))
        return FALSE;
    if (candidate >= count)
    {
        ADMG_StateAccessRejected(candidate, "stored variable index");
        return FALSE;
    }
    *value = candidate;
    return TRUE;
}

static bool8 SpanFitsBank(u32 id, u32 words, u32 first, u32 last)
{
    return id >= first && id <= last && words - 1 <= last - id;
}

static bool8 SpanFitsRegion(u32 id, u32 words)
{
    if (id < ADMG_REGION_VARS_FIRST || id > ADMG_REGION_VARS_LAST)
        return FALSE;
    return words <= ADMG_REGION_VARS - (id - ADMG_REGION_VARS_FIRST) % ADMG_REGION_VARS;
}

u32 *ADMG_GetVarSpan(u32 id, u32 words)
{
    u32 *first;
    u32 i;
    if (words == 0 || id > 0xFFFF)
        return NULL;
    /* Address adjacency cannot make separate banks or individual special
     * scalars one C array. Keep the entire record within one backing object. */
    if (!(SpanFitsBank(id, words, VARS_START, VARS_END)
       || SpanFitsBank(id, words, ADMG_STATE_KANTO_NATIVE_VARS_FIRST, ADMG_STATE_KANTO_NATIVE_VARS_LAST)
       || SpanFitsRegion(id, words)
       || SpanFitsBank(id, words, ADMG_STATE_TEXT_COLOR_SCRATCH_FIRST, ADMG_STATE_TEXT_COLOR_SCRATCH_LAST)
       || SpanFitsBank(id, words, ADMG_STATE_FEATURE_BINDING_VARS_FIRST, ADMG_STATE_FEATURE_BINDING_VARS_LAST)
       || SpanFitsBank(id, words, ADMG_STATE_VAR_TESTING_FIRST, ADMG_STATE_VAR_TESTING_LAST)
       || (words == 1 && id >= SPECIAL_VARS_START && id <= SPECIAL_VARS_END)))
        return NULL;
    first = GetVarPointer((u16)id);
    if (first == NULL)
        return NULL;
    for (i = 1; i < words; ++i)
        if ((u32)GetVarPointer((u16)(id + i)) != (u32)first + i * VAR_BYTES)
            return NULL;
    return first;
}

bool8 ADMG_ReadHiddenItemFlag(u32 offset, bool8 *collected)
{
    if (offset >= (1u << 13))
    {
        ADMG_StateAccessRejected(offset, "hidden item offset");
        return FALSE;
    }
    return ADMG_TryReadFlag(offset + FLAG_HIDDEN_ITEMS_START, collected);
}

void ADMG_ClearKantoProgress(void)
{
    u32 i;
    memset(gADMG_KantoFlags, 0, sizeof(gADMG_KantoFlags));
    memset(gADMG_KantoVars, 0, sizeof(gADMG_KantoVars));
    memset(&gADMG_KantoServices, 0, sizeof(gADMG_KantoServices));
    for (i = 0; i < NUM_TOWER_CHALLENGE_TYPES; ++i)
        gADMG_KantoServices.trainerTower[i].bestTime = TRAINER_TOWER_MAX_TIME;
    // An empty name, which a zeroed one isn't, so text uses GREEN or RED
    gADMG_KantoServices.rivalName[0] = EOS;
}

void ADMG_ClearRegionProgress(u32 slot)
{
    if (slot >= ADMG_REGION_SLOTS)
        return;
    memset(&gADMG_RegionStates[slot], 0, sizeof(gADMG_RegionStates[slot]));
    memset(&gADMG_RegionRoamers[slot], 0, sizeof(gADMG_RegionRoamers[slot]));
    gADMG_RegionStates[slot].rivalName[0] = EOS;
}

#if !IS_FRLG
struct IdRange
{
    u16 first;
    u16 last;
};

// The player's career, and what comes from outside the story
static const struct IdRange sCareerFlags[] =
{
    {FLAG_COOL_PAINTING_MADE, FLAG_TOUGH_PAINTING_MADE},
    {FLAG_RECEIVED_GLASS_ORNAMENT, FLAG_RECEIVED_GOLD_SHIELD},
    // Battle Frontier
    {FLAG_COLLECTED_ALL_SILVER_SYMBOLS, FLAG_COLLECTED_ALL_SILVER_SYMBOLS},
    {FLAG_COLLECTED_ALL_GOLD_SYMBOLS, FLAG_COLLECTED_ALL_GOLD_SYMBOLS},
    {FLAG_SYS_TOWER_SILVER, FLAG_SYS_FRONTIER_PASS},
    {FLAG_LANDMARK_BATTLE_FRONTIER, FLAG_LANDMARK_BATTLE_FRONTIER},
    {FLAG_SCOTT_GIVES_BATTLE_POINTS, FLAG_SCOTT_GIVES_BATTLE_POINTS},
    {FLAG_BATTLE_FRONTIER_TRADE_DONE, FLAG_BATTLE_FRONTIER_TRADE_DONE},
    {FLAG_MET_BATTLE_FRONTIER_BREEDER, FLAG_MET_BATTLE_FRONTIER_MANIAC},
    {FLAG_MET_BATTLE_FRONTIER_GAMBLER, FLAG_MET_BATTLE_FRONTIER_GAMBLER},
    {FLAG_MET_FRONTIER_BEAUTY_MOVE_TUTOR, FLAG_MET_FRONTIER_SWIMMER_MOVE_TUTOR},
    // Mystery Gift, the tickets' ferries, record mixing, and the player's own words and trends
    {FLAG_RECEIVED_AURORA_TICKET, FLAG_WONDER_CARD_UNUSED_17},
    {FLAG_MYSTERY_GIFT_DONE, FLAG_MYSTERY_GIFT_15},
    {FLAG_ENABLE_SHIP_SOUTHERN_ISLAND, FLAG_ENABLE_SHIP_SOUTHERN_ISLAND},
    {FLAG_ENABLE_SHIP_BIRTH_ISLAND, FLAG_ENABLE_SHIP_FARAWAY_ISLAND},
    {FLAG_ENABLE_SHIP_NAVEL_ROCK, FLAG_ENABLE_SHIP_NAVEL_ROCK},
    {FLAG_SYS_CHAT_USED, FLAG_UNLOCKED_TRENDY_SAYINGS},
    {FLAG_SYS_CHANGED_DEWFORD_TREND, FLAG_SYS_MIX_RECORD},
};

static const struct IdRange sCareerVars[] =
{
    {VAR_CYCLING_ROAD_RECORD_COLLISIONS, VAR_CYCLING_ROAD_RECORD_TIME_H},
    {VAR_FRONTIER_MANIAC_FACILITY, VAR_FRONTIER_GAMBLER_STATE},
    {VAR_ALTERING_CAVE_WILD_SET, VAR_DISTRIBUTE_EON_TICKET},
    {VAR_LILYCOVE_MUSEUM_2F_STATE, VAR_LILYCOVE_MUSEUM_2F_STATE},
    {VAR_FRONTIER_BATTLE_MODE, VAR_HAS_ENTERED_BATTLE_FRONTIER},
    {VAR_GIFT_PICHU_SLOT, VAR_GIFT_UNUSED_7},
};

static bool32 IsInRanges(u32 id, const struct IdRange *ranges, u32 count)
{
    for (u32 i = 0; i < count; i++)
    {
        if (id >= ranges[i].first && id <= ranges[i].last)
            return TRUE;
    }
    return FALSE;
}

static bool32 IsHoennProgressFlag(u32 id)
{
    return !IsListed(id, sADMG_SharedFlags, ARRAY_COUNT(sADMG_SharedFlags))
        && !IsListed(id, sADMG_UnusedFlags, ARRAY_COUNT(sADMG_UnusedFlags))
        && !IsInRanges(id, sCareerFlags, ARRAY_COUNT(sCareerFlags));
}

static bool32 IsHoennProgressVar(u32 id)
{
    return !IsListed(id, sADMG_SharedVars, ARRAY_COUNT(sADMG_SharedVars))
        && !IsListed(id, sADMG_UnusedVars, ARRAY_COUNT(sADMG_UnusedVars))
        && !IsInRanges(id, sCareerVars, ARRAY_COUNT(sCareerVars));
}

void ADMG_ClearHoennProgress(void)
{
    for (u32 id = TEMP_FLAGS_END + 1; id < FLAGS_COUNT; id++)
    {
        if (IsHoennProgressFlag(id))
            FlagClear(id);
    }
    // The graphics variables after the temporary ones belong to the loaded map
    for (u32 id = VAR_OBJ_GFX_ID_F + 1; id <= VARS_END; id++)
    {
        if (IsHoennProgressVar(id))
            VarSet(id, 0);
    }
}
#endif

void ADMG_InitRegionalEventData(void)
{
    ADMG_ClearKantoProgress();
    for (u32 slot = 0; slot < ADMG_REGION_SLOTS; slot++)
        ADMG_ClearRegionProgress(slot);
    memset(gADMG_UnionVisibility, 0, sizeof(gADMG_UnionVisibility));
    memset(gADMG_NativeSpecialScratch, 0, sizeof(gADMG_NativeSpecialScratch));
    memset(gADMG_TextColorScratch, 0, sizeof(gADMG_TextColorScratch));
    memset(gADMG_FeatureBindingFlags, 0, sizeof(gADMG_FeatureBindingFlags));
    memset(gADMG_FeatureBindingVars, 0, sizeof(gADMG_FeatureBindingVars));
    memset(gADMG_RegionalContext, 0, sizeof(gADMG_RegionalContext));
}

// Include Kanto flags and vars, Union Room visibility, rematch readiness,
// the VS Seeker counter, regional context, Kanto services and the added regions in native save/load
// These banks live outside the save blocks, so they need their own section descriptors
u32 ADMG_GetRegionalSaveRegions(struct ADMG_SaveRegion *regions)
{
    regions[0] = (struct ADMG_SaveRegion){ADMG_SAVE_SECTION_REGIONAL_FLAGS, gADMG_KantoFlags, sizeof(gADMG_KantoFlags)};
    regions[1] = (struct ADMG_SaveRegion){ADMG_SAVE_SECTION_REGIONAL_UNION_FLAGS, gADMG_UnionVisibility, sizeof(gADMG_UnionVisibility)};
    regions[2] = (struct ADMG_SaveRegion){ADMG_SAVE_SECTION_REGIONAL_VARS, gADMG_KantoVars, sizeof(gADMG_KantoVars)};
    regions[3] = (struct ADMG_SaveRegion){ADMG_SAVE_SECTION_REGIONAL_REMATCH, gADMG_KantoNpcReadiness, sizeof(gADMG_KantoNpcReadiness)};
    regions[4] = (struct ADMG_SaveRegion){ADMG_SAVE_SECTION_REGIONAL_VS_SEEKER, &gADMG_KantoVsSeekerCounter, sizeof(gADMG_KantoVsSeekerCounter)};
    regions[5] = (struct ADMG_SaveRegion){ADMG_SAVE_SECTION_REGIONAL_CONTEXT, gADMG_RegionalContext, sizeof(gADMG_RegionalContext)};
    regions[6] = (struct ADMG_SaveRegion){ADMG_SAVE_SECTION_REGIONAL_KANTO_SERVICES, &gADMG_KantoServices, sizeof(gADMG_KantoServices)};
    regions[7] = (struct ADMG_SaveRegion){ADMG_SAVE_SECTION_ADDED_REGIONS, gADMG_RegionStates, sizeof(gADMG_RegionStates)};
    regions[8] = (struct ADMG_SaveRegion){ADMG_SAVE_SECTION_REGION_ROAMERS, gADMG_RegionRoamers, sizeof(gADMG_RegionRoamers)};
    return ADMG_SAVE_REGIONAL_REGIONS;
}

void ADMG_ClearRegionalDailyFlags(void)
{
    memset(&gADMG_KantoFlags[ADMG_KANTO_DAILY_FIRST / 8], 0, ADMG_KANTO_DAILY_COUNT / 8);
    for (u32 slot = 0; slot < ADMG_REGION_SLOTS; slot++)
        memset(gADMG_RegionStates[slot].flags, 0, ADMG_REGION_DAILY_FLAGS / 8);
}
