#include "global.h"
#include "event_data.h"
#include "ow_abilities.h"
#include "pokemon.h"
#include "random.h"
#include "roamer.h"
#include "admg_feature_settings.h"
#include "admg_region.h"
#include "admg_state.h"
#include "config/overworld.h"
#include "constants/admg_state_ids.h"

// Despite having a variable to track it, Emerald's roamer is
// hard-coded to only ever be in map group 0
#define ROAMER_MAP_GROUP 0

// VAR_STARTER_MON_FRLG: 0 Bulbasaur, 1 Squirtle, 2 Charmander
#define KANTO_STARTER_COUNT 3

// Emerald's records are in SaveBlock1, Kanto's and the added regions' in sections of their own
#define ROAMER(index) (GetRoamer(index))

struct Roamer *GetRoamer(u32 roamerIndex)
{
    if (roamerIndex < ROAMER_COUNT)
        return &gSaveBlock1Ptr->roamer[roamerIndex];
    if (roamerIndex == ADMG_KANTO_ROAMER_INDEX)
        return &gADMG_KantoServices.kantoRoamer;
    roamerIndex -= ADMG_REGION_ROAMERS_FIRST;
    return &gADMG_RegionRoamers[roamerIndex / ADMG_REGION_ROAMERS][roamerIndex % ADMG_REGION_ROAMERS];
}

static bool32 IsKantoRoamerIndex(u32 roamerIndex)
{
    return roamerIndex == ADMG_KANTO_ROAMER_INDEX;
}

// The player's last three maps, whole: an added map's group is 256 or more
EWRAM_DATA static MapId sLocationHistory[ADMG_TOTAL_ROAMER_COUNT][3] = {0};
EWRAM_DATA static MapId sRoamerLocation[ADMG_TOTAL_ROAMER_COUNT] = {0};
EWRAM_DATA u8 gEncounteredRoamerIndex = 0;

#define ___ MAP_NUM(MAP_UNDEFINED) // For empty spots in the location table

