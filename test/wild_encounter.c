#include "global.h"
#include "rtc.h"
#include "wild_encounter.h"
#include "constants/rtc.h"
#include "test/test.h"

static const struct WildPokemonInfo *ListInRom(u32 headerId, enum TimeOfDay timeOfDay, enum WildPokemonArea area)
{
    const struct WildEncounterTypes *types = &gWildMonHeaders[headerId].encounterTypes[timeOfDay];

    switch (area)
    {
    case WILD_AREA_LAND:    return types->landMonsInfo;
    case WILD_AREA_WATER:   return types->waterMonsInfo;
    case WILD_AREA_ROCKS:   return types->rockSmashMonsInfo;
    case WILD_AREA_FISHING: return types->fishingMonsInfo;
    default:                return types->hiddenMonsInfo;
    }
}

TEST("A wild list for the time of day is used at that time, and other areas keep the fallback's")
{
    u32 timed = 0;

    ASSUME(OW_TIME_OF_DAY_ENCOUNTERS && !OW_TIME_OF_DAY_DISABLE_FALLBACK);
    for (u32 i = 0; gWildMonHeaders[i].mapId != MAP_UNDEFINED; i++)
    {
        for (enum WildPokemonArea area = WILD_AREA_LAND; area <= WILD_AREA_HIDDEN; area++)
        {
            for (enum TimeOfDay time = TIME_MORNING; time < TIMES_OF_DAY_COUNT; time++)
            {
                const struct WildPokemonInfo *own = ListInRom(i, time, area);
                if (own != NULL && time != OW_TIME_OF_DAY_FALLBACK)
                    timed++;
                EXPECT_EQ(GetWildMonInfoAtTime(i, time, area), own != NULL ? own : ListInRom(i, OW_TIME_OF_DAY_FALLBACK, area));
            }
        }
    }
    ASSUME(timed > 0);
}

TEST("GetWildMonInfoAtTime gives the wild list an encounter at that hour uses")
{
    struct Time offset = gSaveBlock2Ptr->localTimeOffset;
    u32 hour;

    PARAMETRIZE { hour = 7; }
    PARAMETRIZE { hour = 12; }
    PARAMETRIZE { hour = 19; }
    PARAMETRIZE { hour = 23; }

    ASSUME(OW_TIME_OF_DAY_ENCOUNTERS && !OW_TIME_OF_DAY_DISABLE_FALLBACK);
    RtcInitLocalTimeOffset(hour, 30);
    enum TimeOfDay time = GetTimeOfDayForDex();
    for (u32 i = 0; gWildMonHeaders[i].mapId != MAP_UNDEFINED; i++)
    {
        for (enum WildPokemonArea area = WILD_AREA_LAND; area <= WILD_AREA_HIDDEN; area++)
            EXPECT_EQ(ADMG_GetEffectiveEncounterInfo(i, area), GetWildMonInfoAtTime(i, time, area));
    }
    gSaveBlock2Ptr->localTimeOffset = offset;
}
