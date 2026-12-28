#include "global.h"
#include "admg_feature_bindings.h"
#include "battle.h"
#include "battle_gfx_sfx_util.h"
#include "berry.h"
#include "caps.h"
#include "data.h"
#include "daycare.h"
#include "decompress.h"
#include "event_data.h"
#include "admg_script.h"
#include "field_specials.h"
#include "international_string_util.h"
#include "item.h"
#include "link.h"
#include "link_rfu.h"
#include "load_save.h"
#include "main.h"
#include "menu.h"
#include "overworld.h"
#include "ow_abilities.h"
#include "palette.h"
#include "party_menu.h"
#include "pokedex.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "random.h"
#include "random_mon_generation.h"
#include "script.h"
#include "script_pokemon_util.h"
#include "sprite.h"
#include "string_util.h"
#include "tv.h"
#include "wild_encounter.h"
#include "constants/abilities.h"
#include "constants/items.h"
#include "constants/battle_frontier.h"

static void CB2_ReturnFromChooseHalfParty(void);
static void CB2_ReturnFromChooseBattleFrontierParty(void);
static void HealPlayerBoxes(void);

// While the player's party is short, the slot of each of its Pokémon in the saved, whole party, counted from 1.
// SavePlayerParty and LoadPlayerParty end it, because the player's party and the saved one are the same then.
static EWRAM_DATA u8 sShortPartySlots[PARTY_SIZE] = {0};

void HealPlayerParty(void)
{
    u32 i;
    for (i = 0; i < gPartiesCount[B_TRAINER_PLAYER]; i++)
        HealPokemon(&gParties[B_TRAINER_PLAYER][i]);
    if (OW_PC_HEAL >= GEN_8)
        HealPlayerBoxes();

    // Recharge Tera Orb, if possible.
    if (!IsTeraOrbCharged() && HasPlayerUnlockedGimmick(GIMMICK_TERA))
        FlagSet(ADMG_GetFeatureBinding(ADMG_BINDING_B_FLAG_TERA_ORB_CHARGED));
}

static void HealPlayerBoxes(void)
{
    int boxId, boxPosition;
    struct BoxPokemon *boxMon;

    for (boxId = 0; boxId < TOTAL_BOXES_COUNT; boxId++)
    {
        for (boxPosition = 0; boxPosition < IN_BOX_COUNT; boxPosition++)
        {
            boxMon = &gPokemonStoragePtr->boxes[boxId][boxPosition];
            if (GetBoxMonData(boxMon, MON_DATA_SANITY_HAS_SPECIES))
                HealBoxPokemon(boxMon);
        }
    }
}

u8 ScriptGiveEgg(enum Species species)
{
    struct Pokemon mon;
    u8 isEgg;

    CreateEgg(&mon, species, TRUE);
    isEgg = TRUE;
    SetMonData(&mon, MON_DATA_IS_EGG, &isEgg);

    return GiveCapturedMonToPlayer(&mon);
}

// TODO verify that this is really always the same output as the script special variant
u8 HasEnoughMonsForDoubleBattle2(void)
{
    return GetMonsStateToDoubles() == PLAYER_HAS_TWO_USABLE_MONS;
}

void HasEnoughMonsForDoubleBattle(void)
{
    switch (GetMonsStateToDoubles())
    {
    case PLAYER_HAS_TWO_USABLE_MONS:
        gSpecialVar_Result = PLAYER_HAS_TWO_USABLE_MONS;
        break;
    case PLAYER_HAS_ONE_MON:
        gSpecialVar_Result = PLAYER_HAS_ONE_MON;
        break;
    case PLAYER_HAS_ONE_USABLE_MON:
        gSpecialVar_Result = PLAYER_HAS_ONE_USABLE_MON;
        break;
    }
}