// Note: There are two potential softlocks that can occur with this table if its maps are
//       changed in particular ways. They can be avoided by ensuring the following:
//       - There must be at least 2 location sets that start with a different map,
//         i.e. every location set cannot start with the same map. This is because of
//         the while loop in RoamerMoveToOtherLocationSet.
//       - Each location set must have at least 3 unique maps. This is because of
//         the while loop in RoamerMove. In this loop the first map in the set is
//         ignored, and an additional map is ignored if the roamer was there recently.
//       - Additionally, while not a softlock, it's worth noting that if for any
//         map in the location table there is not a location set that starts with
//         that map then the roamer will be significantly less likely to move away
//         from that map when it lands there.
static const u8 sRoamerLocations[][6] =
{
    { MAP_NUM(MAP_ROUTE110), MAP_NUM(MAP_ROUTE111), MAP_NUM(MAP_ROUTE117), MAP_NUM(MAP_ROUTE118), MAP_NUM(MAP_ROUTE134), ___ },
    { MAP_NUM(MAP_ROUTE111), MAP_NUM(MAP_ROUTE110), MAP_NUM(MAP_ROUTE117), MAP_NUM(MAP_ROUTE118), ___, ___ },
    { MAP_NUM(MAP_ROUTE117), MAP_NUM(MAP_ROUTE111), MAP_NUM(MAP_ROUTE110), MAP_NUM(MAP_ROUTE118), ___, ___ },
    { MAP_NUM(MAP_ROUTE118), MAP_NUM(MAP_ROUTE117), MAP_NUM(MAP_ROUTE110), MAP_NUM(MAP_ROUTE111), MAP_NUM(MAP_ROUTE119), MAP_NUM(MAP_ROUTE123) },
    { MAP_NUM(MAP_ROUTE119), MAP_NUM(MAP_ROUTE118), MAP_NUM(MAP_ROUTE120), ___, ___, ___ },
    { MAP_NUM(MAP_ROUTE120), MAP_NUM(MAP_ROUTE119), MAP_NUM(MAP_ROUTE121), ___, ___, ___ },
    { MAP_NUM(MAP_ROUTE121), MAP_NUM(MAP_ROUTE120), MAP_NUM(MAP_ROUTE122), MAP_NUM(MAP_ROUTE123), ___, ___ },
    { MAP_NUM(MAP_ROUTE122), MAP_NUM(MAP_ROUTE121), MAP_NUM(MAP_ROUTE123), ___, ___, ___ },
    { MAP_NUM(MAP_ROUTE123), MAP_NUM(MAP_ROUTE122), MAP_NUM(MAP_ROUTE118), ___, ___, ___ },
    { MAP_NUM(MAP_ROUTE124), MAP_NUM(MAP_ROUTE121), MAP_NUM(MAP_ROUTE125), MAP_NUM(MAP_ROUTE126), ___, ___ },
    { MAP_NUM(MAP_ROUTE125), MAP_NUM(MAP_ROUTE124), MAP_NUM(MAP_ROUTE127), ___, ___, ___ },
    { MAP_NUM(MAP_ROUTE126), MAP_NUM(MAP_ROUTE124), MAP_NUM(MAP_ROUTE127), ___, ___, ___ },
    { MAP_NUM(MAP_ROUTE127), MAP_NUM(MAP_ROUTE125), MAP_NUM(MAP_ROUTE126), MAP_NUM(MAP_ROUTE128), ___, ___ },
    { MAP_NUM(MAP_ROUTE128), MAP_NUM(MAP_ROUTE127), MAP_NUM(MAP_ROUTE129), ___, ___, ___ },
    { MAP_NUM(MAP_ROUTE129), MAP_NUM(MAP_ROUTE128), MAP_NUM(MAP_ROUTE130), ___, ___, ___ },
    { MAP_NUM(MAP_ROUTE130), MAP_NUM(MAP_ROUTE129), MAP_NUM(MAP_ROUTE131), ___, ___, ___ },
    { MAP_NUM(MAP_ROUTE131), MAP_NUM(MAP_ROUTE130), MAP_NUM(MAP_ROUTE132), ___, ___, ___ },
    { MAP_NUM(MAP_ROUTE132), MAP_NUM(MAP_ROUTE131), MAP_NUM(MAP_ROUTE133), ___, ___, ___ },
    { MAP_NUM(MAP_ROUTE133), MAP_NUM(MAP_ROUTE132), MAP_NUM(MAP_ROUTE134), ___, ___, ___ },
    { MAP_NUM(MAP_ROUTE134), MAP_NUM(MAP_ROUTE133), MAP_NUM(MAP_ROUTE110), ___, ___, ___ },
    { ___, ___, ___, ___, ___, ___ },
};

#define NUM_LOCATION_SETS (ARRAY_COUNT(sRoamerLocations) - 1)
#define NUM_LOCATIONS_PER_SET (ARRAY_COUNT(sRoamerLocations[0]))
#undef ___

