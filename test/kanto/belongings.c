#include "global.h"
#include "admg_belongings.h"
#include "admg_native_save.h"
#include "coins.h"
#include "event_data.h"
#include "item.h"
#include "mail.h"
#include "money.h"
#include "pokeblock.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "regions.h"
#include "save.h"
#include "constants/battle_frontier.h"
#include "constants/items.h"
#include "constants/species.h"
#include "test/overworld_script.h"
#include "test/test.h"

static void ClearAll(void)
{
    ADMG_FreeAllBelongings();
    ClearBag();
    ADMG_ClearBelongings(REGION_NONE);
}

static u32 PartySpecies(u32 slot)
{
    return GetMonData(&gParties[B_TRAINER_PLAYER][slot], MON_DATA_SPECIES);
}

static u32 BoxSpecies(u32 box, u32 pos)
{
    return GetBoxMonData(GetBoxedMonPtr(box, pos), MON_DATA_SPECIES);
}

// One of everything a set holds
static void GiveBelongings(void)
{
    struct Pokemon mon;
    struct Pokeblock pokeblock = {.color = 1, .spicy = 10};
    struct Mail mail = {.itemId = ITEM_HARBOR_MAIL, .species = SPECIES_PIKACHU, .words = {1234}};

    RUN_OVERWORLD_SCRIPT(
        givemon SPECIES_PIKACHU, 10;
        givemon SPECIES_EEVEE, 12;
    );
    GiveMailToMon(&gParties[B_TRAINER_PLAYER][1], &mail);
    CreateMon(&mon, SPECIES_WOBBUFFET, 20, 0, OTID_STRUCT_PLAYER_ID);
    CopyMonToPC(&mon);
    CreateMon(&mon, SPECIES_DITTO, 30, 0, OTID_STRUCT_PLAYER_ID);
    gSaveBlock1Ptr->daycare.mons[0].mon = mon.box;
    AddBagItem(ITEM_POTION, 5);
    AddBagItem(ITEM_GREAT_BALL, 7);
    AddBagItem(ITEM_ORAN_BERRY, 3);
    AddBagItem(ITEM_MACH_BIKE, 1);
    AddPCItem(ITEM_ANTIDOTE, 2);
    AddPokeblock(&pokeblock);
    SetMoney(&gSaveBlock1Ptr->money, 4321);
    SetCoins(99);
}

TEST("Belongings set aside for a region leave only key items")
{
    ClearAll();
    GiveBelongings();

    EXPECT(!ADMG_HasBelongings(REGION_HOENN));
    EXPECT_EQ(ADMG_SetBelongingsAside(REGION_HOENN), ADMG_BELONGINGS_DONE);

    EXPECT(ADMG_HasBelongings(REGION_HOENN));
    EXPECT_EQ(CalculatePlayerPartyCount(), 0);
    EXPECT_EQ(BoxSpecies(0, 0), SPECIES_NONE);
    EXPECT_EQ(GetBoxMonData(&gSaveBlock1Ptr->daycare.mons[0].mon, MON_DATA_SPECIES), SPECIES_NONE);
    EXPECT_EQ(gSaveBlock1Ptr->mail[0].itemId, ITEM_NONE);
    EXPECT(!CheckBagHasItem(ITEM_POTION, 1));
    EXPECT(!CheckBagHasItem(ITEM_GREAT_BALL, 1));
    EXPECT(!CheckBagHasItem(ITEM_ORAN_BERRY, 1));
    EXPECT(CheckBagHasItem(ITEM_MACH_BIKE, 1));
    EXPECT_EQ(gSaveBlock1Ptr->pcItems[0].itemId, ITEM_NONE);
    EXPECT_EQ(gSaveBlock1Ptr->pokeblocks[0].color, 0);
    EXPECT_EQ(GetMoney(&gSaveBlock1Ptr->money), 0);
    EXPECT_EQ(GetCoins(), 0);
}

