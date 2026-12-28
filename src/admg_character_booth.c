#include "global.h"
#include "admg_character.h"
#include "bg.h"
#include "data.h"
#include "decompress.h"
#include "event_object_movement.h"
#include "gpu_regs.h"
#include "graphics.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "menu_helpers.h"
#include "overworld.h"
#include "palette.h"
#include "scanline_effect.h"
#include "sound.h"
#include "sprite.h"
#include "string_util.h"
#include "strings.h"
#include "task.h"
#include "text.h"
#include "text_window.h"
#include "window.h"
#include "constants/event_objects.h"
#include "constants/rgb.h"
#include "constants/songs.h"
#include "constants/trainers.h"

extern const struct ObjectEventGraphicsInfo *const gObjectEventGraphicsInfoPointers[];

#define VISIBLE_ROWS 6
#define ROW_HEIGHT   16
#define ARROW_HEIGHT 5

#define MAX_SWATCHES_WIDE 7
#define SWATCH_DISTANCE   17

#define NO_CHOICE CHARACTER_CHOICE_COUNT

enum
{
    WIN_BACKGROUND,
    WIN_MENU,
    WIN_MESSAGE,
    WIN_SWATCHES,
    WIN_ARROW_UP,
    WIN_ARROW_DOWN,
    WIN_COUNT,
};

enum
{
    PAL_BACKGROUND,
    PAL_MENU = 10,
    PAL_SWATCHES, // the second row's are the next ones
    PAL_FRAME = 13,
    PAL_TEXT = 15,
};

// The first colors of the menu's and the swatches' palettes are the text's
enum
{
    COLOR_BORDER = 4,
    COLOR_SELECTED,
    COLOR_SWATCHES,
};

enum
{
    SPRITE_HEAD,
    SPRITE_BODY,
    SPRITE_MAP,
    SPRITE_COUNT,
};

enum
{
    STATE_FADE_IN,
    STATE_MENU,
    STATE_COLORS,
    STATE_CONFIRM,
    STATE_FADE_OUT,
};

enum
{
    ROW_LOOK,
    ROW_SKIN,
    ROW_EYES,
    ROW_HAIR,
    ROW_HAIR_TIE,
    ROW_HAT,
    ROW_HAT_TRIM,
    ROW_TOP,
    ROW_TRIM,
    ROW_GLOVES,
    ROW_BOTTOM,
    ROW_SHOES,
    ROW_BAG,
    ROW_DONE,
    ROW_COUNT,
};

// The order the small character turns in
enum
{
    FACING_DOWN,
    FACING_LEFT,
    FACING_UP,
    FACING_RIGHT,
    FACING_COUNT,
};

static const struct
{
    const u8 *name;
    u8 style;
    u8 color;
} sRows[ROW_COUNT] =
{
    [ROW_LOOK]     = {COMPOUND_STRING("LOOK"),     CHARACTER_IS_ORIGINAL, NO_CHOICE},
    [ROW_SKIN]     = {COMPOUND_STRING("SKIN"),     NO_CHOICE,             CHARACTER_SKIN},
    [ROW_EYES]     = {COMPOUND_STRING("EYES"),     CHARACTER_EYES,        CHARACTER_EYE_COLOR},
    [ROW_HAIR]     = {COMPOUND_STRING("HAIR"),     CHARACTER_HAIR,        CHARACTER_HAIR_COLOR},
    [ROW_HAIR_TIE] = {COMPOUND_STRING("HAIR TIE"), NO_CHOICE,             CHARACTER_HAIR_TIE_COLOR},
    [ROW_HAT]      = {COMPOUND_STRING("HAT"),      CHARACTER_HAT,         CHARACTER_HAT_COLOR},
    [ROW_HAT_TRIM] = {COMPOUND_STRING("HAT TRIM"), NO_CHOICE,             CHARACTER_HAT_TRIM_COLOR},
    [ROW_TOP]      = {COMPOUND_STRING("TOP"),      CHARACTER_CLOTHES,     CHARACTER_TOP_COLOR},
    [ROW_TRIM]     = {COMPOUND_STRING("TRIM"),     NO_CHOICE,             CHARACTER_TRIM_COLOR},
    [ROW_GLOVES]   = {COMPOUND_STRING("GLOVES"),   NO_CHOICE,             CHARACTER_GLOVES_COLOR},
    [ROW_BOTTOM]   = {COMPOUND_STRING("BOTTOM"),   NO_CHOICE,             CHARACTER_PANTS_COLOR},
    [ROW_SHOES]    = {COMPOUND_STRING("SHOES"),    NO_CHOICE,             CHARACTER_SHOES_COLOR},
    [ROW_BAG]      = {COMPOUND_STRING("BAG"),      NO_CHOICE,             CHARACTER_BAG_COLOR},
    [ROW_DONE]     = {COMPOUND_STRING("DONE"),     NO_CHOICE,             NO_CHOICE},
};