static bool32 CheckPartyMonHasHeldItem(enum Item item)
{
    int i;

    for (i = 0; i < PARTY_SIZE; i++)
    {
        enum Species species = GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_SPECIES_OR_EGG);
        if (species != SPECIES_NONE && species != SPECIES_EGG && GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_HELD_ITEM) == item)
            return TRUE;
    }
    return FALSE;
}

bool8 DoesPartyHaveEnigmaBerry(void)
{
    bool8 hasItem = CheckPartyMonHasHeldItem(ITEM_ENIGMA_BERRY_E_READER);
    if (hasItem == TRUE)
        GetBerryNameByBerryType(BERRY_ID_ENGIMA_E_READER, gStringVar1);

    return hasItem;
}

void CreateScriptedWildMon(enum Species species, u8 level, enum Item item)
{
    u32 heldItem;

    ZeroEnemyPartyMons();
    u32 personality = GetMonPersonality(species,
        GetSynchronizedGender(STATIC_WILDMON_ORIGIN, species),
        GetSynchronizedNature(STATIC_WILDMON_ORIGIN, species),
        RANDOM_UNOWN_LETTER);
    CreateMonWithIVs(&gParties[B_TRAINER_OPPONENT_A][0], species, level, personality, OTID_STRUCT_PLAYER_ID, USE_RANDOM_IVS);
    GiveMonInitialMoveset(&gParties[B_TRAINER_OPPONENT_A][0]);
    if (item)
    {
        heldItem = item;
        SetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_HELD_ITEM, &heldItem);
    }
}
void CreateScriptedDoubleWildMon(enum Species species1, u8 level1, enum Item item1, enum Species species2, u8 level2, enum Item item2)
{
    u32 heldItem1;
    u32 heldItem2;

    ZeroEnemyPartyMons();
    u32 personality = GetMonPersonality(species1,
        GetSynchronizedGender(STATIC_WILDMON_ORIGIN, species1),
        GetSynchronizedNature(STATIC_WILDMON_ORIGIN, species1),
        RANDOM_UNOWN_LETTER);
    CreateMonWithIVs(&gParties[B_TRAINER_OPPONENT_A][0], species1, level1, personality, OTID_STRUCT_PLAYER_ID, USE_RANDOM_IVS);
    GiveMonInitialMoveset(&gParties[B_TRAINER_OPPONENT_A][0]);
    if (item1)
    {
        heldItem1 = item1;
        SetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_HELD_ITEM, &heldItem1);
    }

    personality = GetMonPersonality(species2,
        GetSynchronizedGender(STATIC_WILDMON_ORIGIN, species2),
        GetSynchronizedNature(STATIC_WILDMON_ORIGIN, species2),
        RANDOM_UNOWN_LETTER);
    CreateMonWithIVs(&gParties[B_TRAINER_OPPONENT_A][1], species2, level2, personality, OTID_STRUCT_PLAYER_ID, USE_RANDOM_IVS);
    GiveMonInitialMoveset(&gParties[B_TRAINER_OPPONENT_A][1]);
    if (item2)
    {
        heldItem2 = item2;
        SetMonData(&gParties[B_TRAINER_OPPONENT_A][1], MON_DATA_HELD_ITEM, &heldItem2);
    }
}

void ScriptSetMonMoveSlot(u8 monIndex, enum Move move, enum MoveSlot slot)
{
// Allows monIndex to go out of bounds of gParties[B_TRAINER_PLAYER]. Doesn't occur in vanilla
#ifdef BUGFIX
    if (monIndex >= PARTY_SIZE)
#else
    if (monIndex > PARTY_SIZE)
#endif
        monIndex = gPartiesCount[B_TRAINER_PLAYER] - 1;

    SetMonMoveSlot(&gParties[B_TRAINER_PLAYER][monIndex], move, slot);
}

// Note: When control returns to the event script, gSpecialVar_Result will be
// TRUE if the party selection was successful.
void ChoosePartyForBattle(void)
{
    gMain.savedCallback = CB2_ReturnFromChooseHalfParty;
    VarSet(VAR_FRONTIER_FACILITY, FACILITY_MULTI_OR_EREADER);
    InitChoosePartyForBattle(0);
}

