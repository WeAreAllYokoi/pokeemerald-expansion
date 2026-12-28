#ifndef GUARD_ADMG_REGISTRY_H
#define GUARD_ADMG_REGISTRY_H

// ADMG-101 extensible content registries.
//
// Each content table uses 32-bit IDs, with built-in rows followed by rows added at run time
// Added rows start at a fixed ID, FIRST_ADDED_<KIND>, whatever the base count is: a save records the IDs of added
// rows, so the start must never change once a build has shipped. The IDs between the last built-in row and the start
// are the gap, room for built-in rows of later builds. They hold placeholder rows, and no row refers to them
// The native registry relocates the tables and writes these counts before the game starts
// With no added content, the default counts cover the built-in rows

#include "constants/moves.h"
#include "constants/items.h"
#include "constants/abilities.h"
#include "constants/trainers.h"
#include "constants/pokedex.h"
#include "constants/pokeball.h"
#include "constants/weather.h"
#include "constants/battle_move_effects.h"

struct ADMG_RegistryCounts
{
    u32 species;        // Rows of gSpeciesInfo, including SPECIES_EGG (= NUM_SPECIES)
    u32 moves;          // Rows of gMovesInfo
    u32 items;          // Rows of gItemsInfo
    u32 abilities;      // Rows of gAbilitiesInfo
    u32 types;          // Rows of gTypesInfo, and the row length of gTypeEffectivenessTable
    u32 natures;        // Rows of gNaturesInfo
    u32 trainerClasses; // Rows of gTrainerClasses
    u32 trainerPics;    // Rows of gTrainerPicInfo
    u32 addedTrainers;  // Rows per difficulty of gADMG_AddedTrainers: the trainers added at run time
    u32 nationalDex;    // National Pokédex numbers, including NATIONAL_DEX_NONE
    u32 moveEffects;    // Rows of gBattleMoveEffects
    u32 addedMaps;      // Rows of gADMG_AddedMaps: the maps added at run time, from FIRST_ADDED_MAP
    u32 addedLayouts;   // Rows of gADMG_AddedLayouts: the layouts added at run time, from FIRST_ADDED_LAYOUT
    u32 addedMapSections;   // Rows of gADMG_AddedMapSections, from FIRST_ADDED_MAPSEC
    u32 addedHealLocations; // Rows of gADMG_AddedHealLocations, from FIRST_ADDED_HEAL_LOCATION
    u32 addedObjectEventGraphics; // Rows of gADMG_AddedObjectEventGraphics, from FIRST_ADDED_OBJ_EVENT_GFX
    u32 addedObjectEventPalettes; // Rows of gADMG_AddedObjectEventPalettes, tags from FIRST_ADDED_OBJ_EVENT_PAL_TAG
    u32 addedBalls; // Rows of gADMG_AddedBalls, from FIRST_ADDED_BALL
    u32 addedSongs; // Numbers given to added songs, from FIRST_ADDED_SONG. gSongTable has no rows for them
    u32 addedWeathers; // Rows of gADMG_AddedWeathers, from FIRST_ADDED_WEATHER
};

// Keep the defaults in a separate source file so callers read the counts from ROM
extern const struct ADMG_RegistryCounts gADMG_RegistryCounts;

// The first added ID of the kinds loops go through (NEXT_SPECIES_ID and the others)
struct ADMG_FirstAddedIds
{
    u32 species;
    u32 types;
    u32 items;
};

extern const struct ADMG_FirstAddedIds gADMG_FirstAddedIds;

