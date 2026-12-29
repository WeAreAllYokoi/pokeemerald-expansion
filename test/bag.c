#include "global.h"
#include "battle.h"
#include "event_data.h"
#include "item.h"
#include "item_menu.h"
#include "item_use.h"
#include "pokemon.h"
#include "string_util.h"
#include "test/overworld_script.h"
#include "test/test.h"

TEST("TMs and HMs are sorted correctly in the bag")
{
    struct BagPocket *pocket = &gBagPockets[POCKET_TM_HM];

    ASSUME(GetItemPocket(ITEM_HM07) == POCKET_TM_HM);
    ASSUME(GetItemPocket(ITEM_TM25) == POCKET_TM_HM);
    ASSUME(GetItemPocket(ITEM_TM14) == POCKET_TM_HM);
    ASSUME(GetItemPocket(ITEM_TM42) == POCKET_TM_HM);
    ASSUME(GetItemPocket(ITEM_HM05) == POCKET_TM_HM);
    ASSUME(GetItemPocket(ITEM_TM05) == POCKET_TM_HM);
    ASSUME(GetItemPocket(ITEM_TM01) == POCKET_TM_HM);
    ASSUME(GetItemPocket(ITEM_HM02) == POCKET_TM_HM);

    /*
     * Note: I would add a test to make sure that TMs are sorted correctly by move name,
     * but downstream users are likely to rearrange TMs so this would just be a nuisance.
     */

    RUN_OVERWORLD_SCRIPT(
        additem ITEM_HM07;
        additem ITEM_TM25;
        additem ITEM_TM14;
        additem ITEM_TM42;
        additem ITEM_HM05;
        additem ITEM_TM05;
        additem ITEM_TM01;
        additem ITEM_HM02;
    );

    SortItemsInBag(&gBagPockets[POCKET_TM_HM], SORT_BY_INDEX);

    EXPECT_EQ(pocket->itemSlots[0].itemId, ITEM_TM01);
    EXPECT_EQ(pocket->itemSlots[1].itemId, ITEM_TM05);
    EXPECT_EQ(pocket->itemSlots[2].itemId, ITEM_TM14);
    EXPECT_EQ(pocket->itemSlots[3].itemId, ITEM_TM25);
    EXPECT_EQ(pocket->itemSlots[4].itemId, ITEM_TM42);
    EXPECT_EQ(pocket->itemSlots[5].itemId, ITEM_HM02);
    EXPECT_EQ(pocket->itemSlots[6].itemId, ITEM_HM05);
    EXPECT_EQ(pocket->itemSlots[7].itemId, ITEM_HM07);
    EXPECT_EQ(pocket->itemSlots[8].itemId, ITEM_NONE);
}

TEST("Berries are sorted correctly in the bag")
{
    struct BagPocket *pocket = &gBagPockets[POCKET_BERRIES];

    ASSUME(GetItemPocket(ITEM_POMEG_BERRY) == POCKET_BERRIES);
    ASSUME(GetItemPocket(ITEM_MAGOST_BERRY) == POCKET_BERRIES);
    ASSUME(GetItemPocket(ITEM_KELPSY_BERRY) == POCKET_BERRIES);
    ASSUME(GetItemPocket(ITEM_MICLE_BERRY) == POCKET_BERRIES);
    ASSUME(GetItemPocket(ITEM_CHARTI_BERRY) == POCKET_BERRIES);
    ASSUME(GetItemPocket(ITEM_GANLON_BERRY) == POCKET_BERRIES);
    ASSUME(GetItemPocket(ITEM_ORAN_BERRY) == POCKET_BERRIES);
    ASSUME(GetItemPocket(ITEM_CHERI_BERRY) == POCKET_BERRIES);

    RUN_OVERWORLD_SCRIPT(
        additem ITEM_POMEG_BERRY;
        additem ITEM_MAGOST_BERRY;
        additem ITEM_KELPSY_BERRY;
        additem ITEM_MICLE_BERRY;
        additem ITEM_CHARTI_BERRY;
        additem ITEM_GANLON_BERRY;
        additem ITEM_ORAN_BERRY;
        additem ITEM_CHERI_BERRY;
    );

    SortItemsInBag(&gBagPockets[POCKET_BERRIES], SORT_BY_INDEX);

    EXPECT_EQ(pocket->itemSlots[0].itemId, ITEM_CHERI_BERRY);
    EXPECT_EQ(pocket->itemSlots[1].itemId, ITEM_ORAN_BERRY);
    EXPECT_EQ(pocket->itemSlots[2].itemId, ITEM_POMEG_BERRY);
    EXPECT_EQ(pocket->itemSlots[3].itemId, ITEM_KELPSY_BERRY);
    EXPECT_EQ(pocket->itemSlots[4].itemId, ITEM_MAGOST_BERRY);
    EXPECT_EQ(pocket->itemSlots[5].itemId, ITEM_CHARTI_BERRY);
    EXPECT_EQ(pocket->itemSlots[6].itemId, ITEM_GANLON_BERRY);
    EXPECT_EQ(pocket->itemSlots[7].itemId, ITEM_MICLE_BERRY);
    EXPECT_EQ(pocket->itemSlots[8].itemId, ITEM_NONE);

    SortItemsInBag(&gBagPockets[POCKET_BERRIES], SORT_ALPHABETICALLY);

    EXPECT_EQ(pocket->itemSlots[0].itemId, ITEM_CHARTI_BERRY);
    EXPECT_EQ(pocket->itemSlots[1].itemId, ITEM_CHERI_BERRY);
    EXPECT_EQ(pocket->itemSlots[2].itemId, ITEM_GANLON_BERRY);
    EXPECT_EQ(pocket->itemSlots[3].itemId, ITEM_KELPSY_BERRY);
    EXPECT_EQ(pocket->itemSlots[4].itemId, ITEM_MAGOST_BERRY);
    EXPECT_EQ(pocket->itemSlots[5].itemId, ITEM_MICLE_BERRY);
    EXPECT_EQ(pocket->itemSlots[6].itemId, ITEM_ORAN_BERRY);
    EXPECT_EQ(pocket->itemSlots[7].itemId, ITEM_POMEG_BERRY);
    EXPECT_EQ(pocket->itemSlots[8].itemId, ITEM_NONE);
}

