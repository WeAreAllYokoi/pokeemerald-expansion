#include "global.h"
#include "admg_feature_settings.h"
#include "admg_region.h"
#include "admg_region_menus.h"
#include "admg_retention.h"
#include "admg_state.h"
#include "event_data.h"
#include "pokedex.h"
#include "pokemon.h"
#include "regions.h"
#include "strings.h"
#include "config/overworld.h"
#include "constants/pokedex.h"

bool32 ADMG_MenusShowOtherRegions(void)
{
    return !IS_FRLG && ADMG_GetFeatureSetting(ADMG_SETTING_MENU_REGIONS) != MENU_REGIONS_HOENN;
}

static bool32 HasKantoPokedex(void)
{
    return ADMG_MenusShowOtherRegions() && FlagGet(ADMG_KANTO_FLAG_SYS_POKEDEX_GET);
}

static bool32 HasAddedRegionPokedex(u32 slot)
{
    return ADMG_MenusShowOtherRegions() && gADMG_Regions[slot].pokedexOrder != NULL && gADMG_Regions[slot].pokedexFlag != 0
        && FlagGet(gADMG_Regions[slot].pokedexFlag);
}

static u32 GetFirstAddedRegionWithPokedex(void)
{
    u32 slot;

    for (slot = 0; slot < ADMG_REGION_SLOTS && !HasAddedRegionPokedex(slot); slot++)
        ;
    return slot;
}

NOINLINE ADMG_NATIVE_ENTRY bool32 ADMG_HasPokedex(void)
{
    return FlagGet(FLAG_SYS_POKEDEX_GET) || HasKantoPokedex() || GetFirstAddedRegionWithPokedex() < ADMG_REGION_SLOTS;
}

static u32 CountBadgesFrom(u32 firstFlag)
{
    u32 count = 0;

    for (u32 i = 0; i < NUM_BADGES; i++)
        count += FlagGet(firstFlag + i);
    return count;
}

NOINLINE ADMG_NATIVE_ENTRY u32 ADMG_CountBadges(void)
{
    u32 count = CountBadgesFrom(FLAG_BADGE01_GET);

    if (ADMG_MenusShowOtherRegions())
    {
        count += CountBadgesFrom(ADMG_KANTO_FLAG_BADGE01_GET);
        for (u32 slot = 0; slot < ADMG_REGION_SLOTS; slot++)
        {
            if (gADMG_Regions[slot].badgeFlag != 0)
                count += CountBadgesFrom(gADMG_Regions[slot].badgeFlag);
        }
    }
    return count;
}

static bool32 IsInAddedRegionPokedex(u32 slot, enum NationalDexOrder dexNum)
{
    for (u32 i = 0; i < gADMG_Regions[slot].pokedexCount; i++)
    {
        if (gADMG_Regions[slot].pokedexOrder[i] == dexNum)
            return TRUE;
    }
    return FALSE;
}

bool32 ADMG_IsInRegionalPokedex(enum NationalDexOrder dexNum, bool32 onlyPlayers)
{
    if (dexNum == NATIONAL_DEX_NONE)
        return FALSE;
    // Without any Pokédex, it's Hoenn's, as on the Pokédex screen
    if (NationalToHoennOrder(dexNum) != 0 && (!onlyPlayers || FlagGet(FLAG_SYS_POKEDEX_GET) || !ADMG_HasPokedex()))
        return TRUE;
    if (!ADMG_MenusShowOtherRegions())
        return FALSE;
    if (NationalToKantoOrder(dexNum) != 0 && (!onlyPlayers || HasKantoPokedex()))
        return TRUE;
    for (u32 slot = 0; slot < ADMG_REGION_SLOTS; slot++)
    {
        if ((!onlyPlayers || HasAddedRegionPokedex(slot)) && IsInAddedRegionPokedex(slot, dexNum))
            return TRUE;
    }
    return FALSE;
}

// Count the caught Pokémon that are in this region's Pokédex but not in Hoenn's, Kanto's or an earlier slot's, if the
// player has those
static u32 CountCaughtOnlyInAddedRegionPokedex(u32 slot)
{
    u32 count = 0;

    for (u32 i = 0; i < gADMG_Regions[slot].pokedexCount; i++)
    {
        enum NationalDexOrder dexNum = gADMG_Regions[slot].pokedexOrder[i];
        bool32 isElsewhere = (FlagGet(FLAG_SYS_POKEDEX_GET) && NationalToHoennOrder(dexNum) != 0)
            || (HasKantoPokedex() && NationalToKantoOrder(dexNum) != 0);

        if (!GetSetPokedexFlag(dexNum, FLAG_GET_CAUGHT))
            continue;
        for (u32 other = 0; other < slot && !isElsewhere; other++)
            isElsewhere = HasAddedRegionPokedex(other) && IsInAddedRegionPokedex(other, dexNum);
        if (!isElsewhere)
            count++;
    }
    return count;
}