#define RUNTIME_SPECIES_COUNT          (gADMG_RegistryCounts.species)
#define RUNTIME_MOVES_COUNT            (gADMG_RegistryCounts.moves)
#define RUNTIME_ITEMS_COUNT            (gADMG_RegistryCounts.items)
#define RUNTIME_ABILITIES_COUNT        (gADMG_RegistryCounts.abilities)
#define RUNTIME_TYPES_COUNT            (gADMG_RegistryCounts.types)
#define RUNTIME_NATURES_COUNT          (gADMG_RegistryCounts.natures)
#define RUNTIME_TRAINER_CLASSES_COUNT  (gADMG_RegistryCounts.trainerClasses)
#define RUNTIME_TRAINER_PICS_COUNT     (gADMG_RegistryCounts.trainerPics)
#define RUNTIME_ADDED_TRAINERS_COUNT   (gADMG_RegistryCounts.addedTrainers)
#define RUNTIME_NATIONAL_DEX_COUNT     (gADMG_RegistryCounts.nationalDex)
// How many digits a National Pokédex number needs. Those that mods add have four
#define NATIONAL_DEX_DIGITS            (RUNTIME_NATIONAL_DEX_COUNT > 1000 ? 4 : 3)
#define RUNTIME_MOVE_EFFECTS_COUNT     (gADMG_RegistryCounts.moveEffects)
#define RUNTIME_ADDED_MAPS_COUNT       (gADMG_RegistryCounts.addedMaps)
#define RUNTIME_ADDED_LAYOUTS_COUNT    (gADMG_RegistryCounts.addedLayouts)
#define RUNTIME_ADDED_MAPSECS_COUNT    (gADMG_RegistryCounts.addedMapSections)
#define RUNTIME_ADDED_HEAL_LOCATIONS_COUNT (gADMG_RegistryCounts.addedHealLocations)
#define RUNTIME_ADDED_OBJ_EVENT_GFX_COUNT  (gADMG_RegistryCounts.addedObjectEventGraphics)
#define RUNTIME_ADDED_OBJ_EVENT_PALS_COUNT (gADMG_RegistryCounts.addedObjectEventPalettes)
#define RUNTIME_ADDED_BALLS_COUNT          (gADMG_RegistryCounts.addedBalls)
#define RUNTIME_ADDED_WEATHERS_COUNT       (gADMG_RegistryCounts.addedWeathers)

