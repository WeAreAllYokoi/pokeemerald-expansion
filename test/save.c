#include "global.h"
#include "event_data.h"
#include "field_specials.h"
#include "hall_of_fame.h"
#include "mail.h"
#include "malloc.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "save.h"
#include "test/test.h"

// If you would like to ensure save compatibility, update the values below with those for your hack. You can find these through the debug menu.
// Please note that this simple check is not 100% foolproof, but should be able to catch most unintended shifts.
// ADMG-101's sizes: its save blocks are larger than upstream's by design (32-bit content IDs, its own save format).
#define T_SAVEBLOCK1_SIZE 27172
#define T_SAVEBLOCK2_SIZE 4664
#define T_SAVEBLOCK3_SIZE 4
#define T_POKEMONSTORAGE_SIZE 59760

TEST("SaveBlock1 is backwards compatible")
{
    EXPECT_EQ(sizeof(struct SaveBlock1), T_SAVEBLOCK1_SIZE);
}

TEST("SaveBlock2 is backwards compatible")
{
    EXPECT_EQ(sizeof(struct SaveBlock2), T_SAVEBLOCK2_SIZE);
}

TEST("SaveBlock3 is backwards compatible")
{
    EXPECT_EQ(sizeof(struct SaveBlock3), T_SAVEBLOCK3_SIZE);
}

TEST("PokemonStorage is backwards compatible")
{
    EXPECT_EQ(sizeof(struct PokemonStorage), T_POKEMONSTORAGE_SIZE);
}

TEST("The number that saves use for an egg stays the same and belongs to no other species")
{
    // Players' saves hold this number. A hack changes it only once, to the one its released saves have (see BUILDING.md)
    EXPECT_EQ(SPECIES_EGG_IN_SAVES, 1573);
    EXPECT(SPECIES_EGG == SPECIES_EGG_IN_SAVES || !IsSpeciesEnabled(SPECIES_EGG_IN_SAVES));
}

TEST("The Hall of Fame's eggs change to their saved number and back")
{
    gHoFSaveBuffer = AllocZeroed(gHoFSaveBufferSize);
    gHoFSaveBuffer[0].mon[0].species = SPECIES_EGG;
    gHoFSaveBuffer[0].mon[1].species = SPECIES_WOBBUFFET;
    gHoFSaveBuffer[HALL_OF_FAME_MAX_TEAMS - 1].mon[PARTY_SIZE - 1].species = SPECIES_EGG;

    ConvertHallOfFameSpecies(SpeciesToSavedSpecies);
    EXPECT_EQ(gHoFSaveBuffer[0].mon[0].species, SPECIES_EGG_IN_SAVES);
    EXPECT_EQ(gHoFSaveBuffer[0].mon[1].species, SPECIES_WOBBUFFET);
    EXPECT_EQ(gHoFSaveBuffer[0].mon[2].species, SPECIES_NONE);
    EXPECT_EQ(gHoFSaveBuffer[HALL_OF_FAME_MAX_TEAMS - 1].mon[PARTY_SIZE - 1].species, SPECIES_EGG_IN_SAVES);

    ConvertHallOfFameSpecies(SavedSpeciesToSpecies);
    EXPECT_EQ(gHoFSaveBuffer[0].mon[0].species, SPECIES_EGG);
    EXPECT_EQ(gHoFSaveBuffer[0].mon[1].species, SPECIES_WOBBUFFET);
    EXPECT_EQ(gHoFSaveBuffer[HALL_OF_FAME_MAX_TEAMS - 1].mon[PARTY_SIZE - 1].species, SPECIES_EGG);

    // Saving leaves the teams on the screen as they were, whether or not the write works
    HandleSavingData(SAVE_HALL_OF_FAME);
    EXPECT_EQ(gHoFSaveBuffer[0].mon[0].species, SPECIES_EGG);
    FREE_AND_SET_NULL(gHoFSaveBuffer);
}

TEST("An egg in the Trainer Card's photo is saved with its fixed number")
{
    bool8 isEgg = TRUE;

    ZeroPlayerPartyMons();
    CreateRandomMon(&gParties[B_TRAINER_PLAYER][0], SPECIES_WOBBUFFET, 5);
    SetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_IS_EGG, &isEgg);
    UpdateTrainerCardPhotoIcons();
    EXPECT_EQ(VarGet(VAR_TRAINER_CARD_MON_ICON_1), SPECIES_EGG_IN_SAVES);
    EXPECT_EQ(SavedSpeciesToSpecies(VarGet(VAR_TRAINER_CARD_MON_ICON_1)), SPECIES_EGG);
    EXPECT_EQ(VarGet(VAR_TRAINER_CARD_MON_ICON_2), SPECIES_NONE);
}

#undef T_SAVEBLOCK1_SIZE
#undef T_SAVEBLOCK2_SIZE
#undef T_SAVEBLOCK3_SIZE
#undef T_POKEMONSTORAGE_SIZE
