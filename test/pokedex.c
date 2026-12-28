#include "global.h"
#include "admg_region.h"
#include "admg_region_menus.h"
#include "admg_state.h"
#include "event_data.h"
#include "link_rfu.h"
#include "malloc.h"
#include "pokedex.h"
#include "pokedex_common.h"
#include "pokemon.h"
#include "trade.h"
#include "test/test.h"
#include "constants/global.h"
#include "constants/pokedex.h"
#include "constants/trade.h"

extern struct PokedexView *sPokedexView;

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

TEST("A National Pokédex number gives the first form of its species")
{
    for (u32 i = 1; i <= NATIONAL_DEX_COUNT; i++)
    {
        enum Species species = NationalPokedexNumToSpecies(i);

        if (species == SPECIES_NONE) // Its family can be left out of the build
            continue;
        EXPECT_EQ(gSpeciesInfo[species].natDexNum, i);
        EXPECT_EQ(GetBaseSpecies(species), species);
    }
}

// No mod adds species here, so this covers the game's own
TEST("The Pokédex lists seen species in each order, and a search finds them")
{
    u32 order = 0, count = 0, first = 0;

    PARAMETRIZE { order = ORDER_NUMERICAL;    count = 3; first = NATIONAL_DEX_CHARMELEON; }
    PARAMETRIZE { order = ORDER_ALPHABETICAL; count = 3; first = NATIONAL_DEX_CHARIZARD; }
    PARAMETRIZE { order = ORDER_HEAVIEST;     count = 2; first = NATIONAL_DEX_CHARIZARD; } // By weight and height, only caught ones
    PARAMETRIZE { order = ORDER_LIGHTEST;     count = 2; first = NATIONAL_DEX_CHARMELEON; }
    PARAMETRIZE { order = ORDER_TALLEST;      count = 2; first = NATIONAL_DEX_CHARIZARD; }
    PARAMETRIZE { order = ORDER_SMALLEST;     count = 2; first = NATIONAL_DEX_CHARMELEON; }

    ASSUME(IsSpeciesEnabled(SPECIES_CHARMELEON) && IsSpeciesEnabled(SPECIES_SQUIRTLE));
    memset(gSaveBlock1Ptr->dexSeen, 0, sizeof(gSaveBlock1Ptr->dexSeen));
    memset(gSaveBlock1Ptr->dexCaught, 0, sizeof(gSaveBlock1Ptr->dexCaught));
    EnableNationalPokedex();
    GetSetPokedexFlag(NATIONAL_DEX_CHARMELEON, FLAG_SET_SEEN);
    GetSetPokedexFlag(NATIONAL_DEX_CHARMELEON, FLAG_SET_CAUGHT);
    GetSetPokedexFlag(NATIONAL_DEX_CHARIZARD, FLAG_SET_SEEN);
    GetSetPokedexFlag(NATIONAL_DEX_CHARIZARD, FLAG_SET_CAUGHT);
    GetSetPokedexFlag(NATIONAL_DEX_SQUIRTLE, FLAG_SET_SEEN);
    EXPECT_EQ(GetNationalPokedexCount(FLAG_GET_SEEN), 3);
    EXPECT_EQ(GetNationalPokedexCount(FLAG_GET_CAUGHT), 2);
    sPokedexView = AllocZeroed(sizeof(*sPokedexView));
    ResetPokedexView(sPokedexView);

    CreatePokedexList(DEX_MODE_NATIONAL, order);
    EXPECT_EQ(sPokedexView->pokemonListCount, count);
    EXPECT_EQ(sPokedexView->pokedexList[0].dexNum, first);
    for (u32 i = count; i < POKEDEX_LIST_SIZE; i++)
        EXPECT_EQ(sPokedexView->pokedexList[i].dexNum, 0xFFFF);

    EXPECT_EQ(DoPokedexSearch(DEX_MODE_NATIONAL, order, 0xFF, 0xFF, TYPE_FIRE, TYPE_NONE), 2);
    EXPECT_EQ(sPokedexView->pokedexList[0].dexNum, first);
    FREE_AND_SET_NULL(sPokedexView);
}