static const u8 *const sEyeNames[CHARACTER_EYES_COUNT] =
{
    [CHARACTER_EYES_DEFAULT] = COMPOUND_STRING("NORMAL"),
    [CHARACTER_EYES_BUSHY] = COMPOUND_STRING("BUSHY"),
    [CHARACTER_EYES_DROWSY] = COMPOUND_STRING("DROWSY"),
    [CHARACTER_EYES_INTENSE] = COMPOUND_STRING("INTENSE"),
    [CHARACTER_EYES_POINTED] = COMPOUND_STRING("POINTED"),
    [CHARACTER_EYES_WISE] = COMPOUND_STRING("WISE"),
    [CHARACTER_EYES_BEADY] = COMPOUND_STRING("BEADY"),
    [CHARACTER_EYES_SUNGLASSES] = COMPOUND_STRING("SHADES"),
};

static const struct
{
    const u8 *name;
    bool8 hasTie;
} sHairStyles[CHARACTER_HAIR_COUNT] =
{
    [CHARACTER_HAIR_ANIME] = {COMPOUND_STRING("ANIME")},
    [CHARACTER_HAIR_ACADEMIC] = {COMPOUND_STRING("ACADEMIC")},
    [CHARACTER_HAIR_TEN_HUT] = {COMPOUND_STRING("TEN HUT")},
    [CHARACTER_HAIR_SKULKER] = {COMPOUND_STRING("SKULKER")},
    [CHARACTER_HAIR_NEIGHBOR] = {COMPOUND_STRING("NEIGHBOR")},
    [CHARACTER_HAIR_NERD] = {COMPOUND_STRING("NERD")},
    [CHARACTER_HAIR_COTE_D_AZUR] = {COMPOUND_STRING("COTE D'AZUR"), TRUE},
    [CHARACTER_HAIR_GEMEAS] = {COMPOUND_STRING("GEMEAS"), TRUE},
    [CHARACTER_HAIR_BUSINESS] = {COMPOUND_STRING("BUSINESS")},
    [CHARACTER_HAIR_SWEEP] = {COMPOUND_STRING("SWEEP")},
    [CHARACTER_HAIR_JACKIE] = {COMPOUND_STRING("JACKIE"), TRUE},
    [CHARACTER_HAIR_COWLICK] = {COMPOUND_STRING("COWLICK")},
    [CHARACTER_HAIR_LEGO_MAN] = {COMPOUND_STRING("LEGO MAN")},
    [CHARACTER_HAIR_SEANCE] = {COMPOUND_STRING("SEANCE"), TRUE},
    [CHARACTER_HAIR_CHOPSTICK_BUN] = {COMPOUND_STRING("CHOPSTICK BUN"), TRUE},
    [CHARACTER_HAIR_PONYTAIL] = {COMPOUND_STRING("PONYTAIL"), TRUE},
    [CHARACTER_HAIR_DONE_UP] = {COMPOUND_STRING("DONE UP"), TRUE},
    [CHARACTER_HAIR_MAGNATE] = {COMPOUND_STRING("MAGNATE")},
    [CHARACTER_HAIR_SLICKED_MULLET] = {COMPOUND_STRING("SLICKED MULLET")},
    [CHARACTER_HAIR_WAXED] = {COMPOUND_STRING("WAXED")},
    [CHARACTER_HAIR_WIDOW_S_PEAK] = {COMPOUND_STRING("WIDOW'S PEAK")},
    [CHARACTER_HAIR_MAD_SCIENTIST] = {COMPOUND_STRING("MAD SCIENTIST")},
    [CHARACTER_HAIR_DRAGON_MASTER] = {COMPOUND_STRING("DRAGON MASTER")},
    [CHARACTER_HAIR_WARRIOR] = {COMPOUND_STRING("WARRIOR"), TRUE},
    [CHARACTER_HAIR_TOMBOY] = {COMPOUND_STRING("TOMBOY"), TRUE},
    [CHARACTER_HAIR_JARDIN] = {COMPOUND_STRING("JARDIN"), TRUE},
    [CHARACTER_HAIR_PSYCHIC] = {COMPOUND_STRING("PSYCHIC")},
    [CHARACTER_HAIR_HELI_PAD] = {COMPOUND_STRING("HELI PAD")},
    [CHARACTER_HAIR_WAVES] = {COMPOUND_STRING("WAVES")},
    [CHARACTER_HAIR_AFRO] = {COMPOUND_STRING("AFRO")},
};

