#include "global.h"
#include "admg_belongings.h"
#include "admg_feature_policies.h"
#include "admg_feature_settings.h"
#include "admg_region.h"
#include "admg_retention.h"
#include "admg_state.h"
#include "berry.h"
#include "clock.h"
#include "event_data.h"
#include "item.h"
#include "main.h"
#include "mass_outbreak.h"
#include "match_call.h"
#include "new_game.h"
#include "overworld.h"
#include "pokemon_size_record.h"
#include "regions.h"
#include "roamer.h"
#include "script.h"
#include "secret_base.h"
#include "tv.h"
#include "vs_seeker.h"
#include "constants/decorations.h"
#include "constants/items.h"

extern const u8 EventScript_ResetAllMapFlags[];
extern const u8 EventScript_ResetAllMapFlagsFrlg[];

#if !IS_FRLG
// Hoenn's story gives these again, and having some of them early opens a later part of it.
// METEORITE and SS_TICKET aren't here: Kanto's story has them too
static const enum Item sHoennPlotItems[] =
{
    ITEM_LETTER,
    ITEM_DEVON_PARTS,
    ITEM_GO_GOGGLES,
    ITEM_DEVON_SCOPE,
    ITEM_MAGMA_EMBLEM,
    ITEM_BASEMENT_KEY,
    ITEM_STORAGE_KEY,
    ITEM_KEY_TO_ROOM_1,
    ITEM_KEY_TO_ROOM_2,
    ITEM_KEY_TO_ROOM_4,
    ITEM_KEY_TO_ROOM_6,
    ITEM_SCANNER,
};
#endif

bool32 ADMG_IsFrlgContext(void)
{
    return IS_FRLG || (gMapHeader.mapLayout != NULL && gMapHeader.mapLayout->isFrlg);
}

u16 ADMG_ScriptIsFrlgContext(void)
{
    return ADMG_IsFrlgContext();
}
ADMG_RETAIN_FUNCTION(ADMG_ScriptIsFrlgContext);

ADMG_Word ADMG_GetMapRegion(ADMG_Word mapId)
{
    if (!ADMG_IsMapLoadable(mapId))
        return REGION_NONE;
    return GetRegionForSectionId(GetMapHeader(mapId)->regionMapSectionId);
}

ADMG_Word ADMG_GetCurrentRegion(void)
{
    return GetCurrentRegion();
}

bool32 ADMG_IsRegionInitialized(ADMG_Word region)
{
    return region < REGIONS_COUNT && (gADMG_RegionalContext[0] & (1u << region)) != 0;
}

ADMG_Word ADMG_GetRegionSlot(ADMG_Word region)
{
    u32 slot;
    // Hoenn and Kanto keep their progress elsewhere, so a row for either is ignored
    if (region == REGION_NONE || region == REGION_HOENN || region == REGION_KANTO)
        return ADMG_REGION_SLOTS;
    for (slot = 0; slot < ADMG_REGION_SLOTS; slot++)
    {
        if (gADMG_Regions[slot].region == region)
            break;
    }
    return slot;
}

const struct ADMG_RegionContent *ADMG_GetCurrentAddedRegion(void)
{
    u32 slot = ADMG_GetRegionSlot(GetCurrentRegion());
    return slot < ADMG_REGION_SLOTS ? &gADMG_Regions[slot] : NULL;
}

bool32 ADMG_IsInAddedRegion(void)
{
    return ADMG_GetCurrentAddedRegion() != NULL;
}

u32 ADMG_GetLocalBadgeFlag(u32 flag)
{
    const struct ADMG_RegionContent *region = ADMG_GetCurrentAddedRegion();

    if (region == NULL || region->badgeFlag == 0 || flag < FLAG_BADGE01_GET || flag >= FLAG_BADGE01_GET + NUM_BADGES)
        return flag;
    return region->badgeFlag + flag - FLAG_BADGE01_GET;
}

// The first badge of the one region whose badges count, or 0 if every region's do
static u32 GetFirstCountedBadge(void)
{
    switch (ADMG_GetFeatureSetting(ADMG_SETTING_BADGE_REGIONS))
    {
    case BADGE_REGIONS_LOCAL:
        // An added region's maps can have Kanto's kind of layout too
        if (!ADMG_IsInAddedRegion() && ADMG_IsFrlgContext())
            return ADMG_KANTO_FLAG_BADGE01_GET;
        return ADMG_GetLocalBadgeFlag(FLAG_BADGE01_GET);
    case BADGE_REGIONS_HOENN:
        return FLAG_BADGE01_GET;
    default:
        return 0;
    }
}

