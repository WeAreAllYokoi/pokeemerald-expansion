#include "global.h"
#include "battle.h"
#include "string_util.h"
#include "tv.h"
#include "constants/tv.h"
#include "test/test.h"

TEST("A TV show about a caught Pokémon keeps its ball when the nickname is as long as it can be")
{
    const u8 *nickname = COMPOUND_STRING("ABCDEFGHIJKL");
    const TVShow *caught = NULL;

    EXPECT_EQ(StringLength(nickname), POKEMON_NAME_LENGTH);
    memset(gSaveBlock1Ptr->tvShows, 0, sizeof(gSaveBlock1Ptr->tvShows));
    gBattleResults.caughtMonSpecies = SPECIES_WOBBUFFET;
    StringCopy(gBattleResults.caughtMonNick, nickname);
    gBattleResults.catchAttempts[BALL_ULTRA] = 1;
    gLastUsedItem = ITEM_ULTRA_BALL;

    TryPutPokemonTodayOnAir();

    for (u32 i = 0; i < TV_SHOWS_COUNT; i++)
    {
        if (gSaveBlock1Ptr->tvShows[i].common.kind == TVSHOW_POKEMON_TODAY_CAUGHT)
            caught = &gSaveBlock1Ptr->tvShows[i];
    }
    EXPECT(caught != NULL);
    EXPECT_EQ(caught->pokemonToday.ball, ITEM_ULTRA_BALL);
    EXPECT_EQ(caught->pokemonToday.species, SPECIES_WOBBUFFET);
    EXPECT_EQ(StringCompare(caught->pokemonToday.nickname, COMPOUND_STRING("ABCDEFGHIJ")), 0);
}