static const struct
{
    const u8 *name;
    bool8 hasTrim;
} sHats[CHARACTER_HAT_COUNT] =
{
    [CHARACTER_HAT_NONE] = {COMPOUND_STRING("NONE")},
    [CHARACTER_HAT_YAKYU_CAP] = {COMPOUND_STRING("YAKYU CAP"), TRUE},
    [CHARACTER_HAT_ADVENTURE] = {COMPOUND_STRING("ADVENTURE"), TRUE},
    [CHARACTER_HAT_HIKING_HAT] = {COMPOUND_STRING("HIKING HAT")},
    [CHARACTER_HAT_CAPTAIN] = {COMPOUND_STRING("CAPTAIN"), TRUE},
    [CHARACTER_HAT_CHEF] = {COMPOUND_STRING("CHEF")},
    [CHARACTER_HAT_GATEPERSON] = {COMPOUND_STRING("GATEPERSON"), TRUE},
    [CHARACTER_HAT_BANDANA] = {COMPOUND_STRING("BANDANA"), TRUE},
    [CHARACTER_HAT_KNIT_CAP] = {COMPOUND_STRING("KNIT CAP"), TRUE},
    [CHARACTER_HAT_BIKE_HELMET] = {COMPOUND_STRING("BIKE HELMET"), TRUE},
    [CHARACTER_HAT_TOP_HAT] = {COMPOUND_STRING("TOP HAT"), TRUE},
    [CHARACTER_HAT_BRIMMED_BERET] = {COMPOUND_STRING("BRIMMED BERET")},
    [CHARACTER_HAT_ANGLER_CAP] = {COMPOUND_STRING("ANGLER CAP"), TRUE},
};

static const u8 sText_Help[] = _("{LEFT_ARROW}{RIGHT_ARROW}: Style   A: Color\nL/R: Turn around");
static const u8 sText_ColorHelp[] = _(" color\nA: OK   B: Back");
static const u8 sText_Confirm[] = _("Is this how you look?");

static const u8 sTextColors[] = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_DARK_GRAY, TEXT_COLOR_LIGHT_GRAY};

static const u32 sBackgroundGfx[] = INCGFX_U32("graphics/character/booth.png", ".4bpp.smol");
static const u16 sBackgroundPal[] = INCGFX_U16("graphics/character/booth.png", ".gbapal");

static const struct BgTemplate sBgTemplates[] =
{
    {.bg = 0, .charBaseIndex = 0, .mapBaseIndex = 31, .priority = 1},
    {.bg = 1, .charBaseIndex = 1, .mapBaseIndex = 30, .priority = 3},
    {.bg = 2, .charBaseIndex = 2, .mapBaseIndex = 29, .priority = 0},
};

#define BACKGROUND_WIDTH  13
#define BACKGROUND_HEIGHT 14
#define FRAME_TILE        1
#define YES_NO_TILE       310

static const struct WindowTemplate sWindowTemplates[] =
{
    [WIN_BACKGROUND] = {.bg = 1, .width = BACKGROUND_WIDTH, .height = BACKGROUND_HEIGHT, .paletteNum = PAL_BACKGROUND, .baseBlock = 1},
    [WIN_MENU]       = {.bg = 0, .tilemapLeft = 14, .tilemapTop = 1,  .width = 15, .height = 12, .paletteNum = PAL_MENU, .baseBlock = 10},
    [WIN_MESSAGE]    = {.bg = 0, .tilemapLeft = 1,  .tilemapTop = 15, .width = 28, .height = 4,  .paletteNum = PAL_TEXT, .baseBlock = 190},
    // This background is two pixels higher than the others
    [WIN_SWATCHES]   = {.bg = 2, .tilemapLeft = 14, .tilemapTop = 15, .width = 15, .height = 5,  .paletteNum = PAL_SWATCHES, .baseBlock = 1},
    [WIN_ARROW_UP]   = {.bg = 2, .tilemapLeft = 21, .tilemapTop = 0,  .width = 2,  .height = 2,  .paletteNum = PAL_TEXT, .baseBlock = 76},
    [WIN_ARROW_DOWN] = {.bg = 2, .tilemapLeft = 21, .tilemapTop = 12, .width = 2,  .height = 3,  .paletteNum = PAL_TEXT, .baseBlock = 80},
    DUMMY_WIN_TEMPLATE,
};

static const struct WindowTemplate sYesNoWindowTemplate =
{
    .bg = 0, .tilemapLeft = 23, .tilemapTop = 9, .width = 6, .height = 4, .paletteNum = PAL_TEXT, .baseBlock = YES_NO_TILE,
};

static const struct OamData sPictureOam = {.shape = SPRITE_SHAPE(64x64), .size = SPRITE_SIZE(64x64), .priority = 2};
static const struct OamData sMapCharacterOam = {.shape = SPRITE_SHAPE(16x32), .size = SPRITE_SIZE(16x32), .priority = 2};

