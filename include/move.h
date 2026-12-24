#ifndef GUARD_MOVES_H
#define GUARD_MOVES_H

#include "config_changes.h"
#include "constants/abilities.h"
#include "constants/pokemon.h"
#include "contest_effect.h"
#include "constants/battle.h"
#include "constants/battle_factory.h"
#include "constants/battle_move_effects.h"
#include "constants/battle_string_ids.h"
#include "constants/battle_z_move_effects.h"
#include "constants/battle_set_effect.h"
#include "constants/moves.h"

#define STAT_CHANGE_FORCE_MAX 7 // Used for belly drum as a way to show that stats are maxed

// For defining EFFECT_HIT etc. with battle TV scores and flags etc.
struct __attribute__((packed, aligned(2))) BattleMoveEffect
{
    // ADMG-101: NULL for upstream's built-in effects, which run in C; set for an effect a mod adds, whose script runs
    // instead (GetMoveBattleScript)
    const u8 *battleScript;
    u16 battleTvScore:3;
    enum FactoryStyle battleFactoryStyle:4;
    u16 encourageEncore:1;
    u16 twoTurnEffect:1;
    u16 semiInvulnerableEffect:1;
    u16 usesProtectCounter:1;
    u16 padding:5;
};

#define EFFECTS_ARR(...) (const struct AdditionalEffect[]) {__VA_ARGS__}
#define ADDITIONAL_EFFECTS(...) EFFECTS_ARR( __VA_ARGS__ ), .numAdditionalEffects = ARRAY_COUNT(EFFECTS_ARR( __VA_ARGS__ ))

#define STAT_FIELD(stat) .stat = 1,
#define STATS(...) {.statField = {RECURSIVELY(R_FOR_EACH(STAT_FIELD, __VA_ARGS__))}}
#define STAT_SWAP_OFFENSIVE STATS(atk, spatk)
#define STAT_SWAP_DEFENSIVE STATS(def, spdef)
#define STAT_SWAP_ALL       STATS(atk, def, spatk, spdef, speed, acc, evasion)

#define MAX_RANDOM_ADDITIONAL_EFFECTS   3

struct PACKED StatField
{
    u8 atk : 1;
    u8 def : 1;
    u8 spatk : 1;
    u8 spdef : 1;
    u8 speed : 1;
    u8 acc : 1;
    u8 evasion : 1;
};

struct AdditionalEffect
{
    enum MoveEffect moveEffect;
    u8 self:1;
    u8 onlyIfTargetRaisedStats:1;
    u8 onChargeTurnOnly:1;
    u8 sheerForceOverride:1; // Handles edge cases for Sheer Force - if TRUE, boosts when it shouldn't, or doesn't boost when it should
    u8 preAttackEffect:1;
    u8 onSide:1; // Refers to moves that have an effect on both opposing targets on a single target (see dmax stat drops moves).
    u8 pledgeCombo:1; // If set the move effect only applies during a pledge combo attack
    u8 padding:1;

    union {
        enum MoveEffect randomMoveEffects[MAX_RANDOM_ADDITIONAL_EFFECTS]; // Used by MOVE_EFFECT_RANDOM_FROM_LIST
        enum WrappedStringID wrapped:8;
        enum BrokeProtectionStringID brokeProtect:8;
        u8 absorbPercentage;
        u8 maxHpFraction;
        enum Type type; // ADMG-101: full width, since added types follow the base ones
        enum Ability overwriteAbility; // ADMG-101: full width, since ability IDs are 32-bit
        struct StatField statField;
        enum BattleRoom roomType:8;
    } argument; // argument field for MOVE_EFFECTS

    u8 chance; // 0% = effect certain, primary effect
    u8 stats;

    u32 attack:3;
    u32 defense:3;
    u32 spAtk:3;
    u32 spDef:3;
    u32 speed:3;
    u32 accuracy:3;
    u32 evasion:3;
    u32 padding2:11;
};

enum ProtectType
{
    PROTECT_TYPE_NONE,
    PROTECT_TYPE_SIDE,
    PROTECT_TYPE_SINGLE,
};