TEST("Items are correctly sorted and compacted in the bag")
{
    struct BagPocket *pocket = &gBagPockets[POCKET_ITEMS];
    memset(pocket->itemSlots, 0, sizeof(gSaveBlock1Ptr->bag.items));

    ASSUME(GetItemPocket(ITEM_NUGGET) == POCKET_ITEMS);
    ASSUME(GetItemPocket(ITEM_BIG_NUGGET) == POCKET_ITEMS);
    ASSUME(GetItemPocket(ITEM_TINY_MUSHROOM) == POCKET_ITEMS);
    ASSUME(GetItemPocket(ITEM_BIG_MUSHROOM) == POCKET_ITEMS);
    ASSUME(GetItemPocket(ITEM_PEARL) == POCKET_ITEMS);
    ASSUME(GetItemPocket(ITEM_BIG_PEARL) == POCKET_ITEMS);

    RUN_OVERWORLD_SCRIPT(
        additem ITEM_NUGGET;
        additem ITEM_BIG_NUGGET;
        additem ITEM_TINY_MUSHROOM;
        additem ITEM_BIG_MUSHROOM;
        additem ITEM_PEARL;
        additem ITEM_BIG_PEARL;
    );

    EXPECT_EQ(pocket->itemSlots[0].itemId, ITEM_NUGGET);
    EXPECT_EQ(pocket->itemSlots[0].quantity, 1);
    EXPECT_EQ(pocket->itemSlots[1].itemId, ITEM_BIG_NUGGET);
    EXPECT_EQ(pocket->itemSlots[1].quantity, 1);
    EXPECT_EQ(pocket->itemSlots[2].itemId, ITEM_TINY_MUSHROOM);
    EXPECT_EQ(pocket->itemSlots[2].quantity, 1);
    EXPECT_EQ(pocket->itemSlots[3].itemId, ITEM_BIG_MUSHROOM);
    EXPECT_EQ(pocket->itemSlots[3].quantity, 1);
    EXPECT_EQ(pocket->itemSlots[4].itemId, ITEM_PEARL);
    EXPECT_EQ(pocket->itemSlots[4].quantity, 1);
    EXPECT_EQ(pocket->itemSlots[5].itemId, ITEM_BIG_PEARL);
    EXPECT_EQ(pocket->itemSlots[5].quantity, 1);
    EXPECT_EQ(pocket->itemSlots[6].itemId, ITEM_NONE);

    SortItemsInBag(&gBagPockets[POCKET_ITEMS], SORT_ALPHABETICALLY);

    EXPECT_EQ(pocket->itemSlots[0].itemId, ITEM_BIG_MUSHROOM);
    EXPECT_EQ(pocket->itemSlots[1].itemId, ITEM_BIG_NUGGET);
    EXPECT_EQ(pocket->itemSlots[2].itemId, ITEM_BIG_PEARL);
    EXPECT_EQ(pocket->itemSlots[3].itemId, ITEM_NUGGET);
    EXPECT_EQ(pocket->itemSlots[4].itemId, ITEM_PEARL);
    EXPECT_EQ(pocket->itemSlots[5].itemId, ITEM_TINY_MUSHROOM);
    EXPECT_EQ(pocket->itemSlots[6].itemId, ITEM_NONE);

    // Try removing the big items, check that everything is compacted correctly

    RUN_OVERWORLD_SCRIPT(
        removeitem ITEM_BIG_NUGGET;
        removeitem ITEM_BIG_MUSHROOM;
        removeitem ITEM_BIG_PEARL;
    );

    CompactItemsInBagPocket(POCKET_ITEMS);

    EXPECT_EQ(pocket->itemSlots[0].itemId, ITEM_NUGGET);
    EXPECT_EQ(pocket->itemSlots[0].quantity, 1);
    EXPECT_EQ(pocket->itemSlots[1].itemId, ITEM_PEARL);
    EXPECT_EQ(pocket->itemSlots[1].quantity, 1);
    EXPECT_EQ(pocket->itemSlots[2].itemId, ITEM_TINY_MUSHROOM);
    EXPECT_EQ(pocket->itemSlots[2].quantity, 1);
    EXPECT_EQ(pocket->itemSlots[3].itemId, ITEM_NONE);
    EXPECT_EQ(pocket->itemSlots[4].itemId, ITEM_NONE);
    EXPECT_EQ(pocket->itemSlots[5].itemId, ITEM_NONE);
    EXPECT_EQ(pocket->itemSlots[6].itemId, ITEM_NONE);
}