// src/admg_registry.c checks at build time that the built-in rows end below each start
// A LAST_ADDED_ value with no reason beside it is a chosen limit
#define FIRST_ADDED_SPECIES        2048
#define LAST_ADDED_SPECIES         4095   // An overworld graphics ID keeps OBJ_EVENT_MON and its flags above bit 11
#define FIRST_ADDED_MOVE           2048
#define LAST_ADDED_MOVE            0x3FFE // MOVE_DEFAULT is 0x3FFF
#define FIRST_ADDED_ITEM           2048   // A map's hidden item keeps 11 bits of its item, so it can't be an added one
#define LAST_ADDED_ITEM            0x3FFF // A script operand from VARS_START (0x4000) names a variable
#define FIRST_ADDED_ABILITY        1024
#define LAST_ADDED_ABILITY         0xFFFF
#define FIRST_ADDED_TYPE           32
#define LAST_ADDED_TYPE            63     // Sets of types are 64-bit masks
#define FIRST_ADDED_NATURE         32
#define LAST_ADDED_NATURE          255
#define FIRST_ADDED_TRAINER_CLASS  512
#define LAST_ADDED_TRAINER_CLASS   0xFFFF
#define FIRST_ADDED_TRAINER_PIC    1024
#define LAST_ADDED_TRAINER_PIC     0xFFFE // A front picture's ID is its sprite tag, and 0xFFFF is TAG_NONE
// Trainer IDs share 16 bits with partners and the special IDs of other battle kinds, so added trainers start above
// all of them.
#define FIRST_ADDED_TRAINER        0x10000
#define FIRST_ADDED_NATIONAL_DEX   2048
#define LAST_ADDED_NATIONAL_DEX    0xFFFE // 0xFFFF marks an empty line of the Pokédex's list
#define FIRST_ADDED_MOVE_EFFECT    1024
#define LAST_ADDED_MOVE_EFFECT     0xFFFF
// Layout IDs are 1-based; a script's layout operand below 0x10000 may name a variable, so added layouts start above.
#define FIRST_ADDED_LAYOUT         0x10000
// Above MAPSEC_NONE and the met locations 0xFD-0xFF that share map sections' values.
#define FIRST_ADDED_MAPSEC         0x100
#define LAST_ADDED_MAPSEC          0xFFF  // The sections of regions start at FIRST_REGION_MAPSEC (0x1000)
#define FIRST_ADDED_HEAL_LOCATION  0x100
// Reserve u16 graphics IDs 0x800-0xFFF for added object graphics
// These sit above the built-in graphics and graphics vars, below the Pokémon flag bits
#define FIRST_ADDED_OBJ_EVENT_GFX  0x800
#define MAX_ADDED_OBJ_EVENT_GFX    (0x1000 - FIRST_ADDED_OBJ_EVENT_GFX)
// Reserve palette tags 0x3000-0x3FFF for added object palettes
// This range is above the main 0x1100-0x11FF tags and below OBJ_EVENT_MON (0x4000)
#define FIRST_ADDED_OBJ_EVENT_PAL_TAG 0x3000
#define MAX_ADDED_OBJ_EVENT_PAL_TAGS  0x1000
// 28 (POKEBALL_COUNT) marks the trainer class's ball in trainer data, 29 (BALL_RANDOM) a random ball in Pokémon templates
#define FIRST_ADDED_BALL              32
// Added balls end at 63: catchAttempts and the reserved tag ranges below are sized for 64 IDs
#define BALL_ID_LIMIT                 64
#define MAX_ADDED_BALLS               (BALL_ID_LIMIT - FIRST_ADDED_BALL)
// Sprite and palette tags reserved for added balls, 64 each, indexed by ball ID: the ball's sprite from 0xF000, its open-animation particles from 0xF040
#define ADMG_BALL_GFX_TAG_BASE        0xF000
#define ADMG_BALL_PARTICLES_TAG_BASE  0xF040
#define ADMG_BALL_GFX_TAG(ball)       (ADMG_BALL_GFX_TAG_BASE + (ball))
#define ADMG_BALL_PARTICLES_TAG(ball) (ADMG_BALL_PARTICLES_TAG_BASE + (ball))
#define FIRST_ADDED_WEATHER           128
#define LAST_ADDED_WEATHER            255 // A save and a map header keep a weather in 8 bits

// Songs that mods add. gSongTable has no rows for these numbers or for the gap before them, so none may reach
// m4aSongNumStart, m4aSongNumStartOrChange or m4aSongNumStop: what adds songs has to pass a built-in one instead, also for
// a number that a save kept from a mod that's gone. PlayFanfare plays only the songs in sFanfares
#define FIRST_ADDED_SONG              0x1000
#define LAST_ADDED_SONG               0x3FFF // Commands such as setorcopyvar read VARS_START (0x4000) and up as a variable

// How many IDs a kind has been given, from its run-time count and its first added ID
#define ADDED_ROWS(count, first) ((count) > (first) ? (count) - (first) : 0)

