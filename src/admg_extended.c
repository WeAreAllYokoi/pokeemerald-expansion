#include "global.h"
#include "admg_extended.h"

struct ExtendedStore
{
    u8 *data;
    u32 size;  // bytes
    u32 count; // bits
};

// The stores hold a bit per number that can be added. They're outside the console's memory: warps, battles and returns
// to the map from another screen clear the heap (MoveSaveBlocks_ResetHeap), and ReloadSave clears all of EWRAM
static NATIVE_DATA struct ExtendedStore sStores[ADMG_EXTENDED_STORE_COUNT] = {0};
static NATIVE_DATA u8 sTrainerDefeats[(MAX_ADDED_TRAINERS + 7) / 8] = {0};
static NATIVE_DATA u8 sDexSeen[(MAX_ADDED_NATIONAL_DEX + 7) / 8] = {0};
static NATIVE_DATA u8 sDexCaught[(MAX_ADDED_NATIONAL_DEX + 7) / 8] = {0};

static const struct
{
    u8 *data;
    u32 maxCount;
} sStoreMemory[ADMG_EXTENDED_STORE_COUNT] =
{
    [ADMG_EXTENDED_TRAINER_DEFEATS] = {sTrainerDefeats, MAX_ADDED_TRAINERS},
    [ADMG_EXTENDED_DEX_SEEN] = {sDexSeen, MAX_ADDED_NATIONAL_DEX},
    [ADMG_EXTENDED_DEX_CAUGHT] = {sDexCaught, MAX_ADDED_NATIONAL_DEX},
};

static const u32 sStoreSections[ADMG_EXTENDED_STORE_COUNT] =
{
    [ADMG_EXTENDED_TRAINER_DEFEATS] = ADMG_SAVE_SECTION_EXTENDED_TRAINER_DEFEATS,
    [ADMG_EXTENDED_DEX_SEEN] = ADMG_SAVE_SECTION_EXTENDED_DEX_SEEN,
    [ADMG_EXTENDED_DEX_CAUGHT] = ADMG_SAVE_SECTION_EXTENDED_DEX_CAUGHT,
};

void ADMG_InitExtendedStore(enum ADMG_ExtendedStore store, u32 count)
{
    assertf(count <= sStoreMemory[store].maxCount, "store %d has no room for %d added numbers", store, count)
    {
        count = sStoreMemory[store].maxCount;
    }
    sStores[store].count = count;
    sStores[store].size = (count + 7) / 8;
    sStores[store].data = count != 0 ? sStoreMemory[store].data : NULL;
    memset(sStoreMemory[store].data, 0, sStores[store].size);
}

void ADMG_InitExtendedStores(void)
{
    u32 addedDex = ADDED_ROWS(RUNTIME_NATIONAL_DEX_COUNT, FIRST_ADDED_NATIONAL_DEX);

    ADMG_InitExtendedStore(ADMG_EXTENDED_TRAINER_DEFEATS, RUNTIME_ADDED_TRAINERS_COUNT);
    ADMG_InitExtendedStore(ADMG_EXTENDED_DEX_SEEN, addedDex);
    ADMG_InitExtendedStore(ADMG_EXTENDED_DEX_CAUGHT, addedDex);
}

void ADMG_ClearExtendedStores(void)
{
    u32 i;
    for (i = 0; i < ADMG_EXTENDED_STORE_COUNT; i++)
    {
        if (sStores[i].data != NULL)
            memset(sStores[i].data, 0, sStores[i].size);
    }
}

u8 *ADMG_GetExtendedBitPointer(enum ADMG_ExtendedStore store, u32 index)
{
    if (store >= ADMG_EXTENDED_STORE_COUNT || index >= sStores[store].count || sStores[store].data == NULL)
        return NULL;
    return &sStores[store].data[index / 8];
}

u8 *ADMG_GetExtendedFlagPointer(u32 id)
{
    STATIC_ASSERT(ADMG_ADDED_TRAINER_FLAGS_START % 8 == 0, extendedFlagsStartOnAByte);
    if (id >= ADMG_ADDED_TRAINER_FLAGS_START)
        return ADMG_GetExtendedBitPointer(ADMG_EXTENDED_TRAINER_DEFEATS, id - ADMG_ADDED_TRAINER_FLAGS_START);
    return NULL;
}

u32 ADMG_GetExtendedSaveRegions(struct ADMG_SaveRegion *regions)
{
    u32 i, count = 0;
    for (i = 0; i < ADMG_EXTENDED_STORE_COUNT; i++)
    {
        if (sStores[i].size != 0)
            regions[count++] = (struct ADMG_SaveRegion){sStoreSections[i], sStores[i].data, sStores[i].size};
    }
    return count;
}
