#include "global.h"
#include "admg_battle_request.h"
#include "battle.h"
#include "battle_script_commands.h"
#include "battle_setup.h"
#include "battle_util.h"
#include "event_data.h"
#include "follower_npc.h"
#include "load_save.h"
#include "main.h"
#include "malloc.h"
#include "overworld.h"
#include "party_menu.h"
#include "pokemon.h"
#include "script.h"
#include "script_pokemon_util.h"
#include "task.h"
#include "constants/battle_partner.h"
#include "constants/battle_special.h"
#include "constants/opponents.h"
#include "test/test.h"

#define EXP_FROM_BATTLE 1000

// A script command, so no header has it
void BattleSetup_StartMultiBattle(struct ScriptContext *ctx);

static MainCallback sTestCallback2;

static void MakeParty(void)
{
    sTestCallback2 = gMain.callback2;
    ZeroPlayerPartyMons();
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        // Works out the stats too: a Pokémon without HP counts as fainted
        CreateMonWithIVs(&gParties[B_TRAINER_PLAYER][i], SPECIES_WOBBUFFET + i, 20, 0, OTID_STRUCT_PRESET(0), 0);
    }
    CalculatePlayerPartyCount();
    ClearSelectedPartyOrder();
}

static void StartMultiBattle(enum MultiBattleType type, u32 opponentA, u32 opponentB)
{
    const u8 operands[] = {type};
    struct ScriptContext ctx = {.scriptPtr = operands};

    InitTrainerBattleParameter();
    TRAINER_BATTLE_PARAM.opponentA = opponentA;
    TRAINER_BATTLE_PARAM.opponentB = opponentB;
    gPartnerTrainerId = TRAINER_PARTNER(PARTNER_STEVEN);
    gSpecialVar_Result = 0;
    BattleSetup_StartMultiBattle(&ctx);
    EXPECT_EQ((uintptr_t)ctx.scriptPtr, (uintptr_t)&operands[1]);
}

static void StepStartTask(void)
{
    RunTasks();
    ResetTasks();
}

// The start task's first step begins the transition, which sets this callback. A refused task returns to the field instead.
// Nothing frees the transition's data, because it is cut off there.
#define EXPECT_BATTLE_STARTS                                                 \
    KNOWN_LEAKING;                                                           \
    StepStartTask();                                                         \
    EXPECT_EQ((uintptr_t)gMain.callback2, (uintptr_t)CB2_OverworldBasic)

static void EndBattle(void)
{
    gMain.savedCallback();
    SetMainCallback2(sTestCallback2);
}

static u32 GainExp(enum PartySlot slot)
{
    u32 exp = GetMonData(&gParties[B_TRAINER_PLAYER][slot], MON_DATA_EXP) + EXP_FROM_BATTLE;

    SetMonData(&gParties[B_TRAINER_PLAYER][slot], MON_DATA_EXP, &exp);
    return exp;
}

#define EXPECT_WHOLE_PARTY                                                                             \
    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], PARTY_SIZE);                                            \
    for (u32 i = 0; i < PARTY_SIZE; i++)                                                               \
    {                                                                                                  \
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_SPECIES), SPECIES_WOBBUFFET + i); \
    }                                                                                                  \
    EXPECT_EQ(gSelectedOrderFromParty[0], 0)

TEST("A partner battle with chosen Pokémon starts and gives the whole party back with what they gained")
{
    u32 exp, untouched;

    MakeParty();
    untouched = GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_EXP);
    gSelectedOrderFromParty[0] = 3;
    gSelectedOrderFromParty[1] = 1;
    StartMultiBattle(MULTI_BATTLE_2_VS_2, TRAINER_MAXIE_MOSSDEEP, TRAINER_TABITHA_MOSSDEEP);

    EXPECT_BATTLE_STARTS;
    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], 2);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_WOBBUFFET + 2);
    exp = GainExp(0);
    EndBattle();

    EXPECT_WHOLE_PARTY;
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][2], MON_DATA_EXP), exp);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_EXP), untouched);
}