enum ProtectMethod
{
    PROTECT_NONE,
    PROTECT_NORMAL,
    PROTECT_SPIKY_SHIELD,
    PROTECT_KINGS_SHIELD,
    PROTECT_BANEFUL_BUNKER,
    PROTECT_BURNING_BULWARK,
    PROTECT_OBSTRUCT,
    PROTECT_SILK_TRAP,
    PROTECT_MAX_GUARD,
    PROTECT_WIDE_GUARD,
    PROTECT_QUICK_GUARD,
    PROTECT_CRAFTY_SHIELD,
    PROTECT_MAT_BLOCK,
};

enum TerrainGroundCheck
{
    GROUND_CHECK_NONE,
    GROUND_CHECK_USER,
    GROUND_CHECK_TARGET,
};

struct TypeBasedHalverInfo {
    u32 statusField;
    enum Volatile volatileStatus;
    enum StringID effectString;
};

struct MoveInfo
{
    const u8 *name;
    const u8 *description;
    enum BattleMoveEffects effect;
    enum Type type;
    enum DamageCategory category:2;
    u16 power:9;    // up to 511
    // end of word
    u16 accuracy:7;
    u16 target:9;
    u8 pp;
    union {
        u8 effect;
        u8 powerOverride;
    } zMove;
    // end of word
    s32 priority:4;
    u32 strikeCount:4; // Max 15 hits. Defaults to 1 if not set. May apply its effect on each hit.
    u32 multiHit:1; // Takes precedence over strikeCount
    u32 explosion:1;
    u32 criticalHitStage:2;
    bool32 alwaysCriticalHit:1;
    u32 numAdditionalEffects:3; // limited to 7

    // Flags
    bool32 makesContact:1;
    bool32 ignoresProtect:1;
    bool32 magicCoatAffected:1;
    bool32 snatchAffected:1;
    bool32 ignoresKingsRock:1;
    bool32 punchingMove:1;
    bool32 bitingMove:1;
    bool32 pulseMove:1;
    bool32 soundMove:1;
    bool32 ballisticMove:1;
    bool32 powderMove:1;
    bool32 danceMove:1;
    bool32 windMove:1;
    bool32 slicingMove:1;
    bool32 healingMove:1;
    bool32 minimizeDoubleDamage:1;
    // end of word
    bool32 ignoresTargetAbility:1;
    bool32 ignoresTargetDefenseEvasionStages:1;
    bool32 damagesUnderground:1;
    bool32 damagesUnderwater:1;
    bool32 damagesAirborne:1;
    bool32 damagesAirborneDoubleDamage:1;
    bool32 ignoreTypeIfFlyingAndUngrounded:1;
    bool32 thawsUser:1;
    bool32 ignoresSubstitute:1;
    bool32 forcePressure:1;
    bool32 cantUseTwice:1;
    bool32 alwaysHitsInRain:1;
    bool32 accuracy50InSun:1;
    bool32 alwaysHitsInHailSnow:1;
    bool32 alwaysHitsOnSameType:1; // Always hits if user is of same type as move
    bool32 noAffectOnSameTypeTarget:1; // Fails if target is of same type as move
    bool32 accDecreaseIfUserNotSameType:1; // Accuracy is increased by 10% if user is of same type as move
    bool32 padding1:15;
    // end of word

    // Ban flags
    bool32 gravityBanned:1;
    bool32 mirrorMoveBanned:1;
    bool32 meFirstBanned:1;
    bool32 mimicBanned:1;
    bool32 metronomeBanned:1;
    bool32 copycatBanned:1;
    bool32 assistBanned:1; // Matches same moves as copycatBanned + semi-invulnerable moves and Mirror Coat.
    bool32 sleepTalkBanned:1;
    bool32 instructBanned:1;
    bool32 encoreBanned:1;
    bool32 parentalBondBanned:1;
    bool32 skyBattleBanned:1;
    bool32 sketchBanned:1;
    bool32 dampBanned:1;
    //Other
    bool32 validApprenticeMove:1;
    u32 padding2:17;
    // end of word

