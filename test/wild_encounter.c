#include "global.h"
#include "admg_feature_settings.h"
#include "admg_region.h"
#include "rtc.h"
#include "wild_encounter.h"
#include "constants/layouts.h"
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

TEST("Every wild list is found whatever the fallback time")
{
    enum TimeOfDay fallback = TIME_MORNING;
    u32 untimedOnly = 0;

    PARAMETRIZE { fallback = TIME_MORNING; }
    PARAMETRIZE { fallback = TIME_DAY; }
    PARAMETRIZE { fallback = TIME_EVENING; }
    PARAMETRIZE { fallback = TIME_NIGHT; }

    ASSUME(OW_TIME_OF_DAY_ENCOUNTERS && !OW_TIME_OF_DAY_DISABLE_FALLBACK);
    ADMG_TestSetFeatureSetting(ADMG_SETTING_TIME_ENCOUNTER_FALLBACK, fallback);
    for (u32 i = 0; gWildMonHeaders[i].mapId != MAP_UNDEFINED; i++)
    {
        for (enum WildPokemonArea area = WILD_AREA_LAND; area <= WILD_AREA_HIDDEN; area++)
        {
            const struct WildPokemonInfo *untimed = ListInRom(i, OW_TIME_OF_DAY_FALLBACK, area);
            // A region with its own times doesn't follow the setting
            bool32 hasOwnTimes = ADMG_MapHasTimeEncounters(gWildMonHeaders[i].mapId);
            const struct WildPokemonInfo *chosen = ListInRom(i, hasOwnTimes ? TIME_OF_DAY_DEFAULT : fallback, area);

            if (chosen == NULL && untimed != NULL)
                untimedOnly++;
            for (enum TimeOfDay time = TIME_MORNING; time < TIMES_OF_DAY_COUNT; time++)
            {
                const struct WildPokemonInfo *expected = ListInRom(i, time, area);

                if (expected == NULL)
                    expected = chosen != NULL ? chosen : untimed;
                EXPECT_EQ(GetWildMonInfoAtTime(i, time, area), expected);
            }
        }
    }
    ADMG_TestClearFeatureSettings();
    EXPECT(fallback == OW_TIME_OF_DAY_FALLBACK || untimedOnly > 0);
}

TEST("The Battle Pike and Battle Pyramid find their wild Pokémon whatever the fallback time")
{
    u32 layout = LAYOUT_BATTLE_FRONTIER_BATTLE_PYRAMID_FLOOR;
    enum TimeOfDay time;

    PARAMETRIZE { layout = LAYOUT_BATTLE_FRONTIER_BATTLE_PYRAMID_FLOOR; }
    PARAMETRIZE { layout = LAYOUT_BATTLE_FRONTIER_BATTLE_PIKE_ROOM_WILD_MONS; }

    gMapHeader.mapLayoutId = layout;
    ADMG_TestSetFeatureSetting(ADMG_SETTING_TIME_ENCOUNTER_FALLBACK, TIME_NIGHT);
    time = GetTimeOfDayForEncounters(0, WILD_AREA_LAND);
    ADMG_TestClearFeatureSettings();
    if (layout == LAYOUT_BATTLE_FRONTIER_BATTLE_PYRAMID_FLOOR)
        EXPECT(gBattlePyramidWildMonHeaders[0].encounterTypes[time].landMonsInfo != NULL);
    else
        EXPECT(gBattlePikeWildMonHeaders[0].encounterTypes[time].landMonsInfo != NULL);
}