TEST("Removing items from several stacks takes exactly the count")
{
    struct BagPocket *pocket = &gBagPockets[POCKET_ITEMS];
    u32 first, second, count, left;

    ASSUME(GetItemPocket(ITEM_NUGGET) == POCKET_ITEMS);
    ASSUME(GetItemPocket(ITEM_PEARL) == POCKET_ITEMS);

    // Within the first stack
    PARAMETRIZE { first = 90; second = 3;  count = 5;  }
    // Into the second stack, which has more than the count, exactly the count, or fewer
    PARAMETRIZE { first = 3;  second = 90; count = 5;  }
    PARAMETRIZE { first = 3;  second = 90; count = 90; }
    PARAMETRIZE { first = 90; second = 3;  count = 91; }
    // The whole first stack, and both stacks
    PARAMETRIZE { first = 3;  second = 90; count = 3;  }
    PARAMETRIZE { first = 3;  second = 90; count = 93; }

    memset(pocket->itemSlots, 0, sizeof(gSaveBlock1Ptr->bag.items));
    BagPocket_SetSlotItemIdAndCount(pocket, 0, ITEM_NUGGET, first);
    BagPocket_SetSlotItemIdAndCount(pocket, 1, ITEM_PEARL, 1);
    BagPocket_SetSlotItemIdAndCount(pocket, 2, ITEM_NUGGET, second);

    EXPECT(RemoveBagItem(ITEM_NUGGET, count));

    left = first + second - count;
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_NUGGET), left);
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_PEARL), 1);

    // An emptied stack leaves no gap: the Pearl moves up when the first one goes
    EXPECT_EQ(pocket->itemSlots[count < first ? 1 : 0].itemId, ITEM_PEARL);
    if (count >= first && left > 0)
    {
        EXPECT_EQ(pocket->itemSlots[1].itemId, ITEM_NUGGET);
        EXPECT_EQ(pocket->itemSlots[1].quantity, left);
    }
}

TEST("Removing more items than the bag has takes none")
{
    struct BagPocket *pocket = &gBagPockets[POCKET_ITEMS];

    ASSUME(GetItemPocket(ITEM_NUGGET) == POCKET_ITEMS);

    memset(pocket->itemSlots, 0, sizeof(gSaveBlock1Ptr->bag.items));
    BagPocket_SetSlotItemIdAndCount(pocket, 0, ITEM_NUGGET, 3);
    BagPocket_SetSlotItemIdAndCount(pocket, 1, ITEM_NUGGET, 90);

    EXPECT(!RemoveBagItem(ITEM_NUGGET, 94));
    EXPECT_EQ(pocket->itemSlots[0].quantity, 3);
    EXPECT_EQ(pocket->itemSlots[1].quantity, 90);
}