    union {
        struct {
            u16 stringId;
            enum SemiInvulnerableState state:8;
            enum BattleWeather weather:8;
        } twoTurnAttack;
        struct {
            enum Species species;
            u16 power:9;
            u16 numOfHits:7;
        } speciesPowerOverride;
        struct {
            u16 damagePercent:12;
            u16 damageCategories:4; // bit field
        } reflectDamage;
        struct {
            enum BattleTerrain terrain:8;
            u32 percent:13;
            enum TerrainGroundCheck groundCheck:2;
            u32 hitsBothFoes:1;
            u32 padding:8;
        } terrainBoost;
        struct {
            u16 comboMove;
            u16 resultMove;
        } pledge;
        u32 protectMethod;
        u32 status;
        u32 moveProperty;
        u32 holdEffect;
        u32 type;
        u32 fixedDamage;
        u32 damagePercentage;
        u32 recoilPercentage;
        u32 secondaryEffectChance;
        u32 nonVolatileStatus;
        u32 overwriteAbility;
        u32 weatherType;
        u32 terrainType;
    } argument; // argument field for EFFECTS

    // primary/secondary effects
    const struct AdditionalEffect *additionalEffects;

    // contest parameters
    u8 contestEffect;
    u8 contestCategory:3;
    u8 contestComboStarterId;
    u8 contestComboMoves[MAX_COMBO_MOVES];
    const u8 *battleAnimScript;
};

extern const struct MoveInfo gMovesInfo[MOVES_COUNT_ALL];
extern const u8 gNotDoneYetDescription[];
extern const struct BattleMoveEffect gBattleMoveEffects[];

// A move effect's row. The table grows at run time (gADMG_RegistryCounts.moveEffects); an effect it does not have reads
// as EFFECT_PLACEHOLDER, as an invalid move reads as MOVE_NONE.
SHARED_INLINE const struct BattleMoveEffect *GetBattleMoveEffectInfo(enum BattleMoveEffects effect)
{
    assertf(IsBattleMoveEffectValid(effect), "invalid move effect: %d", effect)
    {
        return &gBattleMoveEffects[EFFECT_PLACEHOLDER];
    }

    return &gBattleMoveEffects[effect];
}


SHARED_INLINE enum Move SanitizeAddedMoveId(enum Move moveId)
{
    assertf(IsMoveIdValid(moveId), "invalid move: %d", moveId)
    {
        return MOVE_NONE;
    }

    return moveId;
}

SHARED_INLINE enum Move SanitizeMoveId(enum Move moveId)
{
    // Every built-in move is valid, so only an added one needs the registry: the AI looks up moves all the time. A mod
    // that wants to refuse a built-in move hooks this function, not IsMoveIdValid.
    if (moveId < MOVES_COUNT_ALL)
        return moveId;

    return SanitizeAddedMoveId(moveId);
}

SHARED_INLINE const u8 *GetMoveName(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].name;
}

SHARED_INLINE enum BattleMoveEffects GetMoveEffect(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].effect;
}

SHARED_INLINE const u8 *GetMoveDescription(enum Move moveId)
{
    moveId = SanitizeMoveId(moveId);
    if (GetMoveEffect(moveId) == EFFECT_PLACEHOLDER)
        return gNotDoneYetDescription;
    return gMovesInfo[moveId].description;
}

SHARED_INLINE enum Type GetMoveType(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].type;
}

SHARED_INLINE enum DamageCategory GetMoveCategory(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].category;
}

SHARED_INLINE u32 GetMovePower(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].power;
}

SHARED_INLINE u32 GetMoveAccuracy(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].accuracy;
}

SHARED_INLINE enum MoveTarget GetMoveTarget(enum Move moveId)
{
    moveId = SanitizeMoveId(moveId);
    enum MoveTarget target = gMovesInfo[moveId].target;
    assertf(target != TARGET_SMART || gMovesInfo[moveId].strikeCount > 1, "Smart target requires strikeCount > 1: %S", gMovesInfo[moveId].name);
    return target;
}

SHARED_INLINE u32 GetMovePP(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].pp;
}

SHARED_INLINE enum ZEffect GetMoveZEffect(enum Move moveId)
{
    moveId = SanitizeMoveId(moveId);
    assertf(GetMoveCategory(moveId) == DAMAGE_CATEGORY_STATUS, "not a status move: %S", gMovesInfo[moveId].name);
    return gMovesInfo[moveId].zMove.effect;
}