static void CB2_ReturnFromChooseHalfParty(void)
{
    switch (gSelectedOrderFromParty[0])
    {
    case 0:
        gSpecialVar_Result = FALSE;
        break;
    default:
        gSpecialVar_Result = TRUE;
        break;
    }

    SetMainCallback2(CB2_ReturnToFieldContinueScriptPlayMapMusic);
}

void ChoosePartyForBattleFrontier(void)
{
    gMain.savedCallback = CB2_ReturnFromChooseBattleFrontierParty;
    InitChoosePartyForBattle(gSpecialVar_0x8004 + 1);
}

static void CB2_ReturnFromChooseBattleFrontierParty(void)
{
    switch (gSelectedOrderFromParty[0])
    {
    case 0:
        gSpecialVar_Result = FALSE;
        break;
    default:
        gSpecialVar_Result = TRUE;
        break;
    }

    SetMainCallback2(CB2_ReturnToFieldContinueScriptPlayMapMusic);
}

// Undoes ReducePlayerPartyToSelectedMons. The party has to have been saved before it was reduced: the selected Pokémon go
// back to their places in it as they are now, and the others come back as they were.
void RestorePlayerPartyFromSelectedMons(void)
{
    SaveSelectedMons();
    LoadPlayerParty();
    ClearSelectedPartyOrder();
}

static void SavePlayerPartyToSlots(const u8 *slots)
{
    for (enum PartySlot i = 0; i < PARTY_SIZE; i++)
    {
        if (slots[i])
        {
            SavePlayerPartyMon(slots[i] - 1, &gParties[B_TRAINER_PLAYER][i]);
        }
    }
}

// Puts the selected Pokémon back in the saved party, as they are now, and leaves the player's party short
void SaveSelectedMons(void)
{
    SavePlayerPartyToSlots(gSelectedOrderFromParty);
}

bool32 IsPlayerPartyShort(void)
{
    return sShortPartySlots[0] != 0;
}

// How many Pokémon the player has when the whole party is back
u32 CalculateWholePlayerPartyCount(void)
{
    u32 count = CalculatePlayerPartyCount();

    if (IsPlayerPartyShort())
    {
        count += *GetSavedPlayerPartyCount();
        for (enum PartySlot i = 0; i < PARTY_SIZE && sShortPartySlots[i]; i++)
        {
            count--;
        }
    }
    return count;
}

void ForgetShortPlayerParty(void)
{
    if (IsPlayerPartyShort())
    {
        memset(sShortPartySlots, 0, sizeof(sShortPartySlots));
        ClearSelectedPartyOrder();
    }
}

// Gives the player the whole party back, with the Pokémon of the short one as they are now. A Pokémon that joined the
// short party, such as a Shedinja, takes a free slot of the whole one or goes to the PC.
void RestoreShortPlayerParty(void)
{
    struct Pokemon gained[PARTY_SIZE];
    u32 count = 0;

    if (!IsPlayerPartyShort())
    {
        return;
    }

    for (enum PartySlot i = 0; i < PARTY_SIZE; i++)
    {
        if (!sShortPartySlots[i] && GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_SPECIES) != SPECIES_NONE)
        {
            gained[count++] = gParties[B_TRAINER_PLAYER][i];
        }
    }

    memcpy(gSelectedOrderFromParty, sShortPartySlots, sizeof(sShortPartySlots));
    RestorePlayerPartyFromSelectedMons();
    // One that left the short party leaves its slot empty
    CompactPartySlots();
    CalculatePlayerPartyCount();

    for (u32 i = 0; i < count; i++)
    {
        if (gPartiesCount[B_TRAINER_PLAYER] < PARTY_SIZE)
        {
            gParties[B_TRAINER_PLAYER][gPartiesCount[B_TRAINER_PLAYER]++] = gained[i];
        }
        else
        {
            CopyMonToPC(&gained[i]);
        }
    }
    // The saved party still has the empty slots, and the old count
    SavePlayerParty();
}

