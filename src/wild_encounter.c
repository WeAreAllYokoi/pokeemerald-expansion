#include "global.h"
#include "region_johto.h"
#include "regions.h"
#include "admg_region.h"
#include "admg_feature_bindings.h"
#include "battle_setup.h"
#include "battle_pike.h"
#include "battle_pyramid.h"
#include "event_data.h"
#include "field_weather.h"
#include "admg_state.h"
#include "event_object_movement.h"
#include "fieldmap.h"
#include "fishing.h"
#include "follower_npc.h"
#include "item.h"
#include "random.h"
#include "field_player_avatar.h"
#include "link.h"
#include "mass_outbreak.h"
#include "metatile_behavior.h"
#include "overworld.h"
#include "ow_abilities.h"
#include "pokeblock.h"
#include "pokemon.h"
#include "random.h"
#include "roamer.h"
#include "safari_zone.h"
#include "script.h"
#include "tv.h"
#include "wild_encounter.h"
#include "admg_feature_policies.h"
#include "admg_feature_settings.h"
#include "admg_retention.h"
#include "battle_debug.h"
#include "battle_pike.h"
#include "battle_pyramid.h"
#include "constants/abilities.h"
#include "constants/field_specials.h"
#include "constants/game_stat.h"
#include "constants/item.h"
#include "constants/items.h"
#include "constants/layouts.h"
#include "constants/weather.h"

extern const u8 EventScript_SprayWoreOff[];

#define MAX_ENCOUNTER_RATE 2880

#define NUM_FEEBAS_SPOTS 6

// Number of accessible fishing spots in each section of Route 119
// Each section is an area of the route between the y coordinates in sRoute119WaterTileData
#define NUM_FISHING_SPOTS_1 131
#define NUM_FISHING_SPOTS_2 167
#define NUM_FISHING_SPOTS_3 149
#define NUM_FISHING_SPOTS (NUM_FISHING_SPOTS_1 + NUM_FISHING_SPOTS_2 + NUM_FISHING_SPOTS_3)

static u16 FeebasRandom(void);
static void FeebasSeedRng(u16 seed);
static void ApplyFluteEncounterRateMod(u32 *encRate);
static void ApplyCleanseTagEncounterRateMod(u32 *encRate);
static u8 GetMaxLevelOfSpeciesInWildTable(const struct WildPokemonInfo *wildMonInfo, enum Species species, enum WildPokemonArea area);
#ifdef BUGFIX
static bool8 TryGetAbilityInfluencedWildMonIndex(const struct WildPokemon *wildMon, enum Type type, enum Ability ability, u8 *monIndex, u32 size);
#else
static bool8 TryGetAbilityInfluencedWildMonIndex(const struct WildPokemon *wildMon, enum Type type, enum Ability ability, u8 *monIndex);
#endif

EWRAM_DATA static u8 sWildEncountersDisabled = 0;
EWRAM_DATA static u32 sFeebasRngValue = 0;
EWRAM_DATA bool8 gIsFishingEncounter = 0;
EWRAM_DATA bool8 gIsSurfingEncounter = 0;
EWRAM_DATA u8 gChainFishingDexNavStreak = 0;

#include "data/wild_encounters.h"

const struct WildPokemon gWildFeebas = {20, 25, SPECIES_FEEBAS};
const struct WildPokemonInfo gWildFeebasInfo = { .wildPokemon = &gWildFeebas };

static const u16 sRoute119WaterTileData[] =
{
//yMin, yMax, numSpots in previous sections
     0,  45,  0,
    46,  91,  NUM_FISHING_SPOTS_1,
    92, 139,  NUM_FISHING_SPOTS_1 + NUM_FISHING_SPOTS_2,
};

// Each fishing spot on Route 119 is given a number between 1 and NUM_FISHING_SPOTS inclusive.
// The number is determined by counting the valid fishing spots left to right top to bottom.
// The map is divided into three sections, with each section having a pre-counted number of
// fishing spots to start from to avoid counting a large number of spots at the bottom of the map.
// Note that a spot is considered valid if it is surfable and not a waterfall. To exclude all
// of the inaccessible water metatiles (so that they can't be selected as a Feebas spot) they
// use a different metatile that isn't actually surfable because it has MB_NORMAL instead.
// This function is given the coordinates and section of a fishing spot and returns which number it is.
static u16 GetFeebasFishingSpotId(s16 targetX, s16 targetY, u8 section)
{
    u16 x, y;
    u16 yMin = sRoute119WaterTileData[section * 3 + 0];
    u16 yMax = sRoute119WaterTileData[section * 3 + 1];
    u16 spotId = sRoute119WaterTileData[section * 3 + 2];

    for (y = yMin; y <= yMax; y++)
    {
        for (x = 0; x < gMapHeader.mapLayout->width; x++)
        {
            u8 behavior = MapGridGetMetatileBehaviorAt(x + MAP_OFFSET, y + MAP_OFFSET);
            if (MetatileBehavior_IsSurfableAndNotWaterfall(behavior) == TRUE)
            {
                spotId++;
                if (targetX == x && targetY == y)
                    return spotId;
            }
        }
    }
    return spotId + 1;
}

bool8 CheckFeebasAtCoords(s16 x, s16 y)
{
    u8 i;
    u16 feebasSpots[NUM_FEEBAS_SPOTS];
    u8 route119Section = 0;
    u16 spotId;

    if (gSaveBlock1Ptr->location.mapId == MAP_ROUTE119)
    {
        x -= MAP_OFFSET;
        y -= MAP_OFFSET;

        // Get which third of the map the player is in
        if (y >= sRoute119WaterTileData[3 * 0 + 0] && y <= sRoute119WaterTileData[3 * 0 + 1])
            route119Section = 0;
        if (y >= sRoute119WaterTileData[3 * 1 + 0] && y <= sRoute119WaterTileData[3 * 1 + 1])
            route119Section = 1;
        if (y >= sRoute119WaterTileData[3 * 2 + 0] && y <= sRoute119WaterTileData[3 * 2 + 1])
            route119Section = 2;

        // 50% chance of encountering Feebas (assuming this is a Feebas spot)
        if (Random() % 100 > 49)
            return FALSE;

        FeebasSeedRng(gSaveBlock1Ptr->dewfordTrends[0].rand);

        // Assign each Feebas spot to a random fishing spot.
        // Randomness is fixed depending on the seed above.
        for (i = 0; i != NUM_FEEBAS_SPOTS;)
        {
            feebasSpots[i] = FeebasRandom() % NUM_FISHING_SPOTS;
            if (feebasSpots[i] == 0)
                feebasSpots[i] = NUM_FISHING_SPOTS;

            // < 1 below is a pointless check, it will never be TRUE.
            // >= 4 to skip fishing spots 1-3, because these are inaccessible
            // spots at the top of the map, at (9,7), (7,13), and (15,16).
            // The first accessible fishing spot is spot 4 at (18,18).
            if (feebasSpots[i] < 1 || feebasSpots[i] >= 4)
                i++;
        }

        // Check which fishing spot the player is at, and see if
        // it matches any of the Feebas spots.
        spotId = GetFeebasFishingSpotId(x, y, route119Section);
        for (i = 0; i < NUM_FEEBAS_SPOTS; i++)
        {
            if (spotId == feebasSpots[i])
                return TRUE;
        }
    }
    return FALSE;
}

static u16 FeebasRandom(void)
{
    sFeebasRngValue = ISO_RANDOMIZE2(sFeebasRngValue);
    return sFeebasRngValue >> 16;
}

static void FeebasSeedRng(u16 seed)
{
    sFeebasRngValue = seed;
}

// NUM_LAND_MONS_ENCOUNTER_SLOTS
u32 ChooseWildMonIndex_Land(void)
{
    ADMG_REQUIRE_VAR_SPAN(VAR_REPEL_STEP_COUNT, 1, 0);

    u8 wildMonIndex = 0;
    bool8 swap = FALSE;
    u8 rand = Random() % ENCOUNTER_CHANCE_LAND_MONS_TOTAL;

    if (rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_0)
        wildMonIndex = 0;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_0 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_1)
        wildMonIndex = 1;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_1 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_2)
        wildMonIndex = 2;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_2 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_3)
        wildMonIndex = 3;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_3 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_4)
        wildMonIndex = 4;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_4 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_5)
        wildMonIndex = 5;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_5 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_6)
        wildMonIndex = 6;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_6 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_7)
        wildMonIndex = 7;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_7 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_8)
        wildMonIndex = 8;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_8 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_9)
        wildMonIndex = 9;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_9 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_10)
        wildMonIndex = 10;
    else
        wildMonIndex = 11;

    if (LURE_STEP_COUNT != 0 && (Random() % 10 < 2))
        swap = TRUE;

    if (swap)
        wildMonIndex = 11 - wildMonIndex;

    return wildMonIndex;
}

// Mostly equivalent to ChooseWildMonIndex_Land
// NUM_LAND_MONS_ENCOUNTER_SLOTS
u8 GetLandEncounterSlotForMatchCall(void)
{
    int rand = Random() % ENCOUNTER_CHANCE_LAND_MONS_TOTAL;

    if (rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_0)
        return 0;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_0 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_1)
        return 1;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_1 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_2)
        return 2;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_2 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_3)
        return 3;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_3 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_4)
        return 4;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_4 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_5)
        return 5;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_5 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_6)
        return 6;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_6 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_7)
        return 7;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_7 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_8)
        return 8;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_8 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_9)
        return 9;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_9 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_10)
        return 10;
    else
        return 11;
}

