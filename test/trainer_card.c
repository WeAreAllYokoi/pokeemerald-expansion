#include "global.h"
#include "admg_feature_settings.h"
#include "admg_region.h"
#include "admg_trainer_card.h"
#include "malloc.h"
#include "config/overworld.h"
#include "constants/admg_regions.h"
#include "test/kanto.h"
#include "test/test.h"

#define JOHTO ADMG_TRAINER_CARD_REGION_ADDED(ADMG_REGION_SLOT_JOHTO)
#define ALOLA ADMG_TRAINER_CARD_REGION_ADDED(ADMG_REGION_SLOT_ALOLA)
#define NOWHERE ADMG_TRAINER_CARD_REGIONS_COUNT // Not in an added region

TEST("Trainer Card: a region has badges if it's Hoenn, Kanto or an added one with a badgeFlag")
{
    u32 regions = ADMG_TrainerCardRegionsWithBadges();

    EXPECT_EQ(regions & ADMG_TRAINER_CARD_BADGES_BOTH, ADMG_TRAINER_CARD_BADGES_BOTH);
    EXPECT(regions & ADMG_TRAINER_CARD_BADGES(JOHTO));
    for (u32 slot = 0; slot < ADMG_REGION_SLOTS; slot++)
    {
        bool32 hasBadges = gADMG_Regions[slot].region != REGION_NONE && gADMG_Regions[slot].badgeFlag != 0;

        EXPECT_EQ((regions & ADMG_TRAINER_CARD_BADGES(ADMG_TRAINER_CARD_REGION_ADDED(slot))) != 0, hasBadges);
    }
}

TEST("Trainer Card: OW_MENU_REGIONS on Hoenn keeps added regions' badges off the card")
{
    TEST_FEATURE_SETTING(ADMG_SETTING_MENU_REGIONS, MENU_REGIONS_BOTH);
    EXPECT_EQ(ADMG_TrainerCardBadgeRegions(), ADMG_TrainerCardRegionsWithBadges());
    TEST_FEATURE_SETTING(ADMG_SETTING_MENU_REGIONS, MENU_REGIONS_HOENN);
    EXPECT_EQ(ADMG_TrainerCardBadgeRegions(), ADMG_TRAINER_CARD_BADGES_BOTH);
}

TEST("Trainer Card: only a card with a third row has tiles below the screen")
{
    u32 hasThirdRow = FALSE;
    u16 *src, *dst;

    PARAMETRIZE { hasThirdRow = FALSE; }
    PARAMETRIZE { hasThirdRow = TRUE; }

    src = AllocZeroed(ADMG_TRAINER_CARD_TILEMAP_SIZE * sizeof(*src));
    dst = AllocZeroed(32 * 32 * sizeof(*dst));
    for (u32 i = 1; i < ADMG_TRAINER_CARD_TILEMAP_SIZE; i++)
        src[i] = i;
    ADMG_TrainerCardApplyTilePalettesToBuffer(dst, src, hasThirdRow);
    for (u32 col = 0; col < 32; col++)
    {
        for (u32 row = 0; row < 2; row++)
            EXPECT_EQ(dst[32 * (ADMG_TRAINER_CARD_THIRD_ROW_Y + row) + col], hasThirdRow ? dst[32 * (16 + row) + col] : 0);
    }
    EXPECT_NE(dst[32 * 16 + 1], 0);
    Free(dst);
    Free(src);
}

TEST("Trainer Card: each region has a badge row, the home region's first")
{
    u32 home = 0, second = 0, third = 0;
    u8 rows[ADMG_TRAINER_CARD_MAX_ROWS];

    PARAMETRIZE { home = ADMG_TRAINER_CARD_REGION_HOENN; second = ADMG_TRAINER_CARD_REGION_KANTO; third = JOHTO; }
    PARAMETRIZE { home = ADMG_TRAINER_CARD_REGION_KANTO; second = ADMG_TRAINER_CARD_REGION_HOENN; third = JOHTO; }
    PARAMETRIZE { home = JOHTO; second = ADMG_TRAINER_CARD_REGION_HOENN; third = ADMG_TRAINER_CARD_REGION_KANTO; }

    EXPECT_EQ(ADMG_ChooseTrainerCardRows(ADMG_TRAINER_CARD_BADGES_BOTH | ADMG_TRAINER_CARD_BADGES(JOHTO), home, NOWHERE, rows), 3);
    EXPECT_EQ(rows[0], home);
    EXPECT_EQ(rows[1], second);
    EXPECT_EQ(rows[2], third);
}

TEST("Trainer Card: a home region the card doesn't show leaves the order as it is")
{
    u8 rows[ADMG_TRAINER_CARD_MAX_ROWS];

    EXPECT_EQ(ADMG_ChooseTrainerCardRows(ADMG_TRAINER_CARD_BADGES_BOTH, JOHTO, NOWHERE, rows), 2);
    EXPECT_EQ(rows[0], ADMG_TRAINER_CARD_REGION_HOENN);
    EXPECT_EQ(rows[1], ADMG_TRAINER_CARD_REGION_KANTO);
}

TEST("Trainer Card: the added region the player is in always has a badge row")
{
    u8 rows[ADMG_TRAINER_CARD_MAX_ROWS];

    // One region's badges give way to it
    EXPECT_EQ(ADMG_ChooseTrainerCardRows(ADMG_TRAINER_CARD_BADGES_HOENN, ADMG_TRAINER_CARD_REGION_HOENN, JOHTO, rows), 1);
    EXPECT_EQ(rows[0], JOHTO);

    // Two regions' badges keep their rows
    EXPECT_EQ(ADMG_ChooseTrainerCardRows(ADMG_TRAINER_CARD_BADGES_BOTH, ADMG_TRAINER_CARD_REGION_KANTO, JOHTO, rows), 3);
    EXPECT_EQ(rows[0], ADMG_TRAINER_CARD_REGION_KANTO);
    EXPECT_EQ(rows[1], ADMG_TRAINER_CARD_REGION_HOENN);
    EXPECT_EQ(rows[2], JOHTO);
}

TEST("Trainer Card: with four regions, the one the player is in takes the last badge row")
{
    u32 regions = ADMG_TRAINER_CARD_BADGES_BOTH | ADMG_TRAINER_CARD_BADGES(JOHTO) | ADMG_TRAINER_CARD_BADGES(ALOLA);
    u8 rows[ADMG_TRAINER_CARD_MAX_ROWS];

    EXPECT_EQ(ADMG_ChooseTrainerCardRows(regions, ADMG_TRAINER_CARD_REGION_HOENN, ALOLA, rows), 3);
    EXPECT_EQ(rows[0], ADMG_TRAINER_CARD_REGION_HOENN);
    EXPECT_EQ(rows[1], ADMG_TRAINER_CARD_REGION_KANTO);
    EXPECT_EQ(rows[2], ALOLA);

    // The home region keeps the first
    EXPECT_EQ(ADMG_ChooseTrainerCardRows(regions, ALOLA, ALOLA, rows), 3);
    EXPECT_EQ(rows[0], ALOLA);
    EXPECT_EQ(rows[1], ADMG_TRAINER_CARD_REGION_HOENN);
    EXPECT_EQ(rows[2], ADMG_TRAINER_CARD_REGION_KANTO);
}