// TrySkyBattle shortens the party and sets the flag, but a script can go on without starting the battle
void EndUnfoughtSkyBattle(void)
{
    RestoreShortPlayerParty();
    FlagClear(ADMG_GetFeatureBinding(ADMG_BINDING_B_FLAG_SKY_BATTLE));
}

static bool32 HasShortPartyChanged(void)
{
    for (enum PartySlot i = 0; i < PARTY_SIZE; i++)
    {
        bool32 hasMon = GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_SPECIES) != SPECIES_NONE;

        if (hasMon != (sShortPartySlots[i] != 0))
        {
            return TRUE;
        }
    }
    return FALSE;
}

// Call this before a battle or a choice that shortens the party again. A Pokémon that joined the short party has no slot
// in the whole one, so the whole one has to come back first.
void RestoreChangedShortPlayerParty(void)
{
    if (IsPlayerPartyShort() && HasShortPartyChanged())
    {
        RestoreShortPlayerParty();
    }
}

// A caught Pokémon needs the slots of the short party's Pokémon in the whole one, also if a menu has cleared the selection
void PrepareShortPlayerPartyForBattle(void)
{
    RestoreChangedShortPlayerParty();
    if (IsPlayerPartyShort())
    {
        memcpy(gSelectedOrderFromParty, sShortPartySlots, sizeof(sShortPartySlots));
    }
}

// Puts the whole party in the save, also while the player's is short. The player's stays short if no Pokémon has joined
// or left it, because a script can save the game between TrySkyBattle and the battle.
void SaveWholePlayerParty(void)
{
    if (IsPlayerPartyShort() && !HasShortPartyChanged())
    {
        SavePlayerPartyToSlots(sShortPartySlots);
        return;
    }
    SavePlayerParty();
}

// Shortens the party to the Pokémon in these slots, in this order. A slot counts from 1, and 0 ends the list. The whole
// party has to be saved first. It can run again on the short party, after RestoreChangedShortPlayerParty:
// gSelectedOrderFromParty and sShortPartySlots then still have each Pokémon's slot in the whole one.
void ReducePlayerPartyToSlots(const u8 *slots)
{
    u8 wholePartySlots[PARTY_SIZE] = {0};

    if (!slots[0])
    {
        return;
    }

    // The Pokémon that this leaves out keep what they gained while the party was short
    SavePlayerPartyToSlots(sShortPartySlots);

    for (enum PartySlot i = 0; i < PARTY_SIZE && slots[i]; i++)
    {
        wholePartySlots[i] = IsPlayerPartyShort() ? sShortPartySlots[slots[i] - 1] : slots[i];
    }

    memcpy(gSelectedOrderFromParty, slots, sizeof(wholePartySlots));
    ReducePlayerPartyToSelectedMons();
    memcpy(gSelectedOrderFromParty, wholePartySlots, sizeof(wholePartySlots));
    memcpy(sShortPartySlots, wholePartySlots, sizeof(wholePartySlots));
}

// Saves the party and leaves the selected Pokémon in it. After TrySkyBattle it's saved and short already: then the
// selection is what TrySkyBattle left, a new choice from the short party, or empty.
void ReducePlayerPartyForMultiBattle(void)
{
    u8 slots[PARTY_SIZE];

    memcpy(slots, gSelectedOrderFromParty, sizeof(slots));
    if (!IsPlayerPartyShort())
    {
        if (slots[0])
        {
            SavePlayerParty();
            ReducePlayerPartyToSlots(slots);
        }
    }
    else if (!slots[0])
    {
        memcpy(gSelectedOrderFromParty, sShortPartySlots, sizeof(sShortPartySlots));
    }
    else if (memcmp(slots, sShortPartySlots, sizeof(slots)) != 0)
    {
        ReducePlayerPartyToSlots(slots);
    }
}

