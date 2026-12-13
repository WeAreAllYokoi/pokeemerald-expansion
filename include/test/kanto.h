#ifndef GUARD_TEST_KANTO_H
#define GUARD_TEST_KANTO_H

#include "admg_feature_settings.h"
#include "admg_region.h"
#include "admg_state.h"
#include "overworld.h"
#include "regions.h"
#include "test/test.h"

// Point the player's location and gMapHeader at map_ without loading the overworld.
#define TEST_STAND_ON_MAP(map_)                                         \
    do {                                                                \
        MapId _mapId = (map_);                                          \
        gSaveBlock1Ptr->location.mapId = _mapId;                        \
        gSaveBlock1Ptr->location.warpId = -1;                           \
        gSaveBlock1Ptr->location.x = 0;                                 \
        gSaveBlock1Ptr->location.y = 0;                                 \
        gMapHeader = *GetMapHeader(_mapId);                             \
        gSaveBlock1Ptr->mapLayoutId = gMapHeader.mapLayoutId;           \
        gMapHeader.mapLayout = GetMapLayout(gMapHeader.mapLayoutId);    \
    } while (0)

// Reset regional state first so each PARAMETRIZE run starts from a clean Kanto.
#define TEST_INIT_KANTO()                                                           \
    do {                                                                            \
        ADMG_InitRegionalEventData();                                               \
        EXPECT_EQ(ADMG_InitRegionalContent(REGION_KANTO), ADMG_REGION_INITIALIZED); \
    } while (0)

#define TEST_FEATURE_SETTING(setting, value) \
    ADMG_TestSetFeatureSetting((setting), (value))

#endif // GUARD_TEST_KANTO_H