static const union AnimCmd sAnim_Normal[] =
{
    ANIMCMD_FRAME(0, 1),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_Flipped[] =
{
    ANIMCMD_FRAME(0, 1, .hFlip = TRUE),
    ANIMCMD_END,
};

static const union AnimCmd *const sAnims[] = {sAnim_Normal, sAnim_Flipped};

static const struct
{
    const struct OamData *oam;
    u16 size;
    u8 x;
    u8 y;
} sSprites[SPRITE_COUNT] =
{
    [SPRITE_HEAD] = {&sPictureOam, 64 * 64 / 2, 42, 68},
    [SPRITE_BODY] = {&sPictureOam, 64 * 64 / 2, 42, 68},
    [SPRITE_MAP]  = {&sMapCharacterOam, 16 * 32 / 2, 92, 90},
};

struct CharacterBooth
{
    MainCallback callback;
    struct CharacterLook look;
    u8 state;
    bool8 isNewGame;
    u8 rows[ROW_COUNT]; // the ones that the character has
    u8 rowCount;
    u8 row;
    u8 firstVisibleRow;
    u8 facing;
    u8 swatch;
    u8 lastColor; // to go back to
    u8 spriteIds[SPRITE_COUNT];
    struct SpriteFrameImage images[SPRITE_COUNT];
    ALIGNED(4) u8 tiles[SPRITE_COUNT][64 * 64 / 2];
    struct CharacterPicture picture;
    struct StandingCharacter standing;
};

static EWRAM_DATA struct CharacterBooth *sBooth = NULL;

static void CB2_InitBooth(void);
static void CB2_Booth(void);

u16 ADMG_IsCharacterCreationOn(void)
{
    return OW_CHARACTER_CREATION;
}

bool32 ADMG_IsPlayersRoom(void)
{
    u32 map = gSaveBlock2Ptr->playerGender == MALE ? MAP_LITTLEROOT_TOWN_BRENDANS_HOUSE_2F : MAP_LITTLEROOT_TOWN_MAYS_HOUSE_2F;

    return gSaveBlock1Ptr->location.mapId == map;
}

void ADMG_UseMirror(void)
{
    CleanupOverworldWindowsAndTilemaps();
    ADMG_OpenCharacterBooth(CB2_ReturnToFieldContinueScriptPlayMapMusic, FALSE);
}

void ADMG_OpenCharacterBooth(MainCallback callback, bool32 isNewGame)
{
    sBooth = AllocZeroed(sizeof(*sBooth));
    sBooth->callback = callback;
    sBooth->isNewGame = isNewGame;
    sBooth->look = gSaveBlock2Ptr->characterLook;
    sBooth->look.choices[CHARACTER_GENDER] = gSaveBlock2Ptr->playerGender;
    SetMainCallback2(CB2_InitBooth);
}

static u32 GetChoice(enum CharacterChoice choice)
{
    return ADMG_GetCharacterChoice(&sBooth->look, choice);
}

static bool32 HasRow(u32 row)
{
    u32 clothes = GetChoice(CHARACTER_CLOTHES);

    if (row == ROW_LOOK || row == ROW_DONE)
        return TRUE;
    if (GetChoice(CHARACTER_IS_ORIGINAL))
        return FALSE;

    switch (row)
    {
    case ROW_HAIR_TIE:
        return sHairStyles[GetChoice(CHARACTER_HAIR)].hasTie;
    case ROW_HAT_TRIM:
        return sHats[GetChoice(CHARACTER_HAT)].hasTrim;
    case ROW_TRIM:
        return clothes == CHARACTER_CLOTHES_GI || (clothes == CHARACTER_CLOTHES_DRESS && GetChoice(CHARACTER_GENDER) == MALE);
    case ROW_BOTTOM:
        return clothes == CHARACTER_CLOTHES_SHIRT;
    default:
        return TRUE;
    }
}

static void UpdateRows(void)
{
    u32 row;

    sBooth->rowCount = 0;
    for (row = 0; row < ROW_COUNT; row++)
    {
        if (HasRow(row))
            sBooth->rows[sBooth->rowCount++] = row;
    }
}

static enum CharacterChoice GetRowColor(u32 row)
{
    if (row == ROW_HAT && GetChoice(CHARACTER_HAT) == CHARACTER_HAT_NONE)
        return NO_CHOICE;
    return sRows[row].color;
}

static const u8 *GetRowValue(u32 row)
{
    bool32 isGirl = GetChoice(CHARACTER_GENDER) == FEMALE;

    switch (row)
    {
    case ROW_LOOK:
        if (!GetChoice(CHARACTER_IS_ORIGINAL))
            return COMPOUND_STRING("CUSTOM");
        return isGirl ? COMPOUND_STRING("MAY") : COMPOUND_STRING("BRENDAN");
    case ROW_EYES:
        return sEyeNames[GetChoice(CHARACTER_EYES)];
    case ROW_HAIR:
        return GetChoice(CHARACTER_HAIR) != CHARACTER_HAIR_BALD ? sHairStyles[GetChoice(CHARACTER_HAIR)].name : gText_EmptyString2;
    case ROW_HAT:
        return sHats[GetChoice(CHARACTER_HAT)].name;
    case ROW_TOP:
        switch (GetChoice(CHARACTER_CLOTHES))
        {
        case CHARACTER_CLOTHES_SHIRT:
            return COMPOUND_STRING("T-SHIRT");
        case CHARACTER_CLOTHES_GI:
            return COMPOUND_STRING("GI");
        default:
            return isGirl ? COMPOUND_STRING("DRESS") : COMPOUND_STRING("APRON");
        }
    case ROW_BOTTOM:
        return COMPOUND_STRING("PANTS");
    case ROW_SHOES:
        return ADMG_IsCharacterBarefoot(&sBooth->look) ? COMPOUND_STRING("NONE") : COMPOUND_STRING("SIMPLE");
    default:
        return gText_EmptyString2;
    }
}

static void Print(u32 windowId, u32 fontId, u32 x, u32 y, const u8 *text)
{
    AddTextPrinterParameterized3(windowId, fontId, x, y, sTextColors, TEXT_SKIP_DRAW, text);
}

static void DrawMenuRow(u32 row, u32 y, u32 swatch)
{
    const u8 *value = GetRowValue(row);
    enum CharacterChoice color = GetRowColor(row);
    u32 right = 116, room, fontId;

    Print(WIN_MENU, FONT_NORMAL, 7, y, sRows[row].name);
    if (color != NO_CHOICE && !(row == ROW_SHOES && ADMG_IsCharacterBarefoot(&sBooth->look)))
    {
        u16 rgb = ADMG_GetCharacterColor(color, GetChoice(color));

        LoadPalette(&rgb, BG_PLTT_ID(PAL_MENU) + COLOR_SWATCHES + swatch, sizeof(rgb));
        FillWindowPixelRect(WIN_MENU, PIXEL_FILL(COLOR_BORDER), right - 11, y + 3, 10, 11);
        FillWindowPixelRect(WIN_MENU, PIXEL_FILL(COLOR_SWATCHES + swatch), right - 10, y + 4, 8, 9);
        right -= 14;
    }
    room = right - 11 - GetStringWidth(FONT_NORMAL, sRows[row].name, 0);
    fontId = GetFontIdToFit(value, FONT_NORMAL, 0, room);
    Print(WIN_MENU, fontId, right - GetStringWidth(fontId, value, 0), y, value);
}

static void DrawArrow(u32 windowId, bool32 isVisible, u32 y)
{
    u32 i, inset;

    FillWindowPixelBuffer(windowId, PIXEL_FILL(TEXT_COLOR_TRANSPARENT));
    for (i = 0; isVisible && i < ARROW_HEIGHT; i++)
    {
        inset = windowId == WIN_ARROW_UP ? ARROW_HEIGHT - 1 - i : i;
        FillWindowPixelRect(windowId, PIXEL_FILL(TEXT_COLOR_DARK_GRAY), 2 + inset, y + i, (ARROW_HEIGHT - inset) * 2 - 1, 1);
    }
    PutWindowTilemap(windowId);
    CopyWindowToVram(windowId, COPYWIN_FULL);
}

static void DrawMenu(void)
{
    u32 i;

    UpdateRows();
    if (sBooth->firstVisibleRow > sBooth->row)
        sBooth->firstVisibleRow = sBooth->row;
    else if (sBooth->row >= sBooth->firstVisibleRow + VISIBLE_ROWS)
        sBooth->firstVisibleRow = sBooth->row - VISIBLE_ROWS + 1;
    if (sBooth->firstVisibleRow + VISIBLE_ROWS > sBooth->rowCount) // a change can hide rows
        sBooth->firstVisibleRow = max((s32)sBooth->rowCount - VISIBLE_ROWS, 0);

    DrawStdFrameWithCustomTileAndPalette(WIN_MENU, FALSE, FRAME_TILE, PAL_FRAME);
    FillWindowPixelBuffer(WIN_MENU, PIXEL_FILL(TEXT_COLOR_WHITE));
    for (i = 0; i < VISIBLE_ROWS && sBooth->firstVisibleRow + i < sBooth->rowCount; i++)
        DrawMenuRow(sBooth->rows[sBooth->firstVisibleRow + i], i * ROW_HEIGHT, i);
    Print(WIN_MENU, FONT_NORMAL, 0, (sBooth->row - sBooth->firstVisibleRow) * ROW_HEIGHT, gText_SelectorArrow2);
    CopyWindowToVram(WIN_MENU, COPYWIN_FULL);

    DrawArrow(WIN_ARROW_UP, sBooth->firstVisibleRow != 0, 4);
    DrawArrow(WIN_ARROW_DOWN, sBooth->firstVisibleRow + VISIBLE_ROWS < sBooth->rowCount, 12);
}

static void DrawMessage(const u8 *text)
{
    FillWindowPixelBuffer(WIN_MESSAGE, PIXEL_FILL(TEXT_COLOR_WHITE));
    Print(WIN_MESSAGE, FONT_NORMAL, 4, 0, text);
    CopyWindowToVram(WIN_MESSAGE, COPYWIN_GFX);
}

static u32 GetSwatchesWide(u32 count)
{
    return count == 7 || count > 12 ? 7 : 6;
}

static void DrawSwatches(void)
{
    enum CharacterChoice choice = GetRowColor(sBooth->rows[sBooth->row]);
    u32 i, count = ADMG_GetCharacterChoiceCount(choice), wide = GetSwatchesWide(count);

    FillWindowPixelBuffer(WIN_SWATCHES, PIXEL_FILL(TEXT_COLOR_TRANSPARENT));
    for (i = 0; i < count; i++)
    {
        u32 x = (i % wide + MAX_SWATCHES_WIDE - wide) * SWATCH_DISTANCE, y = i / wide * SWATCH_DISTANCE;
        u16 rgb = ADMG_GetCharacterColor(choice, i);

        LoadPalette(&rgb, BG_PLTT_ID(PAL_SWATCHES + i / wide) + COLOR_SWATCHES + i % wide, sizeof(rgb));
        FillWindowPixelRect(WIN_SWATCHES, PIXEL_FILL(i == sBooth->swatch ? COLOR_SELECTED : COLOR_BORDER), x, y, 16, 16);
        FillWindowPixelRect(WIN_SWATCHES, PIXEL_FILL(COLOR_SWATCHES + i % wide), x + 2, y + 2, 12, 12);
    }
    PutWindowTilemap(WIN_SWATCHES);
    SetBgTilemapPalette(2, 14, 17, 15, 3, PAL_SWATCHES + 1);
    CopyWindowToVram(WIN_SWATCHES, COPYWIN_FULL);
}

static void LoadOriginalPicture(u32 gender)
{
    u32 trainerPic = gender == MALE ? TRAINER_PIC_BRENDAN : TRAINER_PIC_MAY;

    DecompressDataWithHeaderWram(GetTrainerFrontPicData(trainerPic), sBooth->picture.tiles);
    memcpy(sBooth->picture.headPalette, GetTrainerFrontPicPalette(trainerPic), PLTT_SIZE_4BPP);
    memcpy(sBooth->picture.bodyPalette, GetTrainerFrontPicPalette(trainerPic), PLTT_SIZE_4BPP);
}

static void UpdateMapCharacter(void)
{
    static const u8 sFrames[FACING_COUNT] = {[FACING_DOWN] = 0, [FACING_LEFT] = 2, [FACING_UP] = 1, [FACING_RIGHT] = 2};
    u32 gender = GetChoice(CHARACTER_GENDER), size = sSprites[SPRITE_MAP].size;
    const u8 *tiles = sBooth->standing.tiles[0];

    if (GetChoice(CHARACTER_IS_ORIGINAL))
        tiles = gObjectEventGraphicsInfoPointers[gender == MALE ? OBJ_EVENT_GFX_BRENDAN_NORMAL : OBJ_EVENT_GFX_MAY_NORMAL]->images[0].data;
    memcpy(sBooth->tiles[SPRITE_MAP], &tiles[sFrames[sBooth->facing] * size], size);
    StartSpriteAnim(&gSprites[sBooth->spriteIds[SPRITE_MAP]], sBooth->facing == FACING_RIGHT);
}

static void UpdateCharacter(void)
{
    const u16 *palettes[SPRITE_COUNT] =
    {
        [SPRITE_HEAD] = sBooth->picture.headPalette,
        [SPRITE_BODY] = sBooth->picture.bodyPalette,
        [SPRITE_MAP] = sBooth->standing.palette,
    };
    u32 i;

    if (GetChoice(CHARACTER_IS_ORIGINAL))
    {
        LoadOriginalPicture(GetChoice(CHARACTER_GENDER));
        palettes[SPRITE_MAP] = GetChoice(CHARACTER_GENDER) == MALE ? gObjectEventPal_Brendan : gObjectEventPal_May;
    }
    else
    {
        ADMG_DrawCharacterPicture(&sBooth->look, &sBooth->picture);
        ADMG_DrawStandingCharacter(&sBooth->look, &sBooth->standing);
    }
    ADMG_SplitCharacterPicture(&sBooth->picture, sBooth->tiles[SPRITE_HEAD], sBooth->tiles[SPRITE_BODY]);
    for (i = 0; i < SPRITE_COUNT; i++)
        LoadPalette(palettes[i], OBJ_PLTT_ID(gSprites[sBooth->spriteIds[i]].oam.paletteNum), PLTT_SIZE_4BPP);
    StartSpriteAnim(&gSprites[sBooth->spriteIds[SPRITE_HEAD]], 0);
    StartSpriteAnim(&gSprites[sBooth->spriteIds[SPRITE_BODY]], 0);
    UpdateMapCharacter();
}

static void CreateSprites(void)
{
    u32 i;

    for (i = 0; i < SPRITE_COUNT; i++)
    {
        struct SpriteTemplate template =
        {
            .tileTag = TAG_NONE,
            .paletteTag = i,
            .oam = sSprites[i].oam,
            .anims = sAnims,
            .images = &sBooth->images[i],
            .affineAnims = gDummySpriteAffineAnimTable,
            .callback = SpriteCallbackDummy,
        };

        AllocSpritePalette(i);
        sBooth->images[i] = (struct SpriteFrameImage){.data = sBooth->tiles[i], .size = sSprites[i].size};
        sBooth->spriteIds[i] = CreateSprite(&template, sSprites[i].x, sSprites[i].y, i);
    }
}

static void VBlankCB_Booth(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

static void LoadBoothPalettes(void)
{
    static const u16 sColors[] = {RGB(12, 12, 12), RGB(28, 9, 7)}; // COLOR_BORDER and COLOR_SELECTED
    u32 i;

    LoadPalette(sBackgroundPal, BG_PLTT_ID(PAL_BACKGROUND), PLTT_SIZE_4BPP);
    LoadPalette(gStandardMenuPalette, BG_PLTT_ID(PAL_TEXT), PLTT_SIZE_4BPP);
    for (i = PAL_MENU; i <= PAL_SWATCHES + 1; i++)
    {
        LoadPalette(gStandardMenuPalette, BG_PLTT_ID(i), PLTT_SIZE_4BPP);
        LoadPalette(sColors, BG_PLTT_ID(i) + COLOR_BORDER, sizeof(sColors));
    }
}

static void InitBoothWindows(void)
{
    u32 stripes = sWindowTemplates[WIN_BACKGROUND].baseBlock + BACKGROUND_WIDTH - 1;

    InitWindows(sWindowTemplates);
    DeactivateAllTextPrinters();
    LoadUserWindowBorderGfx(WIN_MENU, FRAME_TILE, BG_PLTT_ID(PAL_FRAME));
    CopyToWindowPixelBuffer(WIN_BACKGROUND, sBackgroundGfx, 0, 0);
    FillBgTilemapBufferRect(1, stripes, 0, 0, DISPLAY_TILE_WIDTH, DISPLAY_TILE_HEIGHT, PAL_BACKGROUND);
    PutWindowTilemap(WIN_BACKGROUND);
    CopyWindowToVram(WIN_BACKGROUND, COPYWIN_FULL);
    DrawStdFrameWithCustomTileAndPalette(WIN_MESSAGE, TRUE, FRAME_TILE, PAL_FRAME);
}

static void CB2_InitBooth(void)
{
    SetVBlankCallback(NULL);
    SetGpuReg(REG_OFFSET_DISPCNT, 0);
    DmaFill16(3, 0, VRAM, VRAM_SIZE);
    DmaFill32(3, 0, OAM, OAM_SIZE);
    DmaFill16(3, 0, PLTT, PLTT_SIZE);
    ResetVramOamAndBgCntRegs();
    ResetAllBgsCoordinates();
    ScanlineEffect_Stop();
    ResetPaletteFade();
    ResetTasks();
    ResetSpriteData();
    FreeAllSpritePalettes();
    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, sBgTemplates, ARRAY_COUNT(sBgTemplates));
    ChangeBgY(2, Q_24_8(2), BG_COORD_SET);
    SetGpuReg(REG_OFFSET_WININ, 0);
    SetGpuReg(REG_OFFSET_WINOUT, 0);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);

    LoadBoothPalettes();
    InitBoothWindows();
    CreateSprites();
    UpdateCharacter();
    DrawMenu();
    DrawMessage(sText_Help);

    BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    ShowBg(0);
    ShowBg(1);
    ShowBg(2);
    EnableInterrupts(INTR_FLAG_VBLANK);
    SetVBlankCallback(VBlankCB_Booth);
    SetMainCallback2(CB2_Booth);
}

