extern const u8 Johto_EventScript_ResetFlags[];

static const u16 sJohtoRivalIcon[] = INCGFX_U16("graphics/naming_screen/silver.png", ".4bpp");
static const u16 sJohtoRivalIconPalette[] = INCGFX_U16("graphics/naming_screen/silver.png", ".gbapal");
static const enum Item sJohtoPlotItems[] = {ITEM_MYSTERY_EGG};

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
        .rivalName = COMPOUND_STRING("SILVER"),
        .rivalIcon = sJohtoRivalIcon,
        .rivalIconPalette = sJohtoRivalIconPalette,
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