TEST("Belongings taken back are as they were, with a new encryption key")
{
    gSaveBlock2Ptr->encryptionKey = 0x12345678;
    ClearAll();
    GiveBelongings();
    ADMG_SetBelongingsAside(REGION_HOENN);
    gSaveBlock2Ptr->encryptionKey = 0x9ABCDEF0;
    ADMG_ClearBelongings(REGION_NONE);

    EXPECT_EQ(ADMG_TakeBelongingsBack(REGION_HOENN), ADMG_BELONGINGS_DONE);

    EXPECT(!ADMG_HasBelongings(REGION_HOENN));
    EXPECT_EQ(CalculatePlayerPartyCount(), 2);
    EXPECT_EQ(PartySpecies(0), SPECIES_PIKACHU);
    EXPECT_EQ(PartySpecies(1), SPECIES_EEVEE);
    EXPECT(MonHasMail(&gParties[B_TRAINER_PLAYER][1]));
    EXPECT_EQ(gSaveBlock1Ptr->mail[GetMonData(&gParties[B_TRAINER_PLAYER][1], MON_DATA_MAIL)].words[0], 1234);
    EXPECT_EQ(BoxSpecies(0, 0), SPECIES_WOBBUFFET);
    EXPECT_EQ(GetBoxMonData(&gSaveBlock1Ptr->daycare.mons[0].mon, MON_DATA_SPECIES), SPECIES_DITTO);
    EXPECT(CheckBagHasItem(ITEM_POTION, 5));
    EXPECT(!CheckBagHasItem(ITEM_POTION, 6));
    EXPECT(CheckBagHasItem(ITEM_GREAT_BALL, 7));
    EXPECT(CheckBagHasItem(ITEM_ORAN_BERRY, 3));
    EXPECT_EQ(gSaveBlock1Ptr->pcItems[0].itemId, ITEM_ANTIDOTE);
    EXPECT_EQ(gSaveBlock1Ptr->pokeblocks[0].spicy, 10);
    EXPECT_EQ(GetMoney(&gSaveBlock1Ptr->money), 4321);
    EXPECT_EQ(GetCoins(), 99);
}

TEST("Belongings never replace something the player has or a set already kept")
{
    ClearAll();
    GiveBelongings();
    ADMG_SetBelongingsAside(REGION_HOENN);
    SetMoney(&gSaveBlock1Ptr->money, 1);

    EXPECT_EQ(ADMG_SetBelongingsAside(REGION_HOENN), ADMG_BELONGINGS_HAS_SET);
    EXPECT_EQ(ADMG_TakeBelongingsBack(REGION_HOENN), ADMG_BELONGINGS_CARRYING);
    EXPECT_EQ(ADMG_TakeBelongingsBack(REGION_KANTO), ADMG_BELONGINGS_NO_SET);
    EXPECT_EQ(ADMG_SetBelongingsAside(REGION_NONE), ADMG_BELONGINGS_REFUSED);
    EXPECT_EQ(GetMoney(&gSaveBlock1Ptr->money), 1);
    EXPECT(ADMG_HasBelongings(REGION_HOENN));
}

TEST("Two regions swap belongings")
{
    ClearAll();
    GiveBelongings();
    ADMG_SetBelongingsAside(REGION_HOENN);
    RUN_OVERWORLD_SCRIPT(
        givemon SPECIES_SQUIRTLE, 5;
    );

    EXPECT_EQ(ADMG_SetBelongingsAside(REGION_KANTO), ADMG_BELONGINGS_DONE);
    EXPECT_EQ(ADMG_TakeBelongingsBack(REGION_HOENN), ADMG_BELONGINGS_DONE);
    EXPECT_EQ(PartySpecies(0), SPECIES_PIKACHU);
    EXPECT_EQ(ADMG_SetBelongingsAside(REGION_HOENN), ADMG_BELONGINGS_DONE);
    EXPECT_EQ(ADMG_TakeBelongingsBack(REGION_KANTO), ADMG_BELONGINGS_DONE);
    EXPECT_EQ(PartySpecies(0), SPECIES_SQUIRTLE);
    EXPECT_EQ(CalculatePlayerPartyCount(), 1);
}

