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