TEST("A mod's partner battle starts and keeps what they gained when its script loads the saved party")
{
    // ADMG_ScriptStartMultiBattle's operands: format, opponent A and text, opponent B and text, partner
    const u8 operands[] =
    {
        ADMG_MULTI_BATTLE_TWO_VS_TWO, 0,
        TRAINER_MAXIE_MOSSDEEP & 0xFF, TRAINER_MAXIE_MOSSDEEP >> 8, 0, 0, 0, 0, 0, 0,
        TRAINER_TABITHA_MOSSDEEP & 0xFF, TRAINER_TABITHA_MOSSDEEP >> 8, 0, 0, 0, 0, 0, 0,
        PARTNER_STEVEN & 0xFF, PARTNER_STEVEN >> 8,
    };
    struct ScriptContext ctx = {.scriptPtr = operands};
    u32 exp;

    MakeParty();
    // Left over from an earlier choice
    gSelectedOrderFromParty[0] = 5;
    SavePlayerParty();
    ADMG_ScriptStartMultiBattle(&ctx);

    EXPECT_EQ(gSpecialVar_Result, ADMG_BATTLE_REQUEST_STARTED);
    EXPECT_BATTLE_STARTS;
    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], PARTY_SIZE);
    exp = GainExp(1);
    EndBattle();
    LoadPlayerParty();

    EXPECT_WHOLE_PARTY;
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][1], MON_DATA_EXP), exp);
}

TEST("A partner battle starts against one trainer and against wild Pokémon")
{
    enum MultiBattleType type;
    u32 opponentA;

    PARAMETRIZE { type = MULTI_BATTLE_2_VS_1; opponentA = TRAINER_MAXIE_MOSSDEEP; }
    PARAMETRIZE { type = MULTI_BATTLE_2_VS_WILD; opponentA = TRAINER_NONE; }

    MakeParty();
    CreateMonWithIVs(&gParties[B_TRAINER_OPPONENT_A][0], SPECIES_WOBBUFFET, 20, 0, OTID_STRUCT_PRESET(0), 0);
    StartMultiBattle(type, opponentA, TRAINER_NONE);

    EXPECT_BATTLE_STARTS;
    EXPECT_EQ((gBattleTypeFlags & BATTLE_TYPE_TRAINER) != 0, type == MULTI_BATTLE_2_VS_1);
    EXPECT_EQ(gBattleTypeFlags & BATTLE_TYPE_TWO_OPPONENTS, 0);
    EndBattle();
    EXPECT_WHOLE_PARTY;
}

TEST("A partner battle refused before it is queued gives back the party the player had")
{
    MakeParty();
    gSelectedOrderFromParty[0] = 4;
    gMain.savedCallback = NULL;
    // No such trainer
    StartMultiBattle(MULTI_BATTLE_2_VS_2, TRAINERS_COUNT + 1, TRAINER_TABITHA_MOSSDEEP);
    ResetTasks();
    SetMainCallback2(sTestCallback2);

    EXPECT_EQ(gSpecialVar_Result, ADMG_BATTLE_REQUEST_REFUSED);
    EXPECT_EQ((uintptr_t)gMain.savedCallback, (uintptr_t)NULL);
    EXPECT_WHOLE_PARTY;
}

TEST("A partner battle refused by its start task gives back the party the player had")
{
    bool32 changesPartner;

    PARAMETRIZE { changesPartner = TRUE; }
    PARAMETRIZE { changesPartner = FALSE; }

    MakeParty();
    gSelectedOrderFromParty[0] = 4;
    StartMultiBattle(MULTI_BATTLE_2_VS_2, TRAINER_MAXIE_MOSSDEEP, TRAINER_TABITHA_MOSSDEEP);
    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], 1);
    // The start task refuses a battle whose partner or callback changed
    if (changesPartner)
        gPartnerTrainerId = TRAINER_PARTNER(PARTNER_STEVEN) + 1;
    else
        gMain.savedCallback = NULL;
    StepStartTask();
    SetMainCallback2(sTestCallback2);

    EXPECT_EQ(gSpecialVar_Result, ADMG_BATTLE_REQUEST_REFUSED);
    EXPECT_WHOLE_PARTY;
}

