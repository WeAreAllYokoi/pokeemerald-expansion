#include "global.h"
#include "admg_registry.h"
#include "admg_state.h"
#include "event_object_movement.h"
#include "field_control_avatar.h"
#include "field_player_avatar.h"
#include "fieldmap.h"
#include "load_save.h"
#include "overworld.h"
#include "script.h"
#include "test/test.h"
#include "constants/layouts.h"
#include "constants/maps.h"
#include "constants/script_commands.h"

TEST("Script warps can leave out the coordinates")
{
    // setdynamicwarp MAP_OLDALE_TOWN, 3
    static const u8 sScript[] =
    {
        SCR_OP_SETDYNAMICWARP,
        MAP_OLDALE_TOWN & 0xFF, (MAP_OLDALE_TOWN >> 8) & 0xFF, 0, 0,
        3,
        0xFF, 0xFF,
        0xFF, 0xFF,
        SCR_OP_END,
    };

    RunScriptImmediately(sScript);

    EXPECT_EQ(gSaveBlock1Ptr->dynamicWarp.mapId, MAP_OLDALE_TOWN);
    EXPECT_EQ(gSaveBlock1Ptr->dynamicWarp.warpId, 3);
    EXPECT_EQ(gSaveBlock1Ptr->dynamicWarp.x, -1);
    EXPECT_EQ(gSaveBlock1Ptr->dynamicWarp.y, -1);
}

TEST("Script warps reach every tile of a map longer than 128 tiles")
{
    // setdynamicwarp MAP_ROUTE119, 255, 20, 135
    // setescapewarp MAP_ROUTE123, 255, 135, 10
    static const u8 sScript[] =
    {
        SCR_OP_SETDYNAMICWARP,
        MAP_ROUTE119 & 0xFF, (MAP_ROUTE119 >> 8) & 0xFF, 0, 0,
        0xFF,
        20, 0,
        135, 0,
        SCR_OP_SETESCAPEWARP,
        MAP_ROUTE123 & 0xFF, (MAP_ROUTE123 >> 8) & 0xFF, 0, 0,
        0xFF,
        135, 0,
        10, 0,
        SCR_OP_END,
    };

    RunScriptImmediately(sScript);

    EXPECT_EQ(gSaveBlock1Ptr->dynamicWarp.mapId, MAP_ROUTE119);
    EXPECT_EQ(gSaveBlock1Ptr->dynamicWarp.warpId, WARP_ID_NONE);
    EXPECT_EQ(gSaveBlock1Ptr->dynamicWarp.x, 20);
    EXPECT_EQ(gSaveBlock1Ptr->dynamicWarp.y, 135);
    EXPECT_EQ(gSaveBlock1Ptr->escapeWarp.mapId, MAP_ROUTE123);
    EXPECT_EQ(gSaveBlock1Ptr->escapeWarp.warpId, WARP_ID_NONE);
    EXPECT_EQ(gSaveBlock1Ptr->escapeWarp.x, 135);
    EXPECT_EQ(gSaveBlock1Ptr->escapeWarp.y, 10);
}

TEST("A map number past the end of its group or of the groups can't be loaded")
{
    EXPECT(ADMG_IsMapLoadable(MAP_OLDALE_TOWN));
    EXPECT(!ADMG_IsMapLoadable(MAP_OLDALE_TOWN | 0xFF)); // more maps than its group has
    EXPECT(!ADMG_IsMapLoadable(MAP_GROUPS_COUNT << 8));
}

TEST("A save on a removed mod's map continues at the last heal location with that map's layout")
{
    u32 map = 0, layout = 0, expectedMap = 0, expectedLayout = 0;

    PARAMETRIZE { map = FIRST_ADDED_MAP; layout = FIRST_ADDED_LAYOUT; expectedMap = MAP_OLDALE_TOWN; expectedLayout = LAYOUT_OLDALE_TOWN; }
    // A map can have another layout than its own for a while, and keeps it in the save
    PARAMETRIZE { map = MAP_ROUTE119; layout = LAYOUT_ROUTE111; expectedMap = MAP_ROUTE119; expectedLayout = LAYOUT_ROUTE111; }

    ClearContinueGameWarpStatus();
    gSaveBlock1Ptr->lastHealLocation = (struct WarpData){.mapId = MAP_OLDALE_TOWN, .warpId = WARP_ID_NONE, .x = 6, .y = 17};
    gSaveBlock1Ptr->location = (struct WarpData){.mapId = map, .warpId = WARP_ID_NONE, .x = 1, .y = 1};
    gSaveBlock1Ptr->mapLayoutId = layout;
    FallBackFromUnloadableMaps();

    EXPECT_EQ(gSaveBlock1Ptr->location.mapId, expectedMap);
    EXPECT_EQ(gSaveBlock1Ptr->mapLayoutId, expectedLayout);
    EXPECT_EQ(UseContinueGameWarp(), map == FIRST_ADDED_MAP);
    ClearContinueGameWarpStatus();
}

TEST("A door leads to its own map, whatever that map's number ends in")
{
    static struct WarpEvent sDoor;
    static struct MapEvents sEvents;
    struct ObjectEvent *player = &gObjectEvents[gPlayerAvatar.objectEventId];
    u32 destination = 0, expected = 0, dynamic = MAP_ROUTE119;

    // The 127th to 129th added maps, and the 128th of the next 256. No mod adds maps here, so their headers are
    // Petalburg City's
    PARAMETRIZE { destination = FIRST_ADDED_MAP + 126; expected = destination; }
    PARAMETRIZE { destination = FIRST_ADDED_MAP + 127; expected = destination; }
    PARAMETRIZE { destination = FIRST_ADDED_MAP + 128; expected = destination; }
    PARAMETRIZE { destination = FIRST_ADDED_MAP + 256 + 127; expected = destination; }
    PARAMETRIZE { destination = MAP_DYNAMIC; expected = MAP_ROUTE119; }
    // The elevator's own door is a dynamic one, so it has to lead back here
    PARAMETRIZE { destination = MAP_LILYCOVE_CITY_DEPARTMENT_STORE_ELEVATOR; expected = destination; dynamic = MAP_OLDALE_TOWN; }

    gSaveBlock1Ptr->location = (struct WarpData){.mapId = MAP_OLDALE_TOWN, .warpId = WARP_ID_NONE, .x = 6, .y = 7};
    gSaveBlock1Ptr->dynamicWarp = (struct WarpData){.mapId = MAP_ROUTE119, .warpId = WARP_ID_NONE, .x = 20, .y = 30};
    sDoor = (struct WarpEvent){.x = 6, .y = 7, .warpId = 0, .mapId = destination};
    sEvents = (struct MapEvents){.warpCount = 1, .warps = &sDoor};
    gMapHeader = *GetMapHeader(MAP_OLDALE_TOWN);
    gMapHeader.mapLayout = GetMapLayout(gMapHeader.mapLayoutId);
    gMapHeader.events = &sEvents;
    player->currentCoords.x = sDoor.x + MAP_OFFSET;
    player->currentCoords.y = sDoor.y + MAP_OFFSET;

    SetCableClubWarp(); // does what every door does, from where the player stands
    WarpIntoMap();

    EXPECT_EQ(gSaveBlock1Ptr->location.mapId, expected);
    EXPECT_EQ(gSaveBlock1Ptr->dynamicWarp.mapId, dynamic);
}
