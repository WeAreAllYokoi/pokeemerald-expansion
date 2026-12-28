#include "global.h"
#include "test/battle.h"

SINGLE_BATTLE_TEST("Perish Body says when both Pokémon faint")
{
    ASSUME(B_PERISH_SONG_TIMER == 3);
    ASSUME(MoveMakesContact(MOVE_SHADOW_CLAW));
    ASSUME(GetMoveType(MOVE_SHADOW_CLAW) == TYPE_GHOST); // Cursola is a Ghost-type, so a Normal-type move does nothing
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_CURSOLA) { Ability(ABILITY_PERISH_BODY); }
    } WHEN {
        TURN { MOVE(player, MOVE_SHADOW_CLAW); }
    } SCENE {
        MESSAGE("Wobbuffet used Shadow Claw!");
        ABILITY_POPUP(opponent, ABILITY_PERISH_BODY);
        MESSAGE("Both Pokémon will faint in three turns!");
    } THEN {
        EXPECT(player->volatiles.perishSong);
        EXPECT(opponent->volatiles.perishSong);
    }
}

TO_DO_BATTLE_TEST("TODO: Write more Perish Body (Ability) test titles")
