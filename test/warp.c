#include "global.h"
#include "admg_state.h"
#include "script.h"
#include "test/test.h"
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
