extern const u8 Johto_EventScript_ResetFlags[];

#include "admg_region_johto.h"

#if TESTING
#include "test/region.h"

static const enum Item sTestRegionPlotItems[] = {ITEM_LETTER};
static const struct Trainer sTestRegionTrainers[DIFFICULTY_COUNT][3] =
{
    [DIFFICULTY_NORMAL][ADMG_REGION_TRAINER_INDEX(TRAINER_TEST_REGION_RIVAL)] = {.trainerName = _("RIVAL")},
    [DIFFICULTY_NORMAL][ADMG_REGION_TRAINER_INDEX(TRAINER_TEST_REGION_LEADER)] = {.trainerName = _("LEADER")},
};
#endif

// The regions a hack adds, by slot (constants/admg_regions.h). A slot without a row is free
const struct ADMG_RegionContent gADMG_Regions[ADMG_REGION_SLOTS] =
{
    [ADMG_REGION_SLOT_JOHTO] =
    {
        .region = REGION_JOHTO,
        .resetScript = Johto_EventScript_ResetFlags,
        .plotItems = sJohtoPlotItems,
        .plotItemsCount = ARRAY_COUNT(sJohtoPlotItems),
        ADMG_REGION_TRAINER_TABLE(sJohtoTrainers),
        .rivalName = COMPOUND_STRING("SILVER"),
        .rivalIcon = sJohtoRivalIcon,
        .rivalIconPalette = sJohtoRivalIconPalette,
        .name = COMPOUND_STRING("JOHTO"),
        .pcOwner = ADMG_PC_OWNER_BILL,
        .badgeFlag = FLAG_JOHTO_BADGE01_GET,
        .fieldMoveBadges = sJohtoFieldMoveBadges,
        .badgeGfx = sJohtoBadges_Gfx,
        .badgePalette = sJohtoBadges_Pal,
        .pokedexFlag = FLAG_JOHTO_POKEDEX_GET,
        .pokedexOrder = sJohtoPokedexOrder,
        .pokedexCount = ARRAY_COUNT(sJohtoPokedexOrder),
        .pokedexLabel = sJohtoPokedexLabel_Gfx,
        .regionMap = &sJohtoRegionMap,
        .regionMapSections = &sJohtoRegionMapSections[0][0],
        .regionMapHeader = sJohtoRegionMapHeader_Gfx,
        .regionMapOption = sJohtoRegionMapOption_Gfx,
        .flyPlaces = sJohtoFlyPlaces,
        .flyPlacesCount = ARRAY_COUNT(sJohtoFlyPlaces),
        .songs = sJohtoSongs,
        .hasTimeEncounters = TRUE,
        .firstBerryTree = BERRY_TREES_JOHTO_FIRST,
        .berryTreesCount = BERRY_TREES_JOHTO_COUNT,
        .roamerRoutes = sJohtoRoamerRoutes,
        .roamerRoutesCount = ARRAY_COUNT(sJohtoRoamerRoutes),
        .getStorySong = GetJohtoStorySong,
        .getLegendarySong = GetJohtoLegendarySong,
        .gameClearFlag = FLAG_JOHTO_IS_CHAMPION,
        .homeHealLocation = HEAL_LOCATION_NEW_BARK_TOWN_HNS,
        .creditsPages = gJohtoCreditsPages,
        .creditsPagesCount = ARRAY_COUNT(gJohtoCreditsPages),
    },
#if TESTING
    [ADMG_TEST_REGION_SLOT] =
    {
        .region = REGION_PALDEA,
        .resetScript = ADMG_TestRegion_ResetScript,
        .plotItems = sTestRegionPlotItems,
        .plotItemsCount = ARRAY_COUNT(sTestRegionPlotItems),
        ADMG_REGION_TRAINER_TABLE(sTestRegionTrainers),
    },
#endif
};