// NUM_WATER_MONS_ENCOUNTER_SLOTS
u32 ChooseWildMonIndex_Water(void)
{
    ADMG_REQUIRE_VAR_SPAN(VAR_REPEL_STEP_COUNT, 1, 0);

    u32 wildMonIndex = 0;
    bool8 swap = FALSE;
    u8 rand = Random() % ENCOUNTER_CHANCE_WATER_MONS_TOTAL;

    if (rand < ENCOUNTER_CHANCE_WATER_MONS_SLOT_0)
        wildMonIndex = 0;
    else if (rand >= ENCOUNTER_CHANCE_WATER_MONS_SLOT_0 && rand < ENCOUNTER_CHANCE_WATER_MONS_SLOT_1)
        wildMonIndex = 1;
    else if (rand >= ENCOUNTER_CHANCE_WATER_MONS_SLOT_1 && rand < ENCOUNTER_CHANCE_WATER_MONS_SLOT_2)
        wildMonIndex = 2;
    else if (rand >= ENCOUNTER_CHANCE_WATER_MONS_SLOT_2 && rand < ENCOUNTER_CHANCE_WATER_MONS_SLOT_3)
        wildMonIndex = 3;
    else
        wildMonIndex = 4;

    if (LURE_STEP_COUNT != 0 && (Random() % 10 < 2))
        swap = TRUE;

    if (swap)
        wildMonIndex = 4 - wildMonIndex;

    return wildMonIndex;
}

// Mostly equivalent to ChooseWildMonIndex_WaterRock
// NUM_WATER_MONS_ENCOUNTER_SLOTS
u8 GetWaterEncounterSlotForMatchCall(void)
{
    int rand = Random() % ENCOUNTER_CHANCE_WATER_MONS_TOTAL;

    if (rand < ENCOUNTER_CHANCE_WATER_MONS_SLOT_0)
        return 0;
    else if (rand >= ENCOUNTER_CHANCE_WATER_MONS_SLOT_0 && rand < ENCOUNTER_CHANCE_WATER_MONS_SLOT_1)
        return 1;
    else if (rand >= ENCOUNTER_CHANCE_WATER_MONS_SLOT_1 && rand < ENCOUNTER_CHANCE_WATER_MONS_SLOT_2)
        return 2;
    else if (rand >= ENCOUNTER_CHANCE_WATER_MONS_SLOT_2 && rand < ENCOUNTER_CHANCE_WATER_MONS_SLOT_3)
        return 3;
    else
        return 4;
}


// NUM_ROCK_SMASH_MONS_ENCOUNTER_SLOTS
u32 ChooseWildMonIndex_Rocks(void)
{
    ADMG_REQUIRE_VAR_SPAN(VAR_REPEL_STEP_COUNT, 1, 0);

    u32 wildMonIndex = 0;
    bool8 swap = FALSE;
    u8 rand = Random() % ENCOUNTER_CHANCE_ROCK_SMASH_MONS_TOTAL;

    if (rand < ENCOUNTER_CHANCE_ROCK_SMASH_MONS_SLOT_0)
        wildMonIndex = 0;
    else if (rand >= ENCOUNTER_CHANCE_ROCK_SMASH_MONS_SLOT_0 && rand < ENCOUNTER_CHANCE_ROCK_SMASH_MONS_SLOT_1)
        wildMonIndex = 1;
    else if (rand >= ENCOUNTER_CHANCE_ROCK_SMASH_MONS_SLOT_1 && rand < ENCOUNTER_CHANCE_ROCK_SMASH_MONS_SLOT_2)
        wildMonIndex = 2;
    else if (rand >= ENCOUNTER_CHANCE_ROCK_SMASH_MONS_SLOT_2 && rand < ENCOUNTER_CHANCE_ROCK_SMASH_MONS_SLOT_3)
        wildMonIndex = 3;
    else
        wildMonIndex = 4;

    if (LURE_STEP_COUNT != 0 && (Random() % 10 < 2))
        swap = TRUE;

    if (swap)
        wildMonIndex = 4 - wildMonIndex;

    return wildMonIndex;
}

// NUM_FISHING_MONS_ENCOUNTER_SLOTS
static u32 ChooseWildMonIndex_Fishing(u8 rod)
{
    ADMG_REQUIRE_VAR_SPAN(VAR_REPEL_STEP_COUNT, 1, 0);

    u8 wildMonIndex = 0;
    bool8 swap = FALSE;
    u8 rand = Random() % max(max(ENCOUNTER_CHANCE_FISHING_MONS_OLD_ROD_TOTAL, ENCOUNTER_CHANCE_FISHING_MONS_GOOD_ROD_TOTAL),
                             ENCOUNTER_CHANCE_FISHING_MONS_SUPER_ROD_TOTAL);

    if (LURE_STEP_COUNT != 0 && (Random() % 10 < 2))
        swap = TRUE;

    switch (rod)
    {
    case OLD_ROD:
        if (rand < ENCOUNTER_CHANCE_FISHING_MONS_OLD_ROD_SLOT_0)
            wildMonIndex = 0;
        else
            wildMonIndex = 1;

        if (swap)
            wildMonIndex = 1 - wildMonIndex;
        break;
    case GOOD_ROD:
        if (rand < ENCOUNTER_CHANCE_FISHING_MONS_GOOD_ROD_SLOT_2)
            wildMonIndex = 2;
        if (rand >= ENCOUNTER_CHANCE_FISHING_MONS_GOOD_ROD_SLOT_2 && rand < ENCOUNTER_CHANCE_FISHING_MONS_GOOD_ROD_SLOT_3)
            wildMonIndex = 3;
        if (rand >= ENCOUNTER_CHANCE_FISHING_MONS_GOOD_ROD_SLOT_3 && rand < ENCOUNTER_CHANCE_FISHING_MONS_GOOD_ROD_SLOT_4)
            wildMonIndex = 4;

        if (swap)
            wildMonIndex = 6 - wildMonIndex;
        break;
    case SUPER_ROD:
        if (rand < ENCOUNTER_CHANCE_FISHING_MONS_SUPER_ROD_SLOT_5)
            wildMonIndex = 5;
        if (rand >= ENCOUNTER_CHANCE_FISHING_MONS_SUPER_ROD_SLOT_5 && rand < ENCOUNTER_CHANCE_FISHING_MONS_SUPER_ROD_SLOT_6)
            wildMonIndex = 6;
        if (rand >= ENCOUNTER_CHANCE_FISHING_MONS_SUPER_ROD_SLOT_6 && rand < ENCOUNTER_CHANCE_FISHING_MONS_SUPER_ROD_SLOT_7)
            wildMonIndex = 7;
        if (rand >= ENCOUNTER_CHANCE_FISHING_MONS_SUPER_ROD_SLOT_7 && rand < ENCOUNTER_CHANCE_FISHING_MONS_SUPER_ROD_SLOT_8)
            wildMonIndex = 8;
        if (rand >= ENCOUNTER_CHANCE_FISHING_MONS_SUPER_ROD_SLOT_8 && rand < ENCOUNTER_CHANCE_FISHING_MONS_SUPER_ROD_SLOT_9)
            wildMonIndex = 9;

        if (swap)
            wildMonIndex = 14 - wildMonIndex;
        break;
    }
    return wildMonIndex;
}

u32 GetWildMonSlotCount(const struct WildPokemonInfo *wildMonInfo, enum WildPokemonArea area)
{
    if (wildMonInfo->numSlots != 0)
        return min(wildMonInfo->numSlots, MAX_WILD_MON_SLOTS);
    return ADMG_GetWildEncounterSlotCount(area);
}

// Picks from a table with its own chances. Random is too coarse for hundredths of a percent, so this takes Random32.
static u32 ChooseWildMonIndexByChance(const struct WildPokemonInfo *wildMonInfo, enum WildPokemonArea area, u32 rod, bool32 isLureActive)
{
    u32 count = GetWildMonSlotCount(wildMonInfo, area);
    u32 first = 0, end, total;

    // Each rod's slots end where their chances add up to the total
    for (u32 skip = (area == WILD_AREA_FISHING) ? rod : 0; ; skip--)
    {
        for (end = first, total = 0; end < count && total < WILD_CHANCE_TOTAL; end++)
            total += wildMonInfo->chances[end];
        if (skip == 0 || end == count)
            break;
        first = end;
    }

    u32 rand = Random32() % WILD_CHANCE_TOTAL;
    u32 index = first;
    while (index + 1 < end && rand >= wildMonInfo->chances[index])
        rand -= wildMonInfo->chances[index++];

    // The slots go from common to rare, as in the standard tables, so this makes the rare ones likelier
    if (isLureActive && Random() % 10 < 2)
        index = first + end - 1 - index;
    return index;
}

