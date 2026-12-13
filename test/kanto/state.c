#include "global.h"
#include "admg_region.h"
#include "admg_state.h"
#include "event_data.h"
#include "constants/flags.h"
#include "constants/maps.h"
#include "constants/vars.h"
#include "constants/admg_frlg_flag_aliases.h"
#include "constants/admg_frlg_var_aliases.h"
#include "test/kanto.h"
#include "test/overworld_script.h"
#include "test/test.h"

TEST("TEST_INIT_KANTO initializes Kanto once per save")
{
    EXPECT(!ADMG_IsRegionInitialized(REGION_KANTO));
    TEST_INIT_KANTO();
    EXPECT(ADMG_IsRegionInitialized(REGION_KANTO));
    EXPECT_EQ(ADMG_InitRegionalContent(REGION_KANTO), ADMG_REGION_ALREADY_INITIALIZED);
}

TEST("Kanto script var writes to Kanto bank without touching Hoenn var")
{
    TEST_INIT_KANTO();
    VarSet(VAR_SOOTOPOLIS_CITY_STATE, 0);
    VarSet(ADMG_KANTO_VAR_MAP_SCENE_ROUTE16, 0);

    RUN_OVERWORLD_SCRIPT(
        setvar VAR_MAP_SCENE_ROUTE16, 1;
    );

    EXPECT_EQ(VarGet(ADMG_KANTO_VAR_MAP_SCENE_ROUTE16), 1);
    EXPECT_EQ(VarGet(VAR_SOOTOPOLIS_CITY_STATE), 0);
}

TEST("Hoenn script var writes to Hoenn bank without touching Kanto var")
{
    TEST_INIT_KANTO();
    VarSet(VAR_SOOTOPOLIS_CITY_STATE, 0);
    VarSet(ADMG_KANTO_VAR_MAP_SCENE_ROUTE16, 0);

    RUN_OVERWORLD_SCRIPT(
        setvar VAR_SOOTOPOLIS_CITY_STATE, 2;
    );

    EXPECT_EQ(VarGet(VAR_SOOTOPOLIS_CITY_STATE), 2);
    EXPECT_EQ(VarGet(ADMG_KANTO_VAR_MAP_SCENE_ROUTE16), 0);
}

TEST("Kanto script flag writes to Kanto bank without touching Hoenn flag")
{
    TEST_INIT_KANTO();
    FlagClear(FLAG_HIDDEN_ITEM_PETALBURG_WOODS_TINY_MUSHROOM_2);
    FlagClear(ADMG_KANTO_FLAG_GOT_POTION_ON_ROUTE_1);

    RUN_OVERWORLD_SCRIPT(
        setflag FLAG_GOT_POTION_ON_ROUTE_1;
    );

    EXPECT(FlagGet(ADMG_KANTO_FLAG_GOT_POTION_ON_ROUTE_1));
    EXPECT(!FlagGet(FLAG_HIDDEN_ITEM_PETALBURG_WOODS_TINY_MUSHROOM_2));
}

TEST("Hoenn script flag writes to Hoenn bank without touching Kanto flag")
{
    TEST_INIT_KANTO();
    FlagClear(FLAG_HIDDEN_ITEM_PETALBURG_WOODS_TINY_MUSHROOM_2);
    FlagClear(ADMG_KANTO_FLAG_GOT_POTION_ON_ROUTE_1);

    RUN_OVERWORLD_SCRIPT(
        setflag FLAG_HIDDEN_ITEM_PETALBURG_WOODS_TINY_MUSHROOM_2;
    );

    EXPECT(FlagGet(FLAG_HIDDEN_ITEM_PETALBURG_WOODS_TINY_MUSHROOM_2));
    EXPECT(!FlagGet(ADMG_KANTO_FLAG_GOT_POTION_ON_ROUTE_1));
}
