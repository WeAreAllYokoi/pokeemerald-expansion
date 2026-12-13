#include "global.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "sprite.h"
#include "constants/event_objects.h"
#include "constants/maps.h"
#include "constants/vars.h"
#include "test/kanto.h"
#include "test/overworld_script.h"
#include "test/test.h"

TEST("RemoveCameraObject special removes template-less camera without stopping script")
{
    PARAMETRIZE { TEST_STAND_ON_MAP(MAP_PALLET_TOWN); }
    PARAMETRIZE { TEST_STAND_ON_MAP(MAP_LITTLEROOT_TOWN); }

    ResetSpriteData();
    ClearObjectEvent(&gObjectEvents[0]);
    ClearObjectEvent(&gObjectEvents[1]);
    // Put the camera at index 1 so index 0 (default gPlayerAvatar.objectEventId) stays clear;
    // GetPlayerAvatarSpriteId and CameraObjectSetFollowedSpriteId are safe with no camera sprite.
    gObjectEvents[1].active = TRUE;
    gObjectEvents[1].localId = LOCALID_CAMERA;
    gObjectEvents[1].mapId = gSaveBlock1Ptr->location.mapId;
    gObjectEvents[1].graphicsId = OBJ_EVENT_GFX_NINJA_BOY;
    gObjectEvents[1].spriteId = CreateInvisibleSprite(SpriteCallbackDummy);

    VarSet(VAR_TEMP_0, 0);
    RUN_OVERWORLD_SCRIPT(
        special RemoveCameraObject;
        setvar VAR_TEMP_0, 1;
    );

    u16 varTemp0 = VarGet(VAR_TEMP_0);
    bool32 stillActive = gObjectEvents[1].active;

    ClearObjectEvent(&gObjectEvents[1]);
    ResetSpriteData();

    EXPECT_EQ(varTemp0, 1);
    EXPECT(!stillActive);
}