// FireRed's table, keyed by the first map in each row. Slots 1..6 are the
// possible next maps; a row is looked up by the roamer's current map.
// Its entries are full MapIds, so the empty marker is MAP_UNDEFINED itself.
#define KANTO___ MAP_UNDEFINED // For empty spots in the FireRed location table
static const MapId sKantoRoamerLocations[][ADMG_ROAMER_ROUTE_MAPS] =
{
    { MAP_ROUTE1, MAP_ROUTE2, MAP_ROUTE21_NORTH, MAP_ROUTE22, KANTO___, KANTO___, KANTO___ },
    { MAP_ROUTE2, MAP_ROUTE1, MAP_ROUTE3, MAP_ROUTE22, KANTO___, KANTO___, KANTO___ },
    { MAP_ROUTE3, MAP_ROUTE2, MAP_ROUTE4, KANTO___, KANTO___, KANTO___, KANTO___ },
    { MAP_ROUTE4, MAP_ROUTE3, MAP_ROUTE5, MAP_ROUTE9, MAP_ROUTE24, KANTO___, KANTO___ },
    { MAP_ROUTE5, MAP_ROUTE4, MAP_ROUTE6, MAP_ROUTE7, MAP_ROUTE8, MAP_ROUTE9, MAP_ROUTE24 },
    { MAP_ROUTE6, MAP_ROUTE5, MAP_ROUTE7, MAP_ROUTE8, MAP_ROUTE11, KANTO___, KANTO___ },
    { MAP_ROUTE7, MAP_ROUTE5, MAP_ROUTE6, MAP_ROUTE8, MAP_ROUTE16, KANTO___, KANTO___ },
    { MAP_ROUTE8, MAP_ROUTE5, MAP_ROUTE6, MAP_ROUTE7, MAP_ROUTE10, MAP_ROUTE12, KANTO___ },
    { MAP_ROUTE9, MAP_ROUTE4, MAP_ROUTE5, MAP_ROUTE10, MAP_ROUTE24, KANTO___, KANTO___ },
    { MAP_ROUTE10, MAP_ROUTE8, MAP_ROUTE9, MAP_ROUTE12, KANTO___, KANTO___, KANTO___ },
    { MAP_ROUTE11, MAP_ROUTE6, MAP_ROUTE12, KANTO___, KANTO___, KANTO___, KANTO___ },
    { MAP_ROUTE12, MAP_ROUTE10, MAP_ROUTE11, MAP_ROUTE13, KANTO___, KANTO___, KANTO___ },
    { MAP_ROUTE13, MAP_ROUTE12, MAP_ROUTE14, KANTO___, KANTO___, KANTO___, KANTO___ },
    { MAP_ROUTE14, MAP_ROUTE13, MAP_ROUTE15, KANTO___, KANTO___, KANTO___, KANTO___ },
    { MAP_ROUTE15, MAP_ROUTE14, MAP_ROUTE18, MAP_ROUTE19, KANTO___, KANTO___, KANTO___ },
    { MAP_ROUTE16, MAP_ROUTE7, MAP_ROUTE17, KANTO___, KANTO___, KANTO___, KANTO___ },
    { MAP_ROUTE17, MAP_ROUTE16, MAP_ROUTE18, KANTO___, KANTO___, KANTO___, KANTO___ },
    { MAP_ROUTE18, MAP_ROUTE15, MAP_ROUTE17, MAP_ROUTE19, KANTO___, KANTO___, KANTO___ },
    { MAP_ROUTE19, MAP_ROUTE15, MAP_ROUTE18, MAP_ROUTE20, KANTO___, KANTO___, KANTO___ },
    { MAP_ROUTE20, MAP_ROUTE19, MAP_ROUTE21_NORTH, KANTO___, KANTO___, KANTO___, KANTO___ },
    { MAP_ROUTE21_NORTH, MAP_ROUTE1, MAP_ROUTE20, KANTO___, KANTO___, KANTO___, KANTO___ },
    { MAP_ROUTE22, MAP_ROUTE1, MAP_ROUTE2, MAP_ROUTE23, KANTO___, KANTO___, KANTO___ },
    { MAP_ROUTE23, MAP_ROUTE22, MAP_ROUTE2, KANTO___, KANTO___, KANTO___, KANTO___ },
    { MAP_ROUTE24, MAP_ROUTE4, MAP_ROUTE5, MAP_ROUTE9, KANTO___, KANTO___, KANTO___ },
    { MAP_ROUTE25, MAP_ROUTE24, MAP_ROUTE9, KANTO___, KANTO___, KANTO___, KANTO___ },
};
#undef KANTO___

// The table of whole map IDs a roamer follows, or NULL for Emerald's, which follows sRoamerLocations
static const MapId (*GetRoamerRoutes(u32 roamerIndex, u32 *count))[ADMG_ROAMER_ROUTE_MAPS]
{
    const struct ADMG_RegionContent *region;

    if (IsKantoRoamerIndex(roamerIndex))
    {
        *count = ARRAY_COUNT(sKantoRoamerLocations);
        return sKantoRoamerLocations;
    }
    *count = 0;
    if (roamerIndex < ADMG_REGION_ROAMERS_FIRST)
        return NULL;
    region = &gADMG_Regions[(roamerIndex - ADMG_REGION_ROAMERS_FIRST) / ADMG_REGION_ROAMERS];
    if (region->roamerRoutes != NULL)
        *count = region->roamerRoutesCount;
    return region->roamerRoutes;
}

void DeactivateAllRoamers(void)
{
    u32 i;

    for (i = 0; i < ADMG_TOTAL_ROAMER_COUNT; i++)
        SetRoamerInactive(i);
}

