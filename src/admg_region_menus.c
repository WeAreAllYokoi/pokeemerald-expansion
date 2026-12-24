#include "global.h"
#include "admg_feature_settings.h"
#include "admg_region_menus.h"
#include "admg_retention.h"
#include "admg_state.h"
#include "event_data.h"
#include "pokedex.h"
#include "pokemon.h"
#include "regions.h"
#include "config/overworld.h"
#include "constants/pokedex.h"

static bool32 MenusShowKanto(void)
{
    return !IS_FRLG && ADMG_GetFeatureSetting(ADMG_SETTING_MENU_REGIONS) != MENU_REGIONS_HOENN;
}

static bool32 HasKantoPokedex(void)
{
    return MenusShowKanto() && FlagGet(ADMG_KANTO_FLAG_SYS_POKEDEX_GET);
}

NOINLINE ADMG_NATIVE_ENTRY bool32 ADMG_HasPokedex(void)
{
    return FlagGet(FLAG_SYS_POKEDEX_GET) || HasKantoPokedex();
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

    if (MenusShowKanto())
        count += CountBadgesFrom(ADMG_KANTO_FLAG_BADGE01_GET);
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
    if (!HasKantoPokedex())
        return GetRegionalPokedexCount(FLAG_GET_CAUGHT);
    if (!FlagGet(FLAG_SYS_POKEDEX_GET))
        return GetKantoPokedexCount(FLAG_GET_CAUGHT);
    return GetHoennPokedexCount(FLAG_GET_CAUGHT) + CountCaughtOnlyInKantoPokedex();
}

NOINLINE ADMG_NATIVE_ENTRY bool32 ADMG_ShowsKantoPokedex(void)
{
    if (IS_FRLG)
        return TRUE;
    return HasKantoPokedex()
        && !IsNationalPokedexEnabled()
        && (!FlagGet(FLAG_SYS_POKEDEX_GET) || GetCurrentRegion() == REGION_KANTO);
}

u32 ADMG_CountInShownPokedex(u8 caseId)
{
    return ADMG_ShowsKantoPokedex() ? GetKantoPokedexCount(caseId) : GetHoennPokedexCount(caseId);
}

ADMG_RETAIN_FUNCTION(ADMG_HasPokedex);
ADMG_RETAIN_FUNCTION(ADMG_CountBadges);
ADMG_RETAIN_FUNCTION(ADMG_CountCaughtForMenus);
ADMG_RETAIN_FUNCTION(ADMG_ShowsKantoPokedex);
