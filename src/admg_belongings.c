#include "global.h"
#include "admg_belongings.h"
#include "admg_native_save.h"
#include "battle_pyramid.h"
#include "coins.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "item.h"
#include "link.h"
#include "mail.h"
#include "main.h"
#include "money.h"
#include "overworld.h"
#include "pokeblock.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "regions.h"
#include "safari_zone.h"
#include "save.h"
#include "script_pokemon_util.h"
#include "constants/battle_pyramid.h"
#include "constants/coins.h"

NATIVE_DATA struct ADMG_Belongings gADMG_Belongings[ADMG_BELONGINGS_SETS] = {0};
// Whether no save of this game has ever had the section, so the next one needn't have it either
static EWRAM_DATA bool8 sNeverSavedSets = FALSE;
// Copies of pockets, which are too big for the stack
static EWRAM_DATA struct ItemSlot sTmsHms[BAG_TMHM_COUNT] = {0};
static EWRAM_DATA struct ItemSlot sHms[BAG_TMHM_COUNT] = {0};
static EWRAM_DATA struct ItemSlot sKeptKeyItems[BAG_KEYITEMS_COUNT] = {0};

// Link partners have copies of the party, and a Frontier challenge keeps the whole party elsewhere
bool32 ADMG_CanChangeBelongings(void)
{
    return gSaveBlock1Ptr != NULL
        && !gMain.inBattle
        && gMain.callback2 != CB2_NewGame
        && !gReceivedRemoteLinkPlayers
        && !InUnionRoom()
        && !GetSafariZoneFlag()
        && gSaveBlock2Ptr->frontier.challengeStatus == 0
        && CurrentBattlePyramidLocation() == PYRAMID_LOCATION_NONE
        && !FlagGet(FLAG_STORING_ITEMS_IN_PYRAMID_BAG);
}

static void UpdateFollower(void)
{
    if (gMain.callback2 == CB2_Overworld)
        UpdateFollowingPokemon();
}

static struct ADMG_Belongings *FindSet(u32 region)
{
    for (u32 i = 0; i < ADMG_BELONGINGS_SETS; i++)
    {
        if (gADMG_Belongings[i].region == region)
            return &gADMG_Belongings[i];
    }
    return NULL;
}

static bool32 IsRegion(ADMG_Word region)
{
    return region != REGION_NONE && region < REGIONS_COUNT;
}

bool32 ADMG_HasBelongings(ADMG_Word region)
{
    return IsRegion(region) && FindSet(region) != NULL;
}

static bool32 HasMons(const struct PokemonStorage *storage)
{
    for (u32 box = 0; box < TOTAL_BOXES_COUNT; box++)
    {
        for (u32 pos = 0; pos < IN_BOX_COUNT; pos++)
        {
            if (GetBoxMonData((struct BoxPokemon *)&storage->boxes[box][pos], MON_DATA_SPECIES) != SPECIES_NONE)
                return TRUE;
        }
    }
    for (u32 i = 0; i < MAX_FUSION_STORAGE; i++)
    {
        if (GetMonData((struct Pokemon *)&storage->fusions[i], MON_DATA_SPECIES) != SPECIES_NONE)
            return TRUE;
    }
    return FALSE;
}

static bool32 HasDaycareMons(const struct DayCare *daycare)
{
    for (u32 i = 0; i < DAYCARE_MON_COUNT; i++)
    {
        if (GetBoxMonData((struct BoxPokemon *)&daycare->mons[i].mon, MON_DATA_SPECIES) != SPECIES_NONE)
            return TRUE;
    }
    return FALSE;
}

static bool32 HasMail(const struct Mail *mail)
{
    for (u32 i = 0; i < MAIL_COUNT; i++)
    {
        if (mail[i].itemId != ITEM_NONE)
            return TRUE;
    }
    return FALSE;
}

static bool32 HasItems(const struct ItemSlot *slots, u32 count)
{
    for (u32 i = 0; i < count; i++)
    {
        if (slots[i].itemId != ITEM_NONE)
            return TRUE;
    }
    return FALSE;
}