SHARED_INLINE u32 GetMoveZPowerOverride(enum Move moveId)
{
    moveId = SanitizeMoveId(moveId);
    assertf(GetMoveCategory(moveId) != DAMAGE_CATEGORY_STATUS, "not a damaging move: %S", gMovesInfo[moveId].name);
    return gMovesInfo[moveId].zMove.powerOverride;
}

SHARED_INLINE s32 GetMovePriority(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].priority;
}

SHARED_INLINE u32 GetMoveStrikeCount(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].strikeCount;
}

SHARED_INLINE u32 IsMultiHitMove(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].multiHit;
}

SHARED_INLINE u32 IsExplosionMove(enum Move move)
{
    return gMovesInfo[SanitizeMoveId(move)].explosion;
}

SHARED_INLINE u32 GetMoveCriticalHitStage(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].criticalHitStage;
}

SHARED_INLINE bool32 MoveAlwaysCrits(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].alwaysCriticalHit;
}

SHARED_INLINE u32 GetMoveAdditionalEffectCount(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].numAdditionalEffects;
}

SHARED_INLINE bool32 MoveMakesContact(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].makesContact;
}

SHARED_INLINE bool32 MoveIgnoresProtect(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].ignoresProtect;
}

SHARED_INLINE bool32 MoveCanBeBouncedBack(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].magicCoatAffected;
}

SHARED_INLINE bool32 MoveCanBeSnatched(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].snatchAffected;
}

SHARED_INLINE bool32 MoveIgnoresKingsRock(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].ignoresKingsRock;
}

SHARED_INLINE bool32 IsPunchingMove(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].punchingMove;
}

SHARED_INLINE bool32 IsBitingMove(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].bitingMove;
}

SHARED_INLINE bool32 IsPulseMove(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].pulseMove;
}

SHARED_INLINE bool32 IsSoundMove(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].soundMove;
}

SHARED_INLINE bool32 IsBallisticMove(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].ballisticMove;
}

SHARED_INLINE bool32 IsPowderMove(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].powderMove;
}

SHARED_INLINE bool32 IsDanceMove(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].danceMove;
}

SHARED_INLINE bool32 IsWindMove(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].windMove;
}

SHARED_INLINE bool32 IsSlicingMove(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].slicingMove;
}

SHARED_INLINE bool32 IsHealingMove(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].healingMove;
}

SHARED_INLINE bool32 MoveIncreasesPowerToMinimizedTargets(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].minimizeDoubleDamage;
}

SHARED_INLINE bool32 MoveIgnoresTargetAbility(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].ignoresTargetAbility;
}

SHARED_INLINE bool32 MoveIgnoresDefenseEvasionStages(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].ignoresTargetDefenseEvasionStages;
}

SHARED_INLINE bool32 MoveDamagesUnderground(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].damagesUnderground;
}

SHARED_INLINE bool32 MoveDamagesUnderWater(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].damagesUnderwater;
}

SHARED_INLINE bool32 MoveDamagesAirborne(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].damagesAirborne;
}

SHARED_INLINE bool32 MoveDamagesAirborneDoubleDamage(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].damagesAirborneDoubleDamage;
}

SHARED_INLINE bool32 MoveIgnoresTypeIfFlyingAndUngrounded(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].ignoreTypeIfFlyingAndUngrounded;
}

SHARED_INLINE bool32 MoveThawsUser(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].thawsUser;
}

SHARED_INLINE bool32 MoveIgnoresSubstitute(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].ignoresSubstitute;
}

SHARED_INLINE bool32 MoveForcesPressure(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].forcePressure;
}

SHARED_INLINE bool32 MoveCantBeUsedTwice(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].cantUseTwice;
}

SHARED_INLINE bool32 MoveAlwaysHitsInRain(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].alwaysHitsInRain;
}

SHARED_INLINE bool32 MoveHas50AccuracyInSun(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].accuracy50InSun;
}

SHARED_INLINE bool32 MoveAlwaysHitsInHailSnow(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].alwaysHitsInHailSnow;
}

SHARED_INLINE bool32 MoveAlwaysHitsOnSameType(enum Move moveId)
{
    #if TESTING
    if (moveId == MOVE_TOXIC && GetConfig(B_TOXIC_NEVER_MISS) < GEN_6)
       return FALSE;
    #endif
    return gMovesInfo[SanitizeMoveId(moveId)].alwaysHitsOnSameType;
}

