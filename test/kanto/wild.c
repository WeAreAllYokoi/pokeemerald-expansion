#include "global.h"
#include "event_data.h"
#include "wild_encounter.h"
#include "constants/maps.h"
#include "constants/vars.h"
#include "config/overworld.h"
#include "admg_feature_settings.h"
#include "test/kanto.h"
#include "test/test.h"

TEST("Viridian Forest selects FireRed or LeafGreen wild header by version setting")
{
    u32 defaultHeader = ADMG_FindWildMonHeaderForMap(MAP_VIRIDIAN_FOREST);
    EXPECT_NE(defaultHeader, HEADER_NONE);
    EXPECT_EQ(gWildMonHeaderVersions[defaultHeader], OW_KANTO_VERSION + 1);

    TEST_FEATURE_SETTING(ADMG_SETTING_KANTO_VERSION, KANTO_VERSION_FIRERED);
    u32 frHeader = ADMG_FindWildMonHeaderForMap(MAP_VIRIDIAN_FOREST);
    EXPECT_NE(frHeader, HEADER_NONE);
    EXPECT_EQ(gWildMonHeaderVersions[frHeader], KANTO_VERSION_FIRERED + 1);

    TEST_FEATURE_SETTING(ADMG_SETTING_KANTO_VERSION, KANTO_VERSION_LEAFGREEN);
    u32 lgHeader = ADMG_FindWildMonHeaderForMap(MAP_VIRIDIAN_FOREST);
    EXPECT_NE(lgHeader, HEADER_NONE);
    EXPECT_EQ(gWildMonHeaderVersions[lgHeader], KANTO_VERSION_LEAFGREEN + 1);
    EXPECT_NE(frHeader, lgHeader);
}

TEST("Hoenn map gives the same wild header under both Kanto version settings")
{
    TEST_FEATURE_SETTING(ADMG_SETTING_KANTO_VERSION, KANTO_VERSION_FIRERED);
    u32 frHeader = ADMG_FindWildMonHeaderForMap(MAP_ROUTE102);
    EXPECT_NE(frHeader, HEADER_NONE);

    TEST_FEATURE_SETTING(ADMG_SETTING_KANTO_VERSION, KANTO_VERSION_LEAFGREEN);
    u32 lgHeader = ADMG_FindWildMonHeaderForMap(MAP_ROUTE102);
    EXPECT_EQ(frHeader, lgHeader);
}

TEST("Altering Cave selects its wild header by VAR_ALTERING_CAVE_WILD_SET")
{
    u32 frIds[NUM_ALTERING_CAVE_TABLES];

    TEST_STAND_ON_MAP(MAP_ALTERING_CAVE);

    TEST_FEATURE_SETTING(ADMG_SETTING_KANTO_VERSION, KANTO_VERSION_FIRERED);
    for (u32 i = 0; i < NUM_ALTERING_CAVE_TABLES; i++)
    {
        VarSet(VAR_ALTERING_CAVE_WILD_SET, i);
        u32 id = GetCurrentMapWildMonHeaderId();
        EXPECT_NE(id, HEADER_NONE);
        EXPECT_EQ(gWildMonHeaders[id].mapId, MAP_ALTERING_CAVE);
        if (i > 0)
            EXPECT_NE(id, frIds[i - 1]);
        frIds[i] = id;
    }

    TEST_FEATURE_SETTING(ADMG_SETTING_KANTO_VERSION, KANTO_VERSION_LEAFGREEN);
    for (u32 i = 0; i < NUM_ALTERING_CAVE_TABLES; i++)
    {
        VarSet(VAR_ALTERING_CAVE_WILD_SET, i);
        u32 id = GetCurrentMapWildMonHeaderId();
        EXPECT_NE(id, HEADER_NONE);
        EXPECT_EQ(gWildMonHeaders[id].mapId, MAP_ALTERING_CAVE);
        EXPECT_EQ(id, frIds[i]);
    }
}