void ReducePlayerPartyToSelectedMons(void)
{
    assertf(gSelectedOrderFromParty[0] != 0, "Trying to reduce player party but no order was selected")
    {
        return;
    }

    struct Pokemon party[PARTY_SIZE];

    CpuFill32(0, party, sizeof party);

    // copy the selected Pokémon according to the order.
    for (enum PartySlot i = 0; i < PARTY_SIZE; i++)
    {
        if (gSelectedOrderFromParty[i]) // as long as the order keeps going (did the player select 1 mon? 2? 3?), do not stop
        {
            party[i] = gParties[B_TRAINER_PLAYER][gSelectedOrderFromParty[i] - 1]; // index is 0 based, not literal
        }
    }

    CpuFill32(0, gParties[B_TRAINER_PLAYER], sizeof gParties[B_TRAINER_PLAYER]);

    // overwrite with the order copied to.
    for (enum PartySlot i = 0; i < PARTY_SIZE; i++)
    {
        gParties[B_TRAINER_PLAYER][i] = party[i];
    }

    CalculatePlayerPartyCount();
}

void CanHyperTrain(struct ScriptContext *ctx)
{
    u32 stat = ScriptReadByte(ctx);
    u32 partyIndex = ADMG_SCRIPT_VALUE(ctx, ScriptReadHalfword(ctx));

    Script_RequestEffects(SCREFF_V1);

    assertf(stat < NUM_STATS, "invalid stat: %d", stat)
    {
        gSpecialVar_Result = FALSE;
        return;
    }

    CalculatePlayerPartyCount();
    assertf(partyIndex < gPartiesCount[B_TRAINER_PLAYER], "invalid party index: %d", partyIndex)
    {
        gSpecialVar_Result = FALSE;
        return;
    }

    if (!GetMonData(&gParties[B_TRAINER_PLAYER][partyIndex], MON_DATA_HYPER_TRAINED_HP + stat)
     && GetMonData(&gParties[B_TRAINER_PLAYER][partyIndex], MON_DATA_HP_IV + stat) < MAX_PER_STAT_IVS)
    {
        gSpecialVar_Result = TRUE;
    }
    else
    {
        gSpecialVar_Result = FALSE;
    }
}

void HyperTrain(struct ScriptContext *ctx)
{
    u32 stat = ScriptReadByte(ctx);
    u32 partyIndex = ADMG_SCRIPT_VALUE(ctx, ScriptReadHalfword(ctx));

    Script_RequestEffects(SCREFF_V1 | SCREFF_SAVE);

    assertf(stat < NUM_STATS, "invalid stat: %d", stat)
    {
        return;
    }

    CalculatePlayerPartyCount();
    assertf(partyIndex < gPartiesCount[B_TRAINER_PLAYER], "invalid party index: %d", partyIndex)
    {
        return;
    }

    bool32 data = TRUE;
    SetMonData(&gParties[B_TRAINER_PLAYER][partyIndex], MON_DATA_HYPER_TRAINED_HP + stat, &data);
    CalculateMonStats(&gParties[B_TRAINER_PLAYER][partyIndex]);
}

void HasGigantamaxFactor(struct ScriptContext *ctx)
{
    u32 partyIndex = ADMG_SCRIPT_VALUE(ctx, ScriptReadHalfword(ctx));

    Script_RequestEffects(SCREFF_V1);

    if (partyIndex < PARTY_SIZE)
        gSpecialVar_Result = GetMonData(&gParties[B_TRAINER_PLAYER][partyIndex], MON_DATA_GIGANTAMAX_FACTOR);
    else
        gSpecialVar_Result = FALSE;
}

