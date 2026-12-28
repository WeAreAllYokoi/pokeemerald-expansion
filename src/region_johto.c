#include "global.h"
#include "admg_feature_settings.h"
#include "admg_region.h"
#include "berry.h"
#include "easy_chat.h"
#include "event_data.h"
#include "field_move.h"
#include "item.h"
#include "mail.h"
#include "main.h"
#include "overworld.h"
#include "party_menu.h"
#include "pokedex.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "random.h"
#include "region_johto.h"
#include "regions.h"
#include "roamer.h"
#include "rtc.h"
#include "script.h"
#include "script_pokemon_util.h"
#include "string_util.h"
#include "voltorb_flip.h"
#include "constants/berry.h"
#include "constants/daycare.h"
#include "constants/easy_chat.h"
#include "constants/items.h"
#include "constants/map_groups.h"
#include "constants/songs.h"
#include "constants/moves.h"

// For scripts, which call these with callnative
void InitJohto(void)
{
    ADMG_InitRegionalContent(REGION_JOHTO);
}

void RestartJohto(void)
{
    ADMG_RestartRegionalContent(REGION_JOHTO);
}

static const u8 sBerryTrees[][2] =
{
    {BERRY_TREE_ROUTE_29_ORAN,      BERRY_ID_ORAN},
    {BERRY_TREE_ROUTE_30_ORAN_1,    BERRY_ID_ORAN},
    {BERRY_TREE_ROUTE_30_ORAN_2,    BERRY_ID_ORAN},
    {BERRY_TREE_ROUTE_31_CHERI,     BERRY_ID_CHERI},
    {BERRY_TREE_VIOLET_CITY_CHERI,  BERRY_ID_CHERI},
    {BERRY_TREE_ROUTE_33_PECHA,     BERRY_ID_PECHA},
    {BERRY_TREE_AZALEA_TOWN_PECHA,  BERRY_ID_PECHA},
    {BERRY_TREE_ROUTE_35_PERSIM,    BERRY_ID_PERSIM},
    {BERRY_TREE_ROUTE_36_PERSIM,    BERRY_ID_PERSIM},
    {BERRY_TREE_ROUTE_37_CHESTO,    BERRY_ID_CHESTO},
    {BERRY_TREE_ROUTE_46_LUM,       BERRY_ID_LUM},
    {BERRY_TREE_ROUTE_38_RAWST,     BERRY_ID_RAWST},
    {BERRY_TREE_ROUTE_39_RAWST,     BERRY_ID_RAWST},
    {BERRY_TREE_ROUTE_47_SITRUS,    BERRY_ID_SITRUS},
    {BERRY_TREE_ROUTE_42_CHESTO,    BERRY_ID_CHESTO},
    {BERRY_TREE_ROUTE_43_LEPPA_1,   BERRY_ID_LEPPA},
    {BERRY_TREE_ROUTE_43_LEPPA_2,   BERRY_ID_LEPPA},
    {BERRY_TREE_ROUTE_44_ASPEAR,    BERRY_ID_ASPEAR},
    {BERRY_TREE_ROUTE_45_ASPEAR,    BERRY_ID_ASPEAR},
    {BERRY_TREE_ROUTE_26_SITRUS,    BERRY_ID_SITRUS},
};

// Johto's bushes bear Berries again every day
static void UpdateBerryTrees(void)
{
    u16 today;

    // Not VAR_DAYS, which the daily update never sets back. A clock set back would stop the Berries until it caught up
    RtcCalcLocalTime();
    today = gLocalTime.days + 1; // 0 is before the player's first day in Johto

    if (VarGet(VAR_JOHTO_BERRIES_DAY) == today)
        return;
    VarSet(VAR_JOHTO_BERRIES_DAY, today);
    for (u32 i = 0; i < ARRAY_COUNT(sBerryTrees); i++)
        PlantBerryTree(sBerryTrees[i][0], sBerryTrees[i][1], BERRY_STAGE_BERRIES, FALSE);
}

// Some of the Pokémon that stand around in Johto are only there by day, or only at night
static void UpdateTimeOfDayPokemon(void)
{
    bool32 isNight = GenConfigTimeOfDay(GetTimeOfDay()) == TIME_NIGHT;

    FlagSet(isNight ? FLAG_HIDE_JOHTO_DAY_POKEMON : FLAG_HIDE_JOHTO_NIGHT_POKEMON);
    FlagClear(isNight ? FLAG_HIDE_JOHTO_NIGHT_POKEMON : FLAG_HIDE_JOHTO_DAY_POKEMON);
}

// For the outdoor maps' transition scripts, with callnative
void UpdateJohtoOutdoors(void)
{
    UpdateTimeOfDayPokemon();
    UpdateBerryTrees();
}