SHARED_INLINE bool32 MoveHasNoEffectOnSameType(enum Move moveId)
{
    #if TESTING
    if (moveId == MOVE_SHEER_COLD && GetConfig(B_SHEER_COLD_IMMUNITY) < GEN_7)
       return FALSE;
    #endif
    return gMovesInfo[SanitizeMoveId(moveId)].noAffectOnSameTypeTarget;
}

SHARED_INLINE bool32 MoveDecreasesAccIfUserNotSameType(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].accDecreaseIfUserNotSameType;
}

SHARED_INLINE bool32 IsMoveGravityBanned(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].gravityBanned;
}

SHARED_INLINE bool32 IsMoveMirrorMoveBanned(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].mirrorMoveBanned;
}

SHARED_INLINE bool32 IsMoveMeFirstBanned(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].meFirstBanned;
}

SHARED_INLINE bool32 IsMoveMimicBanned(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].mimicBanned;
}

SHARED_INLINE bool32 IsMoveMetronomeBanned(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].metronomeBanned;
}

SHARED_INLINE bool32 IsMoveCopycatBanned(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].copycatBanned;
}

SHARED_INLINE bool32 IsMoveAssistBanned(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].assistBanned;
}

SHARED_INLINE bool32 IsMoveSleepTalkBanned(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].sleepTalkBanned;
}

SHARED_INLINE bool32 IsMoveInstructBanned(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].instructBanned;
}

SHARED_INLINE bool32 IsMoveEncoreBanned(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].encoreBanned;
}

SHARED_INLINE bool32 IsMoveParentalBondBanned(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].parentalBondBanned;
}

SHARED_INLINE bool32 IsMoveSkyBattleBanned(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].skyBattleBanned;
}

SHARED_INLINE bool32 IsMoveSketchBanned(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].sketchBanned;
}

SHARED_INLINE bool32 IsMoveDampBanned(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].dampBanned;
}

SHARED_INLINE bool32 IsValidApprenticeMove(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].validApprenticeMove;
}

SHARED_INLINE u32 GetMoveTwoTurnAttackStringId(enum Move moveId)
{
    moveId = SanitizeMoveId(moveId);
    enum BattleMoveEffects effect = gMovesInfo[moveId].effect;
    assertf(GetBattleMoveEffectInfo(effect)->twoTurnEffect, "not a two-turn move: %S", gMovesInfo[moveId].name);
    return gMovesInfo[moveId].argument.twoTurnAttack.stringId;
}

SHARED_INLINE u32 GetTwoTurnMoveSemiInvulnerability(enum Move moveId)
{
    moveId = SanitizeMoveId(moveId);
    enum BattleMoveEffects effect = gMovesInfo[moveId].effect;
    // Check semiInvulnerableEffect so added effects can use this helper too
    // EFFECT_SEMI_INVULNERABLE and EFFECT_SKY_DROP both set it
    assertf(GetBattleMoveEffectInfo(effect)->semiInvulnerableEffect, "not a two-turn move with status: %S", gMovesInfo[moveId].name);
    return gMovesInfo[moveId].argument.twoTurnAttack.state;
}

SHARED_INLINE u32 GetTwoTurnMoveWeather(enum Move moveId)
{
    moveId = SanitizeMoveId(moveId);
    enum BattleMoveEffects effect = gMovesInfo[moveId].effect;
    // Added effects can use this helper with twoTurnEffect set
    // EFFECT_TWO_TURNS_ATTACK, EFFECT_SOLAR_BEAM, EFFECT_SEMI_INVULNERABLE and EFFECT_GEOMANCY set it too; Sky Drop doesn't use weather
    assertf(GetBattleMoveEffectInfo(effect)->twoTurnEffect && effect != EFFECT_SKY_DROP, "not a two-turn move with weather: %S", gMovesInfo[moveId].name);
    return gMovesInfo[moveId].argument.twoTurnAttack.weather;
}

// Two-turn helpers support effect flags
#define ADMG_TWO_TURN_EFFECT_FLAGS 1

// Let the AI recognize added effects with semiInvulnerableEffect, like Fly, Dig and Dive
// Keep Sky Drop excluded here to preserve upstream's behavior at each call site
SHARED_INLINE bool32 IsSemiInvulnerableTwoTurnEffect(enum BattleMoveEffects effect)
{
    return GetBattleMoveEffectInfo(effect)->semiInvulnerableEffect && effect != EFFECT_SKY_DROP;
}