TEST("An item in another pocket than its own is found and removed")
{
    // A Berry in the Items pocket is like a Berry of a mod that was removed and came back
    u32 own = 0, other = 0, count = 0;
    bool32 isEnough = TRUE;

    PARAMETRIZE { own = 0; other = 1; count = 1; }
    PARAMETRIZE { own = 0; other = 5; count = 2; }
    PARAMETRIZE { own = 3; other = 5; count = 2; }
    PARAMETRIZE { own = 3; other = 5; count = 4; }
    PARAMETRIZE { own = 3; other = 5; count = 8; }
    PARAMETRIZE { own = 3; other = 5; count = 9; isEnough = FALSE; }
    PARAMETRIZE { own = 0; other = 0; count = 1; isEnough = FALSE; }

    ASSUME(GetItemPocket(ITEM_ORAN_BERRY) == POCKET_BERRIES);
    ClearBag();
    BagPocket_SetSlotItemIdAndCount(&gBagPockets[POCKET_BERRIES], 0, ITEM_ORAN_BERRY, own);
    BagPocket_SetSlotItemIdAndCount(&gBagPockets[POCKET_ITEMS], 0, ITEM_ORAN_BERRY, other);
    BagPocket_SetSlotItemIdAndCount(&gBagPockets[POCKET_ITEMS], other > 0 ? 1 : 0, ITEM_PEARL, 1);

    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_ORAN_BERRY), own + other);
    EXPECT_EQ(CheckBagHasItem(ITEM_ORAN_BERRY, count), isEnough);
    EXPECT_EQ(RemoveBagItem(ITEM_ORAN_BERRY, count), isEnough);
    if (isEnough)
    {
        // Its own pocket gives first
        u32 fromOwn = count <= own ? count : own;

        own -= fromOwn;
        other -= count - fromOwn;
    }
    EXPECT_EQ(GetBagItemQuantity(POCKET_BERRIES, 0), own);
    EXPECT_EQ(GetBagItemId(POCKET_ITEMS, 0), other > 0 ? ITEM_ORAN_BERRY : ITEM_PEARL);
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_ORAN_BERRY), own + other);
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_PEARL), 1);
}

TEST("More than 65535 of one item are counted and removed")
{
    u32 stacks = 0xFFFF / MAX_BAG_ITEM_CAPACITY + 1;
    u32 total = stacks * MAX_BAG_ITEM_CAPACITY;

    ASSUME(GetItemPocket(ITEM_NUGGET) == POCKET_ITEMS);
    ASSUME(stacks < BAG_ITEMS_COUNT);
    ClearBag();
    for (u32 i = 0; i < stacks; i++)
        BagPocket_SetSlotItemIdAndCount(&gBagPockets[POCKET_ITEMS], i, ITEM_NUGGET, MAX_BAG_ITEM_CAPACITY);
    BagPocket_SetSlotItemIdAndCount(&gBagPockets[POCKET_ITEMS], stacks, ITEM_PEARL, 1);

    EXPECT_GT(total, 0xFFFF);
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_NUGGET), total);

    EXPECT(CheckBagHasItem(ITEM_NUGGET, total));
    EXPECT(!CheckBagHasItem(ITEM_NUGGET, total + 1));
    EXPECT(!RemoveBagItem(ITEM_NUGGET, total + 1));
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_NUGGET), total);
    EXPECT(RemoveBagItem(ITEM_NUGGET, 0x10000));
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_NUGGET), total - 0x10000);

    ClearBag();
    for (u32 i = 0; i < stacks; i++)
        BagPocket_SetSlotItemIdAndCount(&gBagPockets[POCKET_ITEMS], i, ITEM_NUGGET, MAX_BAG_ITEM_CAPACITY);
    BagPocket_SetSlotItemIdAndCount(&gBagPockets[POCKET_ITEMS], stacks, ITEM_PEARL, 1);
    RUN_OVERWORLD_SCRIPT(
        removeallitem ITEM_NUGGET;
    );

    EXPECT_EQ(gSpecialVar_Result, 0xFFFF);
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_NUGGET), 0);
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_PEARL), 1);
}

TEST("Items that evolve the Pokémon holding them work from the bag only with I_USE_EVO_HELD_ITEMS_FROM_BAG")
{
    enum Item item = ITEM_NONE;

    PARAMETRIZE { item = ITEM_PROTECTOR; }
    PARAMETRIZE { item = ITEM_RAZOR_CLAW; }

    EXPECT_EQ(GetItemType(item), I_USE_EVO_HELD_ITEMS_FROM_BAG ? ITEM_USE_PARTY_MENU : ITEM_USE_BAG_MENU);
    EXPECT(GetItemFieldFunc(item) == (I_USE_EVO_HELD_ITEMS_FROM_BAG ? ItemUseOutOfBattle_EvolutionStone : ItemUseOutOfBattle_CannotUse));
}

