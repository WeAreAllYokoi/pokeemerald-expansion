#include "global.h"
#include "random.h"
#include "battle_main.h"
#include "constants/event_objects.h"
#include "constants/songs.h"
#include "constants/vars.h"

// A build with more built-in rows than fit below a kind's first added ID stops here
// Before a hack's first release, raise that start in admg_registry.h. Afterwards, saves hold IDs counted from it
STATIC_ASSERT(NUM_SPECIES < FIRST_ADDED_SPECIES, builtInSpeciesReachFirstAddedSpecies);
STATIC_ASSERT(MOVES_COUNT_ALL <= FIRST_ADDED_MOVE, builtInMovesReachFirstAddedMove);
STATIC_ASSERT(ITEMS_COUNT < FIRST_ADDED_ITEM, builtInItemsReachFirstAddedItem);
STATIC_ASSERT(ABILITIES_COUNT <= FIRST_ADDED_ABILITY, builtInAbilitiesReachFirstAddedAbility);
STATIC_ASSERT(NUMBER_OF_MON_TYPES <= FIRST_ADDED_TYPE, builtInTypesReachFirstAddedType);
STATIC_ASSERT(NUM_NATURES <= FIRST_ADDED_NATURE, builtInNaturesReachFirstAddedNature);
STATIC_ASSERT(TRAINER_CLASS_COUNT <= FIRST_ADDED_TRAINER_CLASS, builtInTrainerClassesReachFirstAddedTrainerClass);
STATIC_ASSERT(NATIONAL_DEX_COUNT < FIRST_ADDED_NATIONAL_DEX, builtInDexNumbersReachFirstAddedNationalDex);
STATIC_ASSERT(NUM_BATTLE_MOVE_EFFECTS <= FIRST_ADDED_MOVE_EFFECT, builtInMoveEffectsReachFirstAddedMoveEffect);
STATIC_ASSERT(LAST_SONG < FIRST_ADDED_SONG, builtInSongsReachFirstAddedSong);
STATIC_ASSERT(WEATHER_COUNT <= FIRST_ADDED_WEATHER, builtInWeathersReachFirstAddedWeather);
// Values just past the built-in rows with a meaning of their own
STATIC_ASSERT(MOVE_RANDOM_TEACHABLE < FIRST_ADDED_MOVE, randomTeachableMoveIsNoAddedMove);
STATIC_ASSERT(MOVE_DEFAULT > LAST_ADDED_MOVE, defaultMoveIsNoAddedMove);
STATIC_ASSERT((NATURE_MAY_SYNCHRONIZE) < FIRST_ADDED_NATURE, synchronizedNatureIsNoAddedNature);
STATIC_ASSERT(BALL_RANDOM < FIRST_ADDED_BALL, randomBallIsNoAddedBall);
// GetTrainerPicTag gives built-in back pictures the tags from TRAINER_PIC_COUNT
STATIC_ASSERT(2 * TRAINER_PIC_COUNT <= FIRST_ADDED_TRAINER_PIC, builtInTrainerPicTagsReachFirstAddedTrainerPic);
STATIC_ASSERT(LAST_ADDED_TRAINER_PIC < TAG_NONE, addedTrainerPicsHaveATag);
STATIC_ASSERT((LAST_ADDED_SPECIES & ~OBJ_EVENT_MON_SPECIES_MASK) == 0, addedSpeciesFitGraphicsIds);
STATIC_ASSERT(LAST_ADDED_ITEM < VARS_START && LAST_ADDED_MOVE < VARS_START && LAST_ADDED_SONG < VARS_START, addedIdsAreNoVariables);

// Graphics added before the dynamic IDs could reach their numbers
STATIC_ASSERT(NUM_OBJ_EVENT_GFX_BEFORE_VARS < OBJ_EVENT_GFX_VARS, objectGraphicsReachDynamicGraphics);
STATIC_ASSERT(NUM_OBJ_EVENT_GFX <= FIRST_ADDED_OBJ_EVENT_GFX, builtInObjectGraphicsReachFirstAddedObjectGraphics);

u32 ADMG_RandomSpecies(u32 first, u32 baseEnd)
{
    // Combine the requested base range with the added species range
    u32 added = ADDED_ROWS(RUNTIME_SPECIES_COUNT, FIRST_ADDED_SPECIES);
    u32 range = baseEnd - first + added;
    u32 species = first + ((range <= 0x10000) ? Random() % range : Random32() % range);
    return species < baseEnd ? species : species - baseEnd + FIRST_ADDED_SPECIES;
}

u16 ADMG_TypeChartEntry(u32 atkType, u32 defType)
{
    return ((const uq4_12_t *)gTypeEffectivenessTable)[atkType * RUNTIME_TYPES_COUNT + defType];
}
