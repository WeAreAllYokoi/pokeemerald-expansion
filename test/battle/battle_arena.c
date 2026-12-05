#include "global.h"
#include "test/battle.h"

SINGLE_BATTLE_TEST("Battle Arena: a move's Skill score depends on its result")
{
    enum Move move;
    enum Move opponentMove = MOVE_CELEBRATE;
    enum Species species = SPECIES_WOBBUFFET;
    bool32 hits = TRUE;
    s32 score;

    PARAMETRIZE { move = MOVE_SCRATCH;      score = 1; }
    PARAMETRIZE { move = MOVE_SHADOW_BALL;  score = 2; }
    PARAMETRIZE { move = MOVE_KARATE_CHOP;  score = -1; }
    PARAMETRIZE { move = MOVE_SCRATCH;      score = -2; species = SPECIES_GASTLY; }
    PARAMETRIZE { move = MOVE_SLAM;         score = -2; hits = FALSE; }
    PARAMETRIZE { move = MOVE_ENDEAVOR;     score = -2; }
    PARAMETRIZE { move = MOVE_SCRATCH;      score = -2; opponentMove = MOVE_DIG; }
    PARAMETRIZE { move = MOVE_SCRATCH;      score = 0; opponentMove = MOVE_PROTECT; }
    PARAMETRIZE { move = MOVE_THUNDER_WAVE; score = 0; opponentMove = MOVE_MAGIC_COAT; }
    PARAMETRIZE { move = MOVE_THUNDER_WAVE; score = 1; species = SPECIES_SQUIRTLE; }
    PARAMETRIZE { move = MOVE_SWORDS_DANCE; score = 1; }

    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleFlags |= BATTLE_TYPE_ARENA;
        ASSUME(GetMoveType(MOVE_SCRATCH) == TYPE_NORMAL);
        ASSUME(GetMoveType(MOVE_SHADOW_BALL) == TYPE_GHOST);
        ASSUME(GetMoveType(MOVE_KARATE_CHOP) == TYPE_FIGHTING);
        ASSUME(GetMoveAccuracy(MOVE_SLAM) < 100);
        ASSUME(GetMoveEffect(MOVE_ENDEAVOR) == EFFECT_ENDEAVOR);
        ASSUME(GetMoveEffect(MOVE_DIG) == EFFECT_SEMI_INVULNERABLE);
        ASSUME(MoveCanBeBouncedBack(MOVE_THUNDER_WAVE));
        ASSUME(GetSpeciesType(SPECIES_WOBBUFFET, 0) == TYPE_PSYCHIC);
        ASSUME(GetSpeciesType(SPECIES_GASTLY, 0) == TYPE_GHOST);
        ASSUME(GetSpeciesType(SPECIES_SQUIRTLE, 0) == TYPE_WATER);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(species);
    } WHEN {
        TURN { MOVE(opponent, opponentMove); MOVE(player, move, hit: hits); }
    } THEN {
        EXPECT_EQ(gBattleStruct->arenaSkillPoints[B_BATTLER_0], score);
        EXPECT_EQ(gBattleStruct->arenaSkillPoints[B_BATTLER_1], opponentMove == MOVE_PROTECT ? 0 : 1);
    }
}
