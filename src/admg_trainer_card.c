#include "global.h"
#include "admg_feature_bindings.h"
#include "admg_retention.h"
#include "admg_trainer_card.h"
#include "bg.h"
#include "event_data.h"
#include "overworld.h"
#include "palette.h"
#include "strings.h"
#include "constants/characters.h"

const u8 gADMG_TrainerCardLookPalSlots[ADMG_TRAINER_CARD_MAX_LOOK_PALETTES] =
{
    0, 5, 6, 7, 10, 11, 12,
};

EWRAM_DATA u16 gADMG_TrainerCardLookPalettes[ADMG_TRAINER_CARD_MAX_LOOK_PALETTES][16] = {0};
EWRAM_DATA u8 gADMG_TrainerCardTilePalMap[ADMG_TRAINER_CARD_TILEMAP_SIZE] = {0};
EWRAM_DATA u8 gADMG_TrainerCardLookPalCount = 0;

static EWRAM_DATA const u16 *sActiveFrontTilemap = NULL;

NOINLINE ADMG_NATIVE_ENTRY bool32 ADMG_IsClusterTrainerCardOn(void)
{
    u32 flag = ADMG_GetFeatureBinding(ADMG_BINDING_OW_FLAG_CLUSTER_TRAINER_CARD);

    return flag != 0 && FlagGet(flag);
}

NOINLINE ADMG_NATIVE_ENTRY u32 ADMG_TrainerCardBadgeRegions(void)
{
    return ADMG_TRAINER_CARD_BADGES_BOTH;
}

NOINLINE ADMG_NATIVE_ENTRY u32 ADMG_TrainerCardHomeRegion(void)
{
    return ADMG_TRAINER_CARD_REGION_HOENN;
}

NOINLINE ADMG_NATIVE_ENTRY void ADMG_TrainerCardAfterPalettes(void)
{
}

NOINLINE ADMG_NATIVE_ENTRY void ADMG_TrainerCardFrame(void)
{
}

NOINLINE ADMG_NATIVE_ENTRY bool32 ADMG_TrainerCardHofStarRed(void)
{
    return FALSE;
}

NOINLINE ADMG_NATIVE_ENTRY u32 ADMG_TrainerCardLookCount(u32 page)
{
    (void)page;
    return 0;
}

NOINLINE ADMG_NATIVE_ENTRY void ADMG_TrainerCardLookName(u32 page, u32 index, u8 *dest)
{
    (void)page;
    (void)index;
    if (dest != NULL)
        dest[0] = EOS;
}

NOINLINE ADMG_NATIVE_ENTRY u16 ADMG_TrainerCardLookSwatch(u32 index)
{
    (void)index;
    return 0;
}

NOINLINE ADMG_NATIVE_ENTRY void ADMG_TrainerCardPreviewLook(u32 page, u32 index)
{
    (void)page;
    (void)index;
}

NOINLINE ADMG_NATIVE_ENTRY const u8 *ADMG_TrainerCardText(u32 which)
{
    (void)which;
    return gText_EmptyString2;
}

NOINLINE ADMG_NATIVE_ENTRY void ADMG_TrainerCardLookChosen(u32 page, u32 index)
{
    (void)page;
    (void)index;
}

NOINLINE ADMG_NATIVE_ENTRY void ADMG_TrainerCardResetLook(void)
{
    memset(gADMG_TrainerCardTilePalMap, 0, sizeof(gADMG_TrainerCardTilePalMap));
    gADMG_TrainerCardLookPalCount = 0;
}

NOINLINE ADMG_NATIVE_ENTRY void ADMG_TrainerCardSetLookPalette(u32 slotIndex, const u16 *palette)
{
    if (slotIndex >= ADMG_TRAINER_CARD_MAX_LOOK_PALETTES || palette == NULL)
        return;

    memcpy(gADMG_TrainerCardLookPalettes[slotIndex], palette, PLTT_SIZE_4BPP);
    LoadPalette(palette, BG_PLTT_ID(gADMG_TrainerCardLookPalSlots[slotIndex]), PLTT_SIZE_4BPP);
    if (slotIndex + 1 > gADMG_TrainerCardLookPalCount)
        gADMG_TrainerCardLookPalCount = slotIndex + 1;
}

NOINLINE ADMG_NATIVE_ENTRY void ADMG_TrainerCardLoadLookPalettes(void)
{
    u32 i;
    u32 count = gADMG_TrainerCardLookPalCount;

    if (count > ADMG_TRAINER_CARD_MAX_LOOK_PALETTES)
        count = ADMG_TRAINER_CARD_MAX_LOOK_PALETTES;

    for (i = 0; i < count; i++)
        LoadPalette(gADMG_TrainerCardLookPalettes[i], BG_PLTT_ID(gADMG_TrainerCardLookPalSlots[i]), PLTT_SIZE_4BPP);
}

