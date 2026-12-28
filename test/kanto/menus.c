#include "global.h"
#include "admg_feature_settings.h"
#include "admg_region_menus.h"
#include "admg_state.h"
#include "event_data.h"
#include "malloc.h"
#include "menu.h"
#include "pokedex.h"
#include "pokedex_common.h"
#include "pokemon.h"
#include "string_util.h"
#include "config/overworld.h"
#include "constants/flags.h"
#include "constants/maps.h"
#include "constants/pokedex.h"
#include "test/kanto.h"
#include "test/test.h"

extern struct PokedexView *sPokedexView;

static void Catch(enum NationalDexOrder dexNum)
{
    GetSetPokedexFlag(dexNum, FLAG_SET_SEEN);
    GetSetPokedexFlag(dexNum, FLAG_SET_CAUGHT);
}

// One Pokémon only in Hoenn's Pokédex, two only in Kanto's, one in both and one in neither
static void CatchSome(void)
{
    ResetPokedex();
    Catch(NATIONAL_DEX_TREECKO);
    Catch(NATIONAL_DEX_BULBASAUR);
    Catch(NATIONAL_DEX_RATTATA);
    Catch(NATIONAL_DEX_PIKACHU);
    Catch(NATIONAL_DEX_CHIKORITA);
}

TEST("The menus show a Pokédex and badges from either region")
{
    TEST_INIT_KANTO();
    EXPECT(!ADMG_HasPokedex());
    EXPECT_EQ(ADMG_CountBadges(), 0);

    FlagSet(ADMG_KANTO_FLAG_SYS_POKEDEX_GET);
    for (u32 i = 0; i < 3; i++)
        FlagSet(ADMG_KANTO_FLAG_BADGE01_GET + i);
    EXPECT(ADMG_HasPokedex());
    EXPECT_EQ(ADMG_CountBadges(), 3);

    for (u32 i = 0; i < NUM_BADGES; i++)
        FlagSet(FLAG_BADGE01_GET + i);
    EXPECT_EQ(ADMG_CountBadges(), 11);
}

TEST("The save window writes a badge count of two digits")
{
    u8 text[32];

    TEST_INIT_KANTO();
    for (u32 i = 0; i < NUM_BADGES; i++)
    {
        FlagSet(FLAG_BADGE01_GET + i);
        FlagSet(ADMG_KANTO_FLAG_BADGE01_GET + i);
    }
    BufferSaveMenuText(SAVE_MENU_BADGES, text, 0);
    // After the two colour codes
    EXPECT_EQ(StringCompare(&text[6], COMPOUND_STRING("16")), 0);
}

TEST("The menus count the caught Pokémon of each Pokédex the player has, wherever they are")
{
    u32 map;
    PARAMETRIZE { map = MAP_PALLET_TOWN; }
    PARAMETRIZE { map = MAP_LITTLEROOT_TOWN; }

    TEST_INIT_KANTO();
    TEST_STAND_ON_MAP(map);
    CatchSome();

    // With the National Pokédex from the start, it's always all five
    FlagSet(FLAG_SYS_POKEDEX_GET);
    EXPECT_EQ(ADMG_CountCaughtForMenus(), P_NATIONAL_DEX_FROM_START ? 5 : 2);
    FlagSet(ADMG_KANTO_FLAG_SYS_POKEDEX_GET);
    EXPECT_EQ(ADMG_CountCaughtForMenus(), P_NATIONAL_DEX_FROM_START ? 5 : 4);
    FlagClear(FLAG_SYS_POKEDEX_GET);
    EXPECT_EQ(ADMG_CountCaughtForMenus(), P_NATIONAL_DEX_FROM_START ? 5 : 3);
    EnableNationalPokedex();
    EXPECT_EQ(ADMG_CountCaughtForMenus(), 5);
}

