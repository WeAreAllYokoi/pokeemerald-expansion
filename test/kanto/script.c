#include "global.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "item.h"
#include "script.h"
#include "sprite.h"
#include "constants/event_objects.h"
#include "constants/items.h"
#include "constants/map_scripts.h"
#include "constants/maps.h"
#include "constants/script_commands.h"
#include "constants/vars.h"
#include "test/kanto.h"
#include "test/overworld_script.h"
#include "test/test.h"

extern const u8 ViridianCity_Mart_EventScript_ParcelScene[];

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

TEST("The Viridian Mart's parcel scene plays only between the battle in Oak's lab and getting the parcel")
{
    u32 state = 0;

    for (u32 i = 0; i <= 9; i++)
        PARAMETRIZE { state = i; }

    TEST_INIT_KANTO();
    TEST_STAND_ON_MAP(MAP_VIRIDIAN_CITY_MART);
    VarSet(ADMG_KANTO_VAR_MAP_SCENE_PALLET_TOWN_PROFESSOR_OAKS_LAB, state);

    EXPECT_EQ(MapHeaderCheckScriptTable(MAP_SCRIPT_ON_FRAME_TABLE) != NULL, state == 4);
}

TEST("The Viridian Mart never gives a second Oak's Parcel")
{
    TEST_INIT_KANTO();
    ClearBag();
    VarSet(ADMG_KANTO_VAR_MAP_SCENE_PALLET_TOWN_PROFESSOR_OAKS_LAB, 4);
    VarSet(ADMG_KANTO_VAR_MAP_SCENE_VIRIDIAN_CITY_MART, 1);

    RunScriptImmediately(ViridianCity_Mart_EventScript_ParcelScene);

    EXPECT_EQ(VarGet(ADMG_KANTO_VAR_MAP_SCENE_PALLET_TOWN_PROFESSOR_OAKS_LAB), 5);
    EXPECT(!CheckBagHasItem(ITEM_OAKS_PARCEL, 1));
}

extern ScrCmdFunc gScriptCmdTable[];
extern ScrCmdFunc gScriptCmdTableEnd[];
extern const u8 PalletTown_ProfessorOaksLab_EventScript_ProfOak[];
extern const u8 PalletTown_ProfessorOaksLab_Text_OakWhichOneWillYouChoose[];
extern const u8 PalletTown_ProfessorOaksLab_Text_OakCanReachNextTownWithMon[];
extern const u8 PalletTown_ProfessorOaksLab_Text_OakBattleMonForItToGrow[];
extern const u8 PalletTown_ProfessorOaksLab_Text_OakHaveSomethingForMe[];
extern const u8 PokedexRating_Text_HowIsPokedexComingAlong[];

static bool8 SkipCommand(struct ScriptContext *ctx)
{
    return FALSE;
}

// msgbox loads its text first
static bool8 StopAtText(struct ScriptContext *ctx)
{
    (void)ScriptReadByte(ctx);
    ctx->data[0] = ScriptReadWord(ctx);
    StopScript(ctx);
    return TRUE;
}

static const u8 *FindFirstText(const u8 *script)
{
    struct ScriptContext ctx;
    ScrCmdFunc commands[256];
    u32 count = gScriptCmdTableEnd - gScriptCmdTable;

    memcpy(commands, gScriptCmdTable, count * sizeof(commands[0]));
    commands[SCR_OP_LOCK] = SkipCommand;
    commands[SCR_OP_FACEPLAYER] = SkipCommand;
    commands[SCR_OP_LOAD_WORD] = StopAtText;
    InitScriptContext(&ctx, commands, &commands[count]);
    SetupBytecodeScript(&ctx, script);
    while (RunScriptCommand(&ctx))
        ;
    return (const u8 *)ctx.data[0];
}

TEST("Oak still gives the Pokédex after the rival in Cerulean City has been beaten")
{
    u32 state = 0;
    bool32 hasParcel = FALSE;
    const u8 *text = NULL;

    PARAMETRIZE { state = 2; hasParcel = TRUE; text = PalletTown_ProfessorOaksLab_Text_OakWhichOneWillYouChoose; }
    PARAMETRIZE { state = 3; hasParcel = TRUE; text = PalletTown_ProfessorOaksLab_Text_OakCanReachNextTownWithMon; }
    PARAMETRIZE { state = 4; hasParcel = FALSE; text = PalletTown_ProfessorOaksLab_Text_OakBattleMonForItToGrow; }
    PARAMETRIZE { state = 4; hasParcel = TRUE; text = PalletTown_ProfessorOaksLab_Text_OakHaveSomethingForMe; }
    PARAMETRIZE { state = 5; hasParcel = TRUE; text = PalletTown_ProfessorOaksLab_Text_OakHaveSomethingForMe; }
    PARAMETRIZE { state = 6; hasParcel = TRUE; text = PokedexRating_Text_HowIsPokedexComingAlong; }

    TEST_INIT_KANTO();
    TEST_STAND_ON_MAP(MAP_PALLET_TOWN_PROFESSOR_OAKS_LAB);
    VarSet(ADMG_KANTO_VAR_MAP_SCENE_CERULEAN_CITY_RIVAL, 1);
    VarSet(ADMG_KANTO_VAR_MAP_SCENE_VIRIDIAN_CITY_MART, hasParcel);
    VarSet(ADMG_KANTO_VAR_MAP_SCENE_PALLET_TOWN_PROFESSOR_OAKS_LAB, state);

    EXPECT_EQ((uintptr_t)FindFirstText(PalletTown_ProfessorOaksLab_EventScript_ProfOak), (uintptr_t)text);
}
