#include "global.h"
#include "admg_region.h"
#include "admg_rematch_state.h"
#include "admg_state.h"
#include "berry.h"
#include "event_data.h"
#include "item.h"
#include "money.h"
#include "overworld.h"
#include "pokemon.h"
#include "safari_zone.h"
#include "string_util.h"
#include "constants/battle_frontier.h"
#include "constants/berry.h"
#include "constants/characters.h"
#include "constants/decorations.h"
#include "constants/flags.h"
#include "constants/game_stat.h"
#include "constants/items.h"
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

TEST("ADMG_RestartRegionalContent starts Hoenn over as a new game does")
{
    TEST_INIT_KANTO();
    FlagSet(FLAG_BADGE01_GET);
    FlagSet(FLAG_SYS_POKENAV_GET);
    FlagSet(TRAINER_FLAGS_START + TRAINER_ROXANNE_1);
    FlagClear(FLAG_HIDE_ROUTE_101_BIRCH);
    VarSet(VAR_SOOTOPOLIS_CITY_STATE, 2);
    gSaveBlock1Ptr->trainerRematches[0] = 1;
    gSaveBlock1Ptr->roamer[0].active = TRUE;
    gSaveBlock1Ptr->secretBases[0].secretBaseId = 5;
    gSaveBlock1Ptr->secretBases[1].secretBaseId = 6;
    gSaveBlock1Ptr->playerRoomDecorations[0] = DECOR_SNORLAX_DOLL;
    gSaveBlock1Ptr->decorationDolls[0] = DECOR_SNORLAX_DOLL;
    ClearBerryTrees();
    AddBagItem(ITEM_MAGMA_EMBLEM, 1);
    AddPCItem(ITEM_DEVON_SCOPE, 1);
    AddBagItem(ITEM_MACH_BIKE, 1);
    AddBagItem(ITEM_HM_SURF, 1);

    EXPECT_EQ(ADMG_RestartRegionalContent(REGION_HOENN), ADMG_REGION_INITIALIZED);

    EXPECT(!FlagGet(FLAG_BADGE01_GET));
    EXPECT(!FlagGet(FLAG_SYS_POKENAV_GET));
    EXPECT(!FlagGet(TRAINER_FLAGS_START + TRAINER_ROXANNE_1));
    EXPECT(FlagGet(FLAG_HIDE_ROUTE_101_BIRCH));
    EXPECT_EQ(VarGet(VAR_SOOTOPOLIS_CITY_STATE), 0);
    EXPECT_NE(VarGet(VAR_SEEDOT_SIZE_RECORD), 0);
    EXPECT_EQ(gSaveBlock1Ptr->trainerRematches[0], 0);
    EXPECT(!gSaveBlock1Ptr->roamer[0].active);
    EXPECT_EQ(gSaveBlock1Ptr->secretBases[0].secretBaseId, 0);
    EXPECT_EQ(gSaveBlock1Ptr->playerRoomDecorations[0], DECOR_NONE);
    EXPECT(gSaveBlock1Ptr->berryTrees[BERRY_TREE_ROUTE_123_PECHA].berry != 0);
    EXPECT(!CheckBagHasItem(ITEM_MAGMA_EMBLEM, 1));
    EXPECT(!CheckPCHasItem(ITEM_DEVON_SCOPE, 1));

    EXPECT_EQ(gSaveBlock1Ptr->secretBases[1].secretBaseId, 6);
    EXPECT_EQ(gSaveBlock1Ptr->decorationDolls[0], DECOR_SNORLAX_DOLL);
    EXPECT(CheckBagHasItem(ITEM_MACH_BIKE, 1));
    EXPECT(CheckBagHasItem(ITEM_HM_SURF, 1));
}