static u32 CountBadgesFrom(u32 firstBadge)
{
    u32 count = 0;

    for (u32 i = 0; i < NUM_BADGES; i++)
        count += FlagGet(firstBadge + i);
    return count;
}

// Adds up every region's badges. regionCount is how many regions the player has any from, and hasBadge whether one of them
// gave the badge with this index
static u32 CountBadgesOfAllRegions(u32 index, u32 *regionCount, bool32 *hasBadge)
{
    u32 firstBadges[ADMG_REGION_SLOTS + 2] = {FLAG_BADGE01_GET, ADMG_KANTO_FLAG_BADGE01_GET};
    u32 total = 0;

    for (u32 slot = 0; slot < ADMG_REGION_SLOTS; slot++)
        firstBadges[slot + 2] = gADMG_Regions[slot].badgeFlag;

    *regionCount = 0;
    *hasBadge = FALSE;
    for (u32 i = 0; i < ARRAY_COUNT(firstBadges); i++)
    {
        u32 count = firstBadges[i] != 0 ? CountBadgesFrom(firstBadges[i]) : 0;

        if (count == 0)
            continue;
        total += count;
        (*regionCount)++;
        if (FlagGet(firstBadges[i] + index))
            *hasBadge = TRUE;
    }
    return total;
}

ADMG_NATIVE_ENTRY bool32 ADMG_IsBadgeCounted(u32 flag)
{
    u32 index = flag - FLAG_BADGE01_GET;
    u32 firstBadge, total, regionCount;
    bool32 hasBadge;

    if (flag < FLAG_BADGE01_GET || index >= NUM_BADGES)
        return FlagGet(flag);
    firstBadge = GetFirstCountedBadge();
    if (firstBadge != 0)
        return FlagGet(firstBadge + index);

    // A badge won out of order still counts as itself, so the first badge of another region never takes it away
    total = CountBadgesOfAllRegions(index, &regionCount, &hasBadge);
    return hasBadge || (regionCount > 1 && index < total);
}

ADMG_NATIVE_ENTRY u32 ADMG_GetCountedBadges(void)
{
    u32 firstBadge = GetFirstCountedBadge();
    u32 total, regionCount;
    bool32 hasBadge;

    if (firstBadge != 0)
        return CountBadgesFrom(firstBadge);
    total = CountBadgesOfAllRegions(0, &regionCount, &hasBadge);
    return min(total, NUM_BADGES);
}
ADMG_RETAIN_FUNCTION(ADMG_IsBadgeCounted);
ADMG_RETAIN_FUNCTION(ADMG_GetCountedBadges);

u32 ADMG_GetPcOwner(void)
{
    const struct ADMG_RegionContent *region = ADMG_GetCurrentAddedRegion();

    if (region != NULL)
        return region->pcOwner;
    if (ADMG_IsFrlgContext())
        return FlagGet(ADMG_KANTO_FLAG_SYS_PC_LANETTE) ? ADMG_PC_OWNER_BILL : ADMG_PC_OWNER_SOMEONE;
    return FlagGet(FLAG_SYS_PC_LANETTE) ? ADMG_PC_OWNER_LANETTE : ADMG_PC_OWNER_SOMEONE;
}

bool32 ADMG_IsGameClear(void)
{
    const struct ADMG_RegionContent *region = ADMG_GetCurrentAddedRegion();

    if (region != NULL && region->gameClearFlag != 0)
        return FlagGet(region->gameClearFlag);
    return FlagGet(ADMG_IsFrlgContext() ? ADMG_KANTO_FLAG_SYS_GAME_CLEAR : FLAG_SYS_GAME_CLEAR);
}

u16 ADMG_ScriptIsGameClear(void)
{
    return ADMG_IsGameClear();
}

u16 ADMG_ScriptGetPcOwner(void)
{
    return ADMG_GetPcOwner();
}

u32 ADMG_GetRegionSong(enum ADMG_RegionSong song, u32 hoennSong)
{
    const struct ADMG_RegionContent *region = ADMG_GetCurrentAddedRegion();

    if (region == NULL || region->songs == NULL || region->songs[song] == 0)
        return hoennSong;
    return region->songs[song];
}