static void StartClosing(bool32 isKept)
{
    if (isKept)
        gSaveBlock2Ptr->characterLook = sBooth->look;
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    sBooth->state = STATE_FADE_OUT;
}

static void Close(void)
{
    MainCallback callback = sBooth->callback;

    SetVBlankCallback(NULL);
    FreeAllWindowBuffers();
    ResetSpriteData();
    FreeAllSpritePalettes();
    TRY_FREE_AND_SET_NULL(sBooth);
    SetMainCallback2(callback);
}

static void ChangeStyle(s32 by)
{
    enum CharacterChoice choice = sRows[sBooth->rows[sBooth->row]].style;
    u32 count;

    if (choice == NO_CHOICE)
        return;
    count = ADMG_GetCharacterChoiceCount(choice);
    PlaySE(SE_SELECT);
    do
    {
        sBooth->look.choices[choice] = (GetChoice(choice) + count + by) % count;
    } while (choice == CHARACTER_HAIR && GetChoice(choice) == CHARACTER_HAIR_BALD); // the menu doesn't offer it
    UpdateCharacter();
    DrawMenu();
}

static void StartChoosingColor(enum CharacterChoice choice)
{
    sBooth->state = STATE_COLORS;
    sBooth->lastColor = sBooth->look.choices[choice];
    sBooth->swatch = GetChoice(choice);
    StringCopy(gStringVar4, sRows[sBooth->rows[sBooth->row]].name);
    StringAppend(gStringVar4, sText_ColorHelp);
    DrawMessage(gStringVar4);
    DrawSwatches();
}