TEST("A Pokémon caught in a partner battle with chosen Pokémon joins the whole party")
{
    u32 exp;
    struct Pokemon *caught = &gParties[B_TRAINER_OPPONENT_A][0];

    MakeParty();
    // Room for one more
    ZeroMonData(&gParties[B_TRAINER_PLAYER][5]);
    CalculatePlayerPartyCount();
    CreateMonWithIVs(caught, SPECIES_MAGIKARP, 20, 0, OTID_STRUCT_PRESET(0), 0);
    gSelectedOrderFromParty[0] = 3;
    gSelectedOrderFromParty[1] = 1;
    StartMultiBattle(MULTI_BATTLE_2_VS_WILD, TRAINER_NONE, TRAINER_NONE);
    EXPECT_BATTLE_STARTS;
    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], 2);
    exp = GainExp(0);

    gBattleStruct = AllocZeroed(sizeof(*gBattleStruct));
    gBattlersCount = MAX_BATTLERS_COUNT;
    gBattlerAttacker = B_BATTLER_0;
    for (enum BattlerId battler = B_BATTLER_0; battler < gBattlersCount; battler++)
    {
        gBattlerPositions[battler] = battler;
        gBattlerPartyIndexes[battler] = 0;
    }
    gBattleStruct->partyState[B_TRAINER_PLAYER][0].sentOut = TRUE;
    gBattleStruct->itemLost[B_TRAINER_PLAYER][1].originalItem = ITEM_ORAN_BERRY;
    gBattleStruct->gimmick.activeGimmick[B_TRAINER_PLAYER][0] = GIMMICK_MEGA;
    memset(gPartyCriticalHits, 0, sizeof(gPartyCriticalHits));
    gPartyCriticalHits[0] = 3;
    gLeveledUpInBattle = 1 << 0;
    // The order of a menu for three of each trainer's
    gBattleStruct->battlerPartyOrders[gBattlerAttacker][0] = 0x03;
    PreparePlayerPartyForCaughtMon();
    PreparePlayerPartyForCaughtMon();

    // The first Pokémon in battle is the third in the party, and the second one is the first
    EXPECT_EQ(gBattlerPartyIndexes[B_BATTLER_0], 2);
    EXPECT_EQ(gBattlerPartyIndexes[B_BATTLER_2], 0);
    EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].sentOut);
    EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][2].sentOut);
    EXPECT_EQ(gBattleStruct->itemLost[B_TRAINER_PLAYER][0].originalItem, ITEM_ORAN_BERRY);
    EXPECT_EQ(gBattleStruct->itemLost[B_TRAINER_PLAYER][1].originalItem, ITEM_NONE);
    EXPECT_EQ(gBattleStruct->gimmick.activeGimmick[B_TRAINER_PLAYER][0], GIMMICK_NONE);
    EXPECT_EQ(gBattleStruct->gimmick.activeGimmick[B_TRAINER_PLAYER][2], GIMMICK_MEGA);
    EXPECT_EQ(gPartyCriticalHits[0], 0);
    EXPECT_EQ(gPartyCriticalHits[2], 3);
    EXPECT_EQ(gLeveledUpInBattle, 1 << 2);
    // The first two Pokémon of the whole party, in its own order
    EXPECT_EQ(gBattleStruct->battlerPartyOrders[gBattlerAttacker][0], 0x01);
    EXPECT(!PlayerAndPartnerSharePartyMenu());

    EXPECT_EQ(GiveCapturedMonToPlayer(caught), MON_GIVEN_TO_PARTY);
    gLeveledUpInBattle = 0;
    FREE_AND_SET_NULL(gBattleStruct);
    EndBattle();

    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], PARTY_SIZE);
    for (u32 i = 0; i < PARTY_SIZE - 1; i++)
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_SPECIES), SPECIES_WOBBUFFET + i);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][5], MON_DATA_SPECIES), SPECIES_MAGIKARP);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][2], MON_DATA_EXP), exp);
}

// The host keeps an NPC follower, so there's none here: these test the parts that PrepareForFollowerNPCBattle uses
TEST("A party shortened as for a battle with a follower comes back whole, once")
{
    u32 exp;

    MakeParty();
    gBattleTypeFlags = BATTLE_TYPE_INGAME_PARTNER;
    gSelectedOrderFromParty[0] = 2;
    gSelectedOrderFromParty[1] = 3;
    gSelectedOrderFromParty[2] = 5;
    SavePlayerParty();
    ReducePlayerPartyToSelectedMons();
    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], 3);
    exp = GainExp(2);
    RestorePartyAfterFollowerNPCBattle();

    EXPECT_WHOLE_PARTY;
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][4], MON_DATA_EXP), exp);

    exp = GainExp(0);
    RestorePartyAfterFollowerNPCBattle();
    EXPECT_WHOLE_PARTY;
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_EXP), exp);
    gBattleTypeFlags = 0;
}

TEST("Only a partner battle with chosen Pokémon has a party that is already reduced")
{
    MakeParty();
    EXPECT(!IsPartyReducedForMultiBattle());
    gSelectedOrderFromParty[0] = 4;
    gMain.savedCallback = NULL;
    EXPECT(!IsPartyReducedForMultiBattle());
    StartMultiBattle(MULTI_BATTLE_2_VS_WILD, TRAINER_NONE, TRAINER_NONE);
    EXPECT(IsPartyReducedForMultiBattle());
    ResetTasks();
    EndBattle();
    EXPECT(!IsPartyReducedForMultiBattle());
    EXPECT_WHOLE_PARTY;
}