u32 ChooseWildMonIndex(const struct WildPokemonInfo *wildMonInfo, enum WildPokemonArea area)
{
    ADMG_REQUIRE_VAR_SPAN(VAR_REPEL_STEP_COUNT, 1, 0);

    if (wildMonInfo->numSlots != 0)
        return ChooseWildMonIndexByChance(wildMonInfo, area, OLD_ROD, area != WILD_AREA_HIDDEN && LURE_STEP_COUNT != 0);

    switch (area)
    {
    case WILD_AREA_LAND: return ChooseWildMonIndex_Land();
    case WILD_AREA_WATER: return ChooseWildMonIndex_Water();
    case WILD_AREA_ROCKS: return ChooseWildMonIndex_Rocks();
    case WILD_AREA_HIDDEN: return ChooseHiddenMonIndex();
    default: return 0;
    }
}

// A trainer who calls names a Pokémon of their route. A Lure makes no difference to it.
u32 ChooseWildMonIndexForMatchCall(const struct WildPokemonInfo *wildMonInfo, enum WildPokemonArea area)
{
    if (wildMonInfo->numSlots != 0)
        return ChooseWildMonIndexByChance(wildMonInfo, area, OLD_ROD, FALSE);
    return area == WILD_AREA_WATER ? GetWaterEncounterSlotForMatchCall() : GetLandEncounterSlotForMatchCall();
}

u8 ChooseWildMonLevel(const struct WildPokemonInfo *wildMonInfo, u8 wildMonIndex, enum WildPokemonArea area)
{
    const struct WildPokemon *wildPokemon = wildMonInfo->wildPokemon;
    ADMG_REQUIRE_VAR_SPAN(VAR_REPEL_STEP_COUNT, 1, 0);

    u8 min;
    u8 max;
    u8 range;
    u8 rand;

    if (LURE_STEP_COUNT == 0)
    {
        // Make sure minimum level is less than maximum level
        if (wildPokemon[wildMonIndex].maxLevel >= wildPokemon[wildMonIndex].minLevel)
        {
            min = wildPokemon[wildMonIndex].minLevel;
            max = wildPokemon[wildMonIndex].maxLevel;
        }
        else
        {
            min = wildPokemon[wildMonIndex].maxLevel;
            max = wildPokemon[wildMonIndex].minLevel;
        }
        range = max - min + 1;
        rand = Random() % range;

        // check ability for max level mon
        if (!GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SANITY_IS_EGG))
        {
            enum Ability ability = GetMonAbility(&gParties[B_TRAINER_PLAYER][0]);
            if (ability == ABILITY_HUSTLE || ability == ABILITY_VITAL_SPIRIT || ability == ABILITY_PRESSURE)
            {
                if (Random() % 2 == 0)
                    return max;

                if (rand != 0)
                    rand--;
            }
        }
        return min + rand;
    }
    else
    {
        // Looks for the max level of all slots that share the same species as the selected slot.
        max = GetMaxLevelOfSpeciesInWildTable(wildMonInfo, wildPokemon[wildMonIndex].species, area);
        if (max > 0)
            return max + 1;
        else // Failsafe
            return wildPokemon[wildMonIndex].maxLevel + 1;
    }
}

ADMG_NATIVE_ENTRY u32 ADMG_GetWildEncounterHeaderCount(void)
{
    u32 count = 0;
    while (gWildMonHeaders[count].mapId != MAP_UNDEFINED)
        count++;
    return count;
}

ADMG_NATIVE_ENTRY u32 ADMG_FindWildMonHeaderForMap(u32 mapId)
{
    u32 count = ADMG_GetWildEncounterHeaderCount();
    u32 preferredVersion = ADMG_GetKantoVersion() + 1;
    u32 fallback = HEADER_NONE;

    for (u32 i = 0; i < count; i++)
    {
        if (gWildMonHeaders[i].mapId != mapId)
            continue;
        if (gWildMonHeaderVersions[i] == 0 || gWildMonHeaderVersions[i] == preferredVersion)
            return i;
        if (fallback == HEADER_NONE)
            fallback = i;
    }
    return fallback;
}

ADMG_NATIVE_ENTRY u32 GetCurrentMapWildMonHeaderId(void)
{
    u32 headerId = ADMG_FindWildMonHeaderForMap(gSaveBlock1Ptr->location.mapId);

    if (headerId == HEADER_NONE)
        return HEADER_NONE;
    if (gSaveBlock1Ptr->location.mapId == MAP_ALTERING_CAVE)
    {
        u32 count = ADMG_GetWildEncounterHeaderCount();
        u32 variant = VarGet(VAR_ALTERING_CAVE_WILD_SET);
        if (variant >= NUM_ALTERING_CAVE_TABLES)
            variant = 0;
        return headerId + variant < count ? headerId + variant : HEADER_NONE;
    }
    return headerId;
}

ADMG_NATIVE_ENTRY u32 ADMG_GetTimeEncounterFallback(void)
{
    u32 selected = ADMG_GetFeatureSetting(ADMG_SETTING_TIME_ENCOUNTER_FALLBACK);
    return selected < TIMES_OF_DAY_COUNT ? selected : ADMG_GetFeatureSettingDefault(ADMG_SETTING_TIME_ENCOUNTER_FALLBACK);
}

static const struct WildPokemonInfo *GetHeaderEncounterInfo(u32 headerId, enum TimeOfDay timeOfDay, u32 area)
{
    const struct WildEncounterTypes *types = &gWildMonHeaders[headerId].encounterTypes[timeOfDay];
    switch (area)
    {
    case WILD_AREA_LAND: return types->landMonsInfo;
    case WILD_AREA_WATER: return types->waterMonsInfo;
    case WILD_AREA_ROCKS: return types->rockSmashMonsInfo;
    case WILD_AREA_FISHING: return types->fishingMonsInfo;
    case WILD_AREA_HIDDEN: return types->hiddenMonsInfo;
    default: return NULL;
    }
}

static const struct WildPokemonInfo *ADMG_EncounterInfoAt(u32 headerId, u32 timeOfDay, u32 area)
{
    if (headerId >= ADMG_GetWildEncounterHeaderCount() || timeOfDay >= TIMES_OF_DAY_COUNT)
        return NULL;
    return GetHeaderEncounterInfo(headerId, timeOfDay, area);
}

// A list whose name has no time is stored under the time that OW_TIME_OF_DAY_FALLBACK names in the source. The setting a
// mod or host changes only says where to look, so it can't be used to find these lists.
static enum TimeOfDay GetTimeOfUntimedLists(void)
{
    return ADMG_GetFeatureSettingDefault(ADMG_SETTING_TIME_ENCOUNTER_FALLBACK);
}

// The time whose list an area uses at timeOfDay: its own, then the fallback's, then the one without a time. A region with
// times of its own, and every map while the policy is off, uses the morning's list in place of the fallback's
static enum TimeOfDay FindTimeWithList(u32 headerId, enum TimeOfDay timeOfDay, enum WildPokemonArea area)
{
    // A region that has times of its own uses them even while the policy is off
    bool32 hasOwnTimes = ADMG_MapHasTimeEncounters(gWildMonHeaders[headerId].mapId);
    if (hasOwnTimes && GetHeaderEncounterInfo(headerId, timeOfDay, area) != NULL)
        return timeOfDay;
    if (hasOwnTimes || !ADMG_GetFeaturePolicy(ADMG_POLICY_TIME_ENCOUNTERS))
    {
        if (GetHeaderEncounterInfo(headerId, TIME_OF_DAY_DEFAULT, area) != NULL)
            return TIME_OF_DAY_DEFAULT;
        return GetTimeOfUntimedLists();
    }

    if (GetHeaderEncounterInfo(headerId, timeOfDay, area) != NULL
     || ADMG_GetFeaturePolicy(ADMG_POLICY_DISABLE_TIME_ENCOUNTER_FALLBACK))
        return timeOfDay;

    enum TimeOfDay fallback = ADMG_GetTimeEncounterFallback();
    if (GetHeaderEncounterInfo(headerId, fallback, area) != NULL)
        return fallback;
    return GetTimeOfUntimedLists();
}

enum TimeOfDay GetTimeOfDayForEncounters(u32 headerId, enum WildPokemonArea area)
{
    // Battle Pike and Battle Pyramid have tables and header numbers of their own, and none of their lists has a time
    if (InBattlePike() || CurrentBattlePyramidLocation() != PYRAMID_LOCATION_NONE)
        return GetTimeOfUntimedLists();
    if (headerId >= ADMG_GetWildEncounterHeaderCount())
        return TIME_OF_DAY_DEFAULT;
    return FindTimeWithList(headerId, GenConfigTimeOfDay(GetTimeOfDay()), area);
}

// The list an area uses at a time of day the caller picks, with the same fallback as an encounter at that hour.
// headerId must be a real header: checking it means counting them all, which is too slow for a screen that asks for
// every map.
const struct WildPokemonInfo *GetWildMonInfoAtTime(u32 headerId, enum TimeOfDay timeOfDay, enum WildPokemonArea area)
{
    return GetHeaderEncounterInfo(headerId, FindTimeWithList(headerId, timeOfDay, area), area);
}

ADMG_NATIVE_ENTRY u32 ADMG_GetEffectiveEncounterTime(u32 headerId, u32 area)
{
    if (headerId >= ADMG_GetWildEncounterHeaderCount() || area > WILD_AREA_HIDDEN)
        return 0xFFFFFFFF;
    return GetTimeOfDayForEncounters(headerId, area);
}