TEST("The regional Pokédex is the one the player has, or the region's they are in")
{
    TEST_INIT_KANTO();
    CatchSome();

    TEST_STAND_ON_MAP(MAP_PALLET_TOWN);
    FlagSet(FLAG_SYS_POKEDEX_GET);
    EXPECT(!ADMG_ShowsKantoPokedex());
    FlagSet(ADMG_KANTO_FLAG_SYS_POKEDEX_GET);
    EXPECT(ADMG_ShowsKantoPokedex());
    EXPECT_EQ(ADMG_CountInShownPokedex(FLAG_GET_SEEN), 3);
    EXPECT_EQ(NationalToRegionalOrder(NATIONAL_DEX_BULBASAUR), 1);
    EXPECT_EQ(RegionalToNationalOrder(1), NATIONAL_DEX_BULBASAUR);

    TEST_STAND_ON_MAP(MAP_LITTLEROOT_TOWN);
    EXPECT(!ADMG_ShowsKantoPokedex());
    EXPECT_EQ(ADMG_CountInShownPokedex(FLAG_GET_SEEN), 2);
    EXPECT_EQ(NationalToRegionalOrder(NATIONAL_DEX_TREECKO), 1);
    FlagClear(FLAG_SYS_POKEDEX_GET);
    EXPECT(ADMG_ShowsKantoPokedex());

    // Kanto's stays beside the National Pokédex
    EnableNationalPokedex();
    EXPECT(ADMG_ShowsKantoPokedex());
}

TEST("With the menus set to Hoenn, Kanto's Pokédex and badges don't count")
{
    TEST_INIT_KANTO();
    TEST_FEATURE_SETTING(ADMG_SETTING_MENU_REGIONS, MENU_REGIONS_HOENN);
    TEST_STAND_ON_MAP(MAP_PALLET_TOWN);
    CatchSome();
    FlagSet(ADMG_KANTO_FLAG_SYS_POKEDEX_GET);
    FlagSet(ADMG_KANTO_FLAG_BADGE01_GET);
    FlagSet(FLAG_BADGE01_GET);

    EXPECT(!ADMG_HasPokedex());
    EXPECT(!ADMG_ShowsKantoPokedex());
    EXPECT_EQ(ADMG_CountBadges(), 1);
    EXPECT_EQ(ADMG_CountCaughtForMenus(), P_NATIONAL_DEX_FROM_START ? 5 : 2);
}

TEST("The National Pokédex has blanks for unseen Pokémon only after a professor's upgrade")
{
    ASSUME(P_NATIONAL_DEX_FROM_START && P_SKIP_POKEDEX_GAPS == DONT_SKIP_GAPS);
    TEST_INIT_KANTO();
    TEST_STAND_ON_MAP(MAP_LITTLEROOT_TOWN);
    CatchSome();
    FlagSet(FLAG_SYS_POKEDEX_GET);
    EXPECT(IsNationalPokedexEnabled());
    EXPECT(!HasNationalPokedexUpgrade());
    EXPECT_EQ(gSaveBlock2Ptr->pokedex.mode, DEX_MODE_NATIONAL);

    sPokedexView = AllocZeroed(sizeof(struct PokedexView));
    CreatePokedexList(DEX_MODE_NATIONAL, ORDER_NUMERICAL);
    EXPECT_EQ(sPokedexView->pokemonListCount, 5);
    EXPECT_EQ(sPokedexView->pokedexList[0].dexNum, NATIONAL_DEX_BULBASAUR);
    EXPECT_EQ(sPokedexView->pokedexList[4].dexNum, NATIONAL_DEX_TREECKO);

    // The region's own list has its blanks from the start
    CreatePokedexList(DEX_MODE_HOENN, ORDER_NUMERICAL);
    EXPECT_EQ(sPokedexView->pokemonListCount, NationalToRegionalOrder(NATIONAL_DEX_PIKACHU));
    EXPECT(!sPokedexView->pokedexList[1].seen);

    EnableNationalPokedex();
    EXPECT(HasNationalPokedexUpgrade());
    CreatePokedexList(DEX_MODE_NATIONAL, ORDER_NUMERICAL);
    EXPECT_EQ(sPokedexView->pokemonListCount, NATIONAL_DEX_TREECKO);
    EXPECT(!sPokedexView->pokedexList[1].seen);
    FREE_AND_SET_NULL(sPokedexView);
}
