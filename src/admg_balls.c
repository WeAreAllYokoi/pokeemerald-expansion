#include "global.h"
#include "event_object_movement.h"
#include "pokeball.h"

#if ADMG_DEFAULT_OW_FOLLOWERS_POKEBALLS
extern const struct ObjectEventGraphicsInfo gPokeballGraphics[];
#endif

const struct PokeBallSprite *GetBallSprite(enum PokeBall ball)
{
    if ((u32)ball < POKEBALL_COUNT)
        return &gPokeBalls[ball];
    if (IsBallIdValid(ball))
        return &gADMG_AddedBalls[ball - FIRST_ADDED_BALL].sprite;
    return &gPokeBalls[BALL_STRANGE];
}

const struct ObjectEventGraphicsInfo *GetBallFollowerGraphics(enum PokeBall ball)
{
    if ((u32)ball >= FIRST_ADDED_BALL && IsBallIdValid(ball))
        return gADMG_AddedBalls[ball - FIRST_ADDED_BALL].follower;
#if ADMG_DEFAULT_OW_FOLLOWERS_POKEBALLS
    if (ball == BALL_POKE)
        return NULL;
    if ((u32)ball < POKEBALL_COUNT)
        return &gPokeballGraphics[ball];
    return &gPokeballGraphics[BALL_STRANGE];
#else
    return NULL;
#endif
}

bool32 IsBallGuaranteedCapture(enum PokeBall ball)
{
    if (ball == BALL_MASTER)
        return TRUE;
    if ((u32)ball >= FIRST_ADDED_BALL && IsBallIdValid(ball))
        return gADMG_AddedBalls[ball - FIRST_ADDED_BALL].guaranteedCapture;
    return FALSE;
}

bool32 IsBallPassedToEggs(enum PokeBall ball)
{
    if ((u32)ball >= FIRST_ADDED_BALL && IsBallIdValid(ball))
        return gADMG_AddedBalls[ball - FIRST_ADDED_BALL].passedToEggs;
    if ((u32)ball < POKEBALL_COUNT)
        return ball != BALL_MASTER && ball != BALL_CHERISH && ball != BALL_STRANGE;
    return FALSE;
}

// Called after a caught Pokémon gets its ball and the ball's own effects, before it is stored
// or registered in the Pokédex; a mod wraps it to change the Pokémon.
__attribute__((noipa)) void ADMG_OnBallCatch(struct Pokemon *mon, enum PokeBall ball)
{
    asm("");
}