ADMG_NATIVE_ENTRY const struct WildPokemonInfo *ADMG_GetEffectiveEncounterInfo(u32 headerId, u32 area)
{
    u32 time = ADMG_GetEffectiveEncounterTime(headerId, area);
    return time == 0xFFFFFFFF ? NULL : ADMG_EncounterInfoAt(headerId, time, area);
}

ADMG_NATIVE_ENTRY u32 ADMG_GetWildEncounterSlotCount(u32 area)
{
    switch (area)
    {
    case WILD_AREA_LAND: return NUM_LAND_MONS_ENCOUNTER_SLOTS;
    case WILD_AREA_WATER: return NUM_WATER_MONS_ENCOUNTER_SLOTS;
    case WILD_AREA_ROCKS: return NUM_ROCK_SMASH_MONS_ENCOUNTER_SLOTS;
    case WILD_AREA_FISHING: return NUM_FISHING_MONS_ENCOUNTER_SLOTS;
    case WILD_AREA_HIDDEN: return NUM_HIDDEN_MONS_ENCOUNTER_SLOTS;
    default: return 0;
    }
}

static nature_t PickWildMonNature(enum Species species)
{
    u32 nature = GetPokeblockFeederNature();
    if (nature < NUM_NATURES)
        return nature;

    return GetSynchronizedNature(WILDMON_ORIGIN, species);
}

// Where OW_SAFARI_FEEDER_BONUS allows it, the color of the Pokéblock in a feeder picks the stats in which the Pokémon it
// lures have perfect IVs: three, or five for a Gold block. How strong the block is doesn't count, since that depends on
// how well the player used the blender.
#define POKEBLOCK_PERFECT_IVS      3
#define POKEBLOCK_GOLD_PERFECT_IVS 5

static const u8 sPokeblockColorIvs[][POKEBLOCK_PERFECT_IVS] =
{
    // PBLOCK_CLR_NONE should never reach here; it shares Black's set as a fallback.
    [PBLOCK_CLR_NONE]      = { MON_DATA_HP_IV,    MON_DATA_DEF_IV,   MON_DATA_SPATK_IV },
    [PBLOCK_CLR_RED]       = { MON_DATA_HP_IV,    MON_DATA_ATK_IV,   MON_DATA_SPEED_IV },
    [PBLOCK_CLR_BLUE]      = { MON_DATA_HP_IV,    MON_DATA_SPATK_IV, MON_DATA_SPEED_IV },
    [PBLOCK_CLR_PINK]      = { MON_DATA_ATK_IV,   MON_DATA_SPATK_IV, MON_DATA_SPEED_IV },
    [PBLOCK_CLR_GREEN]     = { MON_DATA_HP_IV,    MON_DATA_DEF_IV,   MON_DATA_SPDEF_IV },
    [PBLOCK_CLR_YELLOW]    = { MON_DATA_HP_IV,    MON_DATA_ATK_IV,   MON_DATA_DEF_IV   },
    [PBLOCK_CLR_PURPLE]    = { MON_DATA_ATK_IV,   MON_DATA_DEF_IV,   MON_DATA_SPDEF_IV },
    [PBLOCK_CLR_INDIGO]    = { MON_DATA_HP_IV,    MON_DATA_SPATK_IV, MON_DATA_SPDEF_IV },
    [PBLOCK_CLR_BROWN]     = { MON_DATA_DEF_IV,   MON_DATA_SPEED_IV, MON_DATA_SPDEF_IV },
    [PBLOCK_CLR_LITE_BLUE] = { MON_DATA_SPATK_IV, MON_DATA_SPEED_IV, MON_DATA_SPDEF_IV },
    [PBLOCK_CLR_OLIVE]     = { MON_DATA_ATK_IV,   MON_DATA_DEF_IV,   MON_DATA_SPEED_IV },
    [PBLOCK_CLR_GRAY]      = { MON_DATA_HP_IV,    MON_DATA_ATK_IV,   MON_DATA_SPATK_IV },
    [PBLOCK_CLR_BLACK]     = { MON_DATA_HP_IV,    MON_DATA_DEF_IV,   MON_DATA_SPATK_IV },
    // Only reachable by blending with another player over a link.
    [PBLOCK_CLR_WHITE]     = { MON_DATA_HP_IV,    MON_DATA_SPEED_IV, MON_DATA_SPDEF_IV },
};

// A Gold Pokéblock perfects five stats, leaving out the one its strongest flavor
// cares least about: a spicy Gold drops Sp. Atk, a dry Gold drops Attack, and a
// sour Gold drops HP for the classic five-perfect spread.
static const u8 sGoldPokeblockIvs[FLAVOR_COUNT][POKEBLOCK_GOLD_PERFECT_IVS] =
{
    [FLAVOR_SPICY]  = { MON_DATA_HP_IV,  MON_DATA_ATK_IV, MON_DATA_DEF_IV,   MON_DATA_SPEED_IV, MON_DATA_SPDEF_IV },
    [FLAVOR_DRY]    = { MON_DATA_HP_IV,  MON_DATA_DEF_IV, MON_DATA_SPEED_IV, MON_DATA_SPATK_IV, MON_DATA_SPDEF_IV },
    [FLAVOR_SWEET]  = { MON_DATA_HP_IV,  MON_DATA_ATK_IV, MON_DATA_DEF_IV,   MON_DATA_SPEED_IV, MON_DATA_SPATK_IV },
    [FLAVOR_BITTER] = { MON_DATA_HP_IV,  MON_DATA_ATK_IV, MON_DATA_DEF_IV,   MON_DATA_SPATK_IV, MON_DATA_SPDEF_IV },
    [FLAVOR_SOUR]   = { MON_DATA_ATK_IV, MON_DATA_DEF_IV, MON_DATA_SPEED_IV, MON_DATA_SPATK_IV, MON_DATA_SPDEF_IV },
};

// Ties resolve to the earliest flavor, so the answer is always the same block.
static u32 GetDominantPokeblockFlavor(struct Pokeblock *pokeblock)
{
    u32 i, dominant = FLAVOR_SPICY;
    s16 best = GetPokeblockData(pokeblock, PBLOCK_SPICY);

    for (i = FLAVOR_DRY; i < FLAVOR_COUNT; i++)
    {
        s16 flavor = GetPokeblockData(pokeblock, PBLOCK_SPICY + i);
        if (flavor > best)
        {
            best = flavor;
            dominant = i;
        }
    }

    return dominant;
}

// Gives a Pokémon lured by a feeder its Hidden Ability and perfect IVs. PickWildMonNature handles its nature
static void TryApplyPokeblockBonus(struct Pokemon *mon, enum Species species)
{
    u32 i, color, numIvs;
    u8 perfectIv = MAX_PER_STAT_IVS;
    u8 abilityNum = 2;
    const u8 *ivs;
    struct Pokeblock *pokeblock;

    if (!GetSafariZoneFlag() || !HasSafariFeederBonus())
        return;

    pokeblock = SafariZoneGetActivePokeblock();
    if (pokeblock == NULL)
        return;

    // The Hidden Ability is guaranteed no matter which Pokéblock was fed.
    if (GetSpeciesAbility(species, abilityNum) != ABILITY_NONE)
        SetMonData(mon, MON_DATA_ABILITY_NUM, &abilityNum);

    color = GetPokeblockData(pokeblock, PBLOCK_COLOR);
    if (color == PBLOCK_CLR_GOLD)
    {
        ivs = sGoldPokeblockIvs[GetDominantPokeblockFlavor(pokeblock)];
        numIvs = POKEBLOCK_GOLD_PERFECT_IVS;
    }
    else
    {
        if (color >= ARRAY_COUNT(sPokeblockColorIvs))
            color = PBLOCK_CLR_BLACK;
        ivs = sPokeblockColorIvs[color];
        numIvs = POKEBLOCK_PERFECT_IVS;
    }

    for (i = 0; i < numIvs; i++)
        SetMonData(mon, ivs[i], &perfectIv);

    // Max HP depends on the HP IV, and the other stats on theirs, so the mon has
    // to be recalculated after its IVs change.
    CalculateMonStats(mon);
}

void CreateWildMon(enum Species species, u8 level)
{
    ZeroEnemyPartyMons();
    u32 personality = GetMonPersonality(species, GetSynchronizedGender(WILDMON_ORIGIN, species), PickWildMonNature(species), RANDOM_UNOWN_LETTER);
    CreateMonWithIVs(&gParties[B_TRAINER_OPPONENT_A][0], species, level, personality, OTID_STRUCT_PLAYER_ID, USE_RANDOM_IVS);
    TryApplyPokeblockBonus(&gParties[B_TRAINER_OPPONENT_A][0], species);
    GiveMonInitialMoveset(&gParties[B_TRAINER_OPPONENT_A][0]);
}

#ifdef BUGFIX
#define TRY_GET_ABILITY_INFLUENCED_WILD_MON_INDEX(wildPokemon, type, ability, ptr, count) TryGetAbilityInfluencedWildMonIndex(wildPokemon, type, ability, ptr, count)
#else
#define TRY_GET_ABILITY_INFLUENCED_WILD_MON_INDEX(wildPokemon, type, ability, ptr, count) TryGetAbilityInfluencedWildMonIndex(wildPokemon, type, ability, ptr)
#endif