static void ClearRoamerLocationHistory(u32 roamerIndex)
{
    u32 i;

    for (i = 0; i < ARRAY_COUNT(sLocationHistory[roamerIndex]); i++)
        sLocationHistory[roamerIndex][i] = MAP_ID(0, 0);
}

void MoveAllRoamersToOtherLocationSets(void)
{
    u32 i;

    for (i = 0; i < ADMG_TOTAL_ROAMER_COUNT; i++)
        RoamerMoveToOtherLocationSet(i);
}

void MoveAllRoamers(void)
{
    u32 i;

    for (i = 0; i < ADMG_TOTAL_ROAMER_COUNT; i++)
        RoamerMove(i);
}

static void CreateInitialRoamerMon(u32 index, enum Species species, u8 level)
{
    struct Pokemon *mon = &gParties[B_TRAINER_OPPONENT_A][0];

    ClearRoamerLocationHistory(index);
    if (IsKantoRoamerIndex(index))
    {
        // FireRed's roaming beast gets a plain random personality and IVs.
        // CreateRandomMonWithIVs also gives the initial moveset.
        CreateRandomMonWithIVs(mon, species, level, USE_RANDOM_IVS);
    }
    else
    {
        u32 personality = GetMonPersonality(species,
            GetSynchronizedGender(ROAMER_ORIGIN, species),
            GetSynchronizedNature(ROAMER_ORIGIN, species),
            RANDOM_UNOWN_LETTER);

        CreateMonWithIVs(mon, species, level, personality, OTID_STRUCT_PLAYER_ID, USE_RANDOM_IVS);
        GiveMonInitialMoveset(mon);
    }
    ROAMER(index)->ivs = GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_IVS);
    ROAMER(index)->personality = GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_PERSONALITY);
    ROAMER(index)->species = species;
    ROAMER(index)->level = level;
    ROAMER(index)->statusA = 0;
    ROAMER(index)->statusB = 0;
    ROAMER(index)->hp = GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_MAX_HP);
    ROAMER(index)->cool = GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_COOL);
    ROAMER(index)->beauty = GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_BEAUTY);
    ROAMER(index)->cute = GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_CUTE);
    ROAMER(index)->smart = GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_SMART);
    ROAMER(index)->tough = GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_TOUGH);
    ROAMER(index)->shiny = GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_IS_SHINY);
    ROAMER(index)->active = TRUE;
    u32 routesCount;
    const MapId (*routes)[ADMG_ROAMER_ROUTE_MAPS] = GetRoamerRoutes(index, &routesCount);
    if (routesCount != 0)
        sRoamerLocation[index] = routes[Random() % routesCount][0];
    else
        sRoamerLocation[index] = MAP_ID(ROAMER_MAP_GROUP, sRoamerLocations[Random() % NUM_LOCATION_SETS][0]);
}

static u8 GetFirstInactiveRoamerIndex(void)
{
    u32 i;

    for (i = 0; i < ROAMER_COUNT; i++)
    {
        if (!ROAMER(i)->active)
            return i;
    }
    return ROAMER_COUNT;
}

bool8 TryAddRoamer(enum Species species, u8 level)
{
    u8 index = GetFirstInactiveRoamerIndex();

    if (index < ROAMER_COUNT)
    {
        // Create the roamer and stop searching
        CreateInitialRoamerMon(index, species, level);
        return TRUE;
    }

    // Maximum active roamers found: do nothing and let the calling function know
    return FALSE;
}

bool32 ADMG_AddRegionRoamer(enum Region region, enum Species species, u32 level)
{
    u32 slot = ADMG_GetRegionSlot(region);

    if (slot >= ADMG_REGION_SLOTS || gADMG_Regions[slot].roamerRoutes == NULL || gADMG_Regions[slot].roamerRoutesCount < 2)
        return FALSE;
    for (u32 i = 0; i < ADMG_REGION_ROAMERS; i++)
    {
        if (!gADMG_RegionRoamers[slot][i].active)
        {
            CreateInitialRoamerMon(ADMG_REGION_ROAMERS_FIRST + slot * ADMG_REGION_ROAMERS + i, species, level);
            return TRUE;
        }
    }
    return FALSE;
}

void ADMG_RemoveRegionRoamers(enum Region region)
{
    u32 slot = ADMG_GetRegionSlot(region);

    if (slot < ADMG_REGION_SLOTS)
        memset(gADMG_RegionRoamers[slot], 0, sizeof(gADMG_RegionRoamers[slot]));
}

