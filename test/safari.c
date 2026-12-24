#include "global.h"
#include "event_data.h"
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