bool8 TryGenerateWildMon(const struct WildPokemonInfo *wildMonInfo, enum WildPokemonArea area, u8 flags)
{
    ADMG_REQUIRE_VAR_SPAN(VAR_REPEL_STEP_COUNT, 1, FALSE);

    u8 wildMonIndex = 0;
    u32 slotCount = GetWildMonSlotCount(wildMonInfo, area);
    u8 level;

    switch (area)
    {
    case WILD_AREA_LAND:
        if (TRY_GET_ABILITY_INFLUENCED_WILD_MON_INDEX(wildMonInfo->wildPokemon, TYPE_STEEL, ABILITY_MAGNET_PULL, &wildMonIndex, slotCount))
            break;
        if (TRY_GET_ABILITY_INFLUENCED_WILD_MON_INDEX(wildMonInfo->wildPokemon, TYPE_ELECTRIC, ABILITY_STATIC, &wildMonIndex, slotCount))
            break;
        if (OW_LIGHTNING_ROD >= GEN_8 && TRY_GET_ABILITY_INFLUENCED_WILD_MON_INDEX(wildMonInfo->wildPokemon, TYPE_ELECTRIC, ABILITY_LIGHTNING_ROD, &wildMonIndex, slotCount))
            break;
        if (OW_FLASH_FIRE >= GEN_8 && TRY_GET_ABILITY_INFLUENCED_WILD_MON_INDEX(wildMonInfo->wildPokemon, TYPE_FIRE, ABILITY_FLASH_FIRE, &wildMonIndex, slotCount))
            break;
        if (OW_HARVEST >= GEN_8 && TRY_GET_ABILITY_INFLUENCED_WILD_MON_INDEX(wildMonInfo->wildPokemon, TYPE_GRASS, ABILITY_HARVEST, &wildMonIndex, slotCount))
            break;
        if (OW_STORM_DRAIN >= GEN_8 && TRY_GET_ABILITY_INFLUENCED_WILD_MON_INDEX(wildMonInfo->wildPokemon, TYPE_WATER, ABILITY_STORM_DRAIN, &wildMonIndex, slotCount))
            break;

        wildMonIndex = ChooseWildMonIndex(wildMonInfo, area);
        break;
    case WILD_AREA_WATER:
        if (TRY_GET_ABILITY_INFLUENCED_WILD_MON_INDEX(wildMonInfo->wildPokemon, TYPE_STEEL, ABILITY_MAGNET_PULL, &wildMonIndex, slotCount))
            break;
        if (TRY_GET_ABILITY_INFLUENCED_WILD_MON_INDEX(wildMonInfo->wildPokemon, TYPE_ELECTRIC, ABILITY_STATIC, &wildMonIndex, slotCount))
            break;
        if (OW_LIGHTNING_ROD >= GEN_8 && TRY_GET_ABILITY_INFLUENCED_WILD_MON_INDEX(wildMonInfo->wildPokemon, TYPE_ELECTRIC, ABILITY_LIGHTNING_ROD, &wildMonIndex, slotCount))
            break;
        if (OW_FLASH_FIRE >= GEN_8 && TRY_GET_ABILITY_INFLUENCED_WILD_MON_INDEX(wildMonInfo->wildPokemon, TYPE_FIRE, ABILITY_FLASH_FIRE, &wildMonIndex, slotCount))
            break;
        if (OW_HARVEST >= GEN_8 && TRY_GET_ABILITY_INFLUENCED_WILD_MON_INDEX(wildMonInfo->wildPokemon, TYPE_GRASS, ABILITY_HARVEST, &wildMonIndex, slotCount))
            break;
        if (OW_STORM_DRAIN >= GEN_8 && TRY_GET_ABILITY_INFLUENCED_WILD_MON_INDEX(wildMonInfo->wildPokemon, TYPE_WATER, ABILITY_STORM_DRAIN, &wildMonIndex, slotCount))
            break;

        wildMonIndex = ChooseWildMonIndex(wildMonInfo, area);
        break;
    case WILD_AREA_ROCKS:
        wildMonIndex = ChooseWildMonIndex(wildMonInfo, area);
        break;
    default:
    case WILD_AREA_FISHING:
    case WILD_AREA_HIDDEN:
        break;
    }

    level = ChooseWildMonLevel(wildMonInfo, wildMonIndex, area);
    if (flags & WILD_CHECK_REPEL && !IsWildLevelAllowedByRepel(level))
        return FALSE;
    if (gMapHeader.mapLayoutId != LAYOUT_BATTLE_FRONTIER_BATTLE_PIKE_ROOM_WILD_MONS && flags & WILD_CHECK_KEEN_EYE && !IsAbilityAllowingEncounter(level))
        return FALSE;

    CreateWildMon(wildMonInfo->wildPokemon[wildMonIndex].species, level);
    return TRUE;
}

static enum Species GenerateFishingWildMon(const struct WildPokemonInfo *wildMonInfo, u8 rod)
{
    ADMG_REQUIRE_VAR_SPAN(VAR_REPEL_STEP_COUNT, 1, SPECIES_NONE);

    u8 wildMonIndex;
    if (wildMonInfo->numSlots != 0)
        wildMonIndex = ChooseWildMonIndexByChance(wildMonInfo, WILD_AREA_FISHING, rod, LURE_STEP_COUNT != 0);
    else
        wildMonIndex = ChooseWildMonIndex_Fishing(rod);
    enum Species wildMonSpecies = wildMonInfo->wildPokemon[wildMonIndex].species;
    u8 level = ChooseWildMonLevel(wildMonInfo, wildMonIndex, WILD_AREA_FISHING);

    UpdateChainFishingStreak();
    CreateWildMon(wildMonSpecies, level);
    return wildMonSpecies;
}

static bool8 EncounterOddsCheck(u16 encounterRate)
{
    if (Random() % MAX_ENCOUNTER_RATE < encounterRate)
        return TRUE;
    else
        return FALSE;
}

// Returns true if it will try to create a wild encounter.
static u32 WildEncounterOdds(u32 encounterRate, bool8 ignoreAbility)
{
    ADMG_REQUIRE_VAR_SPAN(VAR_REPEL_STEP_COUNT, 1, FALSE);

    encounterRate *= 16;
    if (TestPlayerAvatarFlags(PLAYER_AVATAR_FLAG_MACH_BIKE | PLAYER_AVATAR_FLAG_ACRO_BIKE))
        encounterRate = encounterRate * 80 / 100;
    ApplyFluteEncounterRateMod(&encounterRate);
    ApplyCleanseTagEncounterRateMod(&encounterRate);
    if (LURE_STEP_COUNT != 0)
        encounterRate *= 2;
    if (!ignoreAbility && !GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SANITY_IS_EGG))
    {
        enum Ability ability = GetMonAbility(&gParties[B_TRAINER_PLAYER][0]);

        if (ability == ABILITY_STENCH && gMapHeader.mapLayoutId == LAYOUT_BATTLE_FRONTIER_BATTLE_PYRAMID_FLOOR)
            encounterRate = encounterRate * 3 / 4;
        else if (ability == ABILITY_STENCH)
            encounterRate /= 2;
        else if (ability == ABILITY_ILLUMINATE)
            encounterRate *= 2;
        else if (ability == ABILITY_WHITE_SMOKE)
            encounterRate /= 2;
        else if (ability == ABILITY_ARENA_TRAP)
            encounterRate *= 2;
        else if (ability == ABILITY_SAND_VEIL && ADMG_GetWeatherRules(gSaveBlock1Ptr->weather) == WEATHER_SANDSTORM)
            encounterRate /= 2;
        else if (ability == ABILITY_SNOW_CLOAK && ADMG_GetWeatherRules(gSaveBlock1Ptr->weather) == WEATHER_SNOW)
            encounterRate /= 2;
        else if (ability == ABILITY_QUICK_FEET)
            encounterRate /= 2;
        else if (ability == ABILITY_INFILTRATOR && OW_INFILTRATOR >= GEN_8)
            encounterRate /= 2;
        else if (ability == ABILITY_NO_GUARD)
            encounterRate *= 2;
    }
    if (encounterRate > MAX_ENCOUNTER_RATE)
        encounterRate = MAX_ENCOUNTER_RATE;
    return encounterRate;
}

static bool8 WildEncounterCheck(u32 encounterRate, bool8 ignoreAbility)
{
    return EncounterOddsCheck(WildEncounterOdds(encounterRate, ignoreAbility));
}

// When you first step on a different type of metatile, there's a 40% chance it
// skips the wild encounter check entirely.
static bool8 AllowWildCheckOnNewMetatile(void)
{
    if (Random() % 100 >= 60)
        return FALSE;
    else
        return TRUE;
}

bool8 AreLegendariesInSootopolisPreventingEncounters(void)
{
    if (gSaveBlock1Ptr->location.mapId != MAP_SOOTOPOLIS_CITY)
    {
        return FALSE;
    }

    return FlagGet(FLAG_LEGENDARIES_IN_SOOTOPOLIS);
}

