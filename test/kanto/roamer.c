#include "global.h"
#include "admg_region.h"
#include "admg_state.h"
#include "event_data.h"
#include "random.h"
#include "roamer.h"
#include "config/overworld.h"
#include "constants/maps.h"
#include "constants/species.h"
#include "test/kanto.h"
#include "test/test.h"

TEST("Kanto roamer maps starter var to legendary beast at level 50")
{
    u32 starter = 0;
    enum Species expectedSpecies = SPECIES_NONE;

    PARAMETRIZE { starter = 0; expectedSpecies = SPECIES_ENTEI; }
    PARAMETRIZE { starter = 1; expectedSpecies = SPECIES_RAIKOU; }
    PARAMETRIZE { starter = 2; expectedSpecies = SPECIES_SUICUNE; }

    TEST_STAND_ON_MAP(MAP_PALLET_TOWN);
    TEST_INIT_KANTO();
    VarSet(ADMG_KANTO_VAR_STARTER_MON_FRLG, starter);

    InitRoamer();

    struct Roamer *kantoRoamer = GetRoamer(ADMG_KANTO_ROAMER_INDEX);
    EXPECT(kantoRoamer->active);
    EXPECT_EQ(kantoRoamer->species, expectedSpecies);
    EXPECT_EQ(kantoRoamer->level, 50);
    EXPECT(!GetRoamer(0)->active);
}

TEST("Kanto roamer is not created when ADMG_SETTING_KANTO_ROAMER is off")
{
    TEST_STAND_ON_MAP(MAP_PALLET_TOWN);
    TEST_INIT_KANTO();
    TEST_FEATURE_SETTING(ADMG_SETTING_KANTO_ROAMER, KANTO_ROAMER_EMERALD);
    gSpecialVar_0x8004 = 0;

    InitRoamer();

    EXPECT(!GetRoamer(ADMG_KANTO_ROAMER_INDEX)->active);
    EXPECT(GetRoamer(0)->active);
    EXPECT_EQ(GetRoamer(0)->species, SPECIES_LATIAS);
    EXPECT_EQ(GetRoamer(0)->level, 40);
}

TEST("Hoenn roamer initializes in SaveBlock1 without activating Kanto roamer")
{
    TEST_STAND_ON_MAP(MAP_ROUTE102);
    gSpecialVar_0x8004 = 1;

    InitRoamer();

    EXPECT(GetRoamer(0)->active);
    EXPECT_EQ(GetRoamer(0)->species, SPECIES_LATIOS);
    EXPECT_EQ(GetRoamer(0)->level, 40);
    EXPECT(!GetRoamer(ADMG_KANTO_ROAMER_INDEX)->active);
}

TEST("Kanto roamer only moves onto Kanto maps")
{
    MapId mapId = MAP_UNDEFINED;

    TEST_STAND_ON_MAP(MAP_PALLET_TOWN);
    TEST_INIT_KANTO();
    SeedRng(12345);
    InitRoamer();

    GetRoamerLocation(ADMG_KANTO_ROAMER_INDEX, &mapId);
    EXPECT_EQ(ADMG_GetMapRegion(mapId), REGION_KANTO);

    for (u32 i = 0; i < 50; i++)
    {
        if ((i % 5) == 0)
            RoamerMoveToOtherLocationSet(ADMG_KANTO_ROAMER_INDEX);
        else
            RoamerMove(ADMG_KANTO_ROAMER_INDEX);

        GetRoamerLocation(ADMG_KANTO_ROAMER_INDEX, &mapId);
        EXPECT_NE(mapId, MAP_UNDEFINED);
        EXPECT_EQ(ADMG_GetMapRegion(mapId), REGION_KANTO);
    }
}
