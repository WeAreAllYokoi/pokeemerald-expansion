#include "global.h"

// Built-in table sizes, for the native registry to update in ROM before startup
const struct ADMG_RegistryCounts gADMG_RegistryCounts =
{
    .species = NUM_SPECIES + 1,
    .moves = MOVES_COUNT_ALL,
    .items = ITEMS_COUNT,
    .abilities = ABILITIES_COUNT,
    .types = NUMBER_OF_MON_TYPES,
    .natures = NUM_NATURES,
    .trainerClasses = TRAINER_CLASS_COUNT,
    .trainerPics = TRAINER_PIC_COUNT,
    .addedTrainers = 0,
    .nationalDex = NATIONAL_DEX_COUNT + 1,
    .moveEffects = NUM_BATTLE_MOVE_EFFECTS,
    .addedMaps = 0,
    .addedLayouts = 0,
    .addedMapSections = 0,
    .addedHealLocations = 0,
    .addedObjectEventGraphics = 0,
    .addedObjectEventPalettes = 0,
    .addedBalls = 0,
    .addedSongs = 0,
    .addedWeathers = 0,
};

// Here, away from the loops that read it, so that the compiler can't put the numbers into them
const struct ADMG_FirstAddedIds gADMG_FirstAddedIds =
{
    .species = FIRST_ADDED_SPECIES,
    .types = FIRST_ADDED_TYPE,
    .items = FIRST_ADDED_ITEM,
};