// An ID is valid when a built-in row has it or it was given to an added row; the gap between them is not
SHARED_INLINE bool32 IsSpeciesIdValid(u32 species) { return species <= SPECIES_EGG || (species >= FIRST_ADDED_SPECIES && species < RUNTIME_SPECIES_COUNT); }
SHARED_INLINE bool32 IsMoveIdValid(u32 move) { return move < MOVES_COUNT_ALL || (move >= FIRST_ADDED_MOVE && move < RUNTIME_MOVES_COUNT); }
// Skip the built-in Z-Move and Max Move ranges; allow registered added moves
SHARED_INLINE bool32 IsRegularMoveId(u32 move) { return move < MOVES_COUNT || (move >= FIRST_ADDED_MOVE && move < RUNTIME_MOVES_COUNT); }
SHARED_INLINE bool32 IsItemIdValid(u32 item) { return item < ITEMS_COUNT || (item >= FIRST_ADDED_ITEM && item < RUNTIME_ITEMS_COUNT); }
SHARED_INLINE bool32 IsAbilityIdValid(u32 ability) { return ability < ABILITIES_COUNT || (ability >= FIRST_ADDED_ABILITY && ability < RUNTIME_ABILITIES_COUNT); }
SHARED_INLINE bool32 IsTypeIdValid(u32 type) { return type < NUMBER_OF_MON_TYPES || (type >= FIRST_ADDED_TYPE && type < RUNTIME_TYPES_COUNT); }
SHARED_INLINE bool32 IsNatureIdValid(u32 nature) { return nature < NUM_NATURES || (nature >= FIRST_ADDED_NATURE && nature < RUNTIME_NATURES_COUNT); }
SHARED_INLINE bool32 IsTrainerClassIdValid(u32 trainerClass) { return trainerClass < TRAINER_CLASS_COUNT || (trainerClass >= FIRST_ADDED_TRAINER_CLASS && trainerClass < RUNTIME_TRAINER_CLASSES_COUNT); }
SHARED_INLINE bool32 IsTrainerPicIdValid(u32 pic) { return pic < TRAINER_PIC_COUNT || (pic >= FIRST_ADDED_TRAINER_PIC && pic < RUNTIME_TRAINER_PICS_COUNT); }
SHARED_INLINE bool32 IsBattleMoveEffectValid(u32 effect) { return effect < NUM_BATTLE_MOVE_EFFECTS || (effect >= FIRST_ADDED_MOVE_EFFECT && effect < RUNTIME_MOVE_EFFECTS_COUNT); }
SHARED_INLINE u32 ADMG_RuntimeBallsEnd(void)
{
    u32 added = RUNTIME_ADDED_BALLS_COUNT;
    if (added == 0)
        return POKEBALL_COUNT;
    if (added > MAX_ADDED_BALLS)
        added = MAX_ADDED_BALLS;
    return FIRST_ADDED_BALL + added;
}
#define RUNTIME_BALLS_END ADMG_RuntimeBallsEnd()
SHARED_INLINE bool32 IsBallIdValid(u32 ball) { return ball < POKEBALL_COUNT || (ball >= FIRST_ADDED_BALL && ball < RUNTIME_BALLS_END); }

// Go from a kind's last built-in ID to its first added one in loops up to the run-time count
// Species also skip SPECIES_EGG
// Species, types and items read the first added ID from gADMG_FirstAddedIds: where the compiler sees a table and a
// fixed index past its built-in rows, it takes the row to be zero instead of reading the table the registry moved
#define NEXT_SPECIES_ID(i) ((i) + 1 == SPECIES_EGG ? gADMG_FirstAddedIds.species : (i) + 1)
#define NEXT_TYPE_ID(i)    ((i) + 1 == NUMBER_OF_MON_TYPES ? gADMG_FirstAddedIds.types : (i) + 1)
#define NEXT_ITEM_ID(i)    ((i) + 1 == ITEMS_COUNT ? gADMG_FirstAddedIds.items : (i) + 1)
#define NEXT_NATIONAL_DEX_NUMBER(i) ((i) == NATIONAL_DEX_COUNT ? FIRST_ADDED_NATIONAL_DEX : (i) + 1)
#define NEXT_BALL_ID(i)    ((i) + 1 == POKEBALL_COUNT ? FIRST_ADDED_BALL : (i) + 1)

// Native memory, where the platform places content and assets added at run time. Code that accepts a pointer only
// when it is in ROM accepts one here too.
#define ADMG_NATIVE_MEMORY_START 0x10000000
#define ADMG_NATIVE_MEMORY_END   0x80000000
SHARED_INLINE bool32 ADMG_IsNativeAddress(u32 address) { return address >= ADMG_NATIVE_MEMORY_START && address < ADMG_NATIVE_MEMORY_END; }

// Choose from [first, baseEnd), then the added species starting at FIRST_ADDED_SPECIES
// Keep the original Random() draw when no species have been added
u32 ADMG_RandomSpecies(u32 first, u32 baseEnd);
// Look up [attacker][defender] using the registered type count as the row width
u16 ADMG_TypeChartEntry(u32 atkType, u32 defType);

#endif // GUARD_ADMG_REGISTRY_H