static u32 CountCaughtOnlyInKantoPokedex(void)
{
    u32 count = 0;

    for (enum KantoDexOrder i = 1; i < KANTO_DEX_COUNT; i++)
    {
        enum NationalDexOrder dexNum = KantoToNationalOrder(i);
        if (NationalToHoennOrder(dexNum) == 0 && GetSetPokedexFlag(dexNum, FLAG_GET_CAUGHT))
            count++;
    }
    return count;
}

NOINLINE ADMG_NATIVE_ENTRY u32 ADMG_CountCaughtForMenus(void)
{
    if (IsNationalPokedexEnabled())
        return GetNationalPokedexCount(FLAG_GET_CAUGHT);

    u32 count = 0;
    u32 slot = GetFirstAddedRegionWithPokedex();

    if (!HasKantoPokedex())
    {
        if (slot == ADMG_REGION_SLOTS || FlagGet(FLAG_SYS_POKEDEX_GET))
            count = GetRegionalPokedexCount(FLAG_GET_CAUGHT);
    }
    else if (!FlagGet(FLAG_SYS_POKEDEX_GET))
    {
        count = GetKantoPokedexCount(FLAG_GET_CAUGHT);
    }
    else
    {
        count = GetHoennPokedexCount(FLAG_GET_CAUGHT) + CountCaughtOnlyInKantoPokedex();
    }
    for (; slot < ADMG_REGION_SLOTS; slot++)
    {
        if (HasAddedRegionPokedex(slot))
            count += CountCaughtOnlyInAddedRegionPokedex(slot);
    }
    return count;
}

const struct ADMG_RegionContent *ADMG_GetShownPokedexRegion(void)
{
    u32 slot = ADMG_GetRegionSlot(GetCurrentRegion());

    if (slot < ADMG_REGION_SLOTS && HasAddedRegionPokedex(slot))
        return &gADMG_Regions[slot];
    slot = GetFirstAddedRegionWithPokedex();
    if (slot < ADMG_REGION_SLOTS && !FlagGet(FLAG_SYS_POKEDEX_GET) && !HasKantoPokedex())
        return &gADMG_Regions[slot];
    return NULL;
}

NOINLINE ADMG_NATIVE_ENTRY bool32 ADMG_ShowsKantoPokedex(void)
{
    if (IS_FRLG)
        return TRUE;
    if (ADMG_GetShownPokedexRegion() != NULL)
        return FALSE;
    return HasKantoPokedex()
        && (!FlagGet(FLAG_SYS_POKEDEX_GET) || GetCurrentRegion() == REGION_KANTO);
}

u32 ADMG_CountInShownPokedex(u8 caseId)
{
    const struct ADMG_RegionContent *region = ADMG_GetShownPokedexRegion();

    if (region != NULL)
    {
        u32 count = 0;

        for (u32 i = 0; i < region->pokedexCount; i++)
            count += GetSetPokedexFlag(region->pokedexOrder[i], caseId) != 0;
        return count;
    }
    return ADMG_ShowsKantoPokedex() ? GetKantoPokedexCount(caseId) : GetHoennPokedexCount(caseId);
}

u32 ADMG_GetShownPokedexSize(void)
{
    const struct ADMG_RegionContent *region = ADMG_GetShownPokedexRegion();

    if (region != NULL)
        return region->pokedexCount;
    return ADMG_ShowsKantoPokedex() ? KANTO_DEX_COUNT : HOENN_DEX_COUNT;
}

u32 ADMG_NationalToAddedRegionOrder(const struct ADMG_RegionContent *region, enum NationalDexOrder nationalNum)
{
    for (u32 i = 0; i < region->pokedexCount; i++)
    {
        if (region->pokedexOrder[i] == nationalNum)
            return i + 1;
    }
    return 0;
}

const u8 *ADMG_GetShownPokedexName(void)
{
    const struct ADMG_RegionContent *region = ADMG_GetShownPokedexRegion();

    if (region != NULL && region->name != NULL)
        return region->name;
    return ADMG_ShowsKantoPokedex() ? gText_Kanto : gText_Hoenn;
}

ADMG_RETAIN_FUNCTION(ADMG_HasPokedex);
ADMG_RETAIN_FUNCTION(ADMG_CountBadges);
ADMG_RETAIN_FUNCTION(ADMG_CountCaughtForMenus);
ADMG_RETAIN_FUNCTION(ADMG_ShowsKantoPokedex);