bool8 StandardWildEncounter(u16 curMetatileBehavior, u16 prevMetatileBehavior)
{
    u32 headerId;
    enum TimeOfDay timeOfDay;
    struct Roamer *roamer;

    if (sWildEncountersDisabled == TRUE)
        return FALSE;

    headerId = GetCurrentMapWildMonHeaderId();
    if (headerId == HEADER_NONE)
    {
        if (gMapHeader.mapLayoutId == LAYOUT_BATTLE_FRONTIER_BATTLE_PIKE_ROOM_WILD_MONS)
        {
            headerId = GetBattlePikeWildMonHeaderId();
            timeOfDay = GetTimeOfDayForEncounters(headerId, WILD_AREA_LAND);

            if (prevMetatileBehavior != curMetatileBehavior && !AllowWildCheckOnNewMetatile())
                return FALSE;
            else if (WildEncounterCheck(gBattlePikeWildMonHeaders[headerId].encounterTypes[timeOfDay].landMonsInfo->encounterRate, FALSE) != TRUE)
                return FALSE;
            else if (TryGenerateWildMon(gBattlePikeWildMonHeaders[headerId].encounterTypes[timeOfDay].landMonsInfo, WILD_AREA_LAND, WILD_CHECK_KEEN_EYE) != TRUE)
                return FALSE;
            else if (!TryGenerateBattlePikeWildMon(TRUE))
                return FALSE;

            BattleSetup_StartBattlePikeWildBattle();
            return TRUE;
        }
        if (gMapHeader.mapLayoutId == LAYOUT_BATTLE_FRONTIER_BATTLE_PYRAMID_FLOOR)
        {
            headerId = gSaveBlock2Ptr->frontier.curChallengeBattleNum;
            timeOfDay = GetTimeOfDayForEncounters(headerId, WILD_AREA_LAND);

            if (prevMetatileBehavior != curMetatileBehavior && !AllowWildCheckOnNewMetatile())
                return FALSE;
            else if (WildEncounterCheck(gBattlePyramidWildMonHeaders[headerId].encounterTypes[timeOfDay].landMonsInfo->encounterRate, FALSE) != TRUE)
                return FALSE;
            else if (TryGenerateWildMon(gBattlePyramidWildMonHeaders[headerId].encounterTypes[timeOfDay].landMonsInfo, WILD_AREA_LAND, WILD_CHECK_KEEN_EYE) != TRUE)
                return FALSE;

            GenerateBattlePyramidWildMon(SPECIES_NONE);
            BattleSetup_StartWildBattle();
            return TRUE;
        }
    }
    else
    {
        if (MetatileBehavior_IsLandWildEncounter(curMetatileBehavior) == TRUE)
        {
            timeOfDay = GetTimeOfDayForEncounters(headerId, WILD_AREA_LAND);

            if (gWildMonHeaders[headerId].encounterTypes[timeOfDay].landMonsInfo == NULL)
                return FALSE;
            else if (prevMetatileBehavior != curMetatileBehavior && !AllowWildCheckOnNewMetatile())
                return FALSE;
            else if (WildEncounterCheck(gWildMonHeaders[headerId].encounterTypes[timeOfDay].landMonsInfo->encounterRate, FALSE) != TRUE)
                return FALSE;

            if (TryStartRoamerEncounter())
            {
                roamer = GetRoamer(gEncounteredRoamerIndex);
                if (!IsWildLevelAllowedByRepel(roamer->level))
                    return FALSE;

                BattleSetup_StartRoamerBattle();
                return TRUE;
            }
            else
            {
                if (DoMassOutbreakEncounterTest() == TRUE && SetUpMassOutbreakEncounter(WILD_CHECK_REPEL | WILD_CHECK_KEEN_EYE) == TRUE)
                {
                    BattleSetup_StartWildBattle();
                    return TRUE;
                }

                // try a regular wild land encounter
                if (TryGenerateWildMon(gWildMonHeaders[headerId].encounterTypes[timeOfDay].landMonsInfo, WILD_AREA_LAND, WILD_CHECK_REPEL | WILD_CHECK_KEEN_EYE) == TRUE)
                {
                    if (TryDoDoubleWildBattle())
                    {
                        struct Pokemon mon1 = gParties[B_TRAINER_OPPONENT_A][0];
                        TryGenerateWildMon(gWildMonHeaders[headerId].encounterTypes[timeOfDay].landMonsInfo, WILD_AREA_LAND, WILD_CHECK_KEEN_EYE);
                        gParties[B_TRAINER_OPPONENT_A][1] = mon1;
                        BattleSetup_StartDoubleWildBattle();
                    }
                    else
                    {
                        BattleSetup_StartWildBattle();
                    }
                    return TRUE;
                }

                return FALSE;
            }
        }
        else if (MetatileBehavior_IsWaterWildEncounter(curMetatileBehavior) == TRUE
                 || (TestPlayerAvatarFlags(PLAYER_AVATAR_FLAG_SURFING) && MetatileBehavior_IsBridgeOverWater(curMetatileBehavior) == TRUE))
        {
            timeOfDay = GetTimeOfDayForEncounters(headerId, WILD_AREA_WATER);

            if (AreLegendariesInSootopolisPreventingEncounters() == TRUE)
                return FALSE;
            else if (gWildMonHeaders[headerId].encounterTypes[timeOfDay].waterMonsInfo == NULL)
                return FALSE;
            else if (prevMetatileBehavior != curMetatileBehavior && !AllowWildCheckOnNewMetatile())
                return FALSE;
            else if (WildEncounterCheck(gWildMonHeaders[headerId].encounterTypes[timeOfDay].waterMonsInfo->encounterRate, FALSE) != TRUE)
                return FALSE;

            if (TryStartRoamerEncounter())
            {
                roamer = GetRoamer(gEncounteredRoamerIndex);
                if (!IsWildLevelAllowedByRepel(roamer->level))
                    return FALSE;

                BattleSetup_StartRoamerBattle();
                return TRUE;
            }
            else // try a regular surfing encounter
            {
                if (TryGenerateWildMon(gWildMonHeaders[headerId].encounterTypes[timeOfDay].waterMonsInfo, WILD_AREA_WATER, WILD_CHECK_REPEL | WILD_CHECK_KEEN_EYE) == TRUE)
                {
                    gIsSurfingEncounter = TRUE;
                    if (TryDoDoubleWildBattle())
                    {
                        struct Pokemon mon1 = gParties[B_TRAINER_OPPONENT_A][0];
                        TryGenerateWildMon(gWildMonHeaders[headerId].encounterTypes[timeOfDay].waterMonsInfo, WILD_AREA_WATER, WILD_CHECK_KEEN_EYE);
                        gParties[B_TRAINER_OPPONENT_A][1] = mon1;
                        BattleSetup_StartDoubleWildBattle();
                    }
                    else
                    {
                        BattleSetup_StartWildBattle();
                    }
                    return TRUE;
                }

                return FALSE;
            }
        }
    }

    return FALSE;
}

void rockSmashRNG(struct ScriptContext *ctx)
{
    u32 headerId = GetCurrentMapWildMonHeaderId();
    enum TimeOfDay timeOfDay;
    enum RockSmashResult rockSmashResult;
    u32 encounterChance = 0;

    if (headerId != HEADER_NONE)
    {
        timeOfDay = GetTimeOfDayForEncounters(headerId, WILD_AREA_ROCKS);
        const struct WildPokemonInfo *wildPokemonInfo = gWildMonHeaders[headerId].encounterTypes[timeOfDay].rockSmashMonsInfo;

        // A map can have rocks without any Pokémon in them
        if (wildPokemonInfo != NULL)
            encounterChance = WildEncounterOdds(wildPokemonInfo->encounterRate, TRUE);
    }

    if (OW_ROCK_SMASH_ITEMS >= GEN_6)
    {
        if (encounterChance != 0)
            rockSmashResult = RandomWeighted(RNG_NONE, 1, 1, 1);// 1/3 chance to do each.
        else 
            rockSmashResult = RandomWeighted(RNG_NONE, 2, 0, 1);// 2/3 chance to do nothing, 1/3 chance of item
        //By instead using RandomWeighted(RNG_NONE, 320, encounterChance, 320), you can adjust rock smash encounter odds by map.
    }
    else if (OW_ROCK_SMASH_ITEMS >= GEN_4)
    {
        if (EncounterOddsCheck(encounterChance))
        {
            gSpecialVar_Result = ROCK_SMASH_ENCOUNTER;
            return;
        }
        u16 itemRate = gMapHeader.events->objectEvents[(gSpecialVar_LastTalked - 1)].trainerRange_berryTreeId;// this is 0 on everything by default. 
        itemRate &= 0xFF;//bitmask to remove any data representing user's table
        if (itemRate == 0)
            itemRate = OW_ROCK_SMASH_ITEMS_USE_DEFAULT_CHANCE;

        u32 partySlot = VarGet(VAR_0x8006);
        if (DoesRockSmashUserHaveIncreasedItemLikelihood(partySlot))
            itemRate += 5;

        if (VarGet(VAR_0x8004) == TRUE)// if the script for the follower smashing the rock is playing
            itemRate += 5;

        rockSmashResult = ROCK_SMASH_ITEM * RandomPercentage(RNG_NONE, itemRate);// returns either 0 or 2
    }
    else
    {
        rockSmashResult = EncounterOddsCheck(encounterChance);
//EncounterOddsCheck returns either 0 or 1, meaning nothing or encounter. This violates types, but rockSmashResult is immediately put into a var.
    }

    gSpecialVar_Result = rockSmashResult;
}
void RockSmashWildEncounter(void)
{
    u32 headerId = GetCurrentMapWildMonHeaderId();
    enum TimeOfDay timeOfDay;

    if (headerId != HEADER_NONE)
    {
        timeOfDay = GetTimeOfDayForEncounters(headerId, WILD_AREA_ROCKS);

        const struct WildPokemonInfo *wildPokemonInfo = gWildMonHeaders[headerId].encounterTypes[timeOfDay].rockSmashMonsInfo;

        if (wildPokemonInfo == NULL)
        {
            gSpecialVar_Result = FALSE;
        }
        else if (TryGenerateWildMon(wildPokemonInfo, WILD_AREA_ROCKS, WILD_CHECK_REPEL | WILD_CHECK_KEEN_EYE) == TRUE)
        {
            if (TryDoDoubleWildBattle())
            {
                struct Pokemon mon1 = gParties[B_TRAINER_OPPONENT_A][0];
                TryGenerateWildMon(wildPokemonInfo, WILD_AREA_ROCKS, WILD_CHECK_REPEL | WILD_CHECK_KEEN_EYE);
                gParties[B_TRAINER_OPPONENT_A][1] = mon1;
                BattleSetup_StartDoubleWildBattle();
                gSpecialVar_Result = TRUE;
            }
            else {
                BattleSetup_StartWildBattle();
                gSpecialVar_Result = TRUE;
            }
        }
        else
        {
            gSpecialVar_Result = FALSE;
        }
    }
    else
    {
        gSpecialVar_Result = FALSE;
    }
}