static void StopChoosingColor(void)
{
    sBooth->state = STATE_MENU;
    FillWindowPixelBuffer(WIN_SWATCHES, PIXEL_FILL(TEXT_COLOR_TRANSPARENT));
    CopyWindowToVram(WIN_SWATCHES, COPYWIN_GFX);
    DrawMessage(sText_Help);
}

static void PressA(void)
{
    u32 row = sBooth->rows[sBooth->row];

    if (row == ROW_DONE)
    {
        PlaySE(SE_SELECT);
        if (!sBooth->isNewGame)
        {
            StartClosing(TRUE);
            return;
        }
        sBooth->state = STATE_CONFIRM;
        DrawMessage(sText_Confirm);
        CreateYesNoMenu(&sYesNoWindowTemplate, FRAME_TILE, PAL_FRAME, 0);
    }
    else if (GetRowColor(row) != NO_CHOICE)
    {
        PlaySE(SE_SELECT);
        StartChoosingColor(GetRowColor(row));
    }
}

static void MoveCursor(s32 by)
{
    PlaySE(SE_SELECT);
    sBooth->row = (sBooth->row + sBooth->rowCount + by) % sBooth->rowCount;
    DrawMenu();
}

static void TurnAround(s32 by)
{
    PlaySE(SE_SELECT);
    sBooth->facing = (sBooth->facing + FACING_COUNT + by) % FACING_COUNT;
    UpdateMapCharacter();
}