static bool32 HasPokeblocks(const struct Pokeblock *pokeblocks)
{
    for (u32 i = 0; i < POKEBLOCKS_COUNT; i++)
    {
        if (pokeblocks[i].color != 0)
            return TRUE;
    }
    return FALSE;
}

static bool32 HoldsMailSlot(struct Pokemon *mon, u32 slot)
{
    return GetMonData(mon, MON_DATA_SPECIES) != SPECIES_NONE
        && MonHasMail(mon)
        && GetMonData(mon, MON_DATA_MAIL) == slot;
}

// The first mail slots are for mail that Pokémon hold. A Pokémon deleted or moved with its mail leaves a slot in use
// that nothing can reach, which would otherwise count as something the player has
static void ClearUnheldMail(void)
{
    for (u32 slot = 0; slot < PARTY_SIZE; slot++)
    {
        bool32 held = FALSE;

        for (u32 i = 0; i < PARTY_SIZE; i++)
            held |= HoldsMailSlot(&gParties[B_TRAINER_PLAYER][i], slot);
        for (u32 i = 0; i < MAX_FUSION_STORAGE; i++)
            held |= HoldsMailSlot(&gPokemonStoragePtr->fusions[i], slot);
        if (!held)
            ClearMail(&gSaveBlock1Ptr->mail[slot]);
    }
}

static void ReadPocket(enum Pocket pocket, struct ItemSlot *slots)
{
    for (u32 i = 0; i < gBagPockets[pocket].capacity; i++)
        slots[i] = BagPocket_GetSlotData(&gBagPockets[pocket], i);
}

static void WritePocket(enum Pocket pocket, const struct ItemSlot *slots)
{
    for (u32 i = 0; i < gBagPockets[pocket].capacity; i++)
        BagPocket_SetSlotData(&gBagPockets[pocket], i, slots != NULL ? slots[i] : (struct ItemSlot){0});
}

static bool32 IsHm(enum Item item)
{
    return GetItemTMHMIndex(item) > NUM_TECHNICAL_MACHINES;
}

static u32 ReadHms(struct ItemSlot *hms)
{
    struct BagPocket *pocket = &gBagPockets[POCKET_TM_HM];
    u32 count = 0;

    for (u32 i = 0; i < pocket->capacity; i++)
    {
        struct ItemSlot slot = BagPocket_GetSlotData(pocket, i);
        if (IsHm(slot.itemId))
            hms[count++] = slot;
    }
    return count;
}

// Whether every HM is in the slots now, as one that was there already or in a free slot
static bool32 AddMissingHms(struct ItemSlot *slots, const struct ItemSlot *hms, u32 count)
{
    for (u32 i = 0; i < count; i++)
    {
        struct ItemSlot *free = NULL;
        bool32 isThere = FALSE;

        for (u32 j = 0; j < BAG_TMHM_COUNT; j++)
        {
            isThere |= slots[j].itemId == hms[i].itemId;
            if (free == NULL && slots[j].itemId == ITEM_NONE)
                free = &slots[j];
        }
        if (isThere)
            continue;
        if (free == NULL)
            return FALSE;
        *free = hms[i];
    }
    return TRUE;
}

// Key items and HMs aside
static bool32 IsPlayerCarryingAnything(void)
{
    for (u32 i = 0; i < gBagPockets[POCKET_TM_HM].capacity; i++)
    {
        enum Item item = GetBagItemId(POCKET_TM_HM, i);

        if (item != ITEM_NONE && !IsHm(item))
            return TRUE;
    }
    return CalculatePlayerPartyCount() != 0
        || HasMons(gPokemonStoragePtr)
        || HasDaycareMons(&gSaveBlock1Ptr->daycare)
        || HasMail(gSaveBlock1Ptr->mail)
        || IsBagPocketNonEmpty(POCKET_ITEMS)
        || IsBagPocketNonEmpty(POCKET_POKE_BALLS)
        || IsBagPocketNonEmpty(POCKET_BERRIES)
        || HasItems(gSaveBlock1Ptr->pcItems, PC_ITEMS_COUNT)
        || HasPokeblocks(gSaveBlock1Ptr->pokeblocks)
        || GetMoney(&gSaveBlock1Ptr->money) != 0
        || GetCoins() != 0;
}