SHARED_INLINE enum Species GetMoveSpeciesPowerOverride_Species(enum Move moveId)
{
    moveId = SanitizeMoveId(moveId);
    assertf(gMovesInfo[moveId].effect == EFFECT_SPECIES_POWER_OVERRIDE, "not a species power override move: %S", GetMoveName(moveId));
    return gMovesInfo[SanitizeMoveId(moveId)].argument.speciesPowerOverride.species;
}

SHARED_INLINE u32 GetMoveSpeciesPowerOverride_Power(enum Move moveId)
{
    moveId = SanitizeMoveId(moveId);
    assertf(gMovesInfo[moveId].effect == EFFECT_SPECIES_POWER_OVERRIDE, "not a species power override move: %S", GetMoveName(moveId));
    return gMovesInfo[SanitizeMoveId(moveId)].argument.speciesPowerOverride.power;
}

SHARED_INLINE u32 GetMoveSpeciesPowerOverride_NumOfHits(enum Move moveId)
{
    moveId = SanitizeMoveId(moveId);
    assertf(gMovesInfo[moveId].effect == EFFECT_SPECIES_POWER_OVERRIDE, "not a species power override move: %S", GetMoveName(moveId));
    return gMovesInfo[SanitizeMoveId(moveId)].argument.speciesPowerOverride.numOfHits;
}

SHARED_INLINE u32 GetMoveReflectDamage_DamagePercent(enum Move moveId)
{
    moveId = SanitizeMoveId(moveId);
    assertf(gMovesInfo[moveId].effect == EFFECT_REFLECT_DAMAGE, "not a damage reflection move: %S", GetMoveName(moveId));
    return gMovesInfo[SanitizeMoveId(moveId)].argument.reflectDamage.damagePercent;
}

SHARED_INLINE u32 GetMoveReflectDamage_DamageCategories(enum Move moveId)
{
    moveId = SanitizeMoveId(moveId);
    assertf(gMovesInfo[moveId].effect == EFFECT_REFLECT_DAMAGE, "not a damage reflection move: %S", GetMoveName(moveId));
    return gMovesInfo[SanitizeMoveId(moveId)].argument.reflectDamage.damageCategories;
}

SHARED_INLINE enum BattleTerrain GetMoveTerrainBoost_Terrain(enum Move moveId)
{
    moveId = SanitizeMoveId(moveId);
    assertf(gMovesInfo[moveId].effect == EFFECT_TERRAIN_BOOST, "not a terrain boosted move: %S", GetMoveName(moveId));
    return gMovesInfo[moveId].argument.terrainBoost.terrain;
}

SHARED_INLINE u32 GetMoveTerrainBoost_Percent(enum Move moveId)
{
    moveId = SanitizeMoveId(moveId);
    assertf(gMovesInfo[moveId].effect == EFFECT_TERRAIN_BOOST, "not a terrain boosted move: %S", GetMoveName(moveId));
    return gMovesInfo[moveId].argument.terrainBoost.percent;
}

SHARED_INLINE enum TerrainGroundCheck GetMoveTerrainBoost_GroundCheck(enum Move moveId)
{
    moveId = SanitizeMoveId(moveId);
    assertf(gMovesInfo[moveId].effect == EFFECT_TERRAIN_BOOST, "not a terrain boosted move: %S", GetMoveName(moveId));
    return gMovesInfo[moveId].argument.terrainBoost.groundCheck;
}

SHARED_INLINE bool32 GetMoveTerrainBoost_HitsBothFoes(enum Move moveId)
{
    moveId = SanitizeMoveId(moveId);
    assertf(gMovesInfo[moveId].effect == EFFECT_TERRAIN_BOOST, "not a terrain boosted move: %S", GetMoveName(moveId));
    return gMovesInfo[moveId].argument.terrainBoost.hitsBothFoes;
}

SHARED_INLINE enum Move GetPledgeComboMove(enum Move moveId)
{
    moveId = SanitizeMoveId(moveId);
    assertf(gMovesInfo[moveId].effect == EFFECT_PLEDGE, "not a pledge move: %S", GetMoveName(moveId));
    return gMovesInfo[moveId].argument.pledge.comboMove;
}