void ToggleGigantamaxFactor(struct ScriptContext *ctx)
{
    u32 partyIndex = ADMG_SCRIPT_VALUE(ctx, ScriptReadHalfword(ctx));

    Script_RequestEffects(SCREFF_V1 | SCREFF_SAVE);

    gSpecialVar_Result = FALSE;

    if (partyIndex < PARTY_SIZE)
    {
        bool32 gigantamaxFactor;

        if (gSpeciesInfo[SanitizeSpeciesId(GetMonData(&gParties[B_TRAINER_PLAYER][partyIndex], MON_DATA_SPECIES))].isMythical)
            return;

        gigantamaxFactor = GetMonData(&gParties[B_TRAINER_PLAYER][partyIndex], MON_DATA_GIGANTAMAX_FACTOR);
        gigantamaxFactor = !gigantamaxFactor;
        SetMonData(&gParties[B_TRAINER_PLAYER][partyIndex], MON_DATA_GIGANTAMAX_FACTOR, &gigantamaxFactor);
        gSpecialVar_Result = TRUE;
    }
}

void CheckTeraType(struct ScriptContext *ctx)
{
    u32 partyIndex = ADMG_SCRIPT_VALUE(ctx, ScriptReadHalfword(ctx));

    Script_RequestEffects(SCREFF_V1);

    gSpecialVar_Result = TYPE_NONE;

    if (partyIndex < PARTY_SIZE)
        gSpecialVar_Result = GetMonData(&gParties[B_TRAINER_PLAYER][partyIndex], MON_DATA_TERA_TYPE);
}

void SetTeraType(struct ScriptContext *ctx)
{
    enum Type type = ScriptReadByte(ctx);
    u32 partyIndex = ADMG_SCRIPT_VALUE(ctx, ScriptReadHalfword(ctx));

    Script_RequestEffects(SCREFF_V1 | SCREFF_SAVE);

    if (IsTypeIdValid(type) && partyIndex < PARTY_SIZE)
        SetMonData(&gParties[B_TRAINER_PLAYER][partyIndex], MON_DATA_TERA_TYPE, &type);
}

/* Creates a Pokemon via script
 * if side/slot are assigned, it will create the mon at the assigned party location
 * if slot == PARTY_SIZE, it will give the mon to first available party or storage slot
 */
u32 ScriptGiveMonParameterized(u8 side, u8 slot, struct PokemonTemplate *monTemplate)
{
    struct Pokemon mon;

    CreateMonFromTemplate(&mon, monTemplate);

    if (side == B_SIDE_PLAYER)
        return GiveScriptedMonToPlayer(&mon, slot);

    assertf(slot < PARTY_SIZE, "invalid slot: %d", slot)
    {
        return MON_CANT_GIVE;
    }
    CopyMon(&gParties[B_TRAINER_OPPONENT_A][slot], &mon, sizeof(struct Pokemon));
    return MON_GIVEN_TO_PARTY;
}

u32 ScriptGiveMon(enum Species species, u8 level, enum Item item)
{
    struct Pokemon mon;
    u32 heldItem;

    CreateRandomMon(&mon, species, level);
    if (item)
    {
        heldItem = item;
        SetMonData(&mon, MON_DATA_HELD_ITEM, &heldItem);
    }

    return GiveScriptedMonToPlayer(&mon, PARTY_SIZE);
}

#define PARSE_FLAG(n, default_) (flags & (1 << (n))) ? ADMG_SCRIPT_VALUE(ctx, ScriptReadHalfword(ctx)) : (default_)

/* Give or create a mon to either player or opponent
 */