static void CreateKantoRoamer(void)
{
    u32 starter = 0;
    enum Species species;

    if (!ADMG_TryReadVarIndex(ADMG_KANTO_VAR_STARTER_MON_FRLG, KANTO_STARTER_COUNT, &starter))
        starter = 0;

    // FireRed's beast follows the starter: Bulbasaur Entei, Charmander Suicune, otherwise Squirtle Raikou
    if (starter == 0)
        species = SPECIES_ENTEI;
    else if (starter == 2)
        species = SPECIES_SUICUNE;
    else
        species = SPECIES_RAIKOU;

    CreateInitialRoamerMon(ADMG_KANTO_ROAMER_INDEX, species, 50);
}

// gSpecialVar_0x8004 here corresponds to the options in the multichoice MULTI_TV_LATI (0 for 'Red', 1 for 'Blue')
void InitRoamer(void)
{
    if (ADMG_IsFrlgContext() && ADMG_GetFeatureSetting(ADMG_SETTING_KANTO_ROAMER) != KANTO_ROAMER_EMERALD)
    {
        CreateKantoRoamer();
        return;
    }

    if (gSpecialVar_0x8004 == 0) // Red
        TryAddRoamer(SPECIES_LATIAS, 40);
    else
        TryAddRoamer(SPECIES_LATIOS, 40);
}

void UpdateLocationHistoryForRoamer(void)
{
    u32 i;

    for (i = 0; i < ADMG_TOTAL_ROAMER_COUNT; i++)
    {
        sLocationHistory[i][2] = sLocationHistory[i][1];
        sLocationHistory[i][1] = sLocationHistory[i][0];
        sLocationHistory[i][0] = gSaveBlock1Ptr->location.mapId;
    }
}

void RoamerMoveToOtherLocationSet(u32 roamerIndex)
{
    u32 mapNum = 0;

    if (!ROAMER(roamerIndex)->active)
        return;

    if (roamerIndex >= ROAMER_COUNT)
    {
        MapId mapId;
        u32 count;
        const MapId (*routes)[ADMG_ROAMER_ROUTE_MAPS] = GetRoamerRoutes(roamerIndex, &count);

        // A save can have a roamer in a region that no longer has routes
        if (count < 2)
            return;
        do
        {
            mapId = routes[Random() % count][0];
        } while (mapId == sRoamerLocation[roamerIndex]);
        sRoamerLocation[roamerIndex] = mapId;
        return;
    }

    // Choose a location set that starts with a map
    // different from the roamer's current map
    do
    {
        mapNum = sRoamerLocations[Random() % NUM_LOCATION_SETS][0];
        if (MAP_NUM(sRoamerLocation[roamerIndex]) != mapNum)
        {
            sRoamerLocation[roamerIndex] = MAP_ID(ROAMER_MAP_GROUP, mapNum);
            return;
        }
    } while (MAP_NUM(sRoamerLocation[roamerIndex]) == mapNum);
    sRoamerLocation[roamerIndex] = MAP_ID(ROAMER_MAP_GROUP, mapNum);
}

static void MoveRoamerOnRoutes(u32 roamerIndex)
{
    u32 locSet, count;
    const MapId (*routes)[ADMG_ROAMER_ROUTE_MAPS] = GetRoamerRoutes(roamerIndex, &count);

    for (locSet = 0; locSet < count; locSet++)
    {
        // Find the location set that starts with the roamer's current map
        if (sRoamerLocation[roamerIndex] == routes[locSet][0])
        {
            MapId mapId;

            // Choose a new map (excluding the first) within this set
            // Also exclude empty slots and a map if the roamer was there 2 moves ago
            do
            {
                mapId = routes[locSet][(Random() % (ADMG_ROAMER_ROUTE_MAPS - 1)) + 1];
            } while (mapId == MAP_UNDEFINED || mapId == sLocationHistory[roamerIndex][2]);
            sRoamerLocation[roamerIndex] = mapId;
            return;
        }
    }
}