TEST("Belongings join what the player has")
{
    ClearAll();
    GiveBelongings();
    ADMG_SetBelongingsAside(REGION_HOENN);
    RUN_OVERWORLD_SCRIPT(
        givemon SPECIES_SQUIRTLE, 5;
    );
    AddBagItem(ITEM_POTION, 1);
    SetMoney(&gSaveBlock1Ptr->money, 100);

    EXPECT_EQ(ADMG_JoinBelongings(REGION_HOENN), ADMG_BELONGINGS_DONE);

    EXPECT(!ADMG_HasBelongings(REGION_HOENN));
    EXPECT_EQ(CalculatePlayerPartyCount(), 1);
    EXPECT_EQ(BoxSpecies(0, 0), SPECIES_PIKACHU);
    EXPECT_EQ(BoxSpecies(0, 1), SPECIES_EEVEE);
    EXPECT_EQ(GetBoxMonData(GetBoxedMonPtr(0, 1), MON_DATA_HELD_ITEM), ITEM_NONE);
    EXPECT_EQ(gSaveBlock1Ptr->mail[PARTY_SIZE].itemId, ITEM_HARBOR_MAIL);
    EXPECT_EQ(gSaveBlock1Ptr->mail[PARTY_SIZE].words[0], 1234);
    EXPECT_EQ(BoxSpecies(0, 2), SPECIES_DITTO);
    EXPECT_EQ(BoxSpecies(0, 3), SPECIES_WOBBUFFET);
    EXPECT(CheckBagHasItem(ITEM_POTION, 6));
    EXPECT(!CheckBagHasItem(ITEM_ANTIDOTE, 1));
    EXPECT_EQ(gSaveBlock1Ptr->pcItems[0].itemId, ITEM_ANTIDOTE);
    EXPECT_EQ(gSaveBlock1Ptr->pcItems[0].quantity, 2);
    EXPECT_EQ(GetMoney(&gSaveBlock1Ptr->money), 4421);
    EXPECT_EQ(GetCoins(), 99);
}

TEST("Belongings that don't fit wait in their set")
{
    struct Pokemon mon;

    ClearAll();
    GiveBelongings();
    ADMG_SetBelongingsAside(REGION_HOENN);
    CreateMon(&mon, SPECIES_ZUBAT, 5, 0, OTID_STRUCT_PLAYER_ID);
    for (u32 box = 0; box < TOTAL_BOXES_COUNT; box++)
    {
        for (u32 pos = 0; pos < IN_BOX_COUNT; pos++)
            *GetBoxedMonPtr(box, pos) = mon.box;
    }
    ZeroBoxMonData(GetBoxedMonPtr(2, 3));
    SetMoney(&gSaveBlock1Ptr->money, MAX_MONEY - 1);

    EXPECT_EQ(ADMG_JoinBelongings(REGION_HOENN), ADMG_BELONGINGS_SOME_LEFT);
    EXPECT(ADMG_HasBelongings(REGION_HOENN));
    EXPECT_EQ(BoxSpecies(2, 3), SPECIES_PIKACHU);
    EXPECT_EQ(GetMoney(&gSaveBlock1Ptr->money), MAX_MONEY);

    // With room, the rest follows, and nothing comes twice
    for (u32 pos = 0; pos < 5; pos++)
        ZeroBoxMonData(GetBoxedMonPtr(5, pos));
    SetMoney(&gSaveBlock1Ptr->money, 0);
    EXPECT_EQ(ADMG_JoinBelongings(REGION_HOENN), ADMG_BELONGINGS_DONE);
    EXPECT_EQ(BoxSpecies(5, 0), SPECIES_EEVEE);
    EXPECT_EQ(BoxSpecies(5, 1), SPECIES_DITTO);
    EXPECT_EQ(BoxSpecies(5, 2), SPECIES_WOBBUFFET);
    EXPECT_EQ(BoxSpecies(5, 3), SPECIES_NONE);
    EXPECT(CheckBagHasItem(ITEM_POTION, 5));
    EXPECT(!CheckBagHasItem(ITEM_POTION, 6));
    EXPECT_EQ(GetMoney(&gSaveBlock1Ptr->money), 4320);
}