static bool32 IsSetEmpty(struct ADMG_Belongings *set)
{
    for (u32 i = 0; i < PARTY_SIZE; i++)
    {
        if (GetMonData(&set->party[i], MON_DATA_SPECIES) != SPECIES_NONE)
            return FALSE;
    }
    return !HasMons(&set->storage)
        && !HasDaycareMons(&set->daycare)
        && !HasMail(set->mail)
        && !HasItems(set->items, ARRAY_COUNT(set->items))
        && !HasItems(set->pokeBalls, ARRAY_COUNT(set->pokeBalls))
        && !HasItems(set->tmsHms, ARRAY_COUNT(set->tmsHms))
        && !HasItems(set->berries, ARRAY_COUNT(set->berries))
        && !HasItems(set->pcItems, ARRAY_COUNT(set->pcItems))
        && !HasPokeblocks(set->pokeblocks)
        && set->money == 0
        && set->coins == 0;
}

static void ClearWhatThePlayerHas(void)
{
    // The PC's reset also takes Walda's phrase, which is the player's own wallpaper and not a belonging
    struct WaldaPhrase walda = gSaveBlock1Ptr->waldaPhrase;

    ZeroPlayerPartyMons();
    ResetPokemonStorageSystem();
    gSaveBlock1Ptr->waldaPhrase = walda;
    memset(&gSaveBlock1Ptr->daycare, 0, sizeof(gSaveBlock1Ptr->daycare));
    FlagClear(FLAG_PENDING_DAYCARE_EGG);
    ClearAllMail();
    WritePocket(POCKET_ITEMS, NULL);
    WritePocket(POCKET_POKE_BALLS, NULL);
    WritePocket(POCKET_TM_HM, NULL);
    WritePocket(POCKET_BERRIES, NULL);
    memset(gSaveBlock1Ptr->pcItems, 0, sizeof(gSaveBlock1Ptr->pcItems));
    ClearPokeblocks();
    SetMoney(&gSaveBlock1Ptr->money, 0);
    SetCoins(0);
    UpdateFollower();
}

ADMG_Word ADMG_SetBelongingsAside(ADMG_Word region)
{
    struct ADMG_Belongings *set;

    if (!IsRegion(region) || !ADMG_CanChangeBelongings())
        return ADMG_BELONGINGS_REFUSED;
    if (FindSet(region) != NULL)
        return ADMG_BELONGINGS_HAS_SET;
    set = FindSet(REGION_NONE);
    if (set == NULL)
        return ADMG_BELONGINGS_NO_ROOM;

    // A Sky Battle that never started leaves the party short
    RestoreShortPlayerParty();
    ClearUnheldMail();
    sNeverSavedSets = FALSE;
    set->region = region;
    memcpy(set->party, gParties[B_TRAINER_PLAYER], sizeof(set->party));
    set->storage = *gPokemonStoragePtr;
    set->daycare = gSaveBlock1Ptr->daycare;
    set->isEggWaiting = FlagGet(FLAG_PENDING_DAYCARE_EGG);
    memcpy(set->mail, gSaveBlock1Ptr->mail, sizeof(set->mail));
    ReadPocket(POCKET_ITEMS, set->items);
    ReadPocket(POCKET_POKE_BALLS, set->pokeBalls);
    ReadPocket(POCKET_TM_HM, set->tmsHms);
    ReadPocket(POCKET_BERRIES, set->berries);
    ReadPocket(POCKET_KEY_ITEMS, set->keyItems);
    memcpy(set->pcItems, gSaveBlock1Ptr->pcItems, sizeof(set->pcItems));
    memcpy(set->pokeblocks, gSaveBlock1Ptr->pokeblocks, sizeof(set->pokeblocks));
    set->money = GetMoney(&gSaveBlock1Ptr->money);
    set->coins = GetCoins();

    ClearWhatThePlayerHas();
    return ADMG_BELONGINGS_DONE;
}

