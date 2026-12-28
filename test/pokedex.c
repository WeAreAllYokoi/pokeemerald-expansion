#include "global.h"
#include "admg_region.h"
#include "admg_region_menus.h"
#include "admg_state.h"
#include "event_data.h"
#include "link_rfu.h"
#include "pokemon.h"
#include "trade.h"
#include "test/test.h"
#include "constants/global.h"
#include "constants/pokedex.h"
#include "constants/trade.h"

TEST("Only species in Hoenn's or Kanto's Pokédex count as in it")
{
    ASSUME(IsSpeciesEnabled(SPECIES_TREECKO) && IsSpeciesEnabled(SPECIES_DEOXYS) && IsSpeciesEnabled(SPECIES_BULBASAUR));
    ASSUME(IsSpeciesEnabled(SPECIES_MEW) && IsSpeciesEnabled(SPECIES_CHIKORITA));

    EXPECT(IsSpeciesInHoennDex(SPECIES_TREECKO));
    EXPECT(IsSpeciesInHoennDex(SPECIES_DEOXYS)); // The last number
    EXPECT(!IsSpeciesInHoennDex(SPECIES_BULBASAUR));
    EXPECT(IsSpeciesInKantoDex(SPECIES_BULBASAUR));
    EXPECT(IsSpeciesInKantoDex(SPECIES_MEW)); // The last number
    EXPECT(!IsSpeciesInKantoDex(SPECIES_TREECKO));

    // In neither list
    EXPECT(!IsSpeciesInHoennDex(SPECIES_CHIKORITA));
    EXPECT(!IsSpeciesInKantoDex(SPECIES_CHIKORITA));
    EXPECT(!IsSpeciesInHoennDex(SPECIES_NONE));
    EXPECT(!IsSpeciesInKantoDex(SPECIES_NONE));
    EXPECT(!IsSpeciesInHoennDex(SPECIES_EGG));
    EXPECT(!IsSpeciesInKantoDex(SPECIES_EGG));
}

TEST("A species is in a regional Pokédex if one that the player has lists it")
{
    ASSUME(ADMG_MenusShowOtherRegions());
    ASSUME(IsSpeciesEnabled(SPECIES_TREECKO) && IsSpeciesEnabled(SPECIES_BULBASAUR) && IsSpeciesEnabled(SPECIES_CHIKORITA));
    ASSUME(IsSpeciesEnabled(SPECIES_VICTINI));
    ADMG_InitRegionalEventData();

    FlagSet(FLAG_JOHTO_POKEDEX_GET);
    EXPECT(IsSpeciesInRegionalDex(SPECIES_CHIKORITA));
    EXPECT(!IsSpeciesInRegionalDex(SPECIES_TREECKO));
    FlagSet(FLAG_SYS_POKEDEX_GET);
    EXPECT(IsSpeciesInRegionalDex(SPECIES_CHIKORITA));
    EXPECT(IsSpeciesInRegionalDex(SPECIES_TREECKO));
    FlagClear(FLAG_JOHTO_POKEDEX_GET);
    EXPECT(!IsSpeciesInRegionalDex(SPECIES_CHIKORITA));
    EXPECT(!IsSpeciesInRegionalDex(SPECIES_BULBASAUR));
    FlagSet(ADMG_KANTO_FLAG_SYS_POKEDEX_GET);
    EXPECT(IsSpeciesInRegionalDex(SPECIES_BULBASAUR));
    EXPECT(!IsSpeciesInRegionalDex(SPECIES_VICTINI));
    EXPECT(!IsSpeciesInRegionalDex(SPECIES_EGG));
}

TEST("A partner without the National Pokédex can be offered a species from any region's")
{
    struct RfuGameCompatibilityData player = {.hasNationalDex = TRUE, .version = VERSION_EMERALD};
    struct RfuGameCompatibilityData partner = {.version = VERSION_EMERALD};

    ASSUME(ADMG_MenusShowOtherRegions());
    ASSUME(IsSpeciesEnabled(SPECIES_TREECKO) && IsSpeciesEnabled(SPECIES_CHIKORITA) && IsSpeciesEnabled(SPECIES_SNIVY));
    ADMG_InitRegionalEventData();
    FlagSet(FLAG_SYS_POKEDEX_GET);

    EXPECT_EQ(GetUnionRoomTradeMessageId(player, partner, SPECIES_CHIKORITA, SPECIES_TREECKO, TYPE_GRASS, SPECIES_CHIKORITA, FALSE), UR_TRADE_MSG_NONE);
    EXPECT_EQ(GetUnionRoomTradeMessageId(player, partner, SPECIES_SNIVY, SPECIES_TREECKO, TYPE_GRASS, SPECIES_SNIVY, FALSE), UR_TRADE_MSG_PARTNER_CANT_ACCEPT_MON);

    // A player with only Hoenn's can't answer an offer of a species outside it
    EXPECT_EQ(GetUnionRoomTradeMessageId(partner, player, SPECIES_TREECKO, SPECIES_CHIKORITA, TYPE_GRASS, SPECIES_TREECKO, FALSE), UR_TRADE_MSG_PARTNERS_MON_CANT_BE_TRADED);
}