TEST("Cleared belongings take the key items found since a set was kept, and return none given away")
{
    ClearAll();
    GiveBelongings();
    AddBagItem(ITEM_SOOT_SACK, 1);
    ADMG_SetBelongingsAside(REGION_HOENN);
    RUN_OVERWORLD_SCRIPT(
        givemon SPECIES_SQUIRTLE, 5;
    );
    AddBagItem(ITEM_SILPH_SCOPE, 1);
    RemoveBagItem(ITEM_SOOT_SACK, 1);
    gSaveBlock1Ptr->registeredItem = ITEM_SILPH_SCOPE;

    EXPECT_EQ(ADMG_ClearBelongings(REGION_KANTO), ADMG_BELONGINGS_NO_SET);
    EXPECT_EQ(CalculatePlayerPartyCount(), 1);
    EXPECT_EQ(ADMG_ClearBelongings(REGION_HOENN), ADMG_BELONGINGS_DONE);

    EXPECT_EQ(CalculatePlayerPartyCount(), 0);
    EXPECT(!CheckBagHasItem(ITEM_SILPH_SCOPE, 1));
    EXPECT(!CheckBagHasItem(ITEM_SOOT_SACK, 1));
    EXPECT_EQ(gSaveBlock1Ptr->registeredItem, ITEM_NONE);
    EXPECT(CheckBagHasItem(ITEM_MACH_BIKE, 1));
    EXPECT(ADMG_HasBelongings(REGION_HOENN));
}

TEST("After a partial join, clearing keeps every key item")
{
    ClearAll();
    GiveBelongings();
    ADMG_SetBelongingsAside(REGION_HOENN);
    SetMoney(&gSaveBlock1Ptr->money, MAX_MONEY);
    EXPECT_EQ(ADMG_JoinBelongings(REGION_HOENN), ADMG_BELONGINGS_SOME_LEFT);
    AddBagItem(ITEM_SILPH_SCOPE, 1);

    EXPECT_EQ(ADMG_ClearBelongings(REGION_HOENN), ADMG_BELONGINGS_DONE);
    EXPECT(CheckBagHasItem(ITEM_SILPH_SCOPE, 1));
    EXPECT(CheckBagHasItem(ITEM_MACH_BIKE, 1));
}

TEST("Cleared belongings keep HMs, like key items")
{
    ClearAll();
    GiveBelongings();
    AddBagItem(ITEM_HM_SURF, 1);
    AddBagItem(ITEM_TM_DRAGON_CLAW, 1);

    EXPECT_EQ(ADMG_ClearBelongings(REGION_NONE), ADMG_BELONGINGS_DONE);

    EXPECT(CheckBagHasItem(ITEM_HM_SURF, 1));
    EXPECT(!CheckBagHasItem(ITEM_TM_DRAGON_CLAW, 1));
    EXPECT(!CheckBagHasItem(ITEM_POTION, 1));
}

TEST("Cleared belongings take the HMs found since a set was kept")
{
    ClearAll();
    AddBagItem(ITEM_HM_SURF, 1);
    ADMG_SetBelongingsAside(REGION_HOENN);
    EXPECT(!CheckBagHasItem(ITEM_HM_SURF, 1));
    AddBagItem(ITEM_HM_CUT, 1);

    EXPECT_EQ(ADMG_ClearBelongings(REGION_HOENN), ADMG_BELONGINGS_DONE);
    EXPECT(!CheckBagHasItem(ITEM_HM_CUT, 1));
    EXPECT_EQ(ADMG_TakeBelongingsBack(REGION_HOENN), ADMG_BELONGINGS_DONE);
    EXPECT(CheckBagHasItem(ITEM_HM_SURF, 1));
}

TEST("After a partial join, clearing keeps every HM")
{
    ClearAll();
    GiveBelongings();
    ADMG_SetBelongingsAside(REGION_HOENN);
    SetMoney(&gSaveBlock1Ptr->money, MAX_MONEY);
    EXPECT_EQ(ADMG_JoinBelongings(REGION_HOENN), ADMG_BELONGINGS_SOME_LEFT);
    AddBagItem(ITEM_HM_CUT, 1);

    EXPECT_EQ(ADMG_ClearBelongings(REGION_HOENN), ADMG_BELONGINGS_DONE);
    EXPECT(CheckBagHasItem(ITEM_HM_CUT, 1));
}

TEST("Belongings taken back join the HMs the player has, each once")
{
    ClearAll();
    AddBagItem(ITEM_HM_SURF, 1);
    AddBagItem(ITEM_TM_DRAGON_CLAW, 1);
    ADMG_SetBelongingsAside(REGION_KANTO);
    AddBagItem(ITEM_HM_SURF, 1);
    AddBagItem(ITEM_HM_CUT, 1);

    EXPECT_EQ(ADMG_TakeBelongingsBack(REGION_KANTO), ADMG_BELONGINGS_DONE);

    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_HM_SURF), 1);
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_HM_CUT), 1);
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_TM_DRAGON_CLAW), 1);

    // A TM is still something the set would replace
    ADMG_SetBelongingsAside(REGION_KANTO);
    AddBagItem(ITEM_TM_DRAGON_CLAW, 1);
    EXPECT_EQ(ADMG_TakeBelongingsBack(REGION_KANTO), ADMG_BELONGINGS_CARRYING);
}

