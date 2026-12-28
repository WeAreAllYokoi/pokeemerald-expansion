#include "global.h"
#include "admg_battle_request.h"
#include "battle.h"
#include "battle_script_commands.h"
#include "battle_setup.h"
#include "battle_special.h"
#include "battle_util.h"
#include "bxpy.h"
#include "event_data.h"
#include "follower_npc.h"
#include "load_save.h"
#include "main.h"
#include "malloc.h"
#include "overworld.h"
#include "party_menu.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "script.h"
#include "script_pokemon_util.h"
#include "task.h"
#include "constants/battle_frontier.h"
#include "constants/battle_partner.h"
#include "constants/battle_special.h"
#include "constants/bxpy.h"
#include "constants/opponents.h"
#include "test/test.h"

#define EXP_FROM_BATTLE 1000

// A script command, so no header has it
void BattleSetup_StartMultiBattle(struct ScriptContext *ctx);

static MainCallback sTestCallback2;

static void MakeParty(void)
{
    sTestCallback2 = gMain.callback2;
    // An earlier test or case can end with a short party
    ForgetShortPlayerParty();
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
    const u8 slots[PARTY_SIZE] = {2, 3, 5};

    MakeParty();
    gBattleTypeFlags = BATTLE_TYPE_INGAME_PARTNER;
    SavePlayerParty();
    ReducePlayerPartyToSlots(slots);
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

// Neither Sky Battles nor Bring X Pick Y can start here, because they need flags that a mod or a hack chooses. These test
// the parts that shorten the party and bring it back for them.
TEST("A party shortened more than once comes back whole")
{
    u32 exp;
    const u8 first[PARTY_SIZE] = {2, 4, 5, 6};
    const u8 second[PARTY_SIZE] = {3, 1};

    MakeParty();
    SavePlayerParty();
    ReducePlayerPartyToSlots(first);
    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], 4);
    ReducePlayerPartyToSlots(second);
    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], 2);
    // The third and the first of those four are the fifth and the second of the whole party
    EXPECT_EQ(gSelectedOrderFromParty[0], 5);
    EXPECT_EQ(gSelectedOrderFromParty[1], 2);
    EXPECT_EQ(gSelectedOrderFromParty[2], 0);
    exp = GainExp(0);
    RestorePlayerPartyFromSelectedMons();

    EXPECT_WHOLE_PARTY;
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][4], MON_DATA_EXP), exp);
}

TEST("Pokémon picked out of order for Bring X Pick Y go back to their own places")
{
    u32 exp;
    // The first Pokémon can't take part, so the ones to pick from start at the second
    const u8 able[PARTY_SIZE] = {2, 3, 4, 5, 6};
    u8 picked[PARTY_SIZE] = {1, 0, 2, BXPY_EMPTY_MON, BXPY_EMPTY_MON, BXPY_EMPTY_MON};

    MakeParty();
    SavePlayerParty();
    ReducePlayerPartyToSlots(able);
    BXPY_SelectPartyMembers(gParties[B_TRAINER_PLAYER], picked, B_TRAINER_PLAYER);
    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], 3);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_WOBBUFFET + 2);
    exp = GainExp(0);
    RestorePlayerPartyFromSelectedMons();

    EXPECT_WHOLE_PARTY;
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][2], MON_DATA_EXP), exp);
}

TEST("A short party saved again after a summary still comes back whole")
{
    u32 exp;
    const u8 able[PARTY_SIZE] = {2, 3, 4, 5, 6};
    const u8 picked[PARTY_SIZE] = {4};

    MakeParty();
    SavePlayerParty();
    ReducePlayerPartyToSlots(able);
    exp = GainExp(0);
    SaveSelectedMons();
    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], 5);
    ReducePlayerPartyToSlots(picked);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_WOBBUFFET + 4);
    RestoreShortPlayerParty();

    EXPECT_WHOLE_PARTY;
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][1], MON_DATA_EXP), exp);
}

TEST("A partner battle after the party was shortened for a Sky Battle gives the whole party back")
{
    u32 exp, choice, count, slot;
    const u8 flying[PARTY_SIZE] = {2, 4, 5};

    // The selection that TrySkyBattle left, one that something else has cleared, and a new choice from the short party
    PARAMETRIZE { choice = 0; count = 3; slot = 1; }
    PARAMETRIZE { choice = 1; count = 3; slot = 1; }
    PARAMETRIZE { choice = 2; count = 1; slot = 4; }

    MakeParty();
    SavePlayerParty();
    ReducePlayerPartyToSlots(flying);
    if (choice != 0)
    {
        ClearSelectedPartyOrder();
    }
    if (choice == 2)
    {
        gSelectedOrderFromParty[0] = 3;
    }
    StartMultiBattle(MULTI_BATTLE_2_VS_WILD, TRAINER_NONE, TRAINER_NONE);
    EXPECT_BATTLE_STARTS;
    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], count);
    exp = GainExp(0);
    EndBattle();

    EXPECT_WHOLE_PARTY;
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][slot], MON_DATA_EXP), exp);
}

