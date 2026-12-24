#include "global.h"
#include "item.h"
#include "menu.h"
#include "pokedex.h"
#include "pokemon.h"
#include "test/test.h"

// No mod adds rows here, so the registry holds only the built-in ones

TEST("Added content: IDs between the built-in rows and the first added one are not valid")
{
    EXPECT(IsSpeciesIdValid(NUM_SPECIES - 1));
    EXPECT(!IsSpeciesIdValid(NUM_SPECIES + 1));
    EXPECT(!IsSpeciesIdValid(FIRST_ADDED_SPECIES - 1));
    EXPECT(!IsSpeciesIdValid(FIRST_ADDED_SPECIES));
    EXPECT(IsMoveIdValid(MOVES_COUNT_ALL - 1));
    EXPECT(!IsMoveIdValid(MOVES_COUNT_ALL));
    EXPECT(!IsMoveIdValid(FIRST_ADDED_MOVE));
    EXPECT(IsItemIdValid(ITEMS_COUNT - 1));
    EXPECT(!IsItemIdValid(ITEMS_COUNT));
    EXPECT(!IsItemIdValid(FIRST_ADDED_ITEM));
    EXPECT(IsAbilityIdValid(ABILITIES_COUNT - 1));
    EXPECT(!IsAbilityIdValid(ABILITIES_COUNT));
    EXPECT(IsTypeIdValid(NUMBER_OF_MON_TYPES - 1));
    EXPECT(!IsTypeIdValid(NUMBER_OF_MON_TYPES));
    EXPECT(IsNatureIdValid(NUM_NATURES - 1));
    EXPECT(!IsNatureIdValid(NUM_NATURES));
    EXPECT(IsTrainerClassIdValid(TRAINER_CLASS_COUNT - 1));
    EXPECT(!IsTrainerClassIdValid(TRAINER_CLASS_COUNT));
    EXPECT(IsTrainerPicIdValid(TRAINER_PIC_COUNT - 1));
    EXPECT(!IsTrainerPicIdValid(TRAINER_PIC_COUNT));
    EXPECT(IsBattleMoveEffectValid(NUM_BATTLE_MOVE_EFFECTS - 1));
    EXPECT(!IsBattleMoveEffectValid(NUM_BATTLE_MOVE_EFFECTS));
}

TEST("Added content: loops go from the last built-in ID to the first added one")
{
    EXPECT_EQ(NEXT_SPECIES_ID(SPECIES_EGG - 1), FIRST_ADDED_SPECIES);
    EXPECT_EQ(NEXT_ITEM_ID(ITEMS_COUNT - 1), FIRST_ADDED_ITEM);
    EXPECT_EQ(NEXT_TYPE_ID(NUMBER_OF_MON_TYPES - 1), FIRST_ADDED_TYPE);
    EXPECT_EQ(NEXT_NATIONAL_DEX_NUMBER(NATIONAL_DEX_COUNT), FIRST_ADDED_NATIONAL_DEX);
    EXPECT_EQ(NEXT_BALL_ID(POKEBALL_COUNT - 1), FIRST_ADDED_BALL);
}

TEST("Added content: a National Pokédex number between the built-in and added ones has no flags")
{
    u32 before = GetNationalPokedexCount(FLAG_GET_CAUGHT);

    EXPECT_EQ(GetSetPokedexFlag(NATIONAL_DEX_COUNT, FLAG_GET_CAUGHT), FALSE);
    GetSetPokedexFlag(NATIONAL_DEX_COUNT, FLAG_SET_CAUGHT);
    GetSetPokedexFlag(NATIONAL_DEX_COUNT + 1, FLAG_SET_CAUGHT);
    GetSetPokedexFlag(FIRST_ADDED_NATIONAL_DEX - 1, FLAG_SET_CAUGHT);
    EXPECT_NE(GetSetPokedexFlag(NATIONAL_DEX_COUNT, FLAG_GET_CAUGHT), FALSE);
    EXPECT_EQ(GetSetPokedexFlag(NATIONAL_DEX_COUNT + 1, FLAG_GET_CAUGHT), FALSE);
    EXPECT_EQ(GetSetPokedexFlag(FIRST_ADDED_NATIONAL_DEX - 1, FLAG_GET_CAUGHT), FALSE);
    EXPECT_EQ(GetNationalPokedexCount(FLAG_GET_CAUGHT), before + 1);
    EXPECT_EQ(NationalPokedexNumToSpecies(NATIONAL_DEX_COUNT + 1), SPECIES_NONE);
}

TEST("Added content: an added type shows the ??? type's icon in the TM and trade lists")
{
    EXPECT_EQ(GetTypeMenuInfoIcon(TYPE_FIRE), TYPE_FIRE + 1);
    EXPECT_EQ(GetTypeMenuInfoIcon(FIRST_ADDED_TYPE), TYPE_MYSTERY + 1);
    EXPECT_EQ(GetTypeMenuInfoIcon(LAST_ADDED_TYPE), TYPE_MYSTERY + 1);
}