TEST("An egg waiting at the Day Care stays with its region")
{
    ClearAll();
    GiveBelongings();
    FlagSet(FLAG_PENDING_DAYCARE_EGG);

    ADMG_SetBelongingsAside(REGION_HOENN);
    EXPECT(!FlagGet(FLAG_PENDING_DAYCARE_EGG));
    ADMG_TakeBelongingsBack(REGION_HOENN);
    EXPECT(FlagGet(FLAG_PENDING_DAYCARE_EGG));

    ADMG_SetBelongingsAside(REGION_HOENN);
    EXPECT_EQ(ADMG_JoinBelongings(REGION_HOENN), ADMG_BELONGINGS_DONE);
    EXPECT(!FlagGet(FLAG_PENDING_DAYCARE_EGG));
}

TEST("Mail whose Pokémon is gone keeps nothing waiting")
{
    ClearAll();
    GiveBelongings();
    // As a mod does that deletes a Pokémon without taking its mail
    ZeroMonData(&gParties[B_TRAINER_PLAYER][1]);
    EXPECT_NE(gSaveBlock1Ptr->mail[0].itemId, ITEM_NONE);

    ADMG_SetBelongingsAside(REGION_HOENN);
    EXPECT_EQ(ADMG_JoinBelongings(REGION_HOENN), ADMG_BELONGINGS_DONE);
    EXPECT_EQ(gSaveBlock1Ptr->mail[PARTY_SIZE].itemId, ITEM_NONE);
}

TEST("The other half of a fused Pokémon waits while its slot is taken")
{
    struct Pokemon mon;

    ClearAll();
    CreateMon(&mon, SPECIES_RESHIRAM, 50, 0, OTID_STRUCT_PLAYER_ID);
    gPokemonStoragePtr->fusions[0] = mon;
    ADMG_SetBelongingsAside(REGION_HOENN);
    EXPECT_EQ(GetMonData(&gPokemonStoragePtr->fusions[0], MON_DATA_SPECIES), SPECIES_NONE);
    CreateMon(&mon, SPECIES_ZEKROM, 50, 0, OTID_STRUCT_PLAYER_ID);
    gPokemonStoragePtr->fusions[0] = mon;

    EXPECT_EQ(ADMG_JoinBelongings(REGION_HOENN), ADMG_BELONGINGS_SOME_LEFT);
    EXPECT_EQ(GetMonData(&gPokemonStoragePtr->fusions[0], MON_DATA_SPECIES), SPECIES_ZEKROM);
    ZeroMonData(&gPokemonStoragePtr->fusions[0]);
    EXPECT_EQ(ADMG_JoinBelongings(REGION_HOENN), ADMG_BELONGINGS_DONE);
    EXPECT_EQ(GetMonData(&gPokemonStoragePtr->fusions[0], MON_DATA_SPECIES), SPECIES_RESHIRAM);
}

TEST("Belongings have room for four regions")
{
    ClearAll();
    for (u32 i = 0; i < ADMG_BELONGINGS_SETS; i++)
        EXPECT_EQ(ADMG_SetBelongingsAside(REGION_KANTO + i), ADMG_BELONGINGS_DONE);
    SetMoney(&gSaveBlock1Ptr->money, 5);
    EXPECT_EQ(ADMG_SetBelongingsAside(REGION_KANTO + ADMG_BELONGINGS_SETS), ADMG_BELONGINGS_NO_ROOM);
    EXPECT_EQ(GetMoney(&gSaveBlock1Ptr->money), 5);
}

TEST("Belongings can't change during a Frontier challenge")
{
    ClearAll();
    SetMoney(&gSaveBlock1Ptr->money, 5);
    gSaveBlock2Ptr->frontier.challengeStatus = CHALLENGE_STATUS_SAVING;
    EXPECT_EQ(ADMG_SetBelongingsAside(REGION_HOENN), ADMG_BELONGINGS_REFUSED);
    EXPECT_EQ(ADMG_ClearBelongings(REGION_NONE), ADMG_BELONGINGS_REFUSED);
    EXPECT_EQ(GetMoney(&gSaveBlock1Ptr->money), 5);
}