TEST("Saving the game while the party is short saves the whole party")
{
    u32 exp;
    const u8 slots[PARTY_SIZE] = {3, 5};

    MakeParty();
    SavePlayerParty();
    ReducePlayerPartyToSlots(slots);
    exp = GainExp(1);
    SaveWholePlayerParty();
    // A battle can be going on, so the party stays short
    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], 2);
    EXPECT(IsPlayerPartyShort());
    LoadPlayerParty();

    EXPECT_WHOLE_PARTY;
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][4], MON_DATA_EXP), exp);
}

TEST("A Pokémon that joined a short party stays with the whole one")
{
    bool32 isSaved;
    const u8 slots[PARTY_SIZE] = {2, 4};

    PARAMETRIZE { isSaved = FALSE; }
    PARAMETRIZE { isSaved = TRUE; }

    MakeParty();
    // Room for one more
    ZeroMonData(&gParties[B_TRAINER_PLAYER][5]);
    CalculatePlayerPartyCount();
    SavePlayerParty();
    ReducePlayerPartyToSlots(slots);
    CreateMonWithIVs(&gParties[B_TRAINER_PLAYER][2], SPECIES_SHEDINJA, 20, 0, OTID_STRUCT_PRESET(0), 0);
    CalculatePlayerPartyCount();
    if (isSaved)
    {
        SaveWholePlayerParty();
        LoadPlayerParty();
    }
    else
    {
        RestoreShortPlayerParty();
    }

    EXPECT(!IsPlayerPartyShort());
    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], PARTY_SIZE);
    for (u32 i = 0; i < PARTY_SIZE - 1; i++)
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_SPECIES), SPECIES_WOBBUFFET + i);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][5], MON_DATA_SPECIES), SPECIES_SHEDINJA);
}

TEST("Saving a short party gives the whole one back first")
{
    u32 exp;
    const u8 slots[PARTY_SIZE] = {3, 5};

    MakeParty();
    SavePlayerParty();
    ReducePlayerPartyToSlots(slots);
    exp = GainExp(1);
    SavePlayerParty();
    EXPECT_WHOLE_PARTY;
    LoadPlayerParty();

    EXPECT_WHOLE_PARTY;
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][4], MON_DATA_EXP), exp);
}

TEST("A Pokémon left out when a short party is shortened again keeps what it gained")
{
    u32 exp;
    const u8 first[PARTY_SIZE] = {2, 4};
    const u8 second[PARTY_SIZE] = {1};

    MakeParty();
    SavePlayerParty();
    ReducePlayerPartyToSlots(first);
    exp = GainExp(1);
    ReducePlayerPartyToSlots(second);
    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], 1);
    RestoreShortPlayerParty();

    EXPECT_WHOLE_PARTY;
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][3], MON_DATA_EXP), exp);
}

TEST("A short party that a Pokémon joined or left comes back whole before it is shortened again")
{
    enum { UNCHANGED, JOINED, LEFT };
    u32 change, count;
    const u8 slots[PARTY_SIZE] = {2, 4};

    PARAMETRIZE { change = UNCHANGED; count = 2; }
    PARAMETRIZE { change = JOINED; count = PARTY_SIZE; }
    PARAMETRIZE { change = LEFT; count = PARTY_SIZE - 2; }

    MakeParty();
    // Room for one more
    ZeroMonData(&gParties[B_TRAINER_PLAYER][5]);
    CalculatePlayerPartyCount();
    SavePlayerParty();
    ReducePlayerPartyToSlots(slots);
    if (change == JOINED)
    {
        CreateMonWithIVs(&gParties[B_TRAINER_PLAYER][2], SPECIES_SHEDINJA, 20, 0, OTID_STRUCT_PRESET(0), 0);
    }
    else if (change == LEFT)
    {
        ZeroMonData(&gParties[B_TRAINER_PLAYER][0]);
        CompactPartySlots();
    }
    CalculatePlayerPartyCount();
    RestoreChangedShortPlayerParty();

    EXPECT_EQ(IsPlayerPartyShort(), change == UNCHANGED);
    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], count);
    if (change == JOINED)
    {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][5], MON_DATA_SPECIES), SPECIES_SHEDINJA);
    }
    if (change == LEFT)
    {
        // The one that stayed went to the first slot, and there is still only one of it
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_WOBBUFFET);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][1], MON_DATA_SPECIES), SPECIES_WOBBUFFET + 3);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][2], MON_DATA_SPECIES), SPECIES_WOBBUFFET + 2);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][3], MON_DATA_SPECIES), SPECIES_WOBBUFFET + 4);
    }
}