bool8 SweetScentWildEncounter(void)
{
    s16 x, y;
    u32 headerId;
    enum TimeOfDay timeOfDay;

    PlayerGetDestCoords(&x, &y);
    headerId = GetCurrentMapWildMonHeaderId();
    if (headerId == HEADER_NONE)
    {
        if (gMapHeader.mapLayoutId == LAYOUT_BATTLE_FRONTIER_BATTLE_PIKE_ROOM_WILD_MONS)
        {
            headerId = GetBattlePikeWildMonHeaderId();
            timeOfDay = GetTimeOfDayForEncounters(headerId, WILD_AREA_LAND);

            if (TryGenerateWildMon(gBattlePikeWildMonHeaders[headerId].encounterTypes[timeOfDay].landMonsInfo, WILD_AREA_LAND, 0) != TRUE)
                return FALSE;

            TryGenerateBattlePikeWildMon(FALSE);
            BattleSetup_StartBattlePikeWildBattle();
            return TRUE;
        }
        if (gMapHeader.mapLayoutId == LAYOUT_BATTLE_FRONTIER_BATTLE_PYRAMID_FLOOR)
        {
            headerId = gSaveBlock2Ptr->frontier.curChallengeBattleNum;
            timeOfDay = GetTimeOfDayForEncounters(headerId, WILD_AREA_LAND);

            if (TryGenerateWildMon(gBattlePyramidWildMonHeaders[headerId].encounterTypes[timeOfDay].landMonsInfo, WILD_AREA_LAND, 0) != TRUE)
                return FALSE;

            GenerateBattlePyramidWildMon(SPECIES_NONE);
            BattleSetup_StartWildBattle();
            return TRUE;
        }
    }
    else
    {
        if (MetatileBehavior_IsLandWildEncounter(MapGridGetMetatileBehaviorAt(x, y)) == TRUE)
        {
            timeOfDay = GetTimeOfDayForEncounters(headerId, WILD_AREA_LAND);

            if (gWildMonHeaders[headerId].encounterTypes[timeOfDay].landMonsInfo == NULL)
                return FALSE;

            if (TryStartRoamerEncounter())
            {
                BattleSetup_StartRoamerBattle();
                return TRUE;
            }

            if (DoMassOutbreakEncounterTest() == TRUE)
                SetUpMassOutbreakEncounter(0);
            else
                TryGenerateWildMon(gWildMonHeaders[headerId].encounterTypes[timeOfDay].landMonsInfo, WILD_AREA_LAND, 0);

            BattleSetup_StartWildBattle();
            return TRUE;
        }
        else if (MetatileBehavior_IsWaterWildEncounter(MapGridGetMetatileBehaviorAt(x, y)) == TRUE)
        {
            timeOfDay = GetTimeOfDayForEncounters(headerId, WILD_AREA_WATER);

            if (AreLegendariesInSootopolisPreventingEncounters() == TRUE)
                return FALSE;
            if (gWildMonHeaders[headerId].encounterTypes[timeOfDay].waterMonsInfo == NULL)
                return FALSE;

            if (TryStartRoamerEncounter())
            {
                BattleSetup_StartRoamerBattle();
                return TRUE;
            }

            TryGenerateWildMon(gWildMonHeaders[headerId].encounterTypes[timeOfDay].waterMonsInfo, WILD_AREA_WATER, 0);
            BattleSetup_StartWildBattle();
            return TRUE;
        }
    }

    return FALSE;
}

bool8 DoesCurrentMapHaveFishingMons(void)
{
    u32 headerId = GetCurrentMapWildMonHeaderId();
    enum TimeOfDay timeOfDay = GetTimeOfDayForEncounters(headerId, WILD_AREA_FISHING);

    if (headerId != HEADER_NONE && gWildMonHeaders[headerId].encounterTypes[timeOfDay].fishingMonsInfo != NULL)
        return TRUE;
    else
        return FALSE;
}

void FishingWildEncounter(u8 rod)
{
    ADMG_REQUIRE_VAR_SPAN(VAR_REPEL_STEP_COUNT, 1);

    enum Species species;
    u32 headerId;
    s16 x, y;
    enum TimeOfDay timeOfDay;

    gIsFishingEncounter = TRUE;
    GetXYCoordsOneStepInFrontOfPlayer(&x, &y);
    if (CheckFeebasAtCoords(x, y) == TRUE)
    {
        u8 level = ChooseWildMonLevel(&gWildFeebasInfo, 0, WILD_AREA_FISHING);

        species = gWildFeebas.species;
        CreateWildMon(species, level);
    }
    else
    {
        headerId = GetCurrentMapWildMonHeaderId();
        timeOfDay = GetTimeOfDayForEncounters(headerId, WILD_AREA_FISHING);
        species = GenerateFishingWildMon(gWildMonHeaders[headerId].encounterTypes[timeOfDay].fishingMonsInfo, rod);
    }

    IncrementGameStat(GAME_STAT_FISHING_ENCOUNTERS);
    SetPokemonAnglerSpecies(species);
    BattleSetup_StartWildBattle();
}

u32 GetLocalWildMon(bool8 *isWaterMon)
{
    ADMG_REQUIRE_VAR_SPAN(VAR_REPEL_STEP_COUNT, 1, SPECIES_NONE);

    u32 headerId;
    enum TimeOfDay timeOfDay;
    const struct WildPokemonInfo *landMonsInfo;
    const struct WildPokemonInfo *waterMonsInfo;

    *isWaterMon = FALSE;
    headerId = GetCurrentMapWildMonHeaderId();
    if (headerId == HEADER_NONE)
        return SPECIES_NONE;

    timeOfDay = GetTimeOfDayForEncounters(headerId, WILD_AREA_LAND);
    landMonsInfo = gWildMonHeaders[headerId].encounterTypes[timeOfDay].landMonsInfo;

    timeOfDay = GetTimeOfDayForEncounters(headerId, WILD_AREA_WATER);
    waterMonsInfo = gWildMonHeaders[headerId].encounterTypes[timeOfDay].waterMonsInfo;

    // Neither
    if (landMonsInfo == NULL && waterMonsInfo == NULL)
        return SPECIES_NONE;
    // Land Pokémon
    else if (landMonsInfo != NULL && waterMonsInfo == NULL)
        return landMonsInfo->wildPokemon[ChooseWildMonIndex(landMonsInfo, WILD_AREA_LAND)].species;
    // Water Pokémon
    else if (landMonsInfo == NULL && waterMonsInfo != NULL)
    {
        *isWaterMon = TRUE;
        return waterMonsInfo->wildPokemon[ChooseWildMonIndex(waterMonsInfo, WILD_AREA_WATER)].species;
    }
    // Either land or water Pokémon
    if ((Random() % 100) < 80)
    {
        return landMonsInfo->wildPokemon[ChooseWildMonIndex(landMonsInfo, WILD_AREA_LAND)].species;
    }
    else
    {
        *isWaterMon = TRUE;
        return waterMonsInfo->wildPokemon[ChooseWildMonIndex(waterMonsInfo, WILD_AREA_WATER)].species;
    }
}

u32 GetLocalWaterMon(void)
{
    ADMG_REQUIRE_VAR_SPAN(VAR_REPEL_STEP_COUNT, 1, SPECIES_NONE);

    u32 headerId = GetCurrentMapWildMonHeaderId();
    enum TimeOfDay timeOfDay;

    if (headerId != HEADER_NONE)
    {
        timeOfDay = GetTimeOfDayForEncounters(headerId, WILD_AREA_WATER);

        const struct WildPokemonInfo *waterMonsInfo = gWildMonHeaders[headerId].encounterTypes[timeOfDay].waterMonsInfo;

        if (waterMonsInfo)
            return waterMonsInfo->wildPokemon[ChooseWildMonIndex(waterMonsInfo, WILD_AREA_WATER)].species;
    }
    return SPECIES_NONE;
}