TEST("Saves need the PC in them from the first set on")
{
    ClearAll();
    ADMG_LoadBelongings(SAVE_STATUS_EMPTY);
    EXPECT(!ADMG_BelongingsNeedStorage());
    ADMG_SetBelongingsAside(REGION_HOENN);
    EXPECT(ADMG_BelongingsNeedStorage());
    ADMG_TakeBelongingsBack(REGION_HOENN);
    EXPECT(ADMG_BelongingsNeedStorage());
}

TEST("A save without the belongings section loads with every set free")
{
    ClearAll();
    ADMG_SetBelongingsAside(REGION_HOENN);
    EXPECT_EQ(ADMG_LoadBelongings(SAVE_STATUS_OK), SAVE_STATUS_OK);
    EXPECT(!ADMG_HasBelongings(REGION_HOENN));
    EXPECT(!ADMG_BelongingsNeedStorage());
}

TEST("The belongings section is saved from the first set on")
{
    struct ADMG_SaveRegion region;

    ClearAll();
    ADMG_LoadBelongings(SAVE_STATUS_EMPTY);
    EXPECT(!ADMG_GetBelongingsSaveRegion(&region));

    ADMG_SetBelongingsAside(REGION_HOENN);
    EXPECT(ADMG_GetBelongingsSaveRegion(&region));
    EXPECT_EQ(region.section, ADMG_SAVE_SECTION_REGIONAL_BELONGINGS);
    EXPECT_EQ(region.data, gADMG_Belongings);
    EXPECT_EQ(region.size, sizeof(struct ADMG_Belongings));

    ADMG_TakeBelongingsBack(REGION_HOENN);
    EXPECT(ADMG_GetBelongingsSaveRegion(&region));
    EXPECT_EQ(region.size, sizeof(struct ADMG_Belongings));
    EXPECT(ADMG_GetBelongingsSaveRegion(&region));
}

TEST("A save slot that is empty needs no belongings section, and one that can't be read does")
{
    struct ADMG_SaveRegion region;

    ClearAll();
    EXPECT_EQ(ADMG_LoadBelongings(SAVE_STATUS_EMPTY), SAVE_STATUS_EMPTY);
    EXPECT(!ADMG_GetBelongingsSaveRegion(&region));
    EXPECT_EQ(ADMG_LoadBelongings(SAVE_STATUS_CORRUPT), SAVE_STATUS_CORRUPT);
    EXPECT(ADMG_GetBelongingsSaveRegion(&region));
}

TEST("More than 30 kinds of items are set aside, taken back and joined")
{
    u32 count = 0;

    ASSUME(BAG_ITEMS_COUNT >= 300); // A hack can choose smaller pockets
    ClearAll();
    for (enum Item item = ITEM_NONE + 1; item < ITEMS_COUNT && count < 300; item++)
    {
        if (GetItemPocket(item) == POCKET_ITEMS && AddBagItem(item, 2))
            count++;
    }
    EXPECT_EQ(count, 300);

    EXPECT_EQ(ADMG_SetBelongingsAside(REGION_HOENN), ADMG_BELONGINGS_DONE);
    EXPECT(!IsBagPocketNonEmpty(POCKET_ITEMS));
    EXPECT_EQ(ADMG_TakeBelongingsBack(REGION_HOENN), ADMG_BELONGINGS_DONE);
    EXPECT_NE(GetBagItemId(POCKET_ITEMS, count - 1), ITEM_NONE);
    EXPECT_EQ(GetBagItemId(POCKET_ITEMS, count), ITEM_NONE);

    EXPECT_EQ(ADMG_SetBelongingsAside(REGION_HOENN), ADMG_BELONGINGS_DONE);
    EXPECT(AddBagItem(ITEM_POTION, 1));
    EXPECT_EQ(ADMG_JoinBelongings(REGION_HOENN), ADMG_BELONGINGS_DONE);
    EXPECT(CheckBagHasItem(ITEM_POTION, 3));
    for (u32 i = 0; i < count; i++)
        EXPECT_NE(GetBagItemId(POCKET_ITEMS, i), ITEM_NONE);
}
