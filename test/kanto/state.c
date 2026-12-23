#include "global.h"
#include "admg_region.h"
#include "admg_rematch_state.h"
#include "admg_state.h"
#include "event_data.h"
#include "money.h"
#include "pokemon.h"
#include "string_util.h"
#include "constants/characters.h"
#include "constants/flags.h"
#include "constants/maps.h"
#include "constants/species.h"
#include "constants/trainer_tower.h"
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

TEST("ADMG_RestartRegionalContent starts Kanto over and leaves Hoenn alone")
{
    TEST_INIT_KANTO();
    FlagSet(FLAG_BADGE01_GET);
    VarSet(VAR_SOOTOPOLIS_CITY_STATE, 2);
    FlagSet(ADMG_KANTO_FLAG_BADGE01_GET);
    FlagClear(ADMG_KANTO_FLAG_HIDE_OAK_IN_HIS_LAB);
    VarSet(ADMG_KANTO_VAR_MAP_SCENE_ROUTE16, 1);
    gADMG_KantoNpcReadiness[0] = 1;
    gADMG_KantoVsSeekerCounter = 5;
    StringCopy_PlayerName(ADMG_RIVAL_NAME, COMPOUND_STRING("BLUE"));
    gADMG_KantoServices.trainerTower[0].bestTime = 1234;
    gADMG_KantoServices.kantoRoamer.active = TRUE;
    ZeroPlayerPartyMons();
    RUN_OVERWORLD_SCRIPT(
        givemon SPECIES_PIKACHU, 10;
        givemon SPECIES_EEVEE, 10;
    );
    SetBoxMonData(&ADMG_ROUTE5_DAYCARE_MON.mon, MON_DATA_SPECIES, &(u32){SPECIES_EEVEE});
    SetMoney(&gSaveBlock1Ptr->money, 4321);

    EXPECT_EQ(ADMG_RestartRegionalContent(REGION_KANTO), ADMG_REGION_INITIALIZED);

    EXPECT(ADMG_IsRegionInitialized(REGION_KANTO));
    EXPECT(!FlagGet(ADMG_KANTO_FLAG_BADGE01_GET));
    EXPECT(FlagGet(ADMG_KANTO_FLAG_HIDE_OAK_IN_HIS_LAB));
    EXPECT_EQ(VarGet(ADMG_KANTO_VAR_MAP_SCENE_ROUTE16), 0);
    EXPECT_EQ(gADMG_KantoNpcReadiness[0], 0);
    EXPECT_EQ(gADMG_KantoVsSeekerCounter, 0);
    EXPECT_EQ(ADMG_RIVAL_NAME[0], EOS);
    EXPECT_EQ(gADMG_KantoServices.trainerTower[0].bestTime, TRAINER_TOWER_MAX_TIME);
    EXPECT(!gADMG_KantoServices.kantoRoamer.active);
    EXPECT_EQ(GetBoxMonData(&ADMG_ROUTE5_DAYCARE_MON.mon, MON_DATA_SPECIES), SPECIES_NONE);

    EXPECT(FlagGet(FLAG_BADGE01_GET));
    EXPECT_EQ(VarGet(VAR_SOOTOPOLIS_CITY_STATE), 2);
    EXPECT_EQ(CalculatePlayerPartyCount(), 2);
    EXPECT_EQ(GetMoney(&gSaveBlock1Ptr->money), 4321);
}

TEST("ADMG_RestartRegionalContent refuses Hoenn and changes nothing")
{
    TEST_INIT_KANTO();
    FlagSet(FLAG_BADGE01_GET);
    FlagSet(ADMG_KANTO_FLAG_BADGE01_GET);
    EXPECT_EQ(ADMG_RestartRegionalContent(REGION_HOENN), ADMG_REGION_INIT_REFUSED);
    EXPECT(FlagGet(FLAG_BADGE01_GET));
    EXPECT(FlagGet(ADMG_KANTO_FLAG_BADGE01_GET));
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
