#include "global.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "field_player_avatar.h"
#include "new_game.h"
#include "pokeblock.h"
#include "pokemon.h"
#include "random.h"
#include "safari_zone.h"
#include "test/test.h"

extern struct ADMG_SafariState gADMG_SafariState; // neither is in a header
void GetPokeblockFeederWithinRange(void);

TEST("A new game keeps no Safari or feeders from the save loaded before it")
{
    ASSUME(!OW_DISABLE_POKEFEEDERS);
    gSaveBlock1Ptr->location.mapId = MAP_SAFARI_ZONE_SOUTH;
    ADMG_ResetSafari();
    EnterSafariMode(SAFARI_EVENT_HOENN);
    SafariZoneActivatePokeblockFeeder(0);
    GetPokeblockFeederWithinRange();
    EXPECT(GetSafariZoneFlag());
    EXPECT_NE(GetSafariBallCount(), 0);
    EXPECT_EQ(gSpecialVar_Result, 0);

    NewGameInitData();
    gSaveBlock1Ptr->location.mapId = MAP_SAFARI_ZONE_SOUTH;
    GetPokeblockFeederWithinRange();
    EXPECT(!GetSafariZoneFlag());
    EXPECT_EQ(GetSafariBallCount(), 0);
    EXPECT_NE(gSpecialVar_Result, 0);
}

TEST("A wild Pokémon gets no nature from a feeder when none is in range")
{
    ASSUME(!OW_DISABLE_POKEFEEDERS);
    gSaveBlock1Ptr->location.mapId = MAP_SAFARI_ZONE_SOUTH;
    gSaveBlock1Ptr->pokeblocks[0] = (struct Pokeblock){.color = PBLOCK_CLR_RED, .spicy = 50, .feel = 20};
    ADMG_ResetSafari();
    // The saved copy of the last feeder sits right before the feeders in memory, where an index of -1 would read
    gADMG_SafariState.pokeblockFeeders[NUM_POKEBLOCK_FEEDERS - 1].pokeblock = gSaveBlock1Ptr->pokeblocks[0];
    SET_RNG(RNG_POKEBLOCK_FEEDER_FORCE_NATURE, TRUE);
    EXPECT_EQ(GetPokeblockFeederNature(), NUM_NATURES);

    SafariZoneActivatePokeblockFeeder(0);
    EXPECT_LT(GetPokeblockFeederNature(), NUM_NATURES);
}

static void MovePlayerTo(s32 x, s32 y)
{
    struct ObjectEvent *player = &gObjectEvents[gPlayerAvatar.objectEventId];

    player->currentCoords.x = x;
    player->currentCoords.y = y;
    player->facingDirection = DIR_NONE; // a feeder is then placed where the player stands
}

TEST("Each Pokéblock feeder on a map is measured from the player")
{
    s32 x = 0, y = 0;
    u32 expected = 0;
    ASSUME(!OW_DISABLE_POKEFEEDERS);

    PARAMETRIZE { x = 20; y = 20; expected = 0; }
    PARAMETRIZE { x = 40; y = 30; expected = 1; }
    PARAMETRIZE { x = 43; y = 28; expected = 1; } // 5 steps away
    PARAMETRIZE { x = 44; y = 28; expected = NUM_POKEBLOCK_FEEDERS; }
    PARAMETRIZE { x = 21; y = 11; expected = NUM_POKEBLOCK_FEEDERS; }

    gSaveBlock1Ptr->location.mapId = MAP_SAFARI_ZONE_SOUTH;
    ADMG_ResetSafari();
    MovePlayerTo(20, 20);
    SafariZoneActivatePokeblockFeeder(0);
    MovePlayerTo(40, 30);
    SafariZoneActivatePokeblockFeeder(0);

    MovePlayerTo(x, y);
    GetPokeblockFeederWithinRange();
    if (expected < NUM_POKEBLOCK_FEEDERS)
        EXPECT_EQ(gSpecialVar_Result, expected);
    else
        EXPECT_GE((u32)gSpecialVar_Result, NUM_POKEBLOCK_FEEDERS);
}
