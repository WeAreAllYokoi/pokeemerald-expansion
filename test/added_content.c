#include "global.h"
#include "admg_extended.h"
#include "event_data.h"
#include "item.h"
#include "load_save.h"
#include "malloc.h"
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

// What MoveSaveBlocks_ResetHeap writes over
#define SAVE_COPY_SIZE (sizeof(struct SaveBlock2) + sizeof(struct SaveBlock1) + sizeof(struct PokemonStorage))
static NATIVE_DATA u8 sHeapStart[SAVE_COPY_SIZE] = {0};

TEST("Added content: Pokédex marks and trainers' defeats outlast a cleared heap, and are saved and loaded")
{
    u32 dexNum = FIRST_ADDED_NATIONAL_DEX + 9, flag = ADMG_ADDED_TRAINER_FLAGS_START + 9;
    struct ADMG_SaveRegion regions[ADMG_EXTENDED_STORE_COUNT];
    u8 saved[ADMG_EXTENDED_STORE_COUNT][3];
    bool32 seen, caught, beaten, othersSeen, othersCaught, othersBeaten;
    u32 i;

    ADMG_InitExtendedStore(ADMG_EXTENDED_DEX_SEEN, 20);
    ADMG_InitExtendedStore(ADMG_EXTENDED_DEX_CAUGHT, 20);
    ADMG_InitExtendedStore(ADMG_EXTENDED_TRAINER_DEFEATS, 20);
    EXPECT(!GetSetPokedexFlag(dexNum, FLAG_GET_SEEN));
    GetSetPokedexFlag(dexNum, FLAG_SET_SEEN);
    GetSetPokedexFlag(dexNum, FLAG_SET_CAUGHT);
    FlagSet(flag);

    // As when the player warps or a battle starts, after which other data uses the start of the heap. The test runner
    // keeps its own data there, so that goes back before anything can end the test
    memcpy(sHeapStart, gHeap, sizeof(sHeapStart));
    MoveSaveBlocks_ResetHeap();
    memset(Alloc(0x4000), 0xFF, 0x4000);
    seen = GetSetPokedexFlag(dexNum, FLAG_GET_SEEN);
    caught = GetSetPokedexFlag(dexNum, FLAG_GET_CAUGHT);
    beaten = FlagGet(flag);
    othersSeen = GetSetPokedexFlag(dexNum + 1, FLAG_GET_SEEN);
    othersCaught = GetSetPokedexFlag(dexNum + 1, FLAG_GET_CAUGHT);
    othersBeaten = FlagGet(flag + 1);
    memcpy(gHeap, sHeapStart, sizeof(sHeapStart));
    EXPECT(seen);
    EXPECT(caught);
    EXPECT(beaten);
    EXPECT(!othersSeen);
    EXPECT(!othersCaught);
    EXPECT(!othersBeaten);

    // What a save writes, a new game clears and a load fills again
    ASSUME(ADMG_GetExtendedSaveRegions(regions) == ADMG_EXTENDED_STORE_COUNT);
    for (i = 0; i < ADMG_EXTENDED_STORE_COUNT; i++)
    {
        EXPECT_EQ(regions[i].size, sizeof(saved[i]));
        memcpy(saved[i], regions[i].data, sizeof(saved[i]));
    }
    ADMG_ClearExtendedStores();
    EXPECT(!GetSetPokedexFlag(dexNum, FLAG_GET_SEEN));
    EXPECT(!GetSetPokedexFlag(dexNum, FLAG_GET_CAUGHT));
    EXPECT(!FlagGet(flag));
    for (i = 0; i < ADMG_EXTENDED_STORE_COUNT; i++)
        memcpy(regions[i].data, saved[i], sizeof(saved[i]));
    EXPECT(GetSetPokedexFlag(dexNum, FLAG_GET_SEEN));
    EXPECT(GetSetPokedexFlag(dexNum, FLAG_GET_CAUGHT));
    EXPECT(FlagGet(flag));
    ADMG_InitExtendedStores();
}

TEST("Added content: the last number that can be added has a Pokédex mark or a defeat of its own")
{
    u32 flag = ADMG_ADDED_TRAINER_FLAGS_START + MAX_ADDED_TRAINERS - 1;

    ADMG_InitExtendedStore(ADMG_EXTENDED_DEX_SEEN, MAX_ADDED_NATIONAL_DEX);
    ADMG_InitExtendedStore(ADMG_EXTENDED_DEX_CAUGHT, MAX_ADDED_NATIONAL_DEX);
    ADMG_InitExtendedStore(ADMG_EXTENDED_TRAINER_DEFEATS, MAX_ADDED_TRAINERS);
    GetSetPokedexFlag(LAST_ADDED_NATIONAL_DEX, FLAG_SET_SEEN);
    EXPECT(GetSetPokedexFlag(LAST_ADDED_NATIONAL_DEX, FLAG_GET_SEEN));
    EXPECT(!GetSetPokedexFlag(LAST_ADDED_NATIONAL_DEX, FLAG_GET_CAUGHT));
    EXPECT(!GetSetPokedexFlag(LAST_ADDED_NATIONAL_DEX - 1, FLAG_GET_SEEN));
    EXPECT(!FlagGet(flag));
    FlagSet(flag);
    EXPECT(FlagGet(flag));
    EXPECT(!GetSetPokedexFlag(LAST_ADDED_NATIONAL_DEX, FLAG_GET_CAUGHT));
    ADMG_ClearExtendedStores();
    ADMG_InitExtendedStores();
}