TEST("Slots that a bigger pocket adds to an older save read as empty")
{
    struct BagPocket *pocket = &gBagPockets[POCKET_ITEMS];
    u32 last = pocket->capacity - 1;

    ClearBag();
    gSaveBlock2Ptr->encryptionKey = 0x12345678;
    ClearEmptyBagSlots();
    EXPECT(AddBagItem(ITEM_POTION, 5));
    for (u32 i = 1; i <= last; i++)
        pocket->itemSlots[i] = (struct ItemSlot) {0};
    EXPECT_NE(BagPocket_GetSlotData(pocket, last).quantity, 0);

    ClearEmptyBagSlots();

    for (u32 i = 1; i <= last; i++)
        EXPECT_EQ(BagPocket_GetSlotData(pocket, i).quantity, 0);
    EXPECT_EQ(BagPocket_GetSlotData(pocket, 0).itemId, ITEM_POTION);
    EXPECT_EQ(BagPocket_GetSlotData(pocket, 0).quantity, 5);

    ApplyNewEncryptionKeyToBagItems(0x9ABCDEF0);
    gSaveBlock2Ptr->encryptionKey = 0x9ABCDEF0;
    EXPECT_EQ(BagPocket_GetSlotData(pocket, 0).quantity, 5);
    EXPECT_EQ(BagPocket_GetSlotData(pocket, last).quantity, 0);
}

TEST("An item in a pocket's last slot counts, and an empty pocket is empty")
{
    struct BagPocket *pocket = &gBagPockets[POCKET_ITEMS];

    ClearBag();
    EXPECT(!IsBagPocketNonEmpty(POCKET_ITEMS));

    BagPocket_SetSlotData(pocket, pocket->capacity - 1, (struct ItemSlot) {ITEM_POTION, 1});
    EXPECT(IsBagPocketNonEmpty(POCKET_ITEMS));
    EXPECT(CheckBagHasItem(ITEM_POTION, 1));
}

TEST("The bag holds more than 255 kinds of items, sorts them and gives up the last one")
{
    struct BagPocket *pocket = &gBagPockets[POCKET_ITEMS];
    u32 count = 0;
    enum Item last;

    ASSUME(BAG_ITEMS_COUNT >= 800); // A hack can choose smaller pockets
    ClearBag();
    for (enum Item item = ITEM_NONE + 1; item < ITEMS_COUNT; item++)
    {
        if (GetItemPocket(item) != POCKET_ITEMS || gItemsInfo[item].name[0] == EOS)
            continue;
        EXPECT(AddBagItem(item, 1));
        count++;
    }
    EXPECT_GT(count, 255);

    SortItemsInBag(pocket, SORT_ALPHABETICALLY);

    for (u32 i = 1; i < count; i++)
        EXPECT_LE(StringCompare(GetItemName(BagPocket_GetSlotData(pocket, i - 1).itemId), GetItemName(BagPocket_GetSlotData(pocket, i).itemId)), 0);
    EXPECT_EQ(BagPocket_GetSlotData(pocket, count).itemId, ITEM_NONE);
    for (enum Item item = ITEM_NONE + 1; item < ITEMS_COUNT; item++)
    {
        if (GetItemPocket(item) == POCKET_ITEMS && gItemsInfo[item].name[0] != EOS)
            EXPECT(CheckBagHasItem(item, 1));
    }

    last = BagPocket_GetSlotData(pocket, count - 1).itemId;
    EXPECT_NE(last, ITEM_NONE);
    EXPECT(RemoveBagItem(last, 1));
    EXPECT(!CheckBagHasItem(last, 1));
}

TEST("Every pocket has room for one of everything that goes in it")
{
    u32 kinds[POCKETS_COUNT] = {0};

    ASSUME(BAG_ITEMS_COUNT >= 800); // A hack can choose smaller pockets
    for (enum Item item = ITEM_NONE + 1; item < ITEMS_COUNT; item++)
        kinds[GetItemPocket(item)]++;
    for (enum Pocket pocketId = 0; pocketId < POCKETS_COUNT; pocketId++)
        EXPECT_LE(kinds[pocketId], gBagPockets[pocketId].capacity);
}