TEST("A Pokémon caught by one flyer in a double battle leaves every Pokémon in the PC menu once")
{
    u32 seen = 0, taker;
    u8 slots[PARTY_SIZE] = {0};

    PARAMETRIZE { taker = 0; }
    PARAMETRIZE { taker = 1; }
    PARAMETRIZE { taker = 5; }

    MakeParty();
    SavePlayerParty();
    slots[0] = taker + 1;
    ReducePlayerPartyToSlots(slots);
    gBattleTypeFlags = BATTLE_TYPE_DOUBLE;
    gBattleStruct = AllocZeroed(sizeof(*gBattleStruct));
    gBattlersCount = MAX_BATTLERS_COUNT;
    gBattlerAttacker = B_BATTLER_0;
    for (enum BattlerId battler = B_BATTLER_0; battler < gBattlersCount; battler++)
    {
        gBattlerPositions[battler] = battler;
        gBattlerPartyIndexes[battler] = 0;
    }
    // The second battler has no Pokémon, so it has an empty slot
    gBattlerPartyIndexes[B_BATTLER_2] = 1;
    PreparePlayerPartyForCaughtMon();

    EXPECT_EQ(gBattlerPartyIndexes[B_BATTLER_0], taker);
    EXPECT_NE(gBattlerPartyIndexes[B_BATTLER_2], taker);
    for (u32 i = 0; i < PARTY_SIZE / 2; i++)
    {
        seen |= 1u << (gBattleStruct->battlerPartyOrders[gBattlerAttacker][i] >> 4);
        seen |= 1u << (gBattleStruct->battlerPartyOrders[gBattlerAttacker][i] & 0xF);
    }
    EXPECT_EQ(seen, (1u << PARTY_SIZE) - 1);
    EXPECT_WHOLE_PARTY;
    FREE_AND_SET_NULL(gBattleStruct);
    gBattleTypeFlags = 0;
}

TEST("A wild battle and a rematch give a short party back whole")
{
    u32 exp;
    bool32 isRematch;
    const u8 slots[PARTY_SIZE] = {2, 4};

    PARAMETRIZE { isRematch = FALSE; }
    PARAMETRIZE { isRematch = TRUE; }

    MakeParty();
    SavePlayerParty();
    ReducePlayerPartyToSlots(slots);
    // A menu can clear the selection
    ClearSelectedPartyOrder();
    if (isRematch)
    {
        InitTrainerBattleParameter();
        TRAINER_BATTLE_PARAM.opponentA = TRAINER_MAXIE_MOSSDEEP;
        BattleSetup_StartRematchBattle();
    }
    else
    {
        CreateMonWithIVs(&gParties[B_TRAINER_OPPONENT_A][0], SPECIES_WOBBUFFET, 20, 0, OTID_STRUCT_PRESET(0), 0);
        BattleSetup_StartScriptedWildBattle();
    }
    EXPECT_BATTLE_STARTS;
    PrepareShortPlayerPartyForBattle();
    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], 2);
    EXPECT_EQ(gSelectedOrderFromParty[1], 4);
    exp = GainExp(1);
    // Losing skips what the end of a rematch does to the trainer
    gBattleOutcome = B_OUTCOME_LOST;
    EndBattle();
    gBattleOutcome = 0;

    EXPECT_WHOLE_PARTY;
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][3], MON_DATA_EXP), exp);
}

TEST("A Pokémon that evolution adds to a short party stays after a partner battle")
{
    MakeParty();
    // Room for one more
    ZeroMonData(&gParties[B_TRAINER_PLAYER][5]);
    CalculatePlayerPartyCount();
    EXPECT_EQ(CalculateWholePlayerPartyCount(), PARTY_SIZE - 1);
    gSelectedOrderFromParty[0] = 3;
    StartMultiBattle(MULTI_BATTLE_2_VS_WILD, TRAINER_NONE, TRAINER_NONE);
    EXPECT_BATTLE_STARTS;
    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], 1);
    EXPECT_EQ(CalculateWholePlayerPartyCount(), PARTY_SIZE - 1);
    CreateMonWithIVs(&gParties[B_TRAINER_PLAYER][1], SPECIES_SHEDINJA, 20, 0, OTID_STRUCT_PRESET(0), 0);
    // Now the whole party is full, and evolution adds no more
    EXPECT_EQ(CalculateWholePlayerPartyCount(), PARTY_SIZE);
    EndBattle();
    // As a script does that saved the party before the battle
    LoadPlayerParty();

    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], PARTY_SIZE);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][2], MON_DATA_SPECIES), SPECIES_WOBBUFFET + 2);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][5], MON_DATA_SPECIES), SPECIES_SHEDINJA);
}