bool8 UpdateRepelCounter(void)
{
    u16 repelLureVar = VarGet(VAR_REPEL_STEP_COUNT);
    u16 steps = REPEL_LURE_STEPS(repelLureVar);
    bool32 isLure = IS_LAST_USED_LURE(repelLureVar);

    if (InBattlePike() || CurrentBattlePyramidLocation() != PYRAMID_LOCATION_NONE)
        return FALSE;
    if (InUnionRoom() == TRUE)
        return FALSE;

    if (steps != 0)
    {
        steps--;
        if (!isLure)
        {
            VarSet(VAR_REPEL_STEP_COUNT, steps);
            if (steps == 0)
            {
                ScriptContext_SetupScript(EventScript_SprayWoreOff);
                return TRUE;
            }
        }
        else
        {
            VarSet(VAR_REPEL_STEP_COUNT, steps | REPEL_LURE_MASK);
            if (steps == 0)
            {
                ScriptContext_SetupScript(EventScript_SprayWoreOff);
                return TRUE;
            }
        }

    }
    return FALSE;
}

bool8 IsWildLevelAllowedByRepel(u8 wildLevel)
{
    ADMG_REQUIRE_VAR_SPAN(VAR_REPEL_STEP_COUNT, 1, FALSE);

    u8 i;

    if (!REPEL_STEP_COUNT)
        return TRUE;

    for (i = 0; i < PARTY_SIZE; i++)
    {
        if (I_REPEL_INCLUDE_FAINTED == GEN_1 || I_REPEL_INCLUDE_FAINTED >= GEN_6 || GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_HP))
        {
            if (!GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_IS_EGG))
                return wildLevel >= GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_LEVEL);
        }
    }

    return FALSE;
}

bool8 IsAbilityAllowingEncounter(u8 level)
{
    enum Ability ability;

    if (GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SANITY_IS_EGG))
        return TRUE;

    ability = GetMonAbility(&gParties[B_TRAINER_PLAYER][0]);
    if (ability == ABILITY_KEEN_EYE || ability == ABILITY_INTIMIDATE)
    {
        u8 playerMonLevel = GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_LEVEL);
        if (playerMonLevel > 5 && level <= playerMonLevel - 5 && !(Random() % 2))
            return FALSE;
    }

    return TRUE;
}

static bool8 TryGetRandomWildMonIndexByType(const struct WildPokemon *wildMon, enum Type type, u8 numMon, u8 *monIndex)
{
    u8 validIndexes[numMon]; // variable length array, an interesting feature
    u8 i, validMonCount;

    for (i = 0; i < numMon; i++)
        validIndexes[i] = 0;

    for (validMonCount = 0, i = 0; i < numMon; i++)
    {
        if (GetSpeciesType(wildMon[i].species, 0) == type || GetSpeciesType(wildMon[i].species, 1) == type)
            validIndexes[validMonCount++] = i;
    }

    if (validMonCount == 0 || validMonCount == numMon)
        return FALSE;

    *monIndex = validIndexes[Random() % validMonCount];
    return TRUE;
}

#include "data.h"

static u8 GetMaxLevelOfSpeciesInWildTable(const struct WildPokemonInfo *wildMonInfo, enum Species species, enum WildPokemonArea area)
{
    const struct WildPokemon *wildMon = wildMonInfo->wildPokemon;
    u32 numMon = 0;
    u8 maxLevel = 0;

    if (area == WILD_AREA_LAND || area == WILD_AREA_WATER || area == WILD_AREA_ROCKS)
        numMon = GetWildMonSlotCount(wildMonInfo, area);

    for (u32 i = 0; i < numMon; i++)
    {
        if (wildMon[i].species == species && wildMon[i].maxLevel > maxLevel)
            maxLevel = wildMon[i].maxLevel;
    }

    return maxLevel;
}

#ifdef BUGFIX
static bool8 TryGetAbilityInfluencedWildMonIndex(const struct WildPokemon *wildMon, enum Type type, enum Ability ability, u8 *monIndex, u32 size)
#else
static bool8 TryGetAbilityInfluencedWildMonIndex(const struct WildPokemon *wildMon, enum Type type, enum Ability ability, u8 *monIndex)
#endif
{
    if (GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SANITY_IS_EGG))
        return FALSE;
    else if (GetMonAbility(&gParties[B_TRAINER_PLAYER][0]) != ability)
        return FALSE;
    else if (Random() % 2 != 0)
        return FALSE;

#ifdef BUGFIX
    return TryGetRandomWildMonIndexByType(wildMon, type, size, monIndex);
#else
    return TryGetRandomWildMonIndexByType(wildMon, type, NUM_LAND_MONS_ENCOUNTER_SLOTS, monIndex);
#endif
}

static void ApplyFluteEncounterRateMod(u32 *encRate)
{
    if (FlagGet(FLAG_SYS_ENC_UP_ITEM) == TRUE)
        *encRate += *encRate / 2;
    else if (FlagGet(FLAG_SYS_ENC_DOWN_ITEM) == TRUE)
        *encRate = *encRate / 2;
}

static void ApplyCleanseTagEncounterRateMod(u32 *encRate)
{
    enum Item heldItem = GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HELD_ITEM);
    if (gItemsInfo[heldItem].holdEffect == HOLD_EFFECT_REPEL)
        *encRate = *encRate * 2 / 3;
}

bool8 TryDoDoubleWildBattle(void)
{
    if (GetSafariZoneFlag()
      || (WE_DOUBLE_WILD_REQUIRE_2_MONS && GetMonsStateToDoubles() != PLAYER_HAS_TWO_USABLE_MONS))
        return FALSE;
    if (FollowerNPCIsBattlePartner() && ADMG_GetFeatureBinding(ADMG_BINDING_FNPC_FLAG_PARTNER_WILD_BATTLES) != 0
     && (ADMG_GetFeatureBinding(ADMG_BINDING_FNPC_FLAG_PARTNER_WILD_BATTLES) == FNPC_ALWAYS || FlagGet(ADMG_GetFeatureBinding(ADMG_BINDING_FNPC_FLAG_PARTNER_WILD_BATTLES))) && FNPC_NPC_FOLLOWER_WILD_BATTLE_VS_2 == TRUE)
        return TRUE;
    else if (FlagGet(ADMG_GetFeatureBinding(ADMG_BINDING_WE_FLAG_FORCE_DOUBLE_WILD)))
        return TRUE;
    else if (RandomPercentage(RNG_NONE, WE_DOUBLE_WILD_CHANCE))
        return TRUE;
    return FALSE;
}

u32 ChooseHiddenMonIndex(void)
{
    #ifdef ENCOUNTER_CHANCE_HIDDEN_MONS_TOTAL
        u8 rand = Random() % ENCOUNTER_CHANCE_HIDDEN_MONS_TOTAL;

        if (rand < ENCOUNTER_CHANCE_HIDDEN_MONS_SLOT_0)
            return 0;
        else if (rand >= ENCOUNTER_CHANCE_HIDDEN_MONS_SLOT_0 && rand < ENCOUNTER_CHANCE_HIDDEN_MONS_SLOT_1)
            return 1;
        else
            return 2;
    #else
        return 0xFF;
    #endif
}

bool32 MapHasNoEncounterData(void)
{
    return (GetCurrentMapWildMonHeaderId() == HEADER_NONE);
}

ADMG_RETAIN_FUNCTION(ADMG_GetWildEncounterHeaderCount);
ADMG_RETAIN_FUNCTION(ADMG_FindWildMonHeaderForMap);
ADMG_RETAIN_FUNCTION(GetCurrentMapWildMonHeaderId);
ADMG_RETAIN_FUNCTION(ADMG_GetEffectiveEncounterTime);
ADMG_RETAIN_FUNCTION(ADMG_GetEffectiveEncounterInfo);
ADMG_RETAIN_FUNCTION(ADMG_GetWildEncounterSlotCount);
ADMG_RETAIN_FUNCTION(ADMG_GetTimeEncounterFallback);

ADMG_NATIVE_ENTRY u32 ADMG_FindWildEncounterHeader(u32 mapId)
{
    return ADMG_FindWildMonHeaderForMap(mapId);
}
ADMG_RETAIN_FUNCTION(ADMG_FindWildEncounterHeader);

/* Generate an enemy Pokémon using the current map, encounter area and effective time,
 * without scheduling a battle. The creation path clears both opponent parties
 * before writing opponent A's first slot.
 * Fishing reuses the static generator's slot and level selection and chain-fishing updates. */
ADMG_NATIVE_ENTRY u32 ADMG_GenerateEffectiveEncounter(u32 area, u32 rod)
{
    if (area > WILD_AREA_FISHING || (area == WILD_AREA_FISHING && rod > SUPER_ROD))
        return SPECIES_NONE;
    const struct WildPokemonInfo *info = ADMG_GetEffectiveEncounterInfo(GetCurrentMapWildMonHeaderId(), area);
    if (info == NULL || info->wildPokemon == NULL)
        return SPECIES_NONE;
    if (area == WILD_AREA_FISHING)
        return GenerateFishingWildMon(info, rod);
    if (!TryGenerateWildMon(info, area, 0))
        return SPECIES_NONE;
    return GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_SPECIES);
}
ADMG_RETAIN_FUNCTION(ADMG_GenerateEffectiveEncounter);

ADMG_RETAIN_FUNCTION(GetLocalWildMon);
ADMG_RETAIN_FUNCTION(GetLocalWaterMon);