static void HandleMenuInput(void)
{
    if (JOY_REPEAT(DPAD_UP))
        MoveCursor(-1);
    else if (JOY_REPEAT(DPAD_DOWN))
        MoveCursor(1);
    else if (JOY_REPEAT(DPAD_LEFT))
        ChangeStyle(-1);
    else if (JOY_REPEAT(DPAD_RIGHT))
        ChangeStyle(1);
    else if (JOY_NEW(L_BUTTON)) // before A, because an option makes L work as A too
        TurnAround(1);
    else if (JOY_NEW(R_BUTTON))
        TurnAround(-1);
    else if (JOY_NEW(A_BUTTON))
        PressA();
    else if (JOY_NEW(B_BUTTON) && !sBooth->isNewGame)
    {
        PlaySE(SE_PC_OFF);
        StartClosing(FALSE);
    }
}

static void HandleColorInput(void)
{
    enum CharacterChoice choice = GetRowColor(sBooth->rows[sBooth->row]);
    u32 count = ADMG_GetCharacterChoiceCount(choice), wide = GetSwatchesWide(count), swatch = sBooth->swatch;

    if (JOY_NEW(A_BUTTON))
    {
        PlaySE(SE_SELECT);
        sBooth->look.choices[choice] = swatch;
        StopChoosingColor();
        // Picking the highlighted color without moving can change the look too: it puts shoes on the gi
        UpdateCharacter();
        DrawMenu();
        return;
    }
    if (JOY_NEW(B_BUTTON))
    {
        PlaySE(SE_SELECT);
        sBooth->look.choices[choice] = sBooth->lastColor;
        StopChoosingColor();
        UpdateCharacter();
        DrawMenu();
        return;
    }

    if (JOY_REPEAT(DPAD_RIGHT))
        swatch = (swatch + 1) % count;
    else if (JOY_REPEAT(DPAD_LEFT))
        swatch = (swatch + count - 1) % count;
    else if (JOY_REPEAT(DPAD_UP | DPAD_DOWN) && count > wide)
        swatch = swatch >= wide ? swatch - wide : min(swatch + wide, count - 1);
    if (swatch == sBooth->swatch)
        return;

    PlaySE(SE_SELECT);
    sBooth->swatch = swatch;
    sBooth->look.choices[choice] = swatch;
    DrawSwatches();
    UpdateCharacter();
    DrawMenu();
}

static void HandleConfirmInput(void)
{
    switch (Menu_ProcessInputNoWrapClearOnChoose())
    {
    case 0: // Yes
        PlaySE(SE_SELECT);
        StartClosing(TRUE);
        break;
    case 1: // No
    case MENU_B_PRESSED:
        PlaySE(SE_SELECT);
        sBooth->state = STATE_MENU;
        DrawMessage(sText_Help);
        DrawMenu();
        break;
    }
}

static void CB2_Booth(void)
{
    switch (sBooth->state)
    {
    case STATE_FADE_IN:
        if (!gPaletteFade.active)
            sBooth->state = STATE_MENU;
        break;
    case STATE_MENU:
        HandleMenuInput();
        break;
    case STATE_COLORS:
        HandleColorInput();
        break;
    case STATE_CONFIRM:
        HandleConfirmInput();
        break;
    case STATE_FADE_OUT:
        if (!gPaletteFade.active)
        {
            Close();
            return;
        }
        break;
    }
    RunTextPrinters();
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}