void ScrCmd_createmon(struct ScriptContext *ctx)
{
    u32 i;
    u8 side                   = ScriptReadByte(ctx);
    u8 slot                   = ScriptReadByte(ctx);

    struct PokemonTemplate monTemplate = {0};
    monTemplate.species      = ADMG_SCRIPT_VALUE(ctx, ScriptReadHalfword(ctx));
    monTemplate.level        = ADMG_SCRIPT_VALUE(ctx, ScriptReadHalfword(ctx));

    u32 flags                 = ScriptReadWord(ctx);
    monTemplate.heldItem     = PARSE_FLAG(0, ITEM_NONE);
    if (flags & (1 << 1))
    {
        monTemplate.ball = ADMG_SCRIPT_VALUE(ctx, ScriptReadHalfword(ctx));
        monTemplate.doNotUseDefaultBall = TRUE;
    }
    monTemplate.nature       = PARSE_FLAG(2, NATURE_RANDOM);
    if (flags & (1 << 3))
    {
        monTemplate.abilityNum = ADMG_SCRIPT_VALUE(ctx, ScriptReadHalfword(ctx));
        monTemplate.doNotUseDefaultAbility = TRUE;
    }
    monTemplate.gender       = PARSE_FLAG(4, MON_GENDER_RANDOM);

    for (i = 0; i < NUM_STATS; i++)
        monTemplate.evs[i]   = PARSE_FLAG(5 + i, 0);

    for (i = 0; i < NUM_STATS; i++)
        monTemplate.ivs[i]   = PARSE_FLAG(11 + i, USE_RANDOM_IVS);

    for (i = 0; i < MAX_MON_MOVES; i++)
        monTemplate.moves[i] = PARSE_FLAG(17 + i, MOVE_DEFAULT);

    if (flags & (1 << 21))
    {
        monTemplate.isShiny = ADMG_SCRIPT_VALUE(ctx, ScriptReadHalfword(ctx));
        monTemplate.doNotUseDefaultShinyness = TRUE;
    }

    monTemplate.gmaxFactor   = PARSE_FLAG(22, FALSE);
    if (flags & (1 << 23))
    {
        monTemplate.teraType = ADMG_SCRIPT_VALUE(ctx, ScriptReadHalfword(ctx));
        monTemplate.doNotUseDefaultTeraType = TRUE;
    }
    monTemplate.dmaxLevel    = PARSE_FLAG(24, 0);
    monTemplate.isEgg        = PARSE_FLAG(25, FALSE);
    if (side == B_SIDE_PLAYER)
    {
        Script_RequestEffects(SCREFF_V1 | SCREFF_SAVE);
        monTemplate.origin = GIFTMON_ORIGIN;
    }
    else
    {
        Script_RequestEffects(SCREFF_V1);
        monTemplate.origin = STATIC_WILDMON_ORIGIN;
    }

    monTemplate.ignoreTotalEvCheck = flags >> 26;

    gSpecialVar_Result = ScriptGiveMonParameterized(side, slot, &monTemplate);
}

#undef PARSE_FLAG

void Script_GetChosenMonOffensiveEVs(void)
{
    ConvertIntToDecimalStringN(gStringVar1, GetMonData(&gParties[B_TRAINER_PLAYER][gSpecialVar_0x8004], MON_DATA_ATK_EV), STR_CONV_MODE_LEFT_ALIGN, 3);
    ConvertIntToDecimalStringN(gStringVar2, GetMonData(&gParties[B_TRAINER_PLAYER][gSpecialVar_0x8004], MON_DATA_SPATK_EV), STR_CONV_MODE_LEFT_ALIGN, 3);
    ConvertIntToDecimalStringN(gStringVar3, GetMonData(&gParties[B_TRAINER_PLAYER][gSpecialVar_0x8004], MON_DATA_SPEED_EV), STR_CONV_MODE_LEFT_ALIGN, 3);
}

void Script_GetChosenMonDefensiveEVs(void)
{
    ConvertIntToDecimalStringN(gStringVar1, GetMonData(&gParties[B_TRAINER_PLAYER][gSpecialVar_0x8004], MON_DATA_HP_EV), STR_CONV_MODE_LEFT_ALIGN, 3);
    ConvertIntToDecimalStringN(gStringVar2, GetMonData(&gParties[B_TRAINER_PLAYER][gSpecialVar_0x8004], MON_DATA_DEF_EV), STR_CONV_MODE_LEFT_ALIGN, 3);
    ConvertIntToDecimalStringN(gStringVar3, GetMonData(&gParties[B_TRAINER_PLAYER][gSpecialVar_0x8004], MON_DATA_SPDEF_EV), STR_CONV_MODE_LEFT_ALIGN, 3);
}