SHARED_INLINE enum Move GetPledgeResultMove(enum Move moveId)
{
    moveId = SanitizeMoveId(moveId);
    assertf(gMovesInfo[moveId].effect == EFFECT_PLEDGE, "not a pledge move: %S", GetMoveName(moveId));
    return gMovesInfo[moveId].argument.pledge.resultMove;
}

SHARED_INLINE enum ProtectMethod GetMoveProtectMethod(enum Move moveId)
{
    moveId = SanitizeMoveId(moveId);
    enum BattleMoveEffects effect = gMovesInfo[moveId].effect;
    assertf(effect == EFFECT_PROTECT || effect == EFFECT_ENDURE || effect == EFFECT_MAT_BLOCK, "not a protect move: %S", GetMoveName(moveId));
    return gMovesInfo[moveId].argument.protectMethod;
}

SHARED_INLINE u32 GetMoveEffectArg_Status(enum Move moveId)
{
    // Forward-declared here because 'include/battle_util.h' includes
    // this file.
    extern bool32 MoveHasAdditionalEffect(enum Move move, enum MoveEffect moveEffect);

    moveId = SanitizeMoveId(moveId);
    enum BattleMoveEffects effect = gMovesInfo[moveId].effect;
    assertf(effect == EFFECT_FOCUS_ENERGY || effect == EFFECT_DOUBLE_POWER_ON_ARG_STATUS || MoveHasAdditionalEffect(moveId, MOVE_EFFECT_REMOVE_STATUS), "not a move with status: %S", gMovesInfo[moveId].name);
    return gMovesInfo[moveId].argument.status;
}

SHARED_INLINE u32 GetMoveStatusOnStatChange(enum Move moveId)
{
    moveId = SanitizeMoveId(moveId);
    assertf(gMovesInfo[moveId].effect == EFFECT_STAT_CHANGE_ON_STATUS, "not a stat change on status move: %S", gMovesInfo[moveId].name);
    return gMovesInfo[moveId].argument.status;
}

SHARED_INLINE u32 GetMoveEffectArg_MoveProperty(enum Move moveId)
{
    moveId = SanitizeMoveId(moveId);
    enum BattleMoveEffects effect = gMovesInfo[moveId].effect;
    assertf(effect == EFFECT_FIRST_TURN_ONLY || effect == EFFECT_HEAL_PULSE, "not a move with moveProperty: %S", gMovesInfo[moveId].name);
    return gMovesInfo[SanitizeMoveId(moveId)].argument.moveProperty;
}

SHARED_INLINE enum HoldEffect GetMoveEffectArg_HoldEffect(enum Move moveId)
{
    moveId = SanitizeMoveId(moveId);
    enum BattleMoveEffects effect = gMovesInfo[moveId].effect;
    assertf(effect == EFFECT_CHANGE_TYPE_ON_ITEM, "not a move with a hold effect: %S", gMovesInfo[moveId].name);
    return gMovesInfo[moveId].argument.holdEffect;
}

SHARED_INLINE enum Type GetMoveArgType(enum Move moveId)
{
    moveId = SanitizeMoveId(moveId);
    enum BattleMoveEffects effect = gMovesInfo[moveId].effect;
    assertf(effect == EFFECT_OVERWRITE_TYPE
         || effect == EFFECT_TWO_TYPED_MOVE
         || effect == EFFECT_THIRD_TYPE
         || effect == EFFECT_SUPER_EFFECTIVE_ON_ARG
         || effect == EFFECT_FAIL_IF_NOT_ARG_TYPE
         || effect == EFFECT_FLOWER_SHIELD
         || effect == EFFECT_ROTOTILLER, "not a move with a type: %S", gMovesInfo[moveId].name);
    return gMovesInfo[moveId].argument.type;
}

SHARED_INLINE u32 GetMoveFixedHPDamage(enum Move moveId)
{
    moveId = SanitizeMoveId(moveId);
    assertf(gMovesInfo[moveId].effect == EFFECT_FIXED_HP_DAMAGE, "not a fixed-damage move: %S", gMovesInfo[moveId].name);
    return gMovesInfo[moveId].argument.fixedDamage;
}