u32 ADMG_GetRegionLegendarySong(enum Species species, u32 defaultSong)
{
    const struct ADMG_RegionContent *region = ADMG_GetCurrentAddedRegion();
    u32 song = region != NULL && region->getLegendarySong != NULL ? region->getLegendarySong(species) : 0;

    return song != 0 ? song : defaultSong;
}

static bool32 HasEmeraldCredits(void)
{
    return ADMG_IsInAddedRegion() && ADMG_GetFeatureSetting(ADMG_SETTING_REGION_CREDITS) == REGION_CREDITS_EMERALD;
}

const struct ADMG_RegionContent *ADMG_GetRegionWithCredits(void)
{
    const struct ADMG_RegionContent *region = ADMG_GetCurrentAddedRegion();

    return region != NULL && region->creditsPages != NULL && !HasEmeraldCredits() ? region : NULL;
}

u32 ADMG_GetCreditsSong(enum ADMG_RegionSong song, u32 emeraldSong)
{
    return HasEmeraldCredits() ? emeraldSong : ADMG_GetRegionSong(song, emeraldSong);
}

bool32 ADMG_MapHasTimeEncounters(u32 mapId)
{
    u32 slot = ADMG_GetRegionSlot(ADMG_GetMapRegion(mapId));

#if TESTING
    if (ADMG_TestAreRegionTimesIgnored())
        return FALSE;
#endif
    if (slot >= ADMG_REGION_SLOTS || !gADMG_Regions[slot].hasTimeEncounters)
        return FALSE;
    return ADMG_GetFeatureSetting(ADMG_SETTING_REGION_TIME_ENCOUNTERS) != REGION_TIME_ENCOUNTERS_FOLLOW
        || ADMG_GetFeaturePolicy(ADMG_POLICY_TIME_ENCOUNTERS);
}

u16 ADMG_ScriptHasBeatenFirstLeader(void)
{
    const struct ADMG_RegionContent *region = ADMG_GetCurrentAddedRegion();

    return FlagGet(region != NULL && region->badgeFlag != 0 ? region->badgeFlag : FLAG_DEFEATED_RUSTBORO_GYM);
}

u8 *ADMG_GetRegionRivalName(void)
{
    u32 slot = ADMG_GetRegionSlot(GetCurrentRegion());
    return slot < ADMG_REGION_SLOTS ? gADMG_RegionStates[slot].rivalName : NULL;
}

// Hoenn's reset is a new game's own, and so is Kanto's in an FRLG build
static bool32 CanInitRegionalContent(ADMG_Word region)
{
    return (region == REGION_KANTO || ADMG_GetRegionSlot(region) < ADMG_REGION_SLOTS)
        && !IS_FRLG && gSaveBlock1Ptr != NULL && gMain.callback2 != CB2_NewGame;
}

ADMG_Word ADMG_InitRegionalContent(ADMG_Word region)
{
    if (!CanInitRegionalContent(region))
        return ADMG_REGION_INIT_REFUSED;
    if (ADMG_IsRegionInitialized(region))
        return ADMG_REGION_ALREADY_INITIALIZED;
    if (region == REGION_KANTO)
        RunScriptImmediately(EventScript_ResetAllMapFlagsFrlg);
    else if (gADMG_Regions[ADMG_GetRegionSlot(region)].resetScript != NULL)
        RunScriptImmediately(gADMG_Regions[ADMG_GetRegionSlot(region)].resetScript);
    // Hoenn's clock scene starts the clock. A player who begins in an added region never sees it, and the game's daily
    // events would never happen
    if (region != REGION_KANTO && !FlagGet(FLAG_SYS_CLOCK_SET))
        InitTimeBasedEvents();
    gADMG_RegionalContext[0] |= 1u << region;
    return ADMG_REGION_INITIALIZED;
}

#if !IS_FRLG
static void TakePlotItems(const enum Item *items, u32 itemsCount)
{
    for (u32 i = 0; i < itemsCount; i++)
    {
        enum Item item = items[i];

        u32 count = CountTotalItemQuantityInBag(item);

        if (count != 0)
            RemoveBagItem(item, count);
        for (u32 slot = 0; slot < PC_ITEMS_COUNT; slot++)
        {
            if (gSaveBlock1Ptr->pcItems[slot].itemId == item)
                gSaveBlock1Ptr->pcItems[slot] = (struct ItemSlot){0};
        }
    }
    CompactPCItems();
}

