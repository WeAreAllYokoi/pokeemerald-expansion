#include "global.h"
#include "event_data.h"
#include "new_game.h"
#include "pokeblock.h"
#include "safari_zone.h"
#include "test/test.h"

void GetPokeblockFeederWithinRange(void); // not in a header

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
