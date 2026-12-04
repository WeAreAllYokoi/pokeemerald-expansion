#include "global.h"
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