NOINLINE ADMG_NATIVE_ENTRY void ADMG_TrainerCardSetSurroundPalette(const u16 *palette)
{
    if (palette == NULL)
        return;

    LoadPalette(palette, BG_PLTT_ID(1), PLTT_SIZE_4BPP);
}

NOINLINE ADMG_NATIVE_ENTRY void ADMG_TrainerCardSetTilePaletteMap(const u8 *map)
{
    if (map == NULL)
        memset(gADMG_TrainerCardTilePalMap, 0, sizeof(gADMG_TrainerCardTilePalMap));
    else
        memcpy(gADMG_TrainerCardTilePalMap, map, sizeof(gADMG_TrainerCardTilePalMap));
}

void ADMG_TrainerCardSetActiveFrontTilemap(const u16 *tilemap)
{
    sActiveFrontTilemap = tilemap;
}

void ADMG_TrainerCardApplyTilePalettesToBuffer(u16 *dst, const u16 *src)
{
    u32 row, col;

    for (row = 0; row < ADMG_TRAINER_CARD_TILEMAP_HEIGHT; row++)
    {
        for (col = 0; col < 32; col++)
        {
            if (col < ADMG_TRAINER_CARD_TILEMAP_WIDTH)
            {
                u32 idx = ADMG_TRAINER_CARD_TILEMAP_WIDTH * row + col;
                u16 entry = src[idx];
                u8 slot = gADMG_TrainerCardTilePalMap[idx];

                if (slot > 0 && slot < ADMG_TRAINER_CARD_MAX_LOOK_PALETTES)
                    entry = (entry & 0x0FFF) | ((u16)gADMG_TrainerCardLookPalSlots[slot] << 12);
                dst[32 * row + col] = entry;
            }
            else
            {
                dst[32 * row + col] = src[0];
            }
        }
    }
}

NOINLINE ADMG_NATIVE_ENTRY void ADMG_TrainerCardApplyTilePalettes(void)
{
    u16 *dst = GetBgTilemapBuffer(0);

    if (dst == NULL || sActiveFrontTilemap == NULL)
        return;

    ADMG_TrainerCardApplyTilePalettesToBuffer(dst, sActiveFrontTilemap);
    CopyBgTilemapBufferToVram(0);
}

void ADMG_TrainerCardChooseLook(void)
{
    CleanupOverworldWindowsAndTilemaps();
    ADMG_ShowTrainerCardChooseLook(CB2_ReturnToFieldContinueScriptPlayMapMusic);
}

ADMG_RETAIN_DATA(gADMG_TrainerCardLookPalSlots);
ADMG_RETAIN_DATA(gADMG_TrainerCardLookPalettes);
ADMG_RETAIN_DATA(gADMG_TrainerCardTilePalMap);
ADMG_RETAIN_DATA(gADMG_TrainerCardLookPalCount);

ADMG_RETAIN_FUNCTION(ADMG_IsClusterTrainerCardOn);
ADMG_RETAIN_FUNCTION(ADMG_TrainerCardBadgeRegions);
ADMG_RETAIN_FUNCTION(ADMG_TrainerCardHomeRegion);
ADMG_RETAIN_FUNCTION(ADMG_TrainerCardAfterPalettes);
ADMG_RETAIN_FUNCTION(ADMG_TrainerCardFrame);
ADMG_RETAIN_FUNCTION(ADMG_TrainerCardHofStarRed);
ADMG_RETAIN_FUNCTION(ADMG_TrainerCardLookCount);
ADMG_RETAIN_FUNCTION(ADMG_TrainerCardLookName);
ADMG_RETAIN_FUNCTION(ADMG_TrainerCardLookSwatch);
ADMG_RETAIN_FUNCTION(ADMG_TrainerCardPreviewLook);
ADMG_RETAIN_FUNCTION(ADMG_TrainerCardText);
ADMG_RETAIN_FUNCTION(ADMG_TrainerCardLookChosen);
ADMG_RETAIN_FUNCTION(ADMG_TrainerCardResetLook);
ADMG_RETAIN_FUNCTION(ADMG_TrainerCardSetLookPalette);
ADMG_RETAIN_FUNCTION(ADMG_TrainerCardLoadLookPalettes);
ADMG_RETAIN_FUNCTION(ADMG_TrainerCardSetSurroundPalette);
ADMG_RETAIN_FUNCTION(ADMG_TrainerCardSetTilePaletteMap);
ADMG_RETAIN_FUNCTION(ADMG_TrainerCardApplyTilePalettes);
ADMG_RETAIN_FUNCTION(ADMG_TrainerCardChooseLook);