void ShowUnionCaveLaprasOnFriday(void)
{
    RtcCalcLocalTime();
    if (GetDayOfWeek() == WEEKDAY_FRI)
        FlagClear(FLAG_HIDE_UNION_CAVE_LAPRAS);
}

// Kenya's mail, from Heart & Soul
static const u16 sKenyaMailWords[MAIL_WORDS_COUNT] =
{
    EC_WORD_YUP, EC_WORD_MAIL, EC_WORD_TIME, EC_WORD_TAKE, EC_WORD_THIS, EC_WORD_POKEMON, EC_WORD_DON_T, EC_WORD_LOSE, EC_WORD_IT
};

static const struct
{
    enum Species species;
    enum Item item;
    u32 otId;
    const u8 *nickname;
    const u8 *otName;
} sJohtoGiftMons[] =
{
    [JOHTO_GIFT_KENYA] = {SPECIES_SPEAROW, ITEM_RETRO_MAIL, 61225, COMPOUND_STRING("KENYA"), COMPOUND_STRING("RUDY")},
    [JOHTO_GIFT_SHUCKIE] = {SPECIES_SHUCKLE, ITEM_BERRY_JUICE, 4336, COMPOUND_STRING("SHUCKIE"), COMPOUND_STRING("KIRK")},
    [JOHTO_GIFT_EEVEE] = {SPECIES_EEVEE, ITEM_NONE, 5231, NULL, COMPOUND_STRING("BILL")},
};

#define JOHTO_GIFT_LEVEL 20

// Gives the player the Pokémon in VAR_0x8004, which is someone else's, and sets VAR_RESULT
void GiveJohtoGiftMon(void)
{
    u32 gift = gSpecialVar_0x8004, slot = CalculatePlayerPartyCount(), item, dexNum;
    struct Pokemon *mon;

    gSpecialVar_Result = MON_CANT_GIVE;
    if (gift >= ARRAY_COUNT(sJohtoGiftMons) || sJohtoGiftMons[gift].species == SPECIES_NONE || slot >= PARTY_SIZE)
        return;
    mon = &gParties[B_TRAINER_PLAYER][slot];
    ZeroMonData(mon);
    CreateBoxMon(&mon->box, sJohtoGiftMons[gift].species, JOHTO_GIFT_LEVEL, Random32(), OTID_STRUCT_PRESET(sJohtoGiftMons[gift].otId));
    SetBoxMonIVs(&mon->box, USE_RANDOM_IVS);
    GiveBoxMonInitialMoveset(&mon->box);
    if (sJohtoGiftMons[gift].nickname != NULL)
        SetMonData(mon, MON_DATA_NICKNAME, sJohtoGiftMons[gift].nickname);
    SetMonData(mon, MON_DATA_OT_NAME, sJohtoGiftMons[gift].otName);
    item = sJohtoGiftMons[gift].item;
    if (ItemIsMail(item))
    {
        u32 mailId = GiveMailToMonByItemId(mon, item);
        if (mailId < MAIL_COUNT)
        {
            struct Mail *mail = &gSaveBlock1Ptr->mail[mailId];
            memcpy(mail->words, sKenyaMailWords, sizeof(sKenyaMailWords));
            StringCopy(mail->playerName, sJohtoGiftMons[gift].otName);
            for (u32 i = 0; i < TRAINER_ID_LENGTH; i++)
                mail->trainerId[i] = sJohtoGiftMons[gift].otId >> (8 * i);
        }
    }
    else
    {
        SetMonData(mon, MON_DATA_HELD_ITEM, &item);
    }
    CalculateMonStats(mon);
    CalculatePlayerPartyCount();
    dexNum = SpeciesToNationalPokedexNum(sJohtoGiftMons[gift].species);
    HandleSetPokedexFlag(dexNum, FLAG_SET_SEEN, GetMonData(mon, MON_DATA_PERSONALITY));
    HandleSetPokedexFlag(dexNum, FLAG_SET_CAUGHT, GetMonData(mon, MON_DATA_PERSONALITY));
    gSpecialVar_Result = MON_GIVEN_TO_PARTY;
}

// The Day Care's odd Egg, of the species in VAR_0x8004: it hatches soon, knows Dizzy Punch and is often shiny
#define ODD_EGG_CYCLES 2
#define ODD_EGG_SHINY_PERCENT 14

