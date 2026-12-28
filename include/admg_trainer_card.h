#ifndef GUARD_ADMG_TRAINER_CARD_H
#define GUARD_ADMG_TRAINER_CARD_H

#include "admg_native.h"
#include "gba/types.h"
#include "constants/admg_regions.h"

#define ADMG_TRAINER_CARD_REGION_HOENN 0
#define ADMG_TRAINER_CARD_REGION_KANTO 1
#define ADMG_TRAINER_CARD_REGION_ADDED(slot) (2 + (slot)) // A region in gADMG_Regions
#define ADMG_TRAINER_CARD_REGIONS_COUNT ADMG_TRAINER_CARD_REGION_ADDED(ADMG_REGION_SLOTS)

// Which regions' badges the player's card shows while OW_FLAG_CLUSTER_TRAINER_CARD's flag is set. With two or three, the
// card has a row for each, and it's taller with three; with one, it's the game's own layout with that region's badges.
// Looks and the red star work on any of them. Link cards, the player's own card in the Union Room and FireRed/LeafGreen
// cards ignore the flag.
#define ADMG_TRAINER_CARD_BADGES(region) (1 << (region))
#define ADMG_TRAINER_CARD_BADGES_HOENN ADMG_TRAINER_CARD_BADGES(ADMG_TRAINER_CARD_REGION_HOENN)
#define ADMG_TRAINER_CARD_BADGES_KANTO ADMG_TRAINER_CARD_BADGES(ADMG_TRAINER_CARD_REGION_KANTO)
#define ADMG_TRAINER_CARD_BADGES_BOTH  (ADMG_TRAINER_CARD_BADGES_HOENN | ADMG_TRAINER_CARD_BADGES_KANTO)
#define ADMG_TRAINER_CARD_MAX_ROWS     3
#define ADMG_TRAINER_CARD_THIRD_ROW_Y  20 // In tiles, below the screen, which shows it by scrolling its lines

#define ADMG_TRAINER_CARD_PAGE_COLOURS    0
#define ADMG_TRAINER_CARD_PAGE_DESIGNS    1
#define ADMG_TRAINER_CARD_PAGE_ANIMATIONS 2

#define ADMG_TRAINER_CARD_TEXT_PROMPT           0
#define ADMG_TRAINER_CARD_TEXT_CONFIRM          1
#define ADMG_TRAINER_CARD_TEXT_COLOURS          2
#define ADMG_TRAINER_CARD_TEXT_DESIGNS          3
#define ADMG_TRAINER_CARD_TEXT_ANIMATION_PROMPT 4
#define ADMG_TRAINER_CARD_TEXT_ANIMATIONS       5

#define ADMG_TRAINER_CARD_MAX_LOOK_PALETTES 7
#define ADMG_TRAINER_CARD_TILEMAP_WIDTH     30
#define ADMG_TRAINER_CARD_TILEMAP_HEIGHT    20
#define ADMG_TRAINER_CARD_TILEMAP_SIZE      (ADMG_TRAINER_CARD_TILEMAP_WIDTH * ADMG_TRAINER_CARD_TILEMAP_HEIGHT)

// Reserved BG palette slots on the card front while the flag is set or the look chooser is open:
//   0: card body look #0 (base)
//   1: outer surround stripes (BG 2)
//   2: swatch / YES-NO window frame while a look is chosen, otherwise the third row's badges
//   3: the first row's badges, and the third's while a look is chosen
//   4: gold stars
//   5, 6, 7, 10, 11, 12: extra card body look palettes #1..#6 (5-6 borrowed by COLOURS grid)
//   8: trainer picture body
//   9: custom character head (free when player is Brendan/May)
//  13: the second row's badges
//  14: red Hall of Fame star
//  15: card text & message box
#define ADMG_TRAINER_CARD_PAL_SWATCH_FRAME 2
#define ADMG_TRAINER_CARD_PAL_THIRD_ROW    2
#define ADMG_TRAINER_CARD_PAL_FIRST_ROW    3
#define ADMG_TRAINER_CARD_PAL_SECOND_ROW   13
#define ADMG_TRAINER_CARD_PAL_RED_STAR     14

// BG palette slots used for card body look palettes 0..6
extern const u8 gADMG_TrainerCardLookPalSlots[ADMG_TRAINER_CARD_MAX_LOOK_PALETTES];
// Optional RAM backing store for up to 7 card body look palettes (16 RGB555 colors each)
extern u16 gADMG_TrainerCardLookPalettes[ADMG_TRAINER_CARD_MAX_LOOK_PALETTES][16];
// Per-tile look palette index (0..6, mapping through gADMG_TrainerCardLookPalSlots) for the 30x20 front tilemap
extern u8 gADMG_TrainerCardTilePalMap[ADMG_TRAINER_CARD_TILEMAP_SIZE];
// Number of active look palettes in gADMG_TrainerCardLookPalettes (0..7)
extern u8 gADMG_TrainerCardLookPalCount;

