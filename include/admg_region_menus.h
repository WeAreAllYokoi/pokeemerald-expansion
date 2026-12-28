#ifndef GUARD_ADMG_REGION_MENUS_H
#define GUARD_ADMG_REGION_MENUS_H

#include "admg_native.h"
#include "constants/pokedex.h"

struct ADMG_RegionContent;

// What the START menu, the save window, the title menu, the Trainer Card and the Pokédex show in a game with Hoenn,
// Kanto and the regions a hack adds. With OW_MENU_REGIONS set to MENU_REGIONS_HOENN, only Hoenn's part is there.
// A FireRed or LeafGreen build has only its own flags, and its regional Pokédex is always Kanto's

// Whether those have more than Hoenn's part
bool32 ADMG_MenusShowOtherRegions(void);

// Whether the player has a Pokédex from Professor Birch, from Professor Oak or in a region a hack adds
NOINLINE ADMG_NATIVE_ENTRY bool32 ADMG_HasPokedex(void);

// Every region's badges together
NOINLINE ADMG_NATIVE_ENTRY u32 ADMG_CountBadges(void);

// How many Pokémon the menus say the player has caught. Before the National Pokédex, those in any regional Pokédex the
// player has, each once, so the number is the same wherever they stand
NOINLINE ADMG_NATIVE_ENTRY u32 ADMG_CountCaughtForMenus(void);

// Whether a regional Pokédex lists it: only those the player has, or any region's
bool32 ADMG_IsInRegionalPokedex(enum NationalDexOrder dexNum, bool32 onlyPlayers);

// Whether the regional Pokédex the player sees is Kanto's. It's the one they have, or the region's they are in when they
// have both, unless they're in an added region whose Pokédex they have
NOINLINE ADMG_NATIVE_ENTRY bool32 ADMG_ShowsKantoPokedex(void);

// How many Pokémon of that regional Pokédex the player has seen or caught (FLAG_GET_SEEN, FLAG_GET_CAUGHT)
u32 ADMG_CountInShownPokedex(u8 caseId);

// The added region whose Pokédex the player sees, or NULL if it's Hoenn's or Kanto's. It's the region's they are in, once
// they have it, with the National Pokédex too. Elsewhere, it's one of these only when they have neither of the others
const struct ADMG_RegionContent *ADMG_GetShownPokedexRegion(void);

// How far that Pokédex's numbers can go. Hoenn's and Kanto's count NONE too, so theirs is one more than the last number
u32 ADMG_GetShownPokedexSize(void);

// A Pokémon's place in an added region's Pokédex, from 1, or 0
u32 ADMG_NationalToAddedRegionOrder(const struct ADMG_RegionContent *region, enum NationalDexOrder nationalNum);

// The name, in capitals, of the region whose Pokédex the player sees. HOENN for an added region without a name
const u8 *ADMG_GetShownPokedexName(void);

#endif // GUARD_ADMG_REGION_MENUS_H