ADMG_Word ADMG_TakeBelongingsBack(ADMG_Word region)
{
    struct ADMG_Belongings *set;

    if (!IsRegion(region) || !ADMG_CanChangeBelongings())
        return ADMG_BELONGINGS_REFUSED;
    set = FindSet(region);
    if (set == NULL)
        return ADMG_BELONGINGS_NO_SET;
    ClearUnheldMail();
    memcpy(sTmsHms, set->tmsHms, sizeof(sTmsHms));
    if (IsPlayerCarryingAnything() || !AddMissingHms(sTmsHms, sHms, ReadHms(sHms)))
        return ADMG_BELONGINGS_CARRYING;

    memcpy(gParties[B_TRAINER_PLAYER], set->party, sizeof(set->party));
    CalculatePlayerPartyCount();
    *gPokemonStoragePtr = set->storage;
    gSaveBlock1Ptr->daycare = set->daycare;
    if (set->isEggWaiting)
        FlagSet(FLAG_PENDING_DAYCARE_EGG);
    else
        FlagClear(FLAG_PENDING_DAYCARE_EGG);
    memcpy(gSaveBlock1Ptr->mail, set->mail, sizeof(set->mail));
    WritePocket(POCKET_ITEMS, set->items);
    WritePocket(POCKET_POKE_BALLS, set->pokeBalls);
    WritePocket(POCKET_TM_HM, sTmsHms);
    WritePocket(POCKET_BERRIES, set->berries);
    memcpy(gSaveBlock1Ptr->pcItems, set->pcItems, sizeof(set->pcItems));
    memcpy(gSaveBlock1Ptr->pokeblocks, set->pokeblocks, sizeof(set->pokeblocks));
    SetMoney(&gSaveBlock1Ptr->money, set->money);
    SetCoins(set->coins);

    memset(set, 0, sizeof(*set));
    UpdateFollower();
    return ADMG_BELONGINGS_DONE;
}

static bool32 IsPcFull(void)
{
    for (u32 box = 0; box < TOTAL_BOXES_COUNT; box++)
    {
        if (GetFirstFreeBoxSpot(box) != -1)
            return FALSE;
    }
    return TRUE;
}

static void JoinMail(struct Mail *mail)
{
    if (mail->itemId != ITEM_NONE && SaveMailToPC(mail) != MAIL_NONE)
        ClearMail(mail);
}

// A Pokémon can't hold mail in the PC, and its mail slot is the set's, not the player's, so the mail goes to the PC's
// mailbox. FALSE when the mailbox is full, and both have to wait
static bool32 JoinHeldMail(struct ADMG_Belongings *set, struct Pokemon *mon)
{
    if (MonHasMail(mon))
    {
        struct Mail *mail = &set->mail[GetMonData(mon, MON_DATA_MAIL)];
        u32 none = ITEM_NONE;
        u8 noMail = MAIL_NONE;

        JoinMail(mail);
        if (mail->itemId != ITEM_NONE)
            return FALSE;
        SetMonData(mon, MON_DATA_MAIL, &noMail);
        SetMonData(mon, MON_DATA_HELD_ITEM, &none);
    }
    return TRUE;
}

static void JoinPartyMon(struct ADMG_Belongings *set, struct Pokemon *mon)
{
    if (GetMonData(mon, MON_DATA_SPECIES) == SPECIES_NONE || IsPcFull() || !JoinHeldMail(set, mon))
        return;

    if (CopyMonToPC(mon) == MON_GIVEN_TO_PC)
        ZeroMonData(mon);
}

static void JoinBoxMon(struct BoxPokemon *boxMon)
{
    struct Pokemon mon;

    if (GetBoxMonData(boxMon, MON_DATA_SPECIES) == SPECIES_NONE)
        return;
    BoxMonToMon(boxMon, &mon);
    if (CopyMonToPC(&mon) == MON_GIVEN_TO_PC)
        ZeroBoxMonData(boxMon);
}