// Feature toggle & SDK-wrappable hooks (all non-static, NOINLINE, ADMG_NATIVE_ENTRY)
NOINLINE ADMG_NATIVE_ENTRY bool32 ADMG_IsClusterTrainerCardOn(void);
// ADMG_TRAINER_CARD_BADGES(region) for each region that has badges: Hoenn, Kanto, and the added regions with a badgeFlag.
NOINLINE ADMG_NATIVE_ENTRY u32 ADMG_TrainerCardRegionsWithBadges(void);
// The regions to show, in the same form: all of them unless a mod says otherwise, or Hoenn and Kanto with OW_MENU_REGIONS on
// Hoenn. An answer without a region that has badges counts as no mod's.
NOINLINE ADMG_NATIVE_ENTRY u32 ADMG_TrainerCardBadgeRegions(void);
// ADMG_TRAINER_CARD_REGION_*: the region whose badges come first.
NOINLINE ADMG_NATIVE_ENTRY u32 ADMG_TrainerCardHomeRegion(void);
NOINLINE ADMG_NATIVE_ENTRY void ADMG_TrainerCardAfterPalettes(void);
// Must not write BG palette slots 5-6 while the COLOURS page is open (borrowed by the grid).
NOINLINE ADMG_NATIVE_ENTRY void ADMG_TrainerCardFrame(void);
NOINLINE ADMG_NATIVE_ENTRY bool32 ADMG_TrainerCardHofStarRed(void);

// Swatch / look chooser hooks
NOINLINE ADMG_NATIVE_ENTRY u32 ADMG_TrainerCardLookCount(u32 page);
// Writes at most 63 bytes plus EOS into dest.
NOINLINE ADMG_NATIVE_ENTRY void ADMG_TrainerCardLookName(u32 page, u32 index, u8 *dest);
NOINLINE ADMG_NATIVE_ENTRY u16 ADMG_TrainerCardLookSwatch(u32 index);
// On ADMG_TRAINER_CARD_PAGE_COLOURS (0), must set look palette #0 only (grid borrows BG slots 5-6).
NOINLINE ADMG_NATIVE_ENTRY void ADMG_TrainerCardPreviewLook(u32 page, u32 index);
// ADMG_TRAINER_CARD_TEXT_DESIGNS (3) must fit 60 bytes with the arrow (64-byte footer buffer).
NOINLINE ADMG_NATIVE_ENTRY const u8 *ADMG_TrainerCardText(u32 which);
NOINLINE ADMG_NATIVE_ENTRY void ADMG_TrainerCardLookChosen(u32 page, u32 index);

// C helpers callable by the SDK to apply multi-palette card looks
NOINLINE ADMG_NATIVE_ENTRY void ADMG_TrainerCardResetLook(void);
NOINLINE ADMG_NATIVE_ENTRY void ADMG_TrainerCardSetLookPalette(u32 slotIndex, const u16 *palette);
NOINLINE ADMG_NATIVE_ENTRY void ADMG_TrainerCardLoadLookPalettes(void);
NOINLINE ADMG_NATIVE_ENTRY void ADMG_TrainerCardSetSurroundPalette(const u16 *palette);
NOINLINE ADMG_NATIVE_ENTRY void ADMG_TrainerCardSetTilePaletteMap(const u8 *map);
NOINLINE ADMG_NATIVE_ENTRY void ADMG_TrainerCardApplyTilePalettes(void);

// Internal helpers used by src/trainer_card.c
// Fills rows with the regions the card shows, top to bottom, and returns how many. The home region comes first. The added region
// the player is in, or ADMG_TRAINER_CARD_REGIONS_COUNT for none, always has a row, and has the card's only one if regions is one.
u32 ADMG_ChooseTrainerCardRows(u32 regions, u32 home, u32 current, u8 *rows);
// The regions to show if no mod chooses, as ADMG_TrainerCardBadgeRegions gives them.
u32 ADMG_GetDefaultTrainerCardRegions(void);
void ADMG_TrainerCardSetActiveFrontTilemap(const u16 *tilemap, bool32 hasThirdRow);
// With hasThirdRow, also copies the second badge row's boxes to where the tall card shows the third's from, below the screen.
void ADMG_TrainerCardApplyTilePalettesToBuffer(u16 *dst, const u16 *src, bool32 hasThirdRow);

// Entry point for choosing a card look (defined in src/trainer_card.c) and its script special
NOINLINE ADMG_NATIVE_ENTRY void ADMG_ShowTrainerCardChooseLook(void (*callback)(void));
void ADMG_TrainerCardChooseLook(void);

#endif // GUARD_ADMG_TRAINER_CARD_H