void GiveOddEgg(void)
{
    u32 slot = CalculatePlayerPartyCount(), isEgg = TRUE, isShiny = RandomPercentage(RNG_NONE, ODD_EGG_SHINY_PERCENT), cycles;
    struct Pokemon *mon;

    gSpecialVar_Result = MON_CANT_GIVE;
    if (slot >= PARTY_SIZE)
        return;
    mon = &gParties[B_TRAINER_PLAYER][slot];
    ZeroMonData(mon);
    CreateBoxMon(&mon->box, gSpecialVar_0x8004, EGG_HATCH_LEVEL, Random32(), OTID_STRUCT_PLAYER_ID);
    SetBoxMonIVs(&mon->box, USE_RANDOM_IVS);
    GiveBoxMonInitialMoveset(&mon->box);
    SetMonData(mon, MON_DATA_IS_SHINY, &isShiny);
    SetMonData(mon, MON_DATA_IS_EGG, &isEgg);
    cycles = min(gSpeciesInfo[gSpecialVar_0x8004].eggCycles, ODD_EGG_CYCLES);
    SetMonData(mon, MON_DATA_FRIENDSHIP, &cycles);
    SetMonMoveSlot(mon, MOVE_DIZZY_PUNCH, 1);
    CalculateMonStats(mon);
    CalculatePlayerPartyCount();
    gSpecialVar_Result = MON_GIVEN_TO_PARTY;
}

// For the Bug-Catching Contest, after SavePlayerParty. Changes nothing if the first Pokémon can't battle
void KeepOnlyFirstPartyMon(void)
{
    gSpecialVar_Result = MON_CANT_GIVE;
    if (GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HP) == 0
     || GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES_OR_EGG) == SPECIES_EGG)
        return;
    for (u32 i = 1; i < PARTY_SIZE; i++)
        ZeroMonData(&gParties[B_TRAINER_PLAYER][i]);
    CalculatePlayerPartyCount();
    gSpecialVar_Result = MON_GIVEN_TO_PARTY;
}

void HaircutOlderBrother(void)
{
    AdjustFriendship(&gParties[B_TRAINER_PLAYER][gSpecialVar_0x8004], FRIENDSHIP_EVENT_HAIRCUT_OLDER);
}

void HaircutYoungerBrother(void)
{
    AdjustFriendship(&gParties[B_TRAINER_PLAYER][gSpecialVar_0x8004], FRIENDSHIP_EVENT_HAIRCUT_YOUNGER);
}

void GivePartyNationalRibbon(void)
{
    u32 ribbon = TRUE;

    IncrementGameStat(GAME_STAT_RECEIVED_RIBBONS);
    FlagSet(FLAG_SYS_RIBBON_GET);
    for (u32 i = 0; i < CalculatePlayerPartyCount(); i++)
        SetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_NATIONAL_RIBBON, &ribbon);
}

void PlayVoltorbFlip(void)
{
    gMain.savedCallback = CB2_ReturnToField;
    SetMainCallback2(CB2_ShowVoltorbFlip);
    LockPlayerFieldControls();
}

// Suicune is met on its own, in places the story sets
void ReleaseJohtoBeasts(void)
{
    ADMG_RemoveRegionRoamers(REGION_JOHTO);
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_RAIKOU), FLAG_SET_SEEN);
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_ENTEI), FLAG_SET_SEEN);
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_SUICUNE), FLAG_SET_SEEN);
    ADMG_AddRegionRoamer(REGION_JOHTO, SPECIES_RAIKOU, 40);
    ADMG_AddRegionRoamer(REGION_JOHTO, SPECIES_ENTEI, 40);
}

// The fisherman at the Lake of Rage takes the Pokémon in VAR_0x8004 if it's a Magikarp
void GiveAwayMagikarp(void)
{
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][gSpecialVar_0x8004];

    gSpecialVar_Result = FALSE;
    if (gSpecialVar_0x8004 >= PARTY_SIZE || GetMonData(mon, MON_DATA_SPECIES_OR_EGG) != SPECIES_MAGIKARP)
        return;
    gSpecialVar_Result = GetMonData(mon, MON_DATA_LEVEL) == MAX_LEVEL ? MAGIKARP_LEVEL_100 : MAGIKARP_SMALL;
    ZeroMonData(mon);
    CompactPartySlots();
    CalculatePlayerPartyCount();
}

// Where a Pokémon someone lent the player is in the party, or PARTY_SIZE without it or with nothing else there
static u32 FindJohtoGiftMon(u32 gift)
{
    u32 count = CalculatePlayerPartyCount();

    for (u32 i = 0; i < count && count > 1; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];

        if (GetMonData(mon, MON_DATA_SPECIES_OR_EGG) == sJohtoGiftMons[gift].species
         && (u16)GetMonData(mon, MON_DATA_OT_ID) == sJohtoGiftMons[gift].otId)
            return i;
    }
    return PARTY_SIZE;
}

static void TakePartyMon(u32 slot)
{
    ZeroMonData(&gParties[B_TRAINER_PLAYER][slot]);
    CompactPartySlots();
    CalculatePlayerPartyCount();
}