static void JoinItems(struct ItemSlot *slots, u32 count, bool32 pcFirst)
{
    for (u32 i = 0; i < count; i++)
    {
        enum Item item = slots[i].itemId;
        u16 quantity = slots[i].quantity;

        if (item == ITEM_NONE)
            continue;
        if ((pcFirst && AddPCItem(item, quantity))
            || AddBagItem(item, quantity)
            || (!pcFirst && AddPCItem(item, quantity)))
            slots[i] = (struct ItemSlot){0};
    }
}

ADMG_Word ADMG_JoinBelongings(ADMG_Word region)
{
    struct ADMG_Belongings *set;
    u32 moved;

    if (!IsRegion(region) || !ADMG_CanChangeBelongings())
        return ADMG_BELONGINGS_REFUSED;
    set = FindSet(region);
    if (set == NULL)
        return ADMG_BELONGINGS_NO_SET;

    for (u32 i = 0; i < PARTY_SIZE; i++)
        JoinPartyMon(set, &set->party[i]);
    for (u32 i = 0; i < DAYCARE_MON_COUNT; i++)
    {
        // The Day Care keeps a Pokémon's mail beside it
        JoinMail(&set->daycare.mons[i].mail.message);
        if (set->daycare.mons[i].mail.message.itemId == ITEM_NONE)
            JoinBoxMon(&set->daycare.mons[i].mon);
    }
    for (u32 box = 0; box < TOTAL_BOXES_COUNT; box++)
    {
        for (u32 pos = 0; pos < IN_BOX_COUNT; pos++)
            JoinBoxMon(&set->storage.boxes[box][pos]);
    }
    // A fused Pokémon's other half waits in the slot of the item that fused them
    for (u32 i = 0; i < MAX_FUSION_STORAGE; i++)
    {
        if (GetMonData(&set->storage.fusions[i], MON_DATA_SPECIES) != SPECIES_NONE
            && GetMonData(&gPokemonStoragePtr->fusions[i], MON_DATA_SPECIES) == SPECIES_NONE
            && JoinHeldMail(set, &set->storage.fusions[i]))
        {
            gPokemonStoragePtr->fusions[i] = set->storage.fusions[i];
            ZeroMonData(&set->storage.fusions[i]);
        }
    }
    // The first slots are held mail, which went with its Pokémon or still waits
    for (u32 i = PARTY_SIZE; i < MAIL_COUNT; i++)
        JoinMail(&set->mail[i]);

    JoinItems(set->items, ARRAY_COUNT(set->items), FALSE);
    JoinItems(set->pokeBalls, ARRAY_COUNT(set->pokeBalls), FALSE);
    JoinItems(set->tmsHms, ARRAY_COUNT(set->tmsHms), FALSE);
    JoinItems(set->berries, ARRAY_COUNT(set->berries), FALSE);
    JoinItems(set->pcItems, ARRAY_COUNT(set->pcItems), TRUE);
    for (u32 i = 0; i < POKEBLOCKS_COUNT; i++)
    {
        if (set->pokeblocks[i].color != 0 && AddPokeblock(&set->pokeblocks[i]))
            memset(&set->pokeblocks[i], 0, sizeof(set->pokeblocks[i]));
    }

    moved = min(set->money, MAX_MONEY - min(MAX_MONEY, GetMoney(&gSaveBlock1Ptr->money)));
    AddMoney(&gSaveBlock1Ptr->money, moved);
    set->money -= moved;
    moved = min(set->coins, MAX_COINS - min(MAX_COINS, GetCoins()));
    SetCoins(GetCoins() + moved);
    set->coins -= moved;

    // The parents are leaving the Day Care, so an egg that was waiting there goes too
    set->isEggWaiting = FALSE;
    set->isPartlyJoined = TRUE;
    if (!IsSetEmpty(set))
        return ADMG_BELONGINGS_SOME_LEFT;
    memset(set, 0, sizeof(*set));
    return ADMG_BELONGINGS_DONE;
}

