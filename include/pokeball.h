#ifndef GUARD_POKEBALL_H
#define GUARD_POKEBALL_H

#include "sprite.h"
#include "task.h"
#include "constants/pokeball.h"

struct ObjectEventGraphicsInfo;
struct Pokemon;

enum {
    BALL_AFFINE_ANIM_0,
    BALL_ROTATE_RIGHT,
    BALL_ROTATE_LEFT,
    BALL_AFFINE_ANIM_3,
    BALL_AFFINE_ANIM_4
};

struct PokeBallSprite
{
    struct CompressedSpriteSheet pic;
    struct SpritePalette palette;
    struct SpriteTemplate spriteTemplate;
    enum Item itemId;
};

struct PokeBallParticles
{
    struct CompressedSpriteSheet pic;
    struct SpritePalette palette;
    struct SpriteTemplate spriteTemplate;
    u16 openFadeColor; //To Do: assign different colors
    u8 animNums;
    TaskFunc particleAnimationFunc; //To Do: assign and possibly create different particles
};

// A Poké Ball added at run time (FIRST_ADDED_BALL and up).
struct ADMG_AddedBall
{
    struct PokeBallSprite sprite;                    // ball sheet, palette, sprite template, and bag item ID
    struct PokeBallParticles particles;              // open-animation particle graphics, fade color, and task
    const struct ObjectEventGraphicsInfo *follower;  // follower-ball graphics, shown only when its tileTag is TAG_NONE; NULL shows the generic Poké Ball
    bool8 guaranteedCapture;                         // catches unconditionally, including Ultra Beasts
    bool8 passedToEggs;                              // whether offspring inherit this ball at the Day Care
    bool8 drawsOpenBall;                             // LoadBallGfx writes gOpenPokeballGfx over tiles 8-11 of the sheet, which must be at least 384 bytes
};

extern const struct PokeBallSprite gPokeBalls[];
extern const struct PokeBallParticles gBallParticles[];
extern const struct ADMG_AddedBall gADMG_AddedBalls[];

#define POKEBALL_PLAYER_SENDOUT     0xFF
#define POKEBALL_OPPONENT_SENDOUT   0xFE
#define POKEBALL_PLAYER_SLIDEIN     0xFD

u8 DoPokeballSendOutAnimation(enum BattlerId battler, s16 pan, u8 kindOfThrow);
void CreatePokeballSpriteToReleaseMon(u8 monSpriteId, u8 monPalNum, u8 x, u8 y, u8 oamPriority, u8 subpriority, u8 delay, u32 fadePalettes, enum Species species);
u8 CreateTradePokeballSprite(u8 monSpriteId, u8 monPalNum, u8 x, u8 y, u8 oamPriority, u8 subPriority, u8 delay, u32 fadePalettes);
void StartHealthboxSlideIn(enum BattlerId battler);
void DoHitAnimHealthboxEffect(enum BattlerId battler);
void LoadBallGfx(enum PokeBall ballId);
void FreeBallGfx(enum PokeBall ballId);
enum PokeBall ItemIdToBallId(enum Item ballItem);
const struct PokeBallSprite *GetBallSprite(enum PokeBall ball);
const struct PokeBallParticles *GetBallParticles(enum PokeBall ball);
const struct ObjectEventGraphicsInfo *GetBallFollowerGraphics(enum PokeBall ball);
bool32 IsBallGuaranteedCapture(enum PokeBall ball);
bool32 IsBallPassedToEggs(enum PokeBall ball);
void ADMG_OnBallCatch(struct Pokemon *mon, enum PokeBall ball);

#endif // GUARD_POKEBALL_H