// Gives Kirk his Shuckle back, unless it's happier with the player
void ReturnShuckie(void)
{
    u32 slot = FindJohtoGiftMon(JOHTO_GIFT_SHUCKIE);

    if (slot == PARTY_SIZE)
    {
        gSpecialVar_Result = SHUCKIE_NOT_HERE;
    }
    else if (GetMonData(&gParties[B_TRAINER_PLAYER][slot], MON_DATA_FRIENDSHIP) > 200)
    {
        gSpecialVar_Result = SHUCKIE_IS_HAPPY;
    }
    else
    {
        TakePartyMon(slot);
        gSpecialVar_Result = SHUCKIE_RETURNED;
    }
}

// Hands over Rudy's Spearow and its mail. VAR_RESULT is FALSE without either
void DeliverKenya(void)
{
    u32 slot = FindJohtoGiftMon(JOHTO_GIFT_KENYA);

    gSpecialVar_Result = FALSE;
    if (slot == PARTY_SIZE || !ItemIsMail(GetMonData(&gParties[B_TRAINER_PLAYER][slot], MON_DATA_HELD_ITEM)))
        return;
    TakeMailFromMon(&gParties[B_TRAINER_PLAYER][slot]);
    TakePartyMon(slot);
    gSpecialVar_Result = TRUE;
}

// Whether a healthy Celebi leads the party
u16 IsCelebiLeading(void)
{
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][0];

    return GetMonData(mon, MON_DATA_SPECIES_OR_EGG) == SPECIES_CELEBI && GetMonData(mon, MON_DATA_HP) == GetMonData(mon, MON_DATA_MAX_HP);
}

u32 GetJohtoLegendarySong(enum Species species)
{
    switch (species)
    {
    case SPECIES_HO_OH:
        return MUS_HG_VS_HO_OH;
    case SPECIES_LUGIA:
        return MUS_HG_VS_LUGIA;
    case SPECIES_CELEBI:
        return MUS_VS_MEW;
    default:
        return 0;
    }
}

// Team Rocket's song, while they hold the Radio Tower
u32 GetJohtoStorySong(u32 mapId)
{
    if (VarGet(VAR_MAHOGANY_TOWN_STATE) != 16)
        return 0;
    switch (mapId)
    {
    case MAP_GOLDENROD_CITY_HNS:
    case MAP_GOLDENROD_CITY_RADIO_TOWER_1F_HNS:
    case MAP_GOLDENROD_CITY_RADIO_TOWER_2F_HNS:
    case MAP_GOLDENROD_CITY_RADIO_TOWER_3F_HNS:
    case MAP_GOLDENROD_CITY_RADIO_TOWER_4F_HNS:
    case MAP_GOLDENROD_CITY_RADIO_TOWER_5F_HNS:
    case MAP_GOLDENROD_CITY_UNDERGROUND_ENTRANCE_HNS:
    case MAP_GOLDENROD_CITY_UNDERGROUND_TUNNEL_HNS:
        return MUS_HG_ROCKET_TAKEOVER;
    default:
        return 0;
    }
}

bool32 IsRadioInRange(void)
{
    return GetCurrentRegion() == REGION_JOHTO || ADMG_GetFeatureSetting(ADMG_SETTING_RADIO_REGIONS) == RADIO_REGIONS_ALL;
}

bool32 AreHeadbuttTreesHere(void)
{
    return GetCurrentRegion() == REGION_JOHTO || ADMG_GetFeatureSetting(ADMG_SETTING_HEADBUTT_TREES) == HEADBUTT_TREES_ALL;
}

bool32 HasSafariFeederBonus(void)
{
    switch (ADMG_GetFeatureSetting(ADMG_SETTING_SAFARI_FEEDER_BONUS))
    {
    case SAFARI_FEEDER_BONUS_ALL:  return TRUE;
    case SAFARI_FEEDER_BONUS_NONE: return FALSE;
    default:                       return GetCurrentRegion() == REGION_JOHTO;
    }
}

u16 HasWhirlpoolBadge(void)
{
    return HasBadgeForRegionHm(6, 6); // The seventh badge
}

// The first Pokémon in the party that knows Headbutt, or PARTY_SIZE if there is none or the player has yet to learn in
// Johto how it's done there
u16 GetHeadbuttUser(void)
{
    if (GetCurrentRegion() == REGION_JOHTO && !FlagGet(FLAG_JOHTO_LEARNED_HEADBUTT))
        return PARTY_SIZE;
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];

        if (GetMonData(mon, MON_DATA_SPECIES) != SPECIES_NONE && !GetMonData(mon, MON_DATA_IS_EGG) && MonKnowsMove(mon, MOVE_HEADBUTT))
            return i;
    }
    return PARTY_SIZE;
}
