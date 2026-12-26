#include "global.h"
#include "region_map.h"
#include "regions.h"

_Static_assert(MAPSEC_COUNT <= METLOC_SPECIAL_EGG, "region_map_sections.json has more map sections without a region than fit below the met locations");
_Static_assert(METLOC_FATEFUL_ENCOUNTER < FIRST_ADDED_MAPSEC, "the met locations run into the map sections added at run time");
_Static_assert(LAST_ADDED_MAPSEC < FIRST_REGION_MAPSEC, "the map sections added at run time run into the regions' map sections");
_Static_assert(REGION_MAPSECS_END <= VARS_START, "region_map_sections.json has more map sections with a region than fit below the variables");

static const u16 sKantoSubregionMapsecs[KANTO_SUBREGION_COUNT][30] = {
    [KANTO_SUBREGION_KANTO] =
    {
        MAPSEC_NONE
    },
    [KANTO_SUBREGION_SEVII123] =
    {
        MAPSEC_ONE_ISLAND,
        MAPSEC_TWO_ISLAND,
        MAPSEC_THREE_ISLAND,
        MAPSEC_KINDLE_ROAD,
        MAPSEC_TREASURE_BEACH,
        MAPSEC_CAPE_BRINK,
        MAPSEC_BOND_BRIDGE,
        MAPSEC_THREE_ISLE_PORT,
        MAPSEC_MT_EMBER,
        MAPSEC_BERRY_FOREST,
        MAPSEC_THREE_ISLE_PATH,
        MAPSEC_EMBER_SPA,
        MAPSEC_NONE
    },
    [KANTO_SUBREGION_SEVII45] =
    {
        MAPSEC_FOUR_ISLAND,
        MAPSEC_FIVE_ISLAND,
        MAPSEC_RESORT_GORGEOUS,
        MAPSEC_WATER_LABYRINTH,
        MAPSEC_FIVE_ISLE_MEADOW,
        MAPSEC_MEMORIAL_PILLAR,
        MAPSEC_NAVEL_ROCK_FRLG,
        MAPSEC_ICEFALL_CAVE,
        MAPSEC_ROCKET_WAREHOUSE,
        MAPSEC_LOST_CAVE,
        MAPSEC_NONE
    },
    [KANTO_SUBREGION_SEVII67] =
    {
        MAPSEC_SEVEN_ISLAND,
        MAPSEC_SIX_ISLAND,
        MAPSEC_OUTCAST_ISLAND,
        MAPSEC_GREEN_PATH,
        MAPSEC_WATER_PATH,
        MAPSEC_RUIN_VALLEY,
        MAPSEC_TRAINER_TOWER,
        MAPSEC_CANYON_ENTRANCE,
        MAPSEC_SEVAULT_CANYON,
        MAPSEC_TANOBY_RUINS,
        MAPSEC_SEVII_ISLE_22,
        MAPSEC_SEVII_ISLE_23,
        MAPSEC_SEVII_ISLE_24,
        MAPSEC_TRAINER_TOWER_2,
        MAPSEC_DOTTED_HOLE,
        MAPSEC_PATTERN_BUSH,
        MAPSEC_ALTERING_CAVE_FRLG,
        MAPSEC_TANOBY_CHAMBERS,
        MAPSEC_TANOBY_KEY,
        MAPSEC_BIRTH_ISLAND_FRLG,
        MAPSEC_MONEAN_CHAMBER,
        MAPSEC_LIPTOO_CHAMBER,
        MAPSEC_WEEPTH_CHAMBER,
        MAPSEC_DILFORD_CHAMBER,
        MAPSEC_SCUFIB_CHAMBER,
        MAPSEC_RIXY_CHAMBER,
        MAPSEC_VIAPOIS_CHAMBER,
        MAPSEC_NONE
    }
};

enum Region GetAddedMapSecRegion(u32 mapSecId)
{
    const struct ADMG_AddedMapSection *added = GetAddedMapSection(mapSecId);
    return added != NULL ? added->region : REGION_HOENN;
}

enum KantoSubRegion GetKantoSubregion(u32 mapSecId)
{
    if (GetAddedMapSection(mapSecId) != NULL)
    {
        switch (GetAddedMapSection(mapSecId)->regionMapType)
        {
        case REGION_MAP_SEVII123: return KANTO_SUBREGION_SEVII123;
        case REGION_MAP_SEVII45:  return KANTO_SUBREGION_SEVII45;
        case REGION_MAP_SEVII67:  return KANTO_SUBREGION_SEVII67;
        default:                  return KANTO_SUBREGION_KANTO;
        }
    }
    for (u32 i = KANTO_SUBREGION_KANTO; i <= KANTO_SUBREGION_SEVII67; i++)
    {
        for (u32 j = 0; sKantoSubregionMapsecs[i][j] != MAPSEC_NONE; j++)
        {
            if (mapSecId == sKantoSubregionMapsecs[i][j])
                return i;
        }
    }
    return KANTO_SUBREGION_KANTO;
}