static void KeepListedKeyItems(const struct ItemSlot *listed)
{
    struct BagPocket *pocket = &gBagPockets[POCKET_KEY_ITEMS];
    u32 count = 0;

    memset(sKeptKeyItems, 0, sizeof(sKeptKeyItems));
    for (u32 i = 0; i < pocket->capacity; i++)
    {
        struct ItemSlot slot = BagPocket_GetSlotData(pocket, i);

        for (u32 j = 0; slot.itemId != ITEM_NONE && j < BAG_KEYITEMS_COUNT; j++)
        {
            if (listed[j].itemId == slot.itemId)
            {
                sKeptKeyItems[count++] = slot;
                break;
            }
        }
    }
    WritePocket(POCKET_KEY_ITEMS, sKeptKeyItems);
}

ADMG_Word ADMG_ClearBelongings(ADMG_Word keyItemsOf)
{
    struct ADMG_Belongings *set = NULL;

    if (keyItemsOf >= REGIONS_COUNT || !ADMG_CanChangeBelongings())
        return ADMG_BELONGINGS_REFUSED;
    if (keyItemsOf != REGION_NONE)
    {
        set = FindSet(keyItemsOf);
        if (set == NULL)
            return ADMG_BELONGINGS_NO_SET;
    }

    memset(sHms, 0, sizeof(sHms));
    ReadHms(sHms);
    ClearWhatThePlayerHas();
    // After a partial join the player has gone on with the set's key items, and the list no longer says which are new
    if (set == NULL || set->isPartlyJoined)
    {
        WritePocket(POCKET_TM_HM, sHms);
    }
    else
    {
        // The set took the HMs the player had then, so the ones they have now are new
        KeepListedKeyItems(set->keyItems);
        if (gSaveBlock1Ptr->registeredItem != ITEM_NONE && !CheckBagHasItem(gSaveBlock1Ptr->registeredItem, 1))
            gSaveBlock1Ptr->registeredItem = ITEM_NONE;
    }
    return ADMG_BELONGINGS_DONE;
}

void ADMG_FreeAllBelongings(void)
{
    memset(gADMG_Belongings, 0, sizeof(gADMG_Belongings));
}

// The sets up to the last one in use
static u32 CountSetsToSave(void)
{
    u32 count = 0;
    for (u32 i = 0; i < ADMG_BELONGINGS_SETS; i++)
    {
        if (gADMG_Belongings[i].region != REGION_NONE)
            count = i + 1;
    }
    return count;
}

bool32 ADMG_GetBelongingsSaveRegion(struct ADMG_SaveRegion *region)
{
    u32 count = CountSetsToSave();
    if (count == 0 && sNeverSavedSets)
        return FALSE;
    // A section holds at least one record, so emptied sets are saved as one free one
    region->section = ADMG_SAVE_SECTION_REGIONAL_BELONGINGS;
    region->data = gADMG_Belongings;
    region->size = max(count, 1) * sizeof(gADMG_Belongings[0]);
    return TRUE;
}

bool32 ADMG_BelongingsNeedStorage(void)
{
    return !sNeverSavedSets;
}

u8 ADMG_LoadBelongings(u8 slotStatus)
{
    struct ADMG_SaveRegion region = {ADMG_SAVE_SECTION_REGIONAL_BELONGINGS, gADMG_Belongings, sizeof(gADMG_Belongings)};
    u8 status;

    ADMG_FreeAllBelongings();
    // A slot that can't be read may have sets in it, which a new game's save must write over
    sNeverSavedSets = slotStatus == SAVE_STATUS_EMPTY;
    if (slotStatus != SAVE_STATUS_OK)
        return slotStatus;

    status = ADMG_NativeSaveRead(&region, 1);
    if (status == SAVE_STATUS_EMPTY)
    {
        sNeverSavedSets = TRUE;
        status = SAVE_STATUS_OK;
    }
    return status;
}