TEST("Saving or loading the party ends a short one")
{
    const u8 slots[PARTY_SIZE] = {3, 5};

    MakeParty();
    SavePlayerParty();
    ReducePlayerPartyToSlots(slots);
    EXPECT(IsPlayerPartyShort());
    LoadPlayerParty();
    EXPECT(!IsPlayerPartyShort());
    EXPECT_EQ(gSelectedOrderFromParty[0], 0);
    ReducePlayerPartyToSlots(slots);
    EXPECT(IsPlayerPartyShort());
    SavePlayerParty();
    EXPECT(!IsPlayerPartyShort());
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

TEST("A Pokémon that left or joined a short party isn't doubled when a script loads the saved party after a battle")
{
    bool32 hasJoined;
    const u8 slots[PARTY_SIZE] = {1, 2, 4};

    PARAMETRIZE { hasJoined = FALSE; }
    PARAMETRIZE { hasJoined = TRUE; }

    MakeParty();
    if (hasJoined)
    {
        ZeroMonData(&gParties[B_TRAINER_PLAYER][5]);
        CalculatePlayerPartyCount();
    }
    SavePlayerParty();
    ReducePlayerPartyToSlots(slots);
    if (hasJoined)
    {
        CreateMonWithIVs(&gParties[B_TRAINER_PLAYER][3], SPECIES_SHEDINJA, 20, 0, OTID_STRUCT_PRESET(0), 0);
    }
    else
    {
        ZeroMonData(&gParties[B_TRAINER_PLAYER][1]);
        CompactPartySlots();
    }
    CalculatePlayerPartyCount();
    ClearSelectedPartyOrder();
    StartMultiBattle(MULTI_BATTLE_2_VS_WILD, TRAINER_NONE, TRAINER_NONE);
    EXPECT_BATTLE_STARTS;
    PrepareShortPlayerPartyForBattle();
    EndBattle();
    LoadPlayerParty();

    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], hasJoined ? 6 : 5);
    EXPECT_EQ(CalculatePlayerPartyCount(), hasJoined ? 6 : 5);
    for (u32 i = 0; i < gPartiesCount[B_TRAINER_PLAYER]; i++)
    {
        for (u32 j = 0; j < i; j++)
            EXPECT_NE(GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_SPECIES), GetMonData(&gParties[B_TRAINER_PLAYER][j], MON_DATA_SPECIES));
    }
}

TEST("A secret base or e-Reader battle and a whiteout give back a party that was left short")
{
    enum { SECRET_BASE, EREADER, WHITEOUT };
    u32 event = SECRET_BASE;
    bool32 isShort = FALSE;
    const u8 slots[PARTY_SIZE] = {2, 4};

    PARAMETRIZE { event = SECRET_BASE; isShort = TRUE; }
    PARAMETRIZE { event = SECRET_BASE; isShort = FALSE; }
    PARAMETRIZE { event = EREADER; isShort = TRUE; }
    PARAMETRIZE { event = EREADER; isShort = FALSE; }
    PARAMETRIZE { event = WHITEOUT; isShort = TRUE; }
    PARAMETRIZE { event = WHITEOUT; isShort = FALSE; }

    MakeParty();
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        enum Item item = ITEM_POTION + i;
        u32 hp = 1;

        SetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_HELD_ITEM, &item);
        SetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_HP, &hp);
    }
    SavePlayerParty();
    if (isShort)
    {
        ReducePlayerPartyToSlots(slots);
    }

    if (event == WHITEOUT)
    {
        DoWhiteOut();
    }
    else
    {
        KNOWN_LEAKING; // the transition is cut off
        // The game's scripts check that there is an e-Reader trainer before the battle. An empty one has names without
        // an end, which can't be copied
        for (u32 i = 0; i < ARRAY_COUNT(gSaveBlock2Ptr->frontier.ereaderTrainer.party); i++)
            ConvertPokemonToBattleTowerPokemon(&gParties[B_TRAINER_PLAYER][0], &gSaveBlock2Ptr->frontier.ereaderTrainer.party[i]);
        gBattleOutcome = B_OUTCOME_DREW; // the trainer then says nothing
        gSpecialVar_0x8004 = event == SECRET_BASE ? SPECIAL_BATTLE_SECRET_BASE : SPECIAL_BATTLE_EREADER;
        DoSpecialTrainerBattle();
        ResetTasks();
        CB2_EndSpecialTrainerBattle();
        SetMainCallback2(sTestCallback2);
        gBattleOutcome = 0;
    }

    EXPECT_WHOLE_PARTY;
    EXPECT(!IsPlayerPartyShort());
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_HELD_ITEM), ITEM_POTION + i);
        if (event == WHITEOUT)
            EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_HP), GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_MAX_HP));
        else
            EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_HP), 1);
    }
}