static bool32 IsAnyAddedRegionInitialized(void)
{
    for (u32 slot = 0; slot < ADMG_REGION_SLOTS; slot++)
    {
        if (gADMG_Regions[slot].region != REGION_NONE && ADMG_IsRegionInitialized(gADMG_Regions[slot].region))
            return TRUE;
    }
    return FALSE;
}

static bool32 IsAddedRegionBerryTree(u32 tree)
{
    for (u32 slot = 0; slot < ADMG_REGION_SLOTS; slot++)
    {
        if (tree - gADMG_Regions[slot].firstBerryTree < gADMG_Regions[slot].berryTreesCount)
            return TRUE;
    }
    return FALSE;
}

static ADMG_Word RestartHoenn(void)
{
    // An added region's story may have given the PokéNav, and wouldn't give it again
    bool32 keepsPokenav = FlagGet(FLAG_SYS_POKENAV_GET) && IsAnyAddedRegionInitialized();

    // 1 is a contest going on. It stays at 2 after one, until the player goes outside
    if (!ADMG_CanChangeBelongings() || VarGet(VAR_CONTEST_HALL_STATE) == 1)
        return ADMG_REGION_INIT_REFUSED;

    ADMG_ClearHoennProgress();
    if (keepsPokenav)
        FlagSet(FLAG_SYS_POKENAV_GET);
    InitSeedotSizeRecord();
    TakePlotItems(sHoennPlotItems, ARRAY_COUNT(sHoennPlotItems));
#if FREE_MATCH_CALL == FALSE
    // The step counter stays, because it's also the VS Seeker's charge, which Kanto uses
    memset(gSaveBlock1Ptr->trainerRematches, 0, sizeof(gSaveBlock1Ptr->trainerRematches));
#endif
    for (u32 i = 0; i < ROAMER_COUNT; i++)
        SetRoamerInactive(i);
    ClearPlayersSecretBase();
    // The decorations themselves are in the player's PC, which marks the ones placed
    memset(gSaveBlock1Ptr->playerRoomDecorations, DECOR_NONE, sizeof(gSaveBlock1Ptr->playerRoomDecorations));
    memset(gSaveBlock1Ptr->playerRoomDecorationPositions, 0, sizeof(gSaveBlock1Ptr->playerRoomDecorationPositions));
    ClearTVShowData();
    ResetGabbyAndTy();
    ZeroMassOutbreak();
    InitMatchCallCounters();
    for (u32 i = 0; i < BERRY_TREES_COUNT; i++)
    {
        if (!IsAddedRegionBerryTree(i))
            RemoveBerryTree(i);
    }
    // This plants the new game's berries too
    RunScriptImmediately(EventScript_ResetAllMapFlags);
    return ADMG_REGION_INITIALIZED;
}

static ADMG_Word RestartAddedRegion(ADMG_Word region)
{
    u32 slot = ADMG_GetRegionSlot(region);

    if (!ADMG_CanChangeBelongings())
        return ADMG_REGION_INIT_REFUSED;
    ADMG_ClearRegionProgress(slot);
    TakePlotItems(gADMG_Regions[slot].plotItems, gADMG_Regions[slot].plotItemsCount);
    gADMG_RegionalContext[0] &= ~(1u << region);
    return ADMG_InitRegionalContent(region);
}
#endif

ADMG_Word ADMG_RestartRegionalContent(ADMG_Word region)
{
#if !IS_FRLG
    if (region == REGION_HOENN)
        return RestartHoenn();
#endif
    if (!CanInitRegionalContent(region))
        return ADMG_REGION_INIT_REFUSED;
#if !IS_FRLG
    if (region != REGION_KANTO)
        return RestartAddedRegion(region);
#endif
    // First: it cancels a VS Seeker scan and forgets a rematch battle's trainer, which would write to the new Kanto
    ADMG_InitializeNativeRematchGameState();
    ADMG_ClearKantoProgress();
    gADMG_RegionalContext[0] &= ~(1u << region);
    return ADMG_InitRegionalContent(region);
}