TEST("Starting Hoenn over leaves Kanto, what they share and the player's career alone")
{
    TEST_INIT_KANTO();
    for (u32 i = 0; i < ARRAY_COUNT(gADMG_KantoFlags); i++)
        gADMG_KantoFlags[i] = i;
    for (u32 i = 0; i < ARRAY_COUNT(gADMG_KantoVars); i++)
        gADMG_KantoVars[i] = i + 1;
    gADMG_KantoServices.kantoRoamer.active = TRUE;
    FlagSet(FLAG_SYS_B_DASH);
    FlagSet(FLAG_SYS_CLOCK_SET);
    FlagSet(FLAG_PENDING_DAYCARE_EGG);
    EnableNationalPokedex();
    VarSet(VAR_DAYS, 40);
    VarSet(VAR_REPEL_STEP_COUNT, 30);
    FlagSet(FLAG_SYS_TOWER_GOLD);
    FlagSet(FLAG_SYS_FRONTIER_PASS);
    VarSet(VAR_HAS_ENTERED_BATTLE_FRONTIER, 1);
    gSaveBlock2Ptr->frontier.battlePoints = 50;
    FlagSet(FLAG_COOL_PAINTING_MADE);
    FlagSet(FLAG_ENABLE_SHIP_NAVEL_ROCK);
    SetGameStat(GAME_STAT_ENTERED_HOF, 3);
    VarSet(VAR_OBJ_GFX_ID_0, 7);
    FlagSet(FLAG_UNUSED_0x1AA);

    EXPECT_EQ(ADMG_RestartRegionalContent(REGION_HOENN), ADMG_REGION_INITIALIZED);

    for (u32 i = 0; i < ARRAY_COUNT(gADMG_KantoFlags); i++)
        EXPECT_EQ(gADMG_KantoFlags[i], (u8)i);
    for (u32 i = 0; i < ARRAY_COUNT(gADMG_KantoVars); i++)
        EXPECT_EQ(gADMG_KantoVars[i], i + 1);
    EXPECT(gADMG_KantoServices.kantoRoamer.active);
    EXPECT(ADMG_IsRegionInitialized(REGION_KANTO));
    EXPECT(FlagGet(FLAG_SYS_B_DASH));
    EXPECT(FlagGet(FLAG_SYS_CLOCK_SET));
    EXPECT(FlagGet(FLAG_PENDING_DAYCARE_EGG));
    EXPECT(HasNationalPokedexUpgrade());
    EXPECT_EQ(VarGet(VAR_DAYS), 40);
    EXPECT_EQ(VarGet(VAR_REPEL_STEP_COUNT), 30);
    EXPECT(FlagGet(FLAG_SYS_TOWER_GOLD));
    EXPECT(FlagGet(FLAG_SYS_FRONTIER_PASS));
    EXPECT_EQ(VarGet(VAR_HAS_ENTERED_BATTLE_FRONTIER), 1);
    EXPECT_EQ(gSaveBlock2Ptr->frontier.battlePoints, 50);
    EXPECT(FlagGet(FLAG_COOL_PAINTING_MADE));
    EXPECT(FlagGet(FLAG_ENABLE_SHIP_NAVEL_ROCK));
    EXPECT_EQ(GetGameStat(GAME_STAT_ENTERED_HOF), 3);
    EXPECT_EQ(VarGet(VAR_OBJ_GFX_ID_0), 7);
    EXPECT(FlagGet(FLAG_UNUSED_0x1AA));
}

TEST("Hoenn can't start over during a Frontier challenge, a contest or a Safari Game")
{
    u32 moment;
    PARAMETRIZE { moment = 0; }
    PARAMETRIZE { moment = 1; }
    PARAMETRIZE { moment = 2; }

    TEST_INIT_KANTO();
    FlagSet(FLAG_BADGE01_GET);
    if (moment == 0)
        gSaveBlock2Ptr->frontier.challengeStatus = CHALLENGE_STATUS_SAVING;
    else if (moment == 1)
        VarSet(VAR_CONTEST_HALL_STATE, 1);
    else
        EnterSafariMode(SAFARI_EVENT_HOENN);

    EXPECT_EQ(ADMG_RestartRegionalContent(REGION_HOENN), ADMG_REGION_INIT_REFUSED);
    EXPECT(FlagGet(FLAG_BADGE01_GET));
    ResetSafariZoneFlag();
}

TEST("ADMG_RestartRegionalContent starts Hoenn over after a contest, and keeps the VS Seeker's charge")
{
    TEST_INIT_KANTO();
    FlagSet(FLAG_BADGE01_GET);
    VarSet(VAR_CONTEST_HALL_STATE, 2);
    gSaveBlock1Ptr->trainerRematchStepCounter = 57;
    EXPECT_EQ(ADMG_RestartRegionalContent(REGION_HOENN), ADMG_REGION_INITIALIZED);
    EXPECT(!FlagGet(FLAG_BADGE01_GET));
    EXPECT_EQ(gSaveBlock1Ptr->trainerRematchStepCounter, 57);
}

TEST("ADMG_RestartRegionalContent refuses a region the game doesn't have")
{
    TEST_INIT_KANTO();
    FlagSet(FLAG_BADGE01_GET);
    FlagSet(ADMG_KANTO_FLAG_BADGE01_GET);
    EXPECT_EQ(ADMG_RestartRegionalContent(REGION_GALAR), ADMG_REGION_INIT_REFUSED);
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
