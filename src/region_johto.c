#include "global.h"
#include "admg_region.h"
#include "berry.h"
#include "event_data.h"
#include "rtc.h"
#include "constants/berry.h"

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
    {BERRY_TREE_ROUTE_29_ORAN,     BERRY_ID_ORAN},
    {BERRY_TREE_ROUTE_30_ORAN_1,   BERRY_ID_ORAN},
    {BERRY_TREE_ROUTE_30_ORAN_2,   BERRY_ID_ORAN},
    {BERRY_TREE_ROUTE_31_CHERI,    BERRY_ID_CHERI},
    {BERRY_TREE_VIOLET_CITY_CHERI, BERRY_ID_CHERI},
    {BERRY_TREE_ROUTE_33_PECHA,    BERRY_ID_PECHA},
    {BERRY_TREE_AZALEA_TOWN_PECHA, BERRY_ID_PECHA},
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

// Some of the Pokémon that stand around in Johto are only there by day, or only at night, like the wild ones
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