void Script_GetChosenMonOffensiveIVs(void)
{
    ConvertIntToDecimalStringN(gStringVar1, GetMonData(&gParties[B_TRAINER_PLAYER][gSpecialVar_0x8004], MON_DATA_ATK_IV), STR_CONV_MODE_LEFT_ALIGN, 3);
    ConvertIntToDecimalStringN(gStringVar2, GetMonData(&gParties[B_TRAINER_PLAYER][gSpecialVar_0x8004], MON_DATA_SPATK_IV), STR_CONV_MODE_LEFT_ALIGN, 3);
    ConvertIntToDecimalStringN(gStringVar3, GetMonData(&gParties[B_TRAINER_PLAYER][gSpecialVar_0x8004], MON_DATA_SPEED_IV), STR_CONV_MODE_LEFT_ALIGN, 3);
}

void Script_GetChosenMonDefensiveIVs(void)
{
    ConvertIntToDecimalStringN(gStringVar1, GetMonData(&gParties[B_TRAINER_PLAYER][gSpecialVar_0x8004], MON_DATA_HP_IV), STR_CONV_MODE_LEFT_ALIGN, 3);
    ConvertIntToDecimalStringN(gStringVar2, GetMonData(&gParties[B_TRAINER_PLAYER][gSpecialVar_0x8004], MON_DATA_DEF_IV), STR_CONV_MODE_LEFT_ALIGN, 3);
    ConvertIntToDecimalStringN(gStringVar3, GetMonData(&gParties[B_TRAINER_PLAYER][gSpecialVar_0x8004], MON_DATA_SPDEF_IV), STR_CONV_MODE_LEFT_ALIGN, 3);
}

void Script_SetStatus1(struct ScriptContext *ctx)
{
    u32 status1 = ADMG_SCRIPT_VALUE(ctx, ScriptReadHalfword(ctx));
    u32 slot = ADMG_SCRIPT_VALUE(ctx, ScriptReadHalfword(ctx));

    Script_RequestEffects(SCREFF_V1 | SCREFF_SAVE);

    if (slot >= PARTY_SIZE)
    {
        enum Species species;

        for (slot = 0; slot < PARTY_SIZE; slot++)
        {
            species = GetMonData(&gParties[B_TRAINER_PLAYER][slot], MON_DATA_SPECIES);
            if (species != SPECIES_NONE
             && species != SPECIES_EGG
             && GetMonData(&gParties[B_TRAINER_PLAYER][slot], MON_DATA_HP) != 0)
                SetMonData(&gParties[B_TRAINER_PLAYER][slot], MON_DATA_STATUS, &status1);
        }
    }
    else
    {
        SetMonData(&gParties[B_TRAINER_PLAYER][slot], MON_DATA_STATUS, &status1);
    }
}

void Script_SetKO(struct ScriptContext *ctx)
{
    u32 slot = ADMG_SCRIPT_VALUE(ctx, ScriptReadHalfword(ctx));

    Script_RequestEffects(SCREFF_V1 | SCREFF_SAVE);

    if (slot < PARTY_SIZE)
    {
        u32 hp = 0;
        SetMonData(&gParties[B_TRAINER_PLAYER][slot], MON_DATA_HP, &hp);
    }
}

void Script_GiveRandomBerry(struct ScriptContext *ctx)
{
    enum BerryId loBerry = ScriptReadByte(ctx);
    enum BerryId hiBerry = ScriptReadByte(ctx);

    gSpecialVar_Result = BerryTypeToItemId(RandomUniform(RNG_RANDOM_BERRY, loBerry, hiBerry));
}