SHARED_INLINE u32 GetMoveRecoil(enum Move moveId)
{
    moveId = SanitizeMoveId(moveId);
    assertf(gMovesInfo[moveId].effect == EFFECT_RECOIL, "not a recoil move: %S", gMovesInfo[moveId].name);
    return gMovesInfo[moveId].argument.recoilPercentage;
}

SHARED_INLINE u32 GetMoveSecondaryEffectChance(enum Move moveId)
{
    moveId = SanitizeMoveId(moveId);
    assertf(gMovesInfo[moveId].effect == EFFECT_SECRET_POWER, "not a move with a secondary effect chance argument: %S", GetMoveName(moveId));
    return gMovesInfo[moveId].argument.secondaryEffectChance;
}

SHARED_INLINE enum MoveEffect GetMoveNonVolatileStatus(enum Move move)
{
    move = SanitizeMoveId(move);
    switch (GetMoveEffect(move))
    {
    case EFFECT_NON_VOLATILE_STATUS:
    case EFFECT_YAWN:
    case EFFECT_DARK_VOID:
        return gMovesInfo[move].argument.nonVolatileStatus;
    default:
        return MOVE_EFFECT_NONE;
    }
}

SHARED_INLINE u32 GetMoveDamagePercentage(enum Move move)
{
    move = SanitizeMoveId(move);
    assertf(gMovesInfo[move].effect == EFFECT_FIXED_PERCENT_DAMAGE, "not a percentage-damage move: %S", gMovesInfo[move].name);
    return gMovesInfo[move].argument.damagePercentage;
}

SHARED_INLINE enum Ability GetMoveOverwriteAbility(enum Move move)
{
    move = SanitizeMoveId(move);
    assertf(gMovesInfo[move].effect == EFFECT_OVERWRITE_ABILITY, "not a move that overwrites abilities: %S", gMovesInfo[move].name);
    return gMovesInfo[move].argument.overwriteAbility;
}

SHARED_INLINE enum BattleWeather GetMoveWeatherType(enum Move move)
{
    assertf(gMovesInfo[move].effect == EFFECT_WEATHER || gMovesInfo[move].effect == EFFECT_WEATHER_AND_SWITCH, "not a move that sets weather: %S", gMovesInfo[move].name);
    return gMovesInfo[SanitizeMoveId(move)].argument.weatherType;
}

SHARED_INLINE enum BattleTerrain GetMoveTerrainType(enum Move move)
{
    assertf(gMovesInfo[move].effect == EFFECT_TERRAIN, "not a move that sets terrain: %S", gMovesInfo[move].name);
    return gMovesInfo[SanitizeMoveId(move)].argument.terrainType;
}

SHARED_INLINE const struct AdditionalEffect *GetMoveAdditionalEffectById(enum Move moveId, u32 effect)
{
    return &gMovesInfo[SanitizeMoveId(moveId)].additionalEffects[effect];
}

SHARED_INLINE u32 GetMoveContestEffect(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].contestEffect;
}

SHARED_INLINE enum ContestCategories GetMoveContestCategory(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].contestCategory;
}

SHARED_INLINE u32 GetMoveContestComboStarter(enum Move moveId)
{
    return gMovesInfo[SanitizeMoveId(moveId)].contestComboStarterId;
}

SHARED_INLINE u32 GetMoveContestComboMoves(enum Move moveId, u32 comboMove)
{
    return gMovesInfo[SanitizeMoveId(moveId)].contestComboMoves[comboMove];
}

SHARED_INLINE const u8 *GetMoveAnimationScript(enum Move moveId)
{
    moveId = SanitizeMoveId(moveId);
    assertf(gMovesInfo[moveId].battleAnimScript, "No animation for %S", gMovesInfo[moveId].name)
    {
        return gMovesInfo[MOVE_NONE].battleAnimScript;
    }
    return gMovesInfo[moveId].battleAnimScript;
}

// The script of an effect a mod added, or NULL for upstream's built-in effects, which run in C
SHARED_INLINE const u8 *GetMoveBattleScript(enum Move moveId)
{
    return GetBattleMoveEffectInfo(GetMoveEffect(SanitizeMoveId(moveId)))->battleScript;
}

#endif // GUARD_MOVES_H