void RoamerMove(u32 roamerIndex)
{
    u8 locSet = 0;

    if ((Random() % 16) == 0)
    {
        RoamerMoveToOtherLocationSet(roamerIndex);
    }
    else
    {
        if (!ROAMER(roamerIndex)->active)
            return;

        if (roamerIndex >= ROAMER_COUNT)
        {
            MoveRoamerOnRoutes(roamerIndex);
            return;
        }

        while (locSet < NUM_LOCATION_SETS)
        {
            // Find the location set that starts with the roamer's current map
            if (MAP_NUM(sRoamerLocation[roamerIndex]) == sRoamerLocations[locSet][0])
            {
                u32 mapNum;
                // Choose a new map (excluding the first) within this set
                // Also exclude a map if the roamer was there 2 moves ago
                do
                {
                    mapNum = sRoamerLocations[locSet][(Random() % (NUM_LOCATIONS_PER_SET - 1)) + 1];
                } while (sLocationHistory[roamerIndex][2] == MAP_ID(ROAMER_MAP_GROUP, mapNum)
                        || mapNum == MAP_NUM(MAP_UNDEFINED));
                sRoamerLocation[roamerIndex] = MAP_ID(ROAMER_MAP_GROUP, mapNum);
                return;
            }
            locSet++;
        }
    }
}

bool8 IsRoamerAt(u32 roamerIndex, MapId mapId)
{
    if (ROAMER(roamerIndex)->active && mapId == sRoamerLocation[roamerIndex])
        return TRUE;
    else
        return FALSE;
}

void CreateRoamerMonInstance(u32 roamerIndex)
{
    u32 status = ROAMER(roamerIndex)->statusA + (ROAMER(roamerIndex)->statusB << 8);
    struct Pokemon *mon = &gParties[B_TRAINER_OPPONENT_A][0];
    ZeroEnemyPartyMons();
    CreateMonWithIVsPersonality(mon, ROAMER(roamerIndex)->species, ROAMER(roamerIndex)->level, ROAMER(roamerIndex)->ivs, ROAMER(roamerIndex)->personality);
    SetMonData(mon, MON_DATA_STATUS, &status);
    SetMonData(mon, MON_DATA_HP, &ROAMER(roamerIndex)->hp);
    SetMonData(mon, MON_DATA_COOL, &ROAMER(roamerIndex)->cool);
    SetMonData(mon, MON_DATA_BEAUTY, &ROAMER(roamerIndex)->beauty);
    SetMonData(mon, MON_DATA_CUTE, &ROAMER(roamerIndex)->cute);
    SetMonData(mon, MON_DATA_SMART, &ROAMER(roamerIndex)->smart);
    SetMonData(mon, MON_DATA_TOUGH, &ROAMER(roamerIndex)->tough);
    SetMonData(mon, MON_DATA_IS_SHINY, &ROAMER(roamerIndex)->shiny);
}

bool8 TryStartRoamerEncounter(void)
{
    u32 i;
    bool32 isFrlgContext = ADMG_IsFrlgContext() != FALSE;

    for (i = 0; i < ADMG_TOTAL_ROAMER_COUNT; i++)
    {
        // Kanto's roamer is met only on Kanto maps, Hoenn's only on Hoenn maps
        if (i < ADMG_REGION_ROAMERS_FIRST && IsKantoRoamerIndex(i) != isFrlgContext)
            continue;

        if (IsRoamerAt(i, gSaveBlock1Ptr->location.mapId) == TRUE && (Random() % 4) == 0)
        {
            CreateRoamerMonInstance(i);
            gEncounteredRoamerIndex = i;
            return TRUE;
        }
    }
    return FALSE;
}

void UpdateRoamerHPStatus(struct Pokemon *mon)
{
    u32 status = GetMonData(mon, MON_DATA_STATUS);

    ROAMER(gEncounteredRoamerIndex)->hp = GetMonData(mon, MON_DATA_HP);
    ROAMER(gEncounteredRoamerIndex)->statusA = status;
    ROAMER(gEncounteredRoamerIndex)->statusB = status >> 8;

    RoamerMoveToOtherLocationSet(gEncounteredRoamerIndex);
}

void SetRoamerInactive(u32 roamerIndex)
{
    ROAMER(roamerIndex)->active = FALSE;
}

void GetRoamerLocation(u32 roamerIndex, MapId *mapId)
{
    *mapId = sRoamerLocation[roamerIndex];
}
