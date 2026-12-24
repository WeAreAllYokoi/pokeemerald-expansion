#ifndef GUARD_ADMG_BELONGINGS_H
#define GUARD_ADMG_BELONGINGS_H

#include "admg_native.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"

// A set of belongings for each region: what a player leaves in one region while they're in another
// The sets are saved with the game, so a new build converts them like the rest of the save

struct ADMG_SaveRegion;

// How many regions can have a set at once
#define ADMG_BELONGINGS_SETS 4

struct ADMG_Belongings
{
    u32 region; // enum Region, whose numbers saves keep; REGION_NONE for a free set
    u32 isEggWaiting;   // An egg is ready at the Day Care
    u32 isPartlyJoined; // Some of it is with the player already
    struct Pokemon party[PARTY_SIZE];
    struct PokemonStorage storage;
    struct DayCare daycare;
    struct Mail mail[MAIL_COUNT];
    // Quantities are plain numbers here, unlike the bag's
    struct ItemSlot items[BAG_ITEMS_COUNT];
    struct ItemSlot pokeBalls[BAG_POKEBALLS_COUNT];
    struct ItemSlot tmsHms[BAG_TMHM_COUNT];
    struct ItemSlot berries[BAG_BERRIES_COUNT];
    struct ItemSlot pcItems[PC_ITEMS_COUNT];
    // Key items stay with the player; this is what they had then, for ADMG_ClearBelongings
    struct ItemSlot keyItems[BAG_KEYITEMS_COUNT];
    struct Pokeblock pokeblocks[POKEBLOCKS_COUNT];
    u32 money;
    u32 coins;
};

extern struct ADMG_Belongings gADMG_Belongings[ADMG_BELONGINGS_SETS];

enum ADMG_BelongingsResult
{
    ADMG_BELONGINGS_DONE,
    ADMG_BELONGINGS_SOME_LEFT, // Joined what fits; the rest is still in the region's set
    ADMG_BELONGINGS_NO_SET,    // The region has no set
    ADMG_BELONGINGS_HAS_SET,   // The region has a set already
    ADMG_BELONGINGS_NO_ROOM,   // Every set is in use
    ADMG_BELONGINGS_CARRYING,  // The player still has something a set would replace
    // Not a region, or in a battle, link play, the Safari Zone, a Frontier challenge or a new game's set-up
    ADMG_BELONGINGS_REFUSED,
};

// What a set holds: the party, PC boxes, Day Care and an egg waiting there, mail, bag except key items, PC items,
// Pokéblocks, money and coins
// It holds nothing else: Kanto's Route 5 Day Care, Battle Points, Berry Powder, ash and decorations stay as they are
// Call these only where the START menu offers SAVE, never from a menu that shows the party, bag or PC
// Each one changes all of it or, unless it says otherwise, nothing

// Whether nothing else is keeping part of the player's game: a battle, link play, the Safari Zone, a Frontier challenge or
// a new game's set-up
bool32 ADMG_CanChangeBelongings(void);

ADMG_NATIVE_ENTRY bool32 ADMG_HasBelongings(ADMG_Word region);

// Move what the player has into the region's set, and leave them with nothing but their key items
ADMG_NATIVE_ENTRY ADMG_Word ADMG_SetBelongingsAside(ADMG_Word region);

// Give the player the region's set back as it was, and free it; the player must have nothing but key items and HMs
// The HMs they have stay with them
ADMG_NATIVE_ENTRY ADMG_Word ADMG_TakeBelongingsBack(ADMG_Word region);

// Add the region's set to what the player has: Pokémon and mail to the PC, items to where they were, the bag or the PC
// What doesn't fit stays in the set for another try, and until it is empty the region can't have a new one
// Pokémon arrive as if sent to the PC, without experience from the Day Care or an egg waiting there; box names stay
// Half of a fused Pokémon waits while the player has another fused with the same item
ADMG_NATIVE_ENTRY ADMG_Word ADMG_JoinBelongings(ADMG_Word region);

// Delete what the player has but key items and HMs, which a region's story gives only once
// With a region that has a set, the ones found since it was set aside go too, unless it has been partly joined. A key
// item exchanged for another since then is lost: neither one is left
// REGION_NONE keeps every key item and HM
ADMG_NATIVE_ENTRY ADMG_Word ADMG_ClearBelongings(ADMG_Word keyItemsOf);

// Free every set, as a new game does
void ADMG_FreeAllBelongings(void);

// The section for the next save, or FALSE when the game has never had a set
// Emptied sets are written with every save, since a save that fails later must not leave an old set behind
bool32 ADMG_GetBelongingsSaveRegion(struct ADMG_SaveRegion *region);
// Whether every save must have the PC in it: once the game has had a set, the two have to come from the same moment
bool32 ADMG_BelongingsNeedStorage(void);
// Read the sets after the save slot, given its status; return the status of both
// A save without the section is whole, and every set is free
u8 ADMG_LoadBelongings(u8 slotStatus);

#endif // GUARD_ADMG_BELONGINGS_H
