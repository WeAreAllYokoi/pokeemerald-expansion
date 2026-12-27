#include "global.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "overworld.h"
#include "script.h"
#include "constants/layouts.h"
#include "constants/map_event_ids.h"
#include "constants/maps.h"
#include "constants/vars.h"
#include "test/kanto.h"
#include "test/test.h"

extern const u8 EventScript_SetDefeatedEliteFourFlagsVars[];
extern const u8 IndigoPlateau_PokemonCenter_1F_OnTransition[];
extern const u8 ThreeIsland_DunsparceTunnel_OnTransition[];

TEST("Oak's upgrade comes after Kanto's League, even with a National Pokédex from another region")
{
    u32 labScene, hasNational, expected;
    PARAMETRIZE { labScene = 6; hasNational = FALSE; expected = 2; }
    PARAMETRIZE { labScene = 6; hasNational = TRUE; expected = 2; }
    PARAMETRIZE { labScene = 8; hasNational = TRUE; expected = 3; }
    PARAMETRIZE { labScene = 9; hasNational = TRUE; expected = 3; }

    TEST_INIT_KANTO();
    TEST_STAND_ON_MAP(MAP_PALLET_TOWN);
    DisableNationalPokedex();
    if (hasNational)
        EnableNationalPokedex();
    VarSet(ADMG_KANTO_VAR_MAP_SCENE_PALLET_TOWN_PROFESSOR_OAKS_LAB, labScene);
    VarSet(ADMG_KANTO_VAR_MAP_SCENE_PALLET_TOWN_OAK, 3);
    RunScriptImmediately(EventScript_SetDefeatedEliteFourFlagsVars);
    EXPECT_EQ(VarGet(ADMG_KANTO_VAR_MAP_SCENE_PALLET_TOWN_OAK), expected);
}

TEST("Kanto's League closes only between Oak's upgrade and the end of the Sevii Islands' story")
{
    u32 labScene, hasNational, isLinked, isClosed;
    PARAMETRIZE { labScene = 6; hasNational = FALSE; isLinked = FALSE; isClosed = FALSE; }
    PARAMETRIZE { labScene = 6; hasNational = TRUE; isLinked = FALSE; isClosed = FALSE; }
    PARAMETRIZE { labScene = 8; hasNational = TRUE; isLinked = FALSE; isClosed = TRUE; }
    PARAMETRIZE { labScene = 9; hasNational = TRUE; isLinked = TRUE; isClosed = FALSE; }

    TEST_INIT_KANTO();
    TEST_STAND_ON_MAP(MAP_INDIGO_PLATEAU_POKEMON_CENTER_1F);
    DisableNationalPokedex();
    if (hasNational)
        EnableNationalPokedex();
    VarSet(ADMG_KANTO_VAR_MAP_SCENE_PALLET_TOWN_PROFESSOR_OAKS_LAB, labScene);
    if (isLinked)
        FlagSet(ADMG_KANTO_FLAG_IS_CHAMPION);
    LoadObjEventTemplatesFromHeader();
    RunScriptImmediately(IndigoPlateau_PokemonCenter_1F_OnTransition);

    // The guard stands in the doorway, or beside it
    const struct ObjectEventTemplate *guard = GetObjectEventTemplateByLocalIdAndMap(LOCALID_LEAGUE_DOOR_GUARD,
        gSaveBlock1Ptr->location.mapId);
    EXPECT(guard != NULL);
    EXPECT_EQ(guard->x, isClosed ? 4 : 5);
    EXPECT_EQ(guard->y, isClosed ? 2 : 3);
}

TEST("The Dunsparce Tunnel is dug out only after Oak's upgrade, even with a National Pokédex from another region")
{
    u32 labScene, hasNational, isDugOut;
    PARAMETRIZE { labScene = 6; hasNational = FALSE; isDugOut = FALSE; }
    PARAMETRIZE { labScene = 6; hasNational = TRUE; isDugOut = FALSE; }
    PARAMETRIZE { labScene = 8; hasNational = TRUE; isDugOut = TRUE; }

    TEST_INIT_KANTO();
    TEST_STAND_ON_MAP(MAP_THREE_ISLAND_DUNSPARCE_TUNNEL);
    DisableNationalPokedex();
    if (hasNational)
        EnableNationalPokedex();
    VarSet(ADMG_KANTO_VAR_MAP_SCENE_PALLET_TOWN_PROFESSOR_OAKS_LAB, labScene);
    LoadObjEventTemplatesFromHeader();
    RunScriptImmediately(ThreeIsland_DunsparceTunnel_OnTransition);

    EXPECT_EQ(gSaveBlock1Ptr->mapLayoutId,
        isDugOut ? LAYOUT_THREE_ISLAND_DUNSPARCE_TUNNEL_DUG_OUT : LAYOUT_THREE_ISLAND_DUNSPARCE_TUNNEL);
    // The prospector stands at the wall until the tunnel is dug out
    const struct ObjectEventTemplate *prospector = GetObjectEventTemplateByLocalIdAndMap(LOCALID_PROSPECTOR,
        gSaveBlock1Ptr->location.mapId);
    EXPECT(prospector != NULL);
    EXPECT_EQ(prospector->x == 6 && prospector->y == 3, !isDugOut);
}
