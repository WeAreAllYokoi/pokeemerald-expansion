#include "global.h"
#include "admg_character.h"
#include "admg_region.h"
#include "admg_region_menus.h"
#include "admg_retention.h"
#include "admg_trainer_card.h"
#include "regions.h"
#include "scanline_effect.h"
#include "palette.h"
#include "task.h"
#include "main.h"
#include "window.h"
#include "malloc.h"
#include "link.h"
#include "bg.h"
#include "sound.h"
#include "frontier_pass.h"
#include "overworld.h"
#include "menu.h"
#include "text.h"
#include "text_window.h"
#include "event_data.h"
#include "admg_state.h"
#include "constants/admg_state_ids.h"
#include "easy_chat.h"
#include "money.h"
#include "strings.h"
#include "string_util.h"
#include "trainer_card.h"
#include "gpu_regs.h"
#include "international_string_util.h"
#include "pokedex.h"
#include "pokemon_icon.h"
#include "graphics.h"
#include "pokemon_icon.h"
#include "trainer_pokemon_sprites.h"
#include "contest_util.h"
#include "decompress.h"
#include "constants/songs.h"
#include "constants/game_stat.h"
#include "constants/battle_frontier.h"
#include "constants/rgb.h"
#include "constants/trainers.h"
#include "constants/union_room.h"

enum {
    WIN_MSG,
    WIN_CARD_TEXT,
    WIN_TRAINER_PIC,
};

struct TrainerCardData
{
    u8 mainState;
    u8 printState;
    u8 gfxLoadState;
    u8 bgPalLoadState;
    u8 flipDrawState;
    bool8 isLink;
    u8 timeColonBlinkTimer;
    bool8 timeColonInvisible;
    bool8 onBack;
    bool8 allowDMACopy;
    bool8 hasPokedex;
    bool8 hasHofResult;
    bool8 hasLinkResults;
    bool8 hasBattleTowerWins;
    bool8 unused_E;
    bool8 unused_F;
    bool8 hasTrades;
    u8 easyChatProfile[TRAINER_CARD_PROFILE_LENGTH][13];
    u8 textPlayersCard[70];
    u8 textHofTime[70];
    u8 textLinkBattleType[140];
    u8 textLinkBattleWins[70];
    u8 textLinkBattleLosses[140];
    u8 textNumTrades[140];
    u8 textBerryCrushPts[140];
    u8 textUnionRoomStats[70];
    u8 textNumLinkPokeblocks[70];
    u8 textNumLinkContests[70];
    u8 textBattleFacilityStat[70];
    u16 monIconPal[16 * PARTY_SIZE];
    s8 flipBlendY;
    bool8 timeColonNeedDraw;
    u8 cardType;
    bool8 isHoenn;
    u16 blendColor;
    MainCallback callback2;
    struct TrainerCard trainerCard;
    u16 frontTilemap[600];
    u16 backTilemap[600];
    u16 bgTilemap[600];
    u8 stickerTiles[0x200];
    u8 cardTiles[0x2300];
    u16 cardTilemapBuffer[0x1000];
    u16 bgTilemapBuffer[0x1000];
    u16 cardTop;
    u8 language;
    u8 badgeRegions; // ADMG_TRAINER_CARD_BADGES, or 0 for the game's own card
    bool8 isCluster; // a badge row for each region
    bool8 isTall; // the cluster card with a third row
    u8 rowRegions[ADMG_TRAINER_CARD_MAX_ROWS]; // ADMG_TRAINER_CARD_REGION_* of each badge row, top to bottom
    u8 rowsCount;
    bool8 isFlipping;
    bool8 isChooseLook;
    u8 swatchWindowId;
    u8 yesNoWindowId;
    u8 swatchPage;
    bool8 swatchNeedsPreview;
    u8 swatchColourIndex;
    u16 swatchDesignIndex;
    u16 swatchDesignScroll;
    u8 badgeCount[ADMG_TRAINER_CARD_MAX_ROWS][NUM_BADGES];
    u8 badgeTiles[ADMG_TRAINER_CARD_MAX_ROWS][0x80 * NUM_BADGES];
    u8 tallLines[2][DISPLAY_HEIGHT]; // For the front and the back, the tilemap's line that each line of the screen shows
};

// EWRAM
EWRAM_DATA struct TrainerCard gTrainerCards[4] = {0};
EWRAM_DATA static struct TrainerCardData *sData = NULL;

//this file's functions
static void VblankCb_TrainerCard(void);
static void HblankCb_TrainerCard(void);
static void BlinkTimeColon(void);
static void CB2_TrainerCard(void);
static void CloseTrainerCard(u8 task);
static bool8 PrintAllOnCardFront(void);
static void DrawTrainerCardWindow(u8);
static void CreateTrainerCardTrainerPic(void);
static void DrawCardScreenBackground(u16 *);
static void DrawCardFrontOrBack(u16 *);
static void DrawStarsAndBadgesOnCard(void);
static void PrintTimeOnCard(void);
static void FlipTrainerCard(void);
static bool8 IsCardFlipTaskActive(void);
static bool8 LoadCardGfx(void);
static void CB2_InitTrainerCard(void);
static u32 GetCappedGameStat(u8 statId, u32 maxValue);
static bool8 HasAllFrontierSymbols(void);
static u16 GetCaughtMonsCount(void);
static void SetPlayerCardData(struct TrainerCard *, u8);
static void TrainerCard_GenerateCardForPlayer(struct TrainerCard *);
static u8 VersionToCardType(enum GameVersion);
static void SetDataFromTrainerCard(void);
static void InitGpuRegs(void);
static void ResetGpuRegs(void);
static void InitBgsAndWindows(void);
static void SetTrainerCardCb2(void);
static void SetUpTrainerCardTask(void);
static void InitTrainerCardData(void);
static u8 GetSetCardType(void);
static void PrintNameOnCardFront(void);
static void PrintIdOnCard(void);
static void PrintMoneyOnCard(void);
static void PrintPokedexOnCard(void);
static void PrintProfilePhraseOnCard(void);
static bool8 PrintAllOnCardBack(void);
static void PrintNameOnCardBack(void);
static void PrintHofDebutTimeOnCard(void);
static void PrintLinkBattleResultsOnCard(void);
static void PrintTradesStringOnCard(void);
static void PrintBerryCrushStringOnCard(void);
static void PrintPokeblockStringOnCard(void);
static void PrintUnionStringOnCard(void);
static void PrintContestStringOnCard(void);
static void PrintPokemonIconsOnCard(void);
static void PrintBattleFacilityStringOnCard(void);
static void PrintStickersOnCard(void);
static void BufferTextsVarsForCardPage2(void);
static void BufferNameForCardBack(void);
static void BufferHofDebutTime(void);
static void BufferLinkBattleResults(void);
static void BufferNumTrades(void);
static void BufferBerryCrushPoints(void);
static void BufferUnionRoomStats(void);
static void BufferLinkPokeblocksNum(void);
static void BufferLinkContestNum(void);
static void BufferBattleFacilityStats(void);
static void PrintStatOnBackOfCard(u8 top, const u8 *str1, u8 *str2, const u8 *color);
static void LoadStickerGfx(void);
static u8 SetCardBgsAndPals(void);
static void DrawCardBackStats(void);
static void Task_DoCardFlipTask(u8);
static bool8 Task_BeginCardFlip(struct Task *task);
static bool8 Task_AnimateCardFlipDown(struct Task *task);
static bool8 Task_DrawFlippedCardSide(struct Task *task);
static bool8 Task_SetCardFlipped(struct Task *task);
static bool8 Task_AnimateCardFlipUp(struct Task *task);
static bool8 Task_EndCardFlip(struct Task *task);
static void UpdateCardFlipRegs(u16);
static void LoadMonIconGfx(void);
static bool32 UseLookHooks(void);
static void LoadCardBasePalettes(void);
static void StartChooseLookFlow(void);
static void HandleChoosePromptInput(void);
static void HandleChooseAnimationPromptInput(void);
static void HandleChooseSwatchInput(void);
static void HandleChooseConfirmInput(void);
static void CommitSwatchWindow(void);
static void CommitChooseConfirm(void);

static const u32 sTrainerCardStickers_Gfx[]      = INCGFX_U32("graphics/trainer_card/frlg/stickers.png", ".4bpp.smol");
static const u16 sUnused_Pal[]                   = INCGFX_U16("graphics/trainer_card/unused.pal", ".gbapal");
static const u16 sHoennTrainerCardBronze_Pal[]   = INCGFX_U16("graphics/trainer_card/bronze.pal", ".gbapal");
static const u16 sKantoTrainerCardGreen_Pal[]    = INCGFX_U16("graphics/trainer_card/frlg/green.pal", ".gbapal");
static const u16 sHoennTrainerCardCopper_Pal[]   = INCGFX_U16("graphics/trainer_card/copper.pal", ".gbapal");
static const u16 sKantoTrainerCardBronze_Pal[]   = INCGFX_U16("graphics/trainer_card/frlg/bronze.pal", ".gbapal");
static const u16 sHoennTrainerCardSilver_Pal[]   = INCGFX_U16("graphics/trainer_card/silver.pal", ".gbapal");
static const u16 sKantoTrainerCardSilver_Pal[]   = INCGFX_U16("graphics/trainer_card/frlg/silver.pal", ".gbapal");
static const u16 sHoennTrainerCardGold_Pal[]     = INCGFX_U16("graphics/trainer_card/gold.pal", ".gbapal");
static const u16 sKantoTrainerCardGold_Pal[]     = INCGFX_U16("graphics/trainer_card/frlg/gold.pal", ".gbapal");
static const u16 sHoennTrainerCardFemaleBg_Pal[] = INCGFX_U16("graphics/trainer_card/female_bg.pal", ".gbapal");
static const u16 sKantoTrainerCardFemaleBg_Pal[] = INCGFX_U16("graphics/trainer_card/frlg/female_bg.pal", ".gbapal");
static const u16 sHoennTrainerCardBadges_Pal[]   = INCGFX_U16("graphics/trainer_card/badges.png", ".gbapal");
static const u16 sKantoTrainerCardBadges_Pal[]   = INCGFX_U16("graphics/trainer_card/frlg/badges.png", ".gbapal");
static const u16 sTrainerCardStar_Pal[]          = INCGFX_U16("graphics/trainer_card/star.pal", ".gbapal");
static const u16 sTrainerCardRedStar_Pal[]       = INCGFX_U16("graphics/trainer_card/star_red.pal", ".gbapal");
static const u16 sClusterKantoBlue_Pal[]         = INCGFX_U16("graphics/trainer_card/cluster_kanto_blue.pal", ".gbapal");
static const u16 sTrainerCardSticker1_Pal[]      = INCGFX_U16("graphics/trainer_card/frlg/stickers1.pal", ".gbapal");
static const u16 sTrainerCardSticker2_Pal[]      = INCGFX_U16("graphics/trainer_card/frlg/stickers2.pal", ".gbapal");
static const u16 sTrainerCardSticker3_Pal[]      = INCGFX_U16("graphics/trainer_card/frlg/stickers3.pal", ".gbapal");
static const u16 sTrainerCardSticker4_Pal[]      = INCGFX_U16("graphics/trainer_card/frlg/stickers4.pal", ".gbapal");
static const u32 sHoennTrainerCardBadges_Gfx[]   = INCGFX_U32("graphics/trainer_card/badges.png", ".4bpp.smol");
static const u32 sKantoTrainerCardBadges_Gfx[]   = INCGFX_U32("graphics/trainer_card/frlg/badges.png", ".4bpp.smol");

static const struct BgTemplate sTrainerCardBgTemplates[4] =
{
    {
        .bg = 0,
        .charBaseIndex = 0,
        .mapBaseIndex = 27,
        .screenSize = 2,
        .paletteMode = 0,
        .priority = 2,
        .baseTile = 0
    },
    {
        .bg = 1,
        .charBaseIndex = 2,
        .mapBaseIndex = 29,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 0,
        .baseTile = 0
    },
    {
        .bg = 2,
        .charBaseIndex = 0,
        .mapBaseIndex = 30,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 3,
        .baseTile = 0
    },
    {
        .bg = 3,
        .charBaseIndex = 0,
        .mapBaseIndex = 31,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 1,
        .baseTile = 192
    },
};

static const struct WindowTemplate sTrainerCardWindowTemplates[] =
{
    [WIN_MSG] = {
        .bg = 1,
        .tilemapLeft = 2,
        .tilemapTop = 15,
        .width = 27,
        .height = 4,
        .paletteNum = 15,
        .baseBlock = 0x253,
    },
    [WIN_CARD_TEXT] = {
        .bg = 1,
        .tilemapLeft = 1,
        .tilemapTop = 1,
        .width = 28,
        .height = 18,
        .paletteNum = 15,
        .baseBlock = 0x1,
    },
    [WIN_TRAINER_PIC] = {
        .bg = 3,
        .tilemapLeft = 19,
        .tilemapTop = 5,
        .width = 9,
        .height = 10,
        .paletteNum = 8,
        .baseBlock = 0x150,
    },
    DUMMY_WIN_TEMPLATE
};

static const u16 *const sHoennTrainerCardPals[] =
{
    gHoennTrainerCardGreen_Pal,  // Default (0 stars)
    sHoennTrainerCardBronze_Pal, // 1 star
    sHoennTrainerCardCopper_Pal, // 2 stars
    sHoennTrainerCardSilver_Pal, // 3 stars
    sHoennTrainerCardGold_Pal,   // 4 stars
};

static const u16 *const sKantoTrainerCardPals[] =
{
    gKantoTrainerCardBlue_Pal,   // Default (0 stars)
    sKantoTrainerCardGreen_Pal,  // 1 star
    sKantoTrainerCardBronze_Pal, // 2 stars
    sKantoTrainerCardSilver_Pal, // 3 stars
    sKantoTrainerCardGold_Pal,   // 4 stars
};

static const u8 sTrainerCardTextColors[] = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_DARK_GRAY, TEXT_COLOR_LIGHT_GRAY};
static const u8 sTrainerCardStatColors[] = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_RED, TEXT_COLOR_LIGHT_RED};
static const u8 sTimeColonInvisibleTextColors[6] = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_TRANSPARENT, TEXT_COLOR_TRANSPARENT};

static const u8 sTrainerPicOffset[2][GENDER_COUNT][2] =
{
    // Kanto
    {
        [MALE]   = {13, 4},
        [FEMALE] = {13, 4}
    },
    // Hoenn
    {
        [MALE]   = {1, 0},
        [FEMALE] = {1, 0}
    },
};

static const u8 sTrainerPicFacilityClass[][GENDER_COUNT] =
{
    [CARD_TYPE_FRLG] =
    {
        [MALE]   = FACILITY_CLASS_RED,
        [FEMALE] = FACILITY_CLASS_LEAF
    },
    [CARD_TYPE_RS] =
    {
        [MALE]   = FACILITY_CLASS_RS_BRENDAN,
        [FEMALE] = FACILITY_CLASS_RS_MAY
    },
    [CARD_TYPE_EMERALD] =
    {
        [MALE]   = FACILITY_CLASS_BRENDAN,
        [FEMALE] = FACILITY_CLASS_MAY
    }
};

static bool8 (*const sTrainerCardFlipTasks[])(struct Task *) =
{
    Task_BeginCardFlip,
    Task_AnimateCardFlipDown,
    Task_DrawFlippedCardSide,
    Task_SetCardFlipped,
    Task_AnimateCardFlipUp,
    Task_EndCardFlip,
};

static void VblankCb_TrainerCard(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
    BlinkTimeColon();
    if (sData->allowDMACopy)
        DmaCopy16(3, &gScanlineEffectRegBuffers[0], &gScanlineEffectRegBuffers[1], 0x140);
}

// The cluster card's band (source lines 104-145) has 8 px of colour above the
// badge grid (source 112-143) and 2 px below it, so the grid is drawn 3 px
// higher to sit centred: 5 px of band above it and 5 below. The GBA samples a
// BG pixel at source = (line + VOFS) & 0x1FF, so a positive VOFS pulls the
// content up. The band's stripes are 2 px with a period of 4 (source 104 is the
// top edge, then 105-106 dark, 107-108 light, 109-110 dark, ...).
//   - Lines 105-140 show source 108-143, so the band above the grid and the
//     grid itself keep one unbroken stripe run.
//   - Lines 141-143 show source 108-110 (light, dark, dark), which continues
//     the stripes from line 140 down to the unshifted line 144.
#define CLUSTER_SHIFT_FIRST_LINE       105
#define CLUSTER_SHIFT_LAST_LINE        140
#define CLUSTER_GRID_SHIFT_PX          3
#define CLUSTER_BAND_BOTTOM_FIRST_LINE 141
#define CLUSTER_BAND_BOTTOM_LAST_LINE  143
#define CLUSTER_BAND_BOTTOM_VOFS       ((u16)(-33) & 0x1FF) // (141 - 33) = source 108

static u16 GetClusterCardVOffset(u16 line)
{
    if (line >= CLUSTER_SHIFT_FIRST_LINE && line <= CLUSTER_SHIFT_LAST_LINE)
        return CLUSTER_GRID_SHIFT_PX;
    if (line >= CLUSTER_BAND_BOTTOM_FIRST_LINE && line <= CLUSTER_BAND_BOTTOM_LAST_LINE)
        return CLUSTER_BAND_BOTTOM_VOFS;
    return 0;
}

// The tall card has the cluster card's tilemaps, and each line of the screen shows one of their lines. That makes room for
// a third row of badges, 2 px between the rows and the same white above the banner, and leaves out lines that only repeat
// a stripe. The third row is in the tilemap below the screen.
#define TALL_CARD_TEXT_SHIFT   8 // How far the text of the front is above the cluster card's
#define TALL_CARD_TITLE_SHIFT  6 // The same for the ID on the banner
#define TALL_CARD_BACK_SHIFT   5 // The same for the name on the back's banner

struct TallCardPart
{
    u8 line;   // The screen's line it begins on. It ends where the next begins
    u8 source; // The tilemap's line shown there
};

static const struct TallCardPart sTallCardFront[] =
{
    {0,   0},
    {1,   6},   // border, and the white above the banner
    {10,  16},  // banner
    {25,  33},  // name to time, and the picture
    {95,  104}, // band
    {98,  112}, // first row
    {114, 107},
    {116, 128}, // second row
    {132, 107},
    {134, ADMG_TRAINER_CARD_THIRD_ROW_Y * 8},
    {150, 105},
    {152, 147}, // white below the band, and border
    {159, 159},
};

// The rows of the back stay where they are, and blank lines around them make up the height
static const struct TallCardPart sTallCardBack[] =
{
    {0,   0},
    {1,   6},   // border and banner
    {34,  139}, // below the corners of the white part
    {39,  39},  // rows
    {144, 136},
    {149, 144}, // border
    {159, 159},
};

static void SetTallCardLines(u8 *lines, const struct TallCardPart *parts, u32 count)
{
    u32 part = 0;

    for (u32 line = 0; line < DISPLAY_HEIGHT; line++)
    {
        if (part + 1 < count && line == parts[part + 1].line)
            part++;
        lines[line] = parts[part].source + line - parts[part].line;
    }
}

// The offset that shows the tilemap's line for a line of the screen. While the card flips, fold is the flip's own offset:
// line 1 above the card, and lines from below the screen under it. Line 0 is shown instead, which is always blank.
static u16 GetTallCardVOffset(u32 line, u16 fold)
{
    u32 source = (line + fold) & 0x1FF;

    if (line >= DISPLAY_HEIGHT)
        return 0;
    if ((sData->isFlipping && source <= 1) || source >= DISPLAY_HEIGHT)
        source = 0;
    return (sData->tallLines[sData->onBack][source] - line) & 0x1FF;
}

static void SetTallCardScroll(u32 vcount)
{
    u32 line = (vcount + 1) & 0xFF;
    u16 fold = sData->isFlipping ? gScanlineEffectRegBuffers[1][vcount] : 0;
    u16 offset = GetTallCardVOffset(line, fold);

    REG_BG0VOFS = offset;
    REG_BG3VOFS = sData->isFlipping ? 0 : offset;
}

static void HblankCb_TrainerCard(void)
{
    u32 vcount = REG_VCOUNT & 0xFF; // Read before anything else, because the next line can begin while this runs
    u16 backup;
    u16 bgVOffset;
    u16 clusterVOffset;

    // This sets the scroll for the line after vcount. If something held the interrupt up, that line has already begun,
    // and vcount would be one too high
    if (!(REG_DISPSTAT & DISPSTAT_HBLANK))
        vcount = (REG_VCOUNT - 1) & 0xFF;

    backup = REG_IME;
    REG_IME = 0;
    if (sData->isTall)
    {
        SetTallCardScroll(vcount);
        REG_IME = backup;
        return;
    }
    bgVOffset = gScanlineEffectRegBuffers[1][vcount];
    clusterVOffset = (sData->isCluster && !sData->onBack) ? GetClusterCardVOffset((vcount + 1) & 0xFF) : 0;
    if (!sData->isCluster)
        REG_BG0VOFS = bgVOffset;
    else if (sData->isFlipping)
        REG_BG0VOFS = (bgVOffset + clusterVOffset) & 0x1FF; // fold offset plus the grid shift
    else
        REG_BG0VOFS = clusterVOffset;
    if (sData->isCluster)
        REG_BG3VOFS = sData->isFlipping ? 0 : clusterVOffset; // badges follow the grid; nothing on BG3 during a flip
    REG_IME = backup;
}

// States for Task_TrainerCard. Skips the initial states, which are done once in order
#define STATE_HANDLE_INPUT_FRONT  10
#define STATE_HANDLE_INPUT_BACK   11
#define STATE_WAIT_FLIP_TO_BACK   12
#define STATE_WAIT_FLIP_TO_FRONT  13
#define STATE_CLOSE_CARD          14
#define STATE_WAIT_LINK_PARTNER   15
#define STATE_CLOSE_CARD_LINK     16
#define STATE_CHOOSE_PROMPT           17
#define STATE_CHOOSE_SWATCH           18
#define STATE_CHOOSE_CONFIRM          19
#define STATE_CHOOSE_ANIMATION_PROMPT 20
#define STATE_CHOOSE_SWATCH_COMMIT    21
#define STATE_CHOOSE_CONFIRM_COMMIT   22

static void CB2_TrainerCard(void)
{
    RunTasks();
    if (sData != NULL && UseLookHooks() && !gPaletteFade.active
     && sData->mainState >= STATE_HANDLE_INPUT_FRONT
     && sData->mainState != STATE_CLOSE_CARD)
        ADMG_TrainerCardFrame();
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

static void CloseTrainerCard(u8 taskId)
{
    if (sData->isCluster)
    {
        SetHBlankCallback(NULL);
        REG_BG0VOFS = 0;
        REG_BG3VOFS = 0;
    }
    if (UseLookHooks())
    {
        ADMG_TrainerCardSetActiveFrontTilemap(NULL, FALSE);
        ADMG_TrainerCardResetLook();
    }
    SetMainCallback2(sData->callback2);
    FreeAllWindowBuffers();
    FREE_AND_SET_NULL(sData);
    DestroyTask(taskId);
}

static void Task_TrainerCard(u8 taskId)
{
    switch (sData->mainState)
    {
    // Draw card initially
    case 0:
        if (!IsDma3ManagerBusyWithBgCopy())
        {
            FillWindowPixelBuffer(WIN_CARD_TEXT, PIXEL_FILL(0));
            sData->mainState++;
        }
        break;
    case 1:
        if (PrintAllOnCardFront())
            sData->mainState++;
        break;
    case 2:
        DrawTrainerCardWindow(WIN_CARD_TEXT);
        sData->mainState++;
        break;
    case 3:
        FillWindowPixelBuffer(WIN_TRAINER_PIC, PIXEL_FILL(0));
        CreateTrainerCardTrainerPic();
        DrawTrainerCardWindow(WIN_TRAINER_PIC);
        sData->mainState++;
        break;
    case 4:
        DrawCardScreenBackground(sData->bgTilemap);
        sData->mainState++;
        break;
    case 5:
        DrawCardFrontOrBack(sData->frontTilemap);
        sData->mainState++;
        break;
    case 6:
        DrawStarsAndBadgesOnCard();
        sData->mainState++;
        break;
    // Fade in
    case 7:
        if (gWirelessCommType == 1 && gReceivedRemoteLinkPlayers == TRUE)
        {
            LoadWirelessStatusIndicatorSpriteGfx();
            CreateWirelessStatusIndicatorSprite(DISPLAY_WIDTH - 10, DISPLAY_HEIGHT - 10);
        }
        BlendPalettes(PALETTES_ALL, 16, sData->blendColor);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, sData->blendColor);
        SetVBlankCallback(VblankCb_TrainerCard);
        sData->mainState++;
        break;
    case 8:
        if (!UpdatePaletteFade() && !IsDma3ManagerBusyWithBgCopy())
        {
            PlaySE(SE_RG_CARD_OPEN);
            if (sData->isChooseLook)
                StartChooseLookFlow();
            else
                sData->mainState = STATE_HANDLE_INPUT_FRONT;
        }
        break;
    case 9:
        if (!IsSEPlaying())
            sData->mainState++;
        break;
    case STATE_HANDLE_INPUT_FRONT:
        // Blink the : in play time
        if (!gReceivedRemoteLinkPlayers && sData->timeColonNeedDraw)
        {
            PrintTimeOnCard();
            DrawTrainerCardWindow(WIN_CARD_TEXT);
            sData->timeColonNeedDraw = FALSE;
        }
        if (JOY_NEW(A_BUTTON))
        {
            FlipTrainerCard();
            PlaySE(SE_RG_CARD_FLIP);
            sData->mainState = STATE_WAIT_FLIP_TO_BACK;
        }
        else if (JOY_NEW(B_BUTTON))
        {
            if (gReceivedRemoteLinkPlayers && sData->isLink && InUnionRoom() == TRUE)
            {
                sData->mainState = STATE_WAIT_LINK_PARTNER;
            }
            else
            {
                BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, sData->blendColor);
                sData->mainState = STATE_CLOSE_CARD;
            }
        }
        break;
    case STATE_WAIT_FLIP_TO_BACK:
        if (IsCardFlipTaskActive() && Overworld_IsRecvQueueAtMax() != TRUE)
        {
            PlaySE(SE_RG_CARD_OPEN);
            sData->mainState = STATE_HANDLE_INPUT_BACK;
        }
        break;
    case STATE_HANDLE_INPUT_BACK:
        if (JOY_NEW(B_BUTTON))
        {
            if (gReceivedRemoteLinkPlayers && sData->isLink && InUnionRoom() == TRUE)
            {
                sData->mainState = STATE_WAIT_LINK_PARTNER;
            }
            else if (gReceivedRemoteLinkPlayers)
            {
                BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, sData->blendColor);
                sData->mainState = STATE_CLOSE_CARD;
            }
            else
            {
                FlipTrainerCard();
                sData->mainState = STATE_WAIT_FLIP_TO_FRONT;
                PlaySE(SE_RG_CARD_FLIP);
            }
        }
        else if (JOY_NEW(A_BUTTON))
        {
           if (gReceivedRemoteLinkPlayers && sData->isLink && InUnionRoom() == TRUE)
           {
               sData->mainState = STATE_WAIT_LINK_PARTNER;
           }
           else
           {
               BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, sData->blendColor);
               sData->mainState = STATE_CLOSE_CARD;
           }
        }
        break;
    case STATE_WAIT_LINK_PARTNER:
        SetCloseLinkCallback();
        DrawDialogueFrame(WIN_MSG, TRUE);
        AddTextPrinterParameterized(WIN_MSG, FONT_NORMAL, gText_WaitingTrainerFinishReading, 0, 1, 255, 0);
        CopyWindowToVram(WIN_MSG, COPYWIN_FULL);
        sData->mainState = STATE_CLOSE_CARD_LINK;
        break;
    case STATE_CLOSE_CARD_LINK:
        if (!gReceivedRemoteLinkPlayers)
        {
            BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, sData->blendColor);
            sData->mainState = STATE_CLOSE_CARD;
        }
        break;
    case STATE_CLOSE_CARD:
        if (!UpdatePaletteFade())
            CloseTrainerCard(taskId);
        break;
    case STATE_WAIT_FLIP_TO_FRONT:
        if (IsCardFlipTaskActive() && Overworld_IsRecvQueueAtMax() != TRUE)
        {
            sData->mainState = STATE_HANDLE_INPUT_FRONT;
            PlaySE(SE_RG_CARD_OPEN);
        }
        break;
    case STATE_CHOOSE_PROMPT:
        HandleChoosePromptInput();
        break;
    case STATE_CHOOSE_ANIMATION_PROMPT:
        HandleChooseAnimationPromptInput();
        break;
    case STATE_CHOOSE_SWATCH:
        HandleChooseSwatchInput();
        break;
    case STATE_CHOOSE_CONFIRM:
        HandleChooseConfirmInput();
        break;
    case STATE_CHOOSE_SWATCH_COMMIT:
        CommitSwatchWindow();
        break;
    case STATE_CHOOSE_CONFIRM_COMMIT:
        CommitChooseConfirm();
        break;
   }
}

static const struct ADMG_RegionContent *GetAddedRegionOfRow(u32 region)
{
    return region >= ADMG_TRAINER_CARD_REGION_ADDED(0) ? &gADMG_Regions[region - ADMG_TRAINER_CARD_REGION_ADDED(0)] : NULL;
}

static const u32 *GetBadgeGfx(u32 region)
{
    const struct ADMG_RegionContent *added = GetAddedRegionOfRow(region);

    if (added != NULL && added->badgeGfx != NULL)
        return added->badgeGfx;
    return region == ADMG_TRAINER_CARD_REGION_KANTO ? sKantoTrainerCardBadges_Gfx : sHoennTrainerCardBadges_Gfx;
}

static const u16 *GetBadgePalette(u32 region)
{
    const struct ADMG_RegionContent *added = GetAddedRegionOfRow(region);

    if (added != NULL && added->badgePalette != NULL)
        return added->badgePalette;
    return region == ADMG_TRAINER_CARD_REGION_KANTO ? sKantoTrainerCardBadges_Pal : sHoennTrainerCardBadges_Pal;
}

static u32 GetFirstBadgeFlag(u32 region)
{
    const struct ADMG_RegionContent *added = GetAddedRegionOfRow(region);

    if (added != NULL)
        return added->badgeFlag;
    // A FireRed or LeafGreen card reads the flags of the game it's in
    return region == ADMG_TRAINER_CARD_REGION_KANTO && sData->badgeRegions != 0 ? ADMG_KANTO_FLAG_BADGE01_GET : FLAG_BADGE01_GET;
}

static bool8 LoadCardGfx(void)
{
    switch (sData->gfxLoadState)
    {
    case 0:
        if (sData->cardType != CARD_TYPE_FRLG)
            DecompressDataWithHeaderWram(gHoennTrainerCardBg_Tilemap, sData->bgTilemap);
        else
            DecompressDataWithHeaderWram(gKantoTrainerCardBg_Tilemap, sData->bgTilemap);
        break;
    case 1:
        if (sData->isCluster)
            DecompressDataWithHeaderWram(gHoennTrainerCardClusterBack_Tilemap, sData->backTilemap);
        else if (sData->cardType != CARD_TYPE_FRLG)
            DecompressDataWithHeaderWram(gHoennTrainerCardBack_Tilemap, sData->backTilemap);
        else
            DecompressDataWithHeaderWram(gKantoTrainerCardBack_Tilemap, sData->backTilemap);
        break;
    case 2:
        if (!sData->isLink)
        {
            if (sData->isCluster)
                DecompressDataWithHeaderWram(gHoennTrainerCardClusterFront_Tilemap, sData->frontTilemap);
            else if (sData->cardType != CARD_TYPE_FRLG)
                DecompressDataWithHeaderWram(gHoennTrainerCardFront_Tilemap, sData->frontTilemap);
            else
                DecompressDataWithHeaderWram(gKantoTrainerCardFront_Tilemap, sData->frontTilemap);
        }
        else
        {
            if (sData->cardType != CARD_TYPE_FRLG)
                DecompressDataWithHeaderWram(gHoennTrainerCardFrontLink_Tilemap, sData->frontTilemap);
            else
                DecompressDataWithHeaderWram(gKantoTrainerCardFrontLink_Tilemap, sData->frontTilemap);
        }
        break;
    case 3:
        for (u32 row = 0; row < sData->rowsCount; row++)
            DecompressDataWithHeaderWram(GetBadgeGfx(sData->rowRegions[row]), sData->badgeTiles[row]);
        break;
    case 4:
        if (sData->cardType != CARD_TYPE_FRLG)
            DecompressDataWithHeaderWram(gHoennTrainerCard_Gfx, sData->cardTiles);
        else
            DecompressDataWithHeaderWram(gKantoTrainerCard_Gfx, sData->cardTiles);
        break;
    case 5:
        if (sData->cardType == CARD_TYPE_FRLG)
            DecompressDataWithHeaderWram(sTrainerCardStickers_Gfx, sData->stickerTiles);
        break;
    default:
        sData->gfxLoadState = 0;
        return TRUE;
    }
    sData->gfxLoadState++;
    return FALSE;
}

static void CB2_InitTrainerCard(void)
{
    switch (gMain.state)
    {
    case 0:
        ResetGpuRegs();
        SetUpTrainerCardTask();
        gMain.state++;
        break;
    case 1:
        DmaClear32(3, (void *)OAM, OAM_SIZE);
        gMain.state++;
        break;
    case 2:
        if (!sData->blendColor)
            DmaClear16(3, (void *)PLTT, PLTT_SIZE);
        gMain.state++;
        break;
    case 3:
        ResetSpriteData();
        FreeAllSpritePalettes();
        ResetPaletteFade();
        gMain.state++;
        [[fallthrough]];
    case 4:
        InitBgsAndWindows();
        gMain.state++;
        break;
    case 5:
        LoadMonIconGfx();
        gMain.state++;
        break;
    case 6:
        if (LoadCardGfx() == TRUE)
            gMain.state++;
        break;
    case 7:
        LoadStickerGfx();
        gMain.state++;
        break;
    case 8:
        InitGpuRegs();
        gMain.state++;
        break;
    case 9:
        BufferTextsVarsForCardPage2();
        gMain.state++;
        break;
    case 10:
        if (SetCardBgsAndPals() == TRUE)
            gMain.state++;
        break;
    default:
        SetTrainerCardCb2();
        break;
    }
}

static u32 GetCappedGameStat(u8 statId, u32 maxValue)
{
    u32 statValue = GetGameStat(statId);

    return min(maxValue, statValue);
}

static bool8 HasAllFrontierSymbols(void)
{
    u8 i;
    for (i = 0; i < NUM_FRONTIER_FACILITIES; i++)
    {
        if (!FlagGet(FLAG_SYS_TOWER_SILVER + 2 * i) || !FlagGet(FLAG_SYS_TOWER_GOLD + 2 * i))
            return FALSE;
    }
    return TRUE;
}

u32 CountPlayerTrainerStars(void)
{
    u8 stars = 0;

    if (GetGameStat(GAME_STAT_ENTERED_HOF))
        stars++;
    if (HasAllRegionalMons())
        stars++;

    if (IS_FRLG)
    {
        if (HasAllMons())
            stars++;
#if FREE_POKEMON_JUMP == FALSE
        if (gSaveBlock2Ptr->berryPick.berriesPicked >= 200 && gSaveBlock2Ptr->pokeJump.jumpsInRow >= 200)
            stars++;
#endif // FREE_POKEMON_JUMP
    }
    else
    {
        if (CountPlayerMuseumPaintings() >= CONTEST_CATEGORIES_COUNT)
            stars++;
        if (HasAllFrontierSymbols())
            stars++;
    }

    return stars;
}

static void SetPlayerCardData(struct TrainerCard *trainerCard, u8 cardType)
{
    u32 playTime;
    u8 i;

    trainerCard->gender = gSaveBlock2Ptr->playerGender;
    trainerCard->playTimeHours = gSaveBlock2Ptr->playTimeHours;
    trainerCard->playTimeMinutes = gSaveBlock2Ptr->playTimeMinutes;

    playTime = GetGameStat(GAME_STAT_FIRST_HOF_PLAY_TIME);
    if (!GetGameStat(GAME_STAT_ENTERED_HOF))
        playTime = 0;

    trainerCard->hofDebutHours = playTime >> 16;
    trainerCard->hofDebutMinutes = (playTime >> 8) & 0xFF;
    trainerCard->hofDebutSeconds = playTime & 0xFF;
    if ((playTime >> 16) > 999)
    {
        trainerCard->hofDebutHours = 999;
        trainerCard->hofDebutMinutes = 59;
        trainerCard->hofDebutSeconds = 59;
    }

    trainerCard->hasPokedex = ADMG_HasPokedex();
    trainerCard->caughtAllHoenn = HasAllRegionalMons();
    trainerCard->caughtMonsCount = GetCaughtMonsCount();

    trainerCard->trainerId = (gSaveBlock2Ptr->playerTrainerId[1] << 8) | gSaveBlock2Ptr->playerTrainerId[0];

    trainerCard->linkBattleWins = GetCappedGameStat(GAME_STAT_LINK_BATTLE_WINS, 9999);
    trainerCard->linkBattleLosses = GetCappedGameStat(GAME_STAT_LINK_BATTLE_LOSSES, 9999);

    trainerCard->pokemonTrades = GetCappedGameStat(GAME_STAT_POKEMON_TRADES, 0xFFFF);

    trainerCard->money = GetMoney(&gSaveBlock1Ptr->money);
    trainerCard->stars = CountPlayerTrainerStars();

    for (i = 0; i < TRAINER_CARD_PROFILE_LENGTH; i++)
        trainerCard->easyChatProfile[i] = gSaveBlock1Ptr->easyChatProfile[i];

    StringCopy(trainerCard->playerName, gSaveBlock2Ptr->playerName);

    switch (cardType)
    {
    case CARD_TYPE_EMERALD:
        trainerCard->battleTowerWins = 0;
        trainerCard->battleTowerStraightWins = 0;
        trainerCard->contestsWithFriends = GetCappedGameStat(GAME_STAT_WON_LINK_CONTEST, 999);
        trainerCard->pokeblocksWithFriends = GetCappedGameStat(GAME_STAT_POKEBLOCKS_WITH_FRIENDS, 0xFFFF);
        if (CountPlayerMuseumPaintings() >= CONTEST_CATEGORIES_COUNT)
            trainerCard->hasAllPaintings = TRUE;
        break;
    case CARD_TYPE_FRLG:
        trainerCard->battleTowerWins = 0;
        trainerCard->battleTowerStraightWins = 0;
        trainerCard->contestsWithFriends = 0;
        trainerCard->pokeblocksWithFriends = 0;
        trainerCard->hasAllPaintings = 0;
        trainerCard->linkPoints.berryCrush = GetCappedGameStat(GAME_STAT_PLAYED_BERRY_CRUSH, 0xFFFF);
        trainerCard->unionRoomNum = GetCappedGameStat(GAME_STAT_NUM_UNION_ROOM_BATTLES, 0xFFFF);
        trainerCard->shouldDrawStickers = TRUE;
        trainerCard->stickers[0] = VarGet(VAR_HOF_BRAG_STATE);
        trainerCard->stickers[1] = VarGet(VAR_EGG_BRAG_STATE);
        trainerCard->stickers[2] = VarGet(VAR_LINK_WIN_BRAG_STATE);

        trainerCard->monIconTint = VarGet(VAR_TRAINER_CARD_MON_ICON_TINT_IDX);

        trainerCard->monSpecies[0] = SavedSpeciesToSpecies(VarGet(VAR_TRAINER_CARD_MON_ICON_1));
        trainerCard->monSpecies[1] = SavedSpeciesToSpecies(VarGet(VAR_TRAINER_CARD_MON_ICON_2));
        trainerCard->monSpecies[2] = SavedSpeciesToSpecies(VarGet(VAR_TRAINER_CARD_MON_ICON_3));
        trainerCard->monSpecies[3] = SavedSpeciesToSpecies(VarGet(VAR_TRAINER_CARD_MON_ICON_4));
        trainerCard->monSpecies[4] = SavedSpeciesToSpecies(VarGet(VAR_TRAINER_CARD_MON_ICON_5));
        trainerCard->monSpecies[5] = SavedSpeciesToSpecies(VarGet(VAR_TRAINER_CARD_MON_ICON_6));
        break;
    }
}

static void TrainerCard_GenerateCardForPlayer(struct TrainerCard *trainerCard)
{
    memset(trainerCard, 0, sizeof(struct TrainerCard));
    trainerCard->version = GAME_VERSION;
    SetPlayerCardData(trainerCard, VersionToCardType(GAME_VERSION));

    if (!IS_FRLG)
    {
        trainerCard->hasAllFrontierSymbols = HasAllFrontierSymbols();
        trainerCard->frontierBP = gSaveBlock2Ptr->frontier.cardBattlePoints;
    }

    if (trainerCard->gender == FEMALE)
        trainerCard->unionRoomClass = gUnionRoomFacilityClasses[(trainerCard->trainerId % NUM_UNION_ROOM_CLASSES) + NUM_UNION_ROOM_CLASSES];
    else
        trainerCard->unionRoomClass = gUnionRoomFacilityClasses[trainerCard->trainerId % NUM_UNION_ROOM_CLASSES];

#if IS_FRLG
    trainerCard->monSpecies[0] = SavedSpeciesToSpecies(VarGet(VAR_TRAINER_CARD_MON_ICON_1));
    trainerCard->monSpecies[1] = SavedSpeciesToSpecies(VarGet(VAR_TRAINER_CARD_MON_ICON_2));
    trainerCard->monSpecies[2] = SavedSpeciesToSpecies(VarGet(VAR_TRAINER_CARD_MON_ICON_3));
    trainerCard->monSpecies[3] = SavedSpeciesToSpecies(VarGet(VAR_TRAINER_CARD_MON_ICON_4));
    trainerCard->monSpecies[4] = SavedSpeciesToSpecies(VarGet(VAR_TRAINER_CARD_MON_ICON_5));
    trainerCard->monSpecies[5] = SavedSpeciesToSpecies(VarGet(VAR_TRAINER_CARD_MON_ICON_6));
    trainerCard->monIconTint = VarGet(VAR_TRAINER_CARD_MON_ICON_TINT_IDX);
#endif
}

void TrainerCard_GenerateCardForLinkPlayer(struct TrainerCard *trainerCard)
{
    memset(trainerCard, 0, 0x60);
    trainerCard->version = GAME_VERSION;
    SetPlayerCardData(trainerCard, VersionToCardType(GAME_VERSION));

    if (!IS_FRLG)
    {
        trainerCard->linkHasAllFrontierSymbols = HasAllFrontierSymbols();
        *((u16 *)&trainerCard->linkPoints.frontier) = gSaveBlock2Ptr->frontier.cardBattlePoints;
    }

    if (trainerCard->gender == FEMALE)
        trainerCard->unionRoomClass = gUnionRoomFacilityClasses[(trainerCard->trainerId % NUM_UNION_ROOM_CLASSES) + NUM_UNION_ROOM_CLASSES];
    else
        trainerCard->unionRoomClass = gUnionRoomFacilityClasses[trainerCard->trainerId % NUM_UNION_ROOM_CLASSES];
}

void CopyTrainerCardData(struct TrainerCard *dst, struct TrainerCard *src, u8 gameVersion)
{
    memset(dst, 0, sizeof(struct TrainerCard));
    dst->version = gameVersion;

    switch (VersionToCardType(gameVersion))
    {
    case CARD_TYPE_FRLG:
        memcpy(dst, src, 0x60);
        break;
    case CARD_TYPE_RS:
        memcpy(dst, src, 0x38);
        break;
    case CARD_TYPE_EMERALD:
        memcpy(dst, src, 0x60);
        dst->linkPoints.frontier = 0;
        dst->hasAllFrontierSymbols = src->linkHasAllFrontierSymbols;
        dst->frontierBP = *((u16 *)&src->linkPoints.frontier);
        break;
    }
}

static void SetDataFromTrainerCard(void)
{
    ADMG_REQUIRE_FLAG_RANGE(FLAG_BADGE01_GET, NUM_BADGES, 1);
    ADMG_REQUIRE_FLAG_RANGE(ADMG_KANTO_FLAG_BADGE01_GET, NUM_BADGES, 1);

    sData->hasPokedex = FALSE;
    sData->hasHofResult = FALSE;
    sData->hasLinkResults = FALSE;
    sData->hasBattleTowerWins = FALSE;
    sData->unused_E = FALSE;
    sData->unused_F = FALSE;
    sData->hasTrades = FALSE;
    memset(sData->badgeCount, 0, sizeof(sData->badgeCount));
    if (sData->trainerCard.hasPokedex)
        sData->hasPokedex++;

    if (sData->trainerCard.hofDebutHours
     || sData->trainerCard.hofDebutMinutes
     || sData->trainerCard.hofDebutSeconds)
        sData->hasHofResult++;

    if (sData->trainerCard.linkBattleWins || sData->trainerCard.linkBattleLosses)
        sData->hasLinkResults++;
    if (sData->trainerCard.pokemonTrades)
        sData->hasTrades++;
    if (sData->trainerCard.battleTowerWins || sData->trainerCard.battleTowerStraightWins)
        sData->hasBattleTowerWins++;

    for (u32 row = 0; row < sData->rowsCount; row++)
    {
        u32 firstFlag = GetFirstBadgeFlag(sData->rowRegions[row]);

        for (u32 i = 0; i < NUM_BADGES; i++)
            sData->badgeCount[row][i] = FlagGet(firstFlag + i);
    }
}

static void InitGpuRegs(void)
{
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_WIN0_ON | DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    ShowBg(0);
    ShowBg(1);
    ShowBg(2);
    ShowBg(3);
    SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT1_BG0 | BLDCNT_EFFECT_DARKEN);
    SetGpuReg(REG_OFFSET_BLDY, 0);
    SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_BG_ALL | WININ_WIN0_OBJ | WININ_WIN0_CLR);
    SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WIN01_BG1 | WINOUT_WIN01_BG2 | WINOUT_WIN01_BG3 | WINOUT_WIN01_OBJ);
    SetGpuReg(REG_OFFSET_WIN0V, DISPLAY_HEIGHT);
    SetGpuReg(REG_OFFSET_WIN0H, DISPLAY_WIDTH);
    if (gReceivedRemoteLinkPlayers)
        EnableInterrupts(INTR_FLAG_VBLANK | INTR_FLAG_HBLANK | INTR_FLAG_VCOUNT | INTR_FLAG_TIMER3 | INTR_FLAG_SERIAL);
    else
        EnableInterrupts(INTR_FLAG_VBLANK | INTR_FLAG_HBLANK);
}

static void UpdateCardFlipRegs(u16 cardTop)
{
    s8 blendY = (cardTop + 40) / 10;

    if (blendY <= 4)
        blendY = 0;
    sData->flipBlendY = blendY;
    SetGpuReg(REG_OFFSET_BLDY, sData->flipBlendY);
    SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(sData->cardTop, DISPLAY_HEIGHT - sData->cardTop));
}

static void ResetGpuRegs(void)
{
    SetVBlankCallback(NULL);
    SetHBlankCallback(NULL);
    SetGpuReg(REG_OFFSET_DISPCNT, 0);
    SetGpuReg(REG_OFFSET_BG0CNT, 0);
    SetGpuReg(REG_OFFSET_BG1CNT, 0);
    SetGpuReg(REG_OFFSET_BG2CNT, 0);
    SetGpuReg(REG_OFFSET_BG3CNT, 0);
}

static void InitBgsAndWindows(void)
{
    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, sTrainerCardBgTemplates, ARRAY_COUNT(sTrainerCardBgTemplates));
    ChangeBgX(0, 0, BG_COORD_SET);
    ChangeBgY(0, 0, BG_COORD_SET);
    ChangeBgX(1, 0, BG_COORD_SET);
    ChangeBgY(1, 0, BG_COORD_SET);
    ChangeBgX(2, 0, BG_COORD_SET);
    ChangeBgY(2, 0, BG_COORD_SET);
    ChangeBgX(3, 0, BG_COORD_SET);
    ChangeBgY(3, 0, BG_COORD_SET);
    if (sData->isCluster || sData->isChooseLook)
    {
        struct WindowTemplate templates[ARRAY_COUNT(sTrainerCardWindowTemplates)];

        memcpy(templates, sTrainerCardWindowTemplates, sizeof(templates));
        if (sData->isCluster)
        {
            templates[WIN_TRAINER_PIC].tilemapTop = 4; // The tall card's lines move it up with the front
            templates[WIN_TRAINER_PIC].height = 8;
        }
        if (sData->isChooseLook)
            templates[WIN_CARD_TEXT].height = 13;
        InitWindows(templates);
    }
    else
    {
        InitWindows(sTrainerCardWindowTemplates);
    }
    DeactivateAllTextPrinters();
    LoadMessageBoxAndBorderGfx();
}

static void SetTrainerCardCb2(void)
{
    SetMainCallback2(CB2_TrainerCard);
    if (sData->isCluster)
        SetHBlankCallback(HblankCb_TrainerCard);
}

static void SetUpTrainerCardTask(void)
{
    ResetTasks();
    ScanlineEffect_Stop();
    CreateTask(Task_TrainerCard, 0);
    InitTrainerCardData();
    SetDataFromTrainerCard();
}

static bool8 PrintAllOnCardFront(void)
{
    switch (sData->printState)
    {
    case 0:
        PrintNameOnCardFront();
        break;
    case 1:
        PrintIdOnCard();
        break;
    case 2:
        PrintMoneyOnCard();
        break;
    case 3:
        PrintPokedexOnCard();
        break;
    case 4:
        PrintTimeOnCard();
        break;
    case 5:
        PrintProfilePhraseOnCard();
        break;
    default:
        sData->printState = 0;
        return TRUE;
    }
    sData->printState++;
    return FALSE;
}

static bool8 PrintAllOnCardBack(void)
{
    switch (sData->printState)
    {
    case 0:
        PrintNameOnCardBack();
        break;
    case 1:
        PrintHofDebutTimeOnCard();
        break;
    case 2:
        PrintLinkBattleResultsOnCard();
        break;
    case 3:
        PrintTradesStringOnCard();
        break;
    case 4:
        PrintBerryCrushStringOnCard();
        PrintPokeblockStringOnCard();
        break;
    case 5:
        PrintUnionStringOnCard();
        PrintContestStringOnCard();
        break;
    case 6:
        PrintPokemonIconsOnCard();
        PrintBattleFacilityStringOnCard();
        break;
    case 7:
        PrintStickersOnCard();
        break;
    default:
        sData->printState = 0;
        return TRUE;
    }
    sData->printState++;
    return FALSE;
}

static void BufferTextsVarsForCardPage2(void)
{
    BufferNameForCardBack();
    BufferHofDebutTime();
    BufferLinkBattleResults();
    BufferNumTrades();
    BufferBerryCrushPoints();
    BufferUnionRoomStats();
    BufferLinkPokeblocksNum();
    BufferLinkContestNum();
    BufferBattleFacilityStats();
}

// Where a line of the front's text goes: plainY on the game's own card, clusterY on the cluster card
static u32 GetFrontTextY(u32 plainY, u32 clusterY)
{
    if (sData->isTall)
        return clusterY - TALL_CARD_TEXT_SHIFT;
    return sData->isCluster ? clusterY : plainY;
}

static void PrintNameOnCardFront(void)
{
    u8 buffer[32];
    u8 *txtPtr;
    txtPtr = StringCopy(buffer, gText_TrainerCardName);
    StringCopy(txtPtr, sData->trainerCard.playerName);
    ConvertInternationalString(txtPtr, sData->language);
    if (sData->cardType == CARD_TYPE_FRLG)
        AddTextPrinterParameterized3(WIN_CARD_TEXT, FONT_NORMAL, 20, 28, sTrainerCardTextColors, TEXT_SKIP_DRAW, buffer);
    else
        AddTextPrinterParameterized3(WIN_CARD_TEXT, FONT_NORMAL, 16, GetFrontTextY(33, 24), sTrainerCardTextColors, TEXT_SKIP_DRAW, buffer);
}

static void PrintIdOnCard(void)
{
    u8 buffer[32];
    u8 *txtPtr;
    s32 xPos;
    u32 top;
    txtPtr = StringCopy(buffer, gText_TrainerCardIDNo);
    ConvertIntToDecimalStringN(txtPtr, sData->trainerCard.trainerId, STR_CONV_MODE_LEADING_ZEROS, 5);
    if (sData->cardType == CARD_TYPE_FRLG)
    {
        xPos = GetStringCenterAlignXOffset(FONT_NORMAL, buffer, 80) + 132;
        top = 9;
    }
    else
    {
        xPos = GetStringCenterAlignXOffset(FONT_NORMAL, buffer, 96) + 120;
        top = sData->isTall ? 9 - TALL_CARD_TITLE_SHIFT : 9;
    }

    AddTextPrinterParameterized3(WIN_CARD_TEXT, FONT_NORMAL, xPos, top, sTrainerCardTextColors, TEXT_SKIP_DRAW, buffer);
}

static void PrintMoneyOnCard(void)
{
    s32 xOffset;
    u8 top;

    if (!sData->isHoenn)
        AddTextPrinterParameterized3(WIN_CARD_TEXT, FONT_NORMAL, 20, 56, sTrainerCardTextColors, TEXT_SKIP_DRAW, gText_TrainerCardMoney);
    else
        AddTextPrinterParameterized3(WIN_CARD_TEXT, FONT_NORMAL, 16, GetFrontTextY(57, 48), sTrainerCardTextColors, TEXT_SKIP_DRAW, gText_TrainerCardMoney);

    ConvertIntToDecimalStringN(gStringVar1, sData->trainerCard.money, STR_CONV_MODE_LEFT_ALIGN, MAX_MONEY_DIGITS);
    StringExpandPlaceholders(gStringVar4, gText_PokedollarVar1);
    if (!sData->isHoenn)
    {
        xOffset = GetStringRightAlignXOffset(FONT_NORMAL, gStringVar4, 144);
        top = 56;
    }
    else
    {
        xOffset = GetStringRightAlignXOffset(FONT_NORMAL, gStringVar4, 128);
        top = GetFrontTextY(57, 48);
    }
    AddTextPrinterParameterized3(WIN_CARD_TEXT, FONT_NORMAL, xOffset, top, sTrainerCardTextColors, TEXT_SKIP_DRAW, gStringVar4);
}

static u16 GetCaughtMonsCount(void)
{
    return ADMG_CountCaughtForMenus();
}

static void PrintPokedexOnCard(void)
{
    s32 xOffset;
    u8 top;
    if (ADMG_HasPokedex())
    {
        if (!sData->isHoenn)
            AddTextPrinterParameterized3(WIN_CARD_TEXT, FONT_NORMAL, 20, 72, sTrainerCardTextColors, TEXT_SKIP_DRAW, gText_TrainerCardPokedex);
        else
            AddTextPrinterParameterized3(WIN_CARD_TEXT, FONT_NORMAL, 16, GetFrontTextY(73, 64), sTrainerCardTextColors, TEXT_SKIP_DRAW, gText_TrainerCardPokedex);
        StringCopy(ConvertIntToDecimalStringN(gStringVar4, sData->trainerCard.caughtMonsCount, STR_CONV_MODE_LEFT_ALIGN, 4), gText_EmptyString6);
        if (!sData->isHoenn)
        {
            xOffset = GetStringRightAlignXOffset(FONT_NORMAL, gStringVar4, 144);
            top = 72;
        }
        else
        {
            xOffset = GetStringRightAlignXOffset(FONT_NORMAL, gStringVar4, 128);
            top = GetFrontTextY(73, 64);
        }
        AddTextPrinterParameterized3(WIN_CARD_TEXT, FONT_NORMAL, xOffset, top, sTrainerCardTextColors, TEXT_SKIP_DRAW, gStringVar4);
    }
}

static const u8 *const sTimeColonTextColors[] = {sTrainerCardTextColors, sTimeColonInvisibleTextColors};

static void PrintTimeOnCard(void)
{
    u16 hours;
    u16 minutes;
    s32 width;
    u32 x, y, totalWidth;

    if (!sData->isHoenn)
        AddTextPrinterParameterized3(WIN_CARD_TEXT, FONT_NORMAL, 20, 88, sTrainerCardTextColors, TEXT_SKIP_DRAW, gText_TrainerCardTime);
    else
        AddTextPrinterParameterized3(WIN_CARD_TEXT, FONT_NORMAL, 16, GetFrontTextY(89, 80), sTrainerCardTextColors, TEXT_SKIP_DRAW, gText_TrainerCardTime);

    if (sData->isLink)
    {
        hours = sData->trainerCard.playTimeHours;
        minutes = sData->trainerCard.playTimeMinutes;
    }
    else
    {
        hours = gSaveBlock2Ptr->playTimeHours;
        minutes = gSaveBlock2Ptr->playTimeMinutes;
    }

    if (hours > 999)
        hours = 999;
    if (minutes > 59)
        minutes = 59;
    width = GetStringWidth(FONT_NORMAL, gText_Colon2, 0);

    if (!sData->isHoenn)
    {
        x = 144;
        y = 88;
    }
    else
    {
        x = 128;
        y = GetFrontTextY(89, 80);
    }
    totalWidth = width + 30;
    x -= totalWidth;

    FillWindowPixelRect(WIN_CARD_TEXT, PIXEL_FILL(0), x, y, totalWidth, 15);
    ConvertIntToDecimalStringN(gStringVar4, hours, STR_CONV_MODE_RIGHT_ALIGN, 3);
    AddTextPrinterParameterized3(WIN_CARD_TEXT, FONT_NORMAL, x, y, sTrainerCardTextColors, TEXT_SKIP_DRAW, gStringVar4);
    x += 18;
    AddTextPrinterParameterized3(WIN_CARD_TEXT, FONT_NORMAL, x, y, sTimeColonTextColors[sData->timeColonInvisible], TEXT_SKIP_DRAW, gText_Colon2);
    x += width;
    ConvertIntToDecimalStringN(gStringVar4, minutes, STR_CONV_MODE_LEADING_ZEROS, 2);
    AddTextPrinterParameterized3(WIN_CARD_TEXT, FONT_NORMAL, x, y, sTrainerCardTextColors, TEXT_SKIP_DRAW, gStringVar4);
}

static void PrintProfilePhraseOnCard(void)
{
    static const u8 yOffsetsLine1[] = {113, 104};
    static const u8 yOffsetsLine2[] = {129, 120};

    if (sData->isLink)
    {
        AddTextPrinterParameterized3(WIN_CARD_TEXT, FONT_NORMAL, 8, yOffsetsLine1[sData->isHoenn], sTrainerCardTextColors, TEXT_SKIP_DRAW, sData->easyChatProfile[0]);
        AddTextPrinterParameterized3(WIN_CARD_TEXT, FONT_NORMAL, GetStringWidth(FONT_NORMAL, sData->easyChatProfile[0], 0) + 14, yOffsetsLine1[sData->isHoenn], sTrainerCardTextColors, TEXT_SKIP_DRAW, sData->easyChatProfile[1]);
        AddTextPrinterParameterized3(WIN_CARD_TEXT, FONT_NORMAL, 8, yOffsetsLine2[sData->isHoenn], sTrainerCardTextColors, TEXT_SKIP_DRAW, sData->easyChatProfile[2]);
        AddTextPrinterParameterized3(WIN_CARD_TEXT, FONT_NORMAL, GetStringWidth(FONT_NORMAL, sData->easyChatProfile[2], 0) + 14, yOffsetsLine2[sData->isHoenn], sTrainerCardTextColors, TEXT_SKIP_DRAW, sData->easyChatProfile[3]);
    }
}

static void BufferNameForCardBack(void)
{
    StringCopy(sData->textPlayersCard, sData->trainerCard.playerName);
    ConvertInternationalString(sData->textPlayersCard, sData->language);
    if (sData->cardType != CARD_TYPE_FRLG)
    {
        StringCopy(gStringVar1, sData->textPlayersCard);
        StringExpandPlaceholders(sData->textPlayersCard, gText_Var1sTrainerCard);
    }
}

static void PrintNameOnCardBack(void)
{
    if (!sData->isHoenn)
        AddTextPrinterParameterized3(WIN_CARD_TEXT, FONT_NORMAL, 136, 9, sTrainerCardTextColors, TEXT_SKIP_DRAW, sData->textPlayersCard);
    else
        AddTextPrinterParameterized3(WIN_CARD_TEXT, FONT_NORMAL, GetStringRightAlignXOffset(FONT_NORMAL, sData->textPlayersCard, 216), sData->isTall ? 9 - TALL_CARD_BACK_SHIFT : 9, sTrainerCardTextColors, TEXT_SKIP_DRAW, sData->textPlayersCard);
}

static const u8 sText_HofTime[] = _("{STR_VAR_1}:{STR_VAR_2}:{STR_VAR_3}");

static void BufferHofDebutTime(void)
{
    if (sData->hasHofResult)
    {
        ConvertIntToDecimalStringN(gStringVar1, sData->trainerCard.hofDebutHours, STR_CONV_MODE_RIGHT_ALIGN, 3);
        ConvertIntToDecimalStringN(gStringVar2, sData->trainerCard.hofDebutMinutes, STR_CONV_MODE_LEADING_ZEROS, 2);
        ConvertIntToDecimalStringN(gStringVar3, sData->trainerCard.hofDebutSeconds, STR_CONV_MODE_LEADING_ZEROS, 2);
        StringExpandPlaceholders(sData->textHofTime, sText_HofTime);
    }
}

static void PrintStatOnBackOfCard(u8 top, const u8 *statName, u8 *stat, const u8 *color)
{
    static const u8 xOffsets[] = {8, 16};
    static const u8 widths[] = {216, 216};

    AddTextPrinterParameterized3(WIN_CARD_TEXT, FONT_NORMAL, xOffsets[sData->isHoenn], top * 16 + 33, sTrainerCardTextColors, TEXT_SKIP_DRAW, statName);
    AddTextPrinterParameterized3(WIN_CARD_TEXT, FONT_NORMAL, GetStringRightAlignXOffset(FONT_NORMAL, stat, widths[sData->isHoenn]), top * 16 + 33, color, TEXT_SKIP_DRAW, stat);
}

static void PrintHofDebutTimeOnCard(void)
{
    if (sData->hasHofResult)
        PrintStatOnBackOfCard(0, gText_HallOfFameDebut, sData->textHofTime, sTrainerCardStatColors);
}

static const u8 *const sLinkBattleTexts[] =
{
    [CARD_TYPE_FRLG]    = gText_LinkBattles,
    [CARD_TYPE_RS]      = gText_LinkCableBattles,
    [CARD_TYPE_EMERALD] = gText_LinkBattles
};

static void BufferLinkBattleResults(void)
{
    if (sData->hasLinkResults)
    {
        StringCopy(sData->textLinkBattleType, sLinkBattleTexts[sData->cardType]);
        ConvertIntToDecimalStringN(sData->textLinkBattleWins, sData->trainerCard.linkBattleWins, STR_CONV_MODE_LEFT_ALIGN, 4);
        ConvertIntToDecimalStringN(sData->textLinkBattleLosses, sData->trainerCard.linkBattleLosses, STR_CONV_MODE_LEFT_ALIGN, 4);
    }
}

static void PrintLinkBattleResultsOnCard(void)
{
    if (sData->hasLinkResults)
    {
        StringCopy(gStringVar1, sData->textLinkBattleWins);
        StringCopy(gStringVar2, sData->textLinkBattleLosses);
        StringExpandPlaceholders(gStringVar4, gText_WinsLosses);
        PrintStatOnBackOfCard(1, sData->textLinkBattleType, gStringVar4, sTrainerCardTextColors);
    }
}

static void BufferNumTrades(void)
{
    if (sData->hasTrades)
        ConvertIntToDecimalStringN(sData->textNumTrades, sData->trainerCard.pokemonTrades, STR_CONV_MODE_RIGHT_ALIGN, 5);
}

static void PrintTradesStringOnCard(void)
{
    if (sData->hasTrades)
        PrintStatOnBackOfCard(2, gText_PokemonTrades, sData->textNumTrades, sTrainerCardStatColors);
}

static void BufferBerryCrushPoints(void)
{
    if (sData->cardType == CARD_TYPE_FRLG && sData->trainerCard.linkPoints.berryCrush)
        ConvertIntToDecimalStringN(sData->textBerryCrushPts, sData->trainerCard.linkPoints.berryCrush, STR_CONV_MODE_RIGHT_ALIGN, 5);
}

static void PrintBerryCrushStringOnCard(void)
{
    if (sData->cardType == CARD_TYPE_FRLG && sData->trainerCard.linkPoints.berryCrush)
        PrintStatOnBackOfCard(4, gText_BerryCrush, sData->textBerryCrushPts, sTrainerCardStatColors);
}

static void BufferUnionRoomStats(void)
{
    if (sData->cardType == CARD_TYPE_FRLG && sData->trainerCard.unionRoomNum)
        ConvertIntToDecimalStringN(sData->textUnionRoomStats, sData->trainerCard.unionRoomNum, STR_CONV_MODE_RIGHT_ALIGN, 5);
}

static void PrintUnionStringOnCard(void)
{
    if (sData->cardType == CARD_TYPE_FRLG && sData->trainerCard.unionRoomNum)
        PrintStatOnBackOfCard(3, gText_UnionTradesAndBattles, sData->textUnionRoomStats, sTrainerCardStatColors);
}

static void BufferLinkPokeblocksNum(void)
{
    if (sData->cardType != CARD_TYPE_FRLG && sData->trainerCard.pokeblocksWithFriends)
    {
        ConvertIntToDecimalStringN(gStringVar1, sData->trainerCard.pokeblocksWithFriends, STR_CONV_MODE_RIGHT_ALIGN, 5);
        StringExpandPlaceholders(sData->textNumLinkPokeblocks, gText_NumPokeblocks);
    }
}

static void PrintPokeblockStringOnCard(void)
{
    if (sData->cardType != CARD_TYPE_FRLG && sData->trainerCard.pokeblocksWithFriends)
        PrintStatOnBackOfCard(3, gText_PokeblocksWithFriends, sData->textNumLinkPokeblocks, sTrainerCardStatColors);
}

static void BufferLinkContestNum(void)
{
    if (sData->cardType != CARD_TYPE_FRLG && sData->trainerCard.contestsWithFriends)
        ConvertIntToDecimalStringN(sData->textNumLinkContests, sData->trainerCard.contestsWithFriends, STR_CONV_MODE_RIGHT_ALIGN, 5);
}

static void PrintContestStringOnCard(void)
{
    if (sData->cardType != CARD_TYPE_FRLG && sData->trainerCard.contestsWithFriends)
        PrintStatOnBackOfCard(4, gText_WonContestsWFriends, sData->textNumLinkContests, sTrainerCardStatColors);
}

static void BufferBattleFacilityStats(void)
{
    switch (sData->cardType)
    {
    case CARD_TYPE_RS:
        if (sData->hasBattleTowerWins)
        {
            ConvertIntToDecimalStringN(gStringVar1, sData->trainerCard.battleTowerWins, STR_CONV_MODE_RIGHT_ALIGN, 4);
            ConvertIntToDecimalStringN(gStringVar2, sData->trainerCard.battleTowerStraightWins, STR_CONV_MODE_RIGHT_ALIGN, 4);
            StringExpandPlaceholders(sData->textBattleFacilityStat, gText_WinsStraight);
        }
        break;
    case CARD_TYPE_EMERALD:
        if (sData->trainerCard.frontierBP)
        {
            ConvertIntToDecimalStringN(gStringVar1, sData->trainerCard.frontierBP, STR_CONV_MODE_RIGHT_ALIGN, 5);
            StringExpandPlaceholders(sData->textBattleFacilityStat, gText_NumBP);
        }
        break;
    case CARD_TYPE_FRLG:
        break;
    }
}

static void PrintBattleFacilityStringOnCard(void)
{
    switch (sData->cardType)
    {
    case CARD_TYPE_RS:
        if (sData->hasBattleTowerWins)
            PrintStatOnBackOfCard(5, gText_BattleTower, sData->textBattleFacilityStat, sTrainerCardTextColors);
        break;
    case CARD_TYPE_EMERALD:
        if (sData->trainerCard.frontierBP)
            PrintStatOnBackOfCard(5, gText_BattlePtsWon, sData->textBattleFacilityStat, sTrainerCardStatColors);
        break;
    case CARD_TYPE_FRLG:
        break;
    }
}

static void PrintPokemonIconsOnCard(void)
{
    u8 i;
    u8 paletteSlots[PARTY_SIZE] = {5, 6, 7, 8, 9, 10};
    u8 xOffsets[PARTY_SIZE] = {0, 4, 8, 12, 16, 20};

    if (sData->cardType == CARD_TYPE_FRLG)
    {
        for (i = 0; i < PARTY_SIZE; i++)
        {
            if (sData->trainerCard.monSpecies[i])
            {
                u8 monSpecies = GetMonIconPaletteIndexFromSpecies(sData->trainerCard.monSpecies[i]);
                WriteSequenceToBgTilemapBuffer(3, 16 * i + 224, xOffsets[i] + 3, 15, 4, 4, paletteSlots[monSpecies], 1);
            }
        }
    }
}

static void LoadMonIconGfx(void)
{
    u8 i;

    CpuSet(gMonIconPalettes, sData->monIconPal, 0x60);
    switch (sData->trainerCard.monIconTint)
    {
    case MON_ICON_TINT_NORMAL:
        break;
    case MON_ICON_TINT_BLACK:
        TintPalette_CustomTone(sData->monIconPal, 96, 0, 0, 0);
        break;
    case MON_ICON_TINT_PINK:
        TintPalette_CustomTone(sData->monIconPal, 96, 500, 330, 310);
        break;
    case MON_ICON_TINT_SEPIA:
        TintPalette_SepiaTone(sData->monIconPal, 96);
        break;
    }
    LoadPalette(sData->monIconPal, BG_PLTT_ID(5), 6 * PLTT_SIZE_4BPP);

    for (i = 0; i < PARTY_SIZE; i++)
    {
        if (sData->trainerCard.monSpecies[i])
            LoadBgTilesComp(3, GetMonIconTiles(sData->trainerCard.monSpecies[i], 0), 512, 16 * i + 32, TRUE, 0);
    }
}

static void PrintStickersOnCard(void)
{
    u8 i;
    u8 paletteSlots[4] = {11, 12, 13, 14};

    if (sData->cardType == CARD_TYPE_FRLG && sData->trainerCard.shouldDrawStickers == TRUE)
    {
        for (i = 0; i < TRAINER_CARD_STICKER_TYPES; i++)
        {
            u8 sticker = sData->trainerCard.stickers[i];
            if (sData->trainerCard.stickers[i])
                WriteSequenceToBgTilemapBuffer(3, i * 4 + 320, i * 3 + 2, 2, 2, 2, paletteSlots[sticker - 1], 1);
        }
    }
}

static void LoadStickerGfx(void)
{
    LoadPalette(sTrainerCardSticker1_Pal, BG_PLTT_ID(11), PLTT_SIZE_4BPP);
    LoadPalette(sTrainerCardSticker2_Pal, BG_PLTT_ID(12), PLTT_SIZE_4BPP);
    LoadPalette(sTrainerCardSticker3_Pal, BG_PLTT_ID(13), PLTT_SIZE_4BPP);
    LoadPalette(sTrainerCardSticker4_Pal, BG_PLTT_ID(14), PLTT_SIZE_4BPP);
    LoadBgTiles(3, sData->stickerTiles, 1024, 128);
}

static bool32 HasCustomCharacter(void)
{
    return !sData->isLink && sData->cardType == CARD_TYPE_EMERALD && ADMG_IsPlayerCustom();
}

static void DrawTrainerCardWindow(u8 windowId)
{
    PutWindowTilemap(windowId);
    if (windowId == WIN_TRAINER_PIC && HasCustomCharacter())
        PutWindowRectTilemapOverridePalette(windowId, 0, 0, 9, CHARACTER_PICTURE_HEAD_HEIGHT / 8, 9);
    CopyWindowToVram(windowId, COPYWIN_FULL);
}

static bool32 UseLookHooks(void)
{
    return sData != NULL && (sData->badgeRegions != 0 || sData->isChooseLook);
}

#define BADGE_ROW_TILES 32

static u32 GetBadgeRowPalette(u32 row)
{
    static const u8 palettes[ADMG_TRAINER_CARD_MAX_ROWS] =
    {
        ADMG_TRAINER_CARD_PAL_FIRST_ROW, ADMG_TRAINER_CARD_PAL_SECOND_ROW, ADMG_TRAINER_CARD_PAL_THIRD_ROW,
    };

    // The look chooser's windows have the third one
    if (sData->isChooseLook && palettes[row] == ADMG_TRAINER_CARD_PAL_SWATCH_FRAME)
        return ADMG_TRAINER_CARD_PAL_FIRST_ROW;
    return palettes[row];
}

static void LoadCardBasePalettes(void)
{
    u32 basePalCount = sData->isChooseLook ? 2 : 3;

    if (sData->cardType != CARD_TYPE_FRLG)
    {
        bool32 useKantoStartPal = sData->badgeRegions != 0 && sData->trainerCard.stars == 0
            && ADMG_TrainerCardHomeRegion() == ADMG_TRAINER_CARD_REGION_KANTO;
        const u16 *cardPal = useKantoStartPal
            ? sClusterKantoBlue_Pal
            : sHoennTrainerCardPals[sData->trainerCard.stars];

        LoadPalette(cardPal, BG_PLTT_ID(0), basePalCount * PLTT_SIZE_4BPP);
        // A female character keeps Emerald's pink surround in both regions; the
        // Kanto start palette changes only the card body.
        if (sData->trainerCard.gender != MALE)
            LoadPalette(sHoennTrainerCardFemaleBg_Pal, BG_PLTT_ID(1), PLTT_SIZE_4BPP);
    }
    else
    {
        LoadPalette(sKantoTrainerCardPals[sData->trainerCard.stars], BG_PLTT_ID(0), basePalCount * PLTT_SIZE_4BPP);
        if (sData->trainerCard.gender != MALE)
            LoadPalette(sKantoTrainerCardFemaleBg_Pal, BG_PLTT_ID(1), PLTT_SIZE_4BPP);
    }
    LoadPalette(sTrainerCardStar_Pal, BG_PLTT_ID(4), PLTT_SIZE_4BPP);
    // From the last, because a third row that shares the first one's palette leaves it with the first one's colours
    for (u32 row = sData->rowsCount; row-- > 0;)
        LoadPalette(GetBadgePalette(sData->rowRegions[row]), BG_PLTT_ID(GetBadgeRowPalette(row)), PLTT_SIZE_4BPP);
    if (UseLookHooks())
        LoadPalette(sTrainerCardRedStar_Pal, BG_PLTT_ID(ADMG_TRAINER_CARD_PAL_RED_STAR), PLTT_SIZE_4BPP);
    if (sData->isChooseLook)
        LoadPalette(GetWindowFrameTilesPal(gSaveBlock2Ptr->optionsWindowFrameType)->pal, BG_PLTT_ID(ADMG_TRAINER_CARD_PAL_SWATCH_FRAME), PLTT_SIZE_4BPP);
}

static u8 SetCardBgsAndPals(void)
{
    switch (sData->bgPalLoadState)
    {
    case 0:
        for (u32 row = 0; row < sData->rowsCount; row++)
            LoadBgTiles(3, sData->badgeTiles[row], sizeof(sData->badgeTiles[row]), row * BADGE_ROW_TILES);
        break;
    case 1:
        LoadBgTiles(0, sData->cardTiles, 0x1800, 0);
        break;
    case 2:
        LoadCardBasePalettes();
        if (UseLookHooks())
            ADMG_TrainerCardAfterPalettes();
        break;
    case 3:
        SetBgTilemapBuffer(0, sData->cardTilemapBuffer);
        SetBgTilemapBuffer(2, sData->bgTilemapBuffer);
        break;
    case 4:
        FillBgTilemapBufferRect_Palette0(0, 0, 0, 0, 32, 32);
        FillBgTilemapBufferRect_Palette0(2, 0, 0, 0, 32, 32);
        FillBgTilemapBufferRect_Palette0(3, 0, 0, 0, 32, 32);
        [[fallthrough]];
    default:
        return 1;
    }
    sData->bgPalLoadState++;
    return 0;
}

static void DrawCardScreenBackground(u16 *ptr)
{
    s16 i, j;
    u16 *dst = sData->bgTilemapBuffer;

    for (i = 0; i < 20; i++)
    {
        for (j = 0; j < 32; j++)
        {
            if (j < 30)
                dst[32 * i + j] = ptr[30 * i + j];
            else
                dst[32 * i + j] = ptr[0];
        }
    }
    CopyBgTilemapBufferToVram(2);
}

static void DrawCardFrontOrBack(u16 *ptr)
{
    s16 i, j;
    u16 *dst = sData->cardTilemapBuffer;

    if (UseLookHooks() && ptr == sData->frontTilemap)
    {
        ADMG_TrainerCardSetActiveFrontTilemap(ptr, sData->isTall);
        ADMG_TrainerCardApplyTilePalettesToBuffer(dst, ptr, sData->isTall);
    }
    else
    {
        if (UseLookHooks())
            ADMG_TrainerCardSetActiveFrontTilemap(NULL, FALSE);
        for (i = 0; i < 20; i++)
        {
            for (j = 0; j < 32; j++)
            {
                if (j < 30)
                    dst[32 * i + j] = ptr[30 * i + j];
                else
                    dst[32 * i + j] = ptr[0];
            }
        }
    }
    CopyBgTilemapBufferToVram(0);
}

static void DrawBadgeRow(const u8 *badgeCount, u16 tileNum, u8 palNum, s16 y)
{
    s16 i, x = 4;

    for (i = 0; i < NUM_BADGES; i++, tileNum += 2, x += 3)
    {
        if (badgeCount[i])
        {
            FillBgTilemapBufferRect(3, tileNum, x, y, 1, 1, palNum);
            FillBgTilemapBufferRect(3, tileNum + 1, x + 1, y, 1, 1, palNum);
            FillBgTilemapBufferRect(3, tileNum + 16, x, y + 1, 1, 1, palNum);
            FillBgTilemapBufferRect(3, tileNum + 17, x + 1, y + 1, 1, 1, palNum);
        }
    }
}

static void DrawStarsAndBadgesOnCard(void)
{
    static const u8 yOffsets[] = {7, 7};

    u8 starY = sData->isCluster ? 6 : yOffsets[sData->isHoenn];

    FillBgTilemapBufferRect(3, 143, 15, starY, sData->trainerCard.stars, 1, 4);
    if (UseLookHooks() && sData->trainerCard.stars > 0
     && GetGameStat(GAME_STAT_ENTERED_HOF) && ADMG_TrainerCardHofStarRed())
        FillBgTilemapBufferRect(3, 143, 15, starY, 1, 1, ADMG_TRAINER_CARD_PAL_RED_STAR);
    if (!sData->isLink)
    {
        static const u8 rowY[ADMG_TRAINER_CARD_MAX_ROWS] = {14, 16, ADMG_TRAINER_CARD_THIRD_ROW_Y};

        for (u32 row = 0; row < sData->rowsCount; row++)
        {
            s16 y = sData->isCluster ? rowY[row] : IS_FRLG ? 16 : 15;

            DrawBadgeRow(sData->badgeCount[row], 192 + row * BADGE_ROW_TILES, GetBadgeRowPalette(row), y);
        }
    }
    CopyBgTilemapBufferToVram(3);
}

static void DrawCardBackStats(void)
{
    if (sData->cardType == CARD_TYPE_FRLG)
    {
        if (sData->hasTrades)
        {
            FillBgTilemapBufferRect(3, 141, 27, 9, 1, 1, 1);
            FillBgTilemapBufferRect(3, 157, 27, 10, 1, 1, 1);
        }
        if (sData->trainerCard.linkPoints.berryCrush)
        {
            FillBgTilemapBufferRect(3, 141, 21, 13, 1, 1, 1);
            FillBgTilemapBufferRect(3, 157, 21, 14, 1, 1, 1);
        }
        if (sData->trainerCard.unionRoomNum)
        {
            FillBgTilemapBufferRect(3, 141, 27, 11, 1, 1, 1);
            FillBgTilemapBufferRect(3, 157, 27, 12, 1, 1, 1);
        }
    }
    else
    {
        if (sData->hasTrades)
        {
            FillBgTilemapBufferRect(3, 141, 27, 9, 1, 1, 0);
            FillBgTilemapBufferRect(3, 157, 27, 10, 1, 1, 0);
        }
        if (sData->trainerCard.contestsWithFriends)
        {
            FillBgTilemapBufferRect(3, 141, 27, 13, 1, 1, 0);
            FillBgTilemapBufferRect(3, 157, 27, 14, 1, 1, 0);
        }
        if (sData->hasBattleTowerWins)
        {
            FillBgTilemapBufferRect(3, 141, 17, 15, 1, 1, 0);
            FillBgTilemapBufferRect(3, 157, 17, 16, 1, 1, 0);
            FillBgTilemapBufferRect(3, 140, 27, 15, 1, 1, 0);
            FillBgTilemapBufferRect(3, 156, 27, 16, 1, 1, 0);
        }
    }
    CopyBgTilemapBufferToVram(3);
}

static void BlinkTimeColon(void)
{
    if (++sData->timeColonBlinkTimer > 60)
    {
        sData->timeColonBlinkTimer = 0;
        sData->timeColonInvisible ^= 1;
        sData->timeColonNeedDraw = TRUE;
    }
}

u8 GetTrainerCardStars(u8 cardId)
{
    struct TrainerCard *trainerCards = gTrainerCards;
    return trainerCards[cardId].stars;
}

#define tFlipState data[0]
#define tCardTop   data[1]

static void FlipTrainerCard(void)
{
    u8 taskId = CreateTask(Task_DoCardFlipTask, 0);
    Task_DoCardFlipTask(taskId);
    sData->isFlipping = TRUE;
    SetHBlankCallback(HblankCb_TrainerCard);
}

static bool8 IsCardFlipTaskActive(void)
{
    if (FindTaskIdByFunc(Task_DoCardFlipTask) == TASK_NONE)
        return TRUE;
    else
        return FALSE;
}

static void Task_DoCardFlipTask(u8 taskId)
{
    while (sTrainerCardFlipTasks[gTasks[taskId].tFlipState](&gTasks[taskId]))
        ;
}

static bool8 Task_BeginCardFlip(struct Task *task)
{
    u32 i;

    HideBg(1);
    HideBg(3);
    ScanlineEffect_Stop();
    ScanlineEffect_Clear();
    for (i = 0; i < DISPLAY_HEIGHT; i++)
        gScanlineEffectRegBuffers[1][i] = 0;
    task->tFlipState++;
    return FALSE;
}

// Note: Cannot be DISPLAY_HEIGHT / 2, or cardHeight will be 0
#define CARD_FLIP_Y ((DISPLAY_HEIGHT / 2) - 3)

static bool8 Task_AnimateCardFlipDown(struct Task *task)
{
    u32 cardHeight, r5, r10, cardTop, r6, var_24, cardBottom, var;
    s16 i;

    sData->allowDMACopy = FALSE;
    if (task->tCardTop >= CARD_FLIP_Y)
        task->tCardTop = CARD_FLIP_Y;
    else
        task->tCardTop += 7;

    sData->cardTop = task->tCardTop;
    UpdateCardFlipRegs(task->tCardTop);

    cardTop = task->tCardTop;
    cardBottom = DISPLAY_HEIGHT - cardTop;
    cardHeight = cardBottom - cardTop;
    r6 = -cardTop << 16;
    r5 = (DISPLAY_HEIGHT << 16) / cardHeight;
    r5 -= 1 << 16;
    var_24 = r6;
    var_24 += r5 * cardHeight;
    r10 = r5 / cardHeight;
    r5 *= 2;

    for (i = 0; i < cardTop; i++)
        gScanlineEffectRegBuffers[0][i] = -i;
    for (; i < (s16)cardBottom; i++)
    {
        var = r6 >> 16;
        r6 += r5;
        r5 -= r10;
        gScanlineEffectRegBuffers[0][i] = var;
    }
    var = var_24 >> 16;
    for (; i < DISPLAY_HEIGHT; i++)
        gScanlineEffectRegBuffers[0][i] = var;

    sData->allowDMACopy = TRUE;
    if (task->tCardTop >= CARD_FLIP_Y)
        task->tFlipState++;

    return FALSE;
}

static bool8 Task_DrawFlippedCardSide(struct Task *task)
{
    sData->allowDMACopy = FALSE;
    if (Overworld_IsRecvQueueAtMax() == TRUE)
        return FALSE;

    do
    {
        switch (sData->flipDrawState)
        {
        case 0:
            FillWindowPixelBuffer(WIN_CARD_TEXT, PIXEL_FILL(0));
            FillBgTilemapBufferRect_Palette0(3, 0, 0, 0, 0x20, 0x20);
            break;
        case 1:
            if (!sData->onBack)
            {
                if (!PrintAllOnCardBack())
                    return FALSE;
            }
            else
            {
                if (!PrintAllOnCardFront())
                    return FALSE;
            }
            break;
        case 2:
            if (!sData->onBack)
                DrawCardFrontOrBack(sData->backTilemap);
            else
                DrawTrainerCardWindow(WIN_CARD_TEXT);
            break;
        case 3:
            if (!sData->onBack)
                DrawCardBackStats();
            else
                FillWindowPixelBuffer(WIN_TRAINER_PIC, PIXEL_FILL(0));
            break;
        case 4:
            if (sData->onBack)
                CreateTrainerCardTrainerPic();
            break;
        default:
            task->tFlipState++;
            sData->allowDMACopy = TRUE;
            sData->flipDrawState = 0;
            return FALSE;
        }
        sData->flipDrawState++;
    } while (!gReceivedRemoteLinkPlayers);

    return FALSE;
}

static bool8 Task_SetCardFlipped(struct Task *task)
{
    sData->allowDMACopy = FALSE;

    // If on back of card, draw front of card because its being flipped
    if (sData->onBack)
    {
        if (UseLookHooks())
        {
            ADMG_TrainerCardResetLook();
            LoadCardBasePalettes();
            ADMG_TrainerCardAfterPalettes();
        }
        DrawTrainerCardWindow(WIN_TRAINER_PIC);
        DrawCardScreenBackground(sData->bgTilemap);
        DrawCardFrontOrBack(sData->frontTilemap);
        DrawStarsAndBadgesOnCard();
    }
    DrawTrainerCardWindow(WIN_CARD_TEXT);
    sData->onBack ^= 1;
    task->tFlipState++;
    sData->allowDMACopy = TRUE;
    PlaySE(SE_RG_CARD_FLIPPING);
    return FALSE;
}

static bool8 Task_AnimateCardFlipUp(struct Task *task)
{
    u32 cardHeight, r5, r10, cardTop, r6, var_24, cardBottom, var;
    s16 i;

    sData->allowDMACopy = FALSE;
    if (task->tCardTop <= 5)
        task->tCardTop = 0;
    else
        task->tCardTop -= 5;

    sData->cardTop = task->tCardTop;
    UpdateCardFlipRegs(task->tCardTop);

    cardTop = task->tCardTop;
    cardBottom = DISPLAY_HEIGHT - cardTop;
    cardHeight = cardBottom - cardTop;
    r6 = -cardTop << 16;
    r5 = (DISPLAY_HEIGHT << 16) / cardHeight;
    r5 -= 1 << 16;
    var_24 = r6;
    var_24 += r5 * cardHeight;
    r10 = r5 / cardHeight;
    r5 /= 2;

    for (i = 0; i < cardTop; i++)
        gScanlineEffectRegBuffers[0][i] = -i;
    for (; i < (s16)cardBottom; i++)
    {
        var = r6 >> 16;
        r6 += r5;
        r5 += r10;
        gScanlineEffectRegBuffers[0][i] = var;
    }
    var = var_24 >> 16;
    for (; i < DISPLAY_HEIGHT; i++)
        gScanlineEffectRegBuffers[0][i] = var;

    sData->allowDMACopy = TRUE;
    if (task->tCardTop <= 0)
        task->tFlipState++;

    return FALSE;
}

static bool8 Task_EndCardFlip(struct Task *task)
{
    ShowBg(1);
    ShowBg(3);
    if (sData->isCluster)
    {
        sData->isFlipping = FALSE;
        SetHBlankCallback(HblankCb_TrainerCard);
    }
    else
    {
        SetHBlankCallback(NULL);
    }
    DestroyTask(FindTaskIdByFunc(Task_DoCardFlipTask));
    return FALSE;
}

void ShowPlayerTrainerCard(void (*callback)(void))
{
    sData = AllocZeroed(sizeof(*sData));
    sData->callback2 = callback;
    if (callback == CB2_ReshowFrontierPass)
        sData->blendColor = RGB_WHITE;
    else
        sData->blendColor = RGB_BLACK;

    if (InUnionRoom() == TRUE)
        sData->isLink = TRUE;
    else
        sData->isLink = FALSE;

    sData->language = GAME_LANGUAGE;
    TrainerCard_GenerateCardForPlayer(&sData->trainerCard);
    SetMainCallback2(CB2_InitTrainerCard);
}

void ShowTrainerCardInLink(u8 cardId, void (*callback)(void))
{
    sData = AllocZeroed(sizeof(*sData));
    sData->callback2 = callback;
    sData->isLink = TRUE;
    sData->trainerCard = gTrainerCards[cardId];
    sData->language = gLinkPlayers[cardId].language;
    SetMainCallback2(CB2_InitTrainerCard);
}

static void SetBadgeRows(void)
{
    u32 current = ADMG_TRAINER_CARD_REGIONS_COUNT;
    u32 slot = sData->isLink || !ADMG_MenusShowOtherRegions() ? ADMG_REGION_SLOTS : ADMG_GetRegionSlot(GetCurrentRegion());

    if (slot < ADMG_REGION_SLOTS && gADMG_Regions[slot].badgeFlag != 0)
        current = ADMG_TRAINER_CARD_REGION_ADDED(slot);
    if (sData->badgeRegions != 0)
    {
        sData->rowsCount = ADMG_ChooseTrainerCardRows(sData->badgeRegions, ADMG_TrainerCardHomeRegion(), current, sData->rowRegions);
    }
    else
    {
        sData->rowsCount = 1;
        sData->rowRegions[0] = current < ADMG_TRAINER_CARD_REGIONS_COUNT ? current
            : sData->cardType == CARD_TYPE_FRLG ? ADMG_TRAINER_CARD_REGION_KANTO
            : ADMG_TRAINER_CARD_REGION_HOENN;
    }
    sData->isCluster = sData->rowsCount > 1;
    sData->isTall = sData->rowsCount > 2;
    if (sData->isTall)
    {
        SetTallCardLines(sData->tallLines[FALSE], sTallCardFront, ARRAY_COUNT(sTallCardFront));
        SetTallCardLines(sData->tallLines[TRUE], sTallCardBack, ARRAY_COUNT(sTallCardBack));
    }
}

static void InitTrainerCardData(void)
{
    u8 i;

    sData->mainState = 0;
    sData->timeColonBlinkTimer = gSaveBlock2Ptr->playTimeVBlanks;
    sData->timeColonInvisible = FALSE;
    sData->onBack = FALSE;
    sData->flipBlendY = 0;
    sData->cardType = GetSetCardType();
    sData->badgeRegions = 0;
    if (!sData->isLink && sData->cardType != CARD_TYPE_FRLG && ADMG_IsClusterTrainerCardOn())
    {
        sData->badgeRegions = ADMG_TrainerCardBadgeRegions() & ADMG_TrainerCardRegionsWithBadges();
        if (sData->badgeRegions == 0)
            sData->badgeRegions = ADMG_GetDefaultTrainerCardRegions();
    }
    SetBadgeRows();
    sData->isFlipping = FALSE;
    sData->swatchWindowId = WINDOW_NONE;
    sData->yesNoWindowId = WINDOW_NONE;
    sData->swatchNeedsPreview = FALSE;
    if (UseLookHooks())
    {
        ADMG_TrainerCardSetActiveFrontTilemap(NULL, FALSE);
        ADMG_TrainerCardResetLook();
    }
    for (i = 0; i < TRAINER_CARD_PROFILE_LENGTH; i++)
        CopyEasyChatWord(sData->easyChatProfile[i], sData->trainerCard.easyChatProfile[i]);
}

static u8 GetSetCardType(void)
{
    if (sData == NULL)
    {
        if (gGameVersion == VERSION_FIRE_RED || gGameVersion == VERSION_LEAF_GREEN)
            return CARD_TYPE_FRLG;
        else if (gGameVersion == VERSION_EMERALD)
            return CARD_TYPE_EMERALD;
        else
            return CARD_TYPE_RS;
    }
    else
    {
        if (sData->trainerCard.version == VERSION_FIRE_RED || sData->trainerCard.version == VERSION_LEAF_GREEN)
        {
            sData->isHoenn = FALSE;
            return CARD_TYPE_FRLG;
        }
        else if (sData->trainerCard.version == VERSION_EMERALD)
        {
            sData->isHoenn = TRUE;
            return CARD_TYPE_EMERALD;
        }
        else
        {
            sData->isHoenn = TRUE;
            return CARD_TYPE_RS;
        }
    }
}

static u8 VersionToCardType(enum GameVersion version)
{
    if (version == VERSION_FIRE_RED || version == VERSION_LEAF_GREEN)
        return CARD_TYPE_FRLG;
    else if (version == VERSION_EMERALD)
        return CARD_TYPE_EMERALD;
    else
        return CARD_TYPE_RS;
}

static void CreateTrainerCardTrainerPic(void)
{
    if (InUnionRoom() == TRUE && gReceivedRemoteLinkPlayers)
    {
        CreateTrainerCardTrainerPicSprite(FacilityClassToPicIndex(sData->trainerCard.unionRoomClass),
                    TRUE,
                    sTrainerPicOffset[sData->isHoenn][sData->trainerCard.gender][0],
                    sTrainerPicOffset[sData->isHoenn][sData->trainerCard.gender][1],
                    8,
                    WIN_TRAINER_PIC);
    }
    else if (HasCustomCharacter())
    {
        ADMG_DrawPlayerOnWindow(WIN_TRAINER_PIC,
                    sTrainerPicOffset[sData->isHoenn][sData->trainerCard.gender][0],
                    sTrainerPicOffset[sData->isHoenn][sData->trainerCard.gender][1],
                    9,
                    8);
    }
    else
    {
        CreateTrainerCardTrainerPicSprite(FacilityClassToPicIndex(sTrainerPicFacilityClass[sData->cardType][sData->trainerCard.gender]),
                    TRUE,
                    sTrainerPicOffset[sData->isHoenn][sData->trainerCard.gender][0],
                    sTrainerPicOffset[sData->isHoenn][sData->trainerCard.gender][1],
                    8,
                    WIN_TRAINER_PIC);
    }
}

#define SWATCH_GRID_COLS           4
#define SWATCH_GRID_ROWS           4
#define SWATCH_GRID_MAX            (SWATCH_GRID_COLS * SWATCH_GRID_ROWS)
#define SWATCH_DESIGN_VISIBLE_ROWS 5
#define SWATCH_WIN_BASE_BLOCK      0x16D
#define YESNO_WIN_BASE_BLOCK       0x21D

#define SWATCH_PAL_TOP             5
#define SWATCH_PAL_BOTTOM          6
#define SWATCH_COLOR_BORDER        4
#define SWATCH_COLOR_SELECTED      5
#define SWATCH_COLOR_FIRST         6

static const struct WindowTemplate sSwatchColoursWindowTemplate =
{
    .bg = 1,
    .tilemapLeft = 20,
    .tilemapTop = 1,
    .width = 9,
    .height = 12,
    .paletteNum = SWATCH_PAL_TOP,
    .baseBlock = SWATCH_WIN_BASE_BLOCK,
};

static const struct WindowTemplate sSwatchDesignsWindowTemplate =
{
    .bg = 1,
    .tilemapLeft = 17,
    .tilemapTop = 1,
    .width = 12,
    .height = 12,
    .paletteNum = DLG_WINDOW_PALETTE_NUM,
    .baseBlock = SWATCH_WIN_BASE_BLOCK,
};

static const struct WindowTemplate sChooseLookYesNoWindowTemplate =
{
    .bg = 1,
    .tilemapLeft = 23,
    .tilemapTop = 9,
    .width = 6,
    .height = 4,
    .paletteNum = DLG_WINDOW_PALETTE_NUM,
    .baseBlock = YESNO_WIN_BASE_BLOCK,
};

static void UpdateChooseLookTimeColon(void)
{
    if (!gReceivedRemoteLinkPlayers && sData->timeColonNeedDraw)
    {
        PrintTimeOnCard();
        CopyWindowToVram(WIN_CARD_TEXT, COPYWIN_GFX);
        sData->timeColonNeedDraw = FALSE;
    }
}

static void CloseSwatchWindow(bool8 copyToVram)
{
    if (sData->swatchWindowId != WINDOW_NONE)
    {
        ClearStdWindowAndFrameToTransparent(sData->swatchWindowId, FALSE);
        RemoveWindow(sData->swatchWindowId);
        sData->swatchWindowId = WINDOW_NONE;
        PutWindowTilemap(WIN_CARD_TEXT);
        if (copyToVram)
            CopyBgTilemapBufferToVram(1);
    }
}

static void CloseYesNoWindow(bool8 copyToVram)
{
    if (sData->yesNoWindowId != WINDOW_NONE)
    {
        ClearStdWindowAndFrameToTransparent(sData->yesNoWindowId, FALSE);
        RemoveWindow(sData->yesNoWindowId);
        sData->yesNoWindowId = WINDOW_NONE;
        PutWindowTilemap(WIN_CARD_TEXT);
        if (copyToVram)
            CopyBgTilemapBufferToVram(1);
    }
}

static u32 GetSelectedLookIndex(void)
{
    return sData->swatchPage == ADMG_TRAINER_CARD_PAGE_COLOURS
        ? sData->swatchColourIndex
        : sData->swatchDesignIndex;
}

static void PreviewCurrentLook(void)
{
    ADMG_TrainerCardResetLook();
    LoadCardBasePalettes();
    if (sData->swatchPage == ADMG_TRAINER_CARD_PAGE_ANIMATIONS)
        ADMG_TrainerCardAfterPalettes();
    ADMG_TrainerCardPreviewLook(sData->swatchPage, GetSelectedLookIndex());
    ADMG_TrainerCardApplyTilePalettes();
}

static void LoadSwatchGridPalette(u8 palSlot, u32 startIdx, u32 count)
{
    u16 pal[16];
    u32 j;

    memcpy(pal, gStandardMenuPalette, 4 * sizeof(u16));
    pal[SWATCH_COLOR_BORDER] = RGB(12, 12, 12);
    pal[SWATCH_COLOR_SELECTED] = RGB_BLACK;
    for (j = 0; j < 8; j++)
    {
        u32 idx = startIdx + j;
        pal[SWATCH_COLOR_FIRST + j] = idx < count ? ADMG_TrainerCardLookSwatch(idx) : RGB_WHITE;
    }
    pal[14] = RGB_WHITE;
    pal[15] = RGB_BLACK;
    LoadPalette(pal, BG_PLTT_ID(palSlot), PLTT_SIZE_4BPP);
}

static void LoadSwatchGridPalettes(void)
{
    u32 count = ADMG_TrainerCardLookCount(ADMG_TRAINER_CARD_PAGE_COLOURS);

    if (count > SWATCH_GRID_MAX)
        count = SWATCH_GRID_MAX;
    LoadSwatchGridPalette(SWATCH_PAL_TOP, 0, count);
    LoadSwatchGridPalette(SWATCH_PAL_BOTTOM, 8, count);
}

static void RenderSwatchWindowPixels(void)
{
    u8 win = sData->swatchWindowId;

    if (win == WINDOW_NONE)
        return;

    FillWindowPixelBuffer(win, PIXEL_FILL(TEXT_COLOR_WHITE));

    if (sData->swatchPage == ADMG_TRAINER_CARD_PAGE_COLOURS)
    {
        u32 count = ADMG_TrainerCardLookCount(ADMG_TRAINER_CARD_PAGE_COLOURS);
        u32 designCount = ADMG_TrainerCardLookCount(ADMG_TRAINER_CARD_PAGE_DESIGNS);
        const u8 *header = ADMG_TrainerCardText(ADMG_TRAINER_CARD_TEXT_COLOURS);
        u32 i;

        if (count > SWATCH_GRID_MAX)
            count = SWATCH_GRID_MAX;

        if (header != NULL && header[0] != EOS)
        {
            u32 fontId = GetFontIdToFit(header, FONT_NORMAL, 0, 68);
            AddTextPrinterParameterized3(win, fontId, 2, 0, sTrainerCardTextColors, TEXT_SKIP_DRAW, header);
        }

        for (i = 0; i < count; i++)
        {
            u32 col = i % SWATCH_GRID_COLS;
            u32 row = i / SWATCH_GRID_COLS;
            u32 x = 1 + col * 18;
            u32 y = 16 + row * 16;
            u8 fillColor = PIXEL_FILL(SWATCH_COLOR_FIRST + (i & 7));

            if (i == sData->swatchColourIndex)
            {
                FillWindowPixelRect(win, PIXEL_FILL(SWATCH_COLOR_SELECTED), x, y, 16, 15);
                FillWindowPixelRect(win, fillColor, x + 2, y + 2, 12, 11);
            }
            else
            {
                FillWindowPixelRect(win, PIXEL_FILL(SWATCH_COLOR_BORDER), x, y, 16, 15);
                FillWindowPixelRect(win, fillColor, x + 1, y + 1, 14, 13);
            }
        }

        if (designCount > 0)
        {
            const u8 *designs = ADMG_TrainerCardText(ADMG_TRAINER_CARD_TEXT_DESIGNS);
            u8 footer[64];
            u8 *end = footer;
            u32 fontId;

            if (designs != NULL && designs[0] != EOS)
            {
                end = StringCopy(footer, designs);
                *end++ = CHAR_SPACE;
            }
            StringCopy(end, gText_SelectorArrow2);
            fontId = GetFontIdToFit(footer, FONT_NORMAL, 0, 68);
            AddTextPrinterParameterized3(win, fontId, 2, 80, sTrainerCardTextColors, TEXT_SKIP_DRAW, footer);
        }
    }
    else
    {
        u8 page = sData->swatchPage;
        u32 count = ADMG_TrainerCardLookCount(page);
        u32 headerText = page == ADMG_TRAINER_CARD_PAGE_ANIMATIONS
            ? ADMG_TRAINER_CARD_TEXT_ANIMATIONS
            : ADMG_TRAINER_CARD_TEXT_DESIGNS;
        const u8 *header = ADMG_TrainerCardText(headerText);
        u32 row;

        if (count > 0 && sData->swatchDesignIndex >= count)
            sData->swatchDesignIndex = count - 1;
        if (sData->swatchDesignIndex < sData->swatchDesignScroll)
            sData->swatchDesignScroll = sData->swatchDesignIndex;
        else if (sData->swatchDesignIndex >= sData->swatchDesignScroll + SWATCH_DESIGN_VISIBLE_ROWS)
            sData->swatchDesignScroll = sData->swatchDesignIndex - SWATCH_DESIGN_VISIBLE_ROWS + 1;

        if (header != NULL && header[0] != EOS)
        {
            u32 fontId = GetFontIdToFit(header, FONT_NORMAL, 0, 92);
            AddTextPrinterParameterized3(win, fontId, 2, 0, sTrainerCardTextColors, TEXT_SKIP_DRAW, header);
        }

        for (row = 0; row < SWATCH_DESIGN_VISIBLE_ROWS && sData->swatchDesignScroll + row < count; row++)
        {
            u32 idx = sData->swatchDesignScroll + row;
            u32 y = 16 + row * 16;
            u8 nameBuf[64];
            u32 fontId;

            nameBuf[0] = EOS;
            ADMG_TrainerCardLookName(page, idx, nameBuf);
            fontId = GetFontIdToFit(nameBuf, FONT_NORMAL, 0, 86);
            AddTextPrinterParameterized3(win, fontId, 8, y, sTrainerCardTextColors, TEXT_SKIP_DRAW, nameBuf);
            if (idx == sData->swatchDesignIndex)
                AddTextPrinterParameterized3(win, FONT_NORMAL, 0, y, sTrainerCardTextColors, TEXT_SKIP_DRAW, gText_SelectorArrow2);
        }
    }
}

static void PutSwatchWindowTilemap(void)
{
    u8 win = sData->swatchWindowId;

    if (win == WINDOW_NONE)
        return;

    DrawTextBorderOuter(win, STD_WINDOW_BASE_TILE_NUM, ADMG_TRAINER_CARD_PAL_SWATCH_FRAME);
    PutWindowTilemap(win);
    if (sData->swatchPage == ADMG_TRAINER_CARD_PAGE_COLOURS)
    {
        SetBgTilemapPalette(1, sSwatchColoursWindowTemplate.tilemapLeft,
                            sSwatchColoursWindowTemplate.tilemapTop + 6,
                            sSwatchColoursWindowTemplate.width,
                            sSwatchColoursWindowTemplate.height - 6,
                            SWATCH_PAL_BOTTOM);
    }
}

static void BeginOpenSwatchWindow(u8 page, bool8 needsPreview)
{
    if (sData->swatchWindowId != WINDOW_NONE)
        CloseSwatchWindow(TRUE);

    sData->swatchPage = page;
    sData->swatchNeedsPreview = needsPreview;
    if (page == ADMG_TRAINER_CARD_PAGE_COLOURS)
        sData->swatchWindowId = AddWindow(&sSwatchColoursWindowTemplate);
    else
        sData->swatchWindowId = AddWindow(&sSwatchDesignsWindowTemplate);

    RenderSwatchWindowPixels();
    CopyWindowToVram(sData->swatchWindowId, COPYWIN_GFX);
    sData->mainState = STATE_CHOOSE_SWATCH_COMMIT;
}

static void CommitSwatchWindow(void)
{
    if (IsDma3ManagerBusyWithBgCopy())
        return;

    CloseYesNoWindow(FALSE);
    ClearDialogWindowAndFrameToTransparent(WIN_MSG, FALSE);
    PutWindowTilemap(WIN_CARD_TEXT);
    if (sData->swatchNeedsPreview)
    {
        PreviewCurrentLook();
        sData->swatchNeedsPreview = FALSE;
    }
    if (sData->swatchPage == ADMG_TRAINER_CARD_PAGE_COLOURS)
        LoadSwatchGridPalettes();
    PutSwatchWindowTilemap();
    CopyBgTilemapBufferToVram(1);
    sData->mainState = STATE_CHOOSE_SWATCH;
}

static void EnterSwatchMenu(void)
{
    u32 colourCount = ADMG_TrainerCardLookCount(ADMG_TRAINER_CARD_PAGE_COLOURS);
    u32 designCount = ADMG_TrainerCardLookCount(ADMG_TRAINER_CARD_PAGE_DESIGNS);

    sData->swatchColourIndex = 0;
    sData->swatchDesignIndex = 0;
    sData->swatchDesignScroll = 0;

    if (colourCount == 0 && designCount == 0)
    {
        ClearDialogWindowAndFrameToTransparent(WIN_MSG, TRUE);
        sData->mainState = STATE_CHOOSE_SWATCH;
        return;
    }

    BeginOpenSwatchWindow(colourCount > 0 ? ADMG_TRAINER_CARD_PAGE_COLOURS : ADMG_TRAINER_CARD_PAGE_DESIGNS, TRUE);
}

static void StartChooseLookFlow(void)
{
    const u8 *prompt = ADMG_TrainerCardText(ADMG_TRAINER_CARD_TEXT_PROMPT);

    if (prompt != NULL && prompt[0] != EOS)
    {
        DrawDialogueFrame(WIN_MSG, FALSE);
        AddTextPrinterParameterized3(WIN_MSG, FONT_NORMAL, 0, 1, sTrainerCardTextColors, TEXT_SKIP_DRAW, prompt);
        CopyWindowToVram(WIN_MSG, COPYWIN_FULL);
        sData->mainState = STATE_CHOOSE_PROMPT;
    }
    else
    {
        EnterSwatchMenu();
    }
}

static void SwitchSwatchPage(u8 newPage)
{
    BeginOpenSwatchWindow(newPage, TRUE);
}

static void EnterChooseConfirm(void)
{
    const u8 *confirm = ADMG_TrainerCardText(ADMG_TRAINER_CARD_TEXT_CONFIRM);

    FillWindowPixelBuffer(WIN_MSG, PIXEL_FILL(1));
    if (confirm != NULL && confirm[0] != EOS)
        AddTextPrinterParameterized3(WIN_MSG, FONT_NORMAL, 0, 1, sTrainerCardTextColors, TEXT_SKIP_DRAW, confirm);
    CopyWindowToVram(WIN_MSG, COPYWIN_GFX);

    CloseYesNoWindow(FALSE);
    sData->yesNoWindowId = AddWindow(&sChooseLookYesNoWindowTemplate);
    FillWindowPixelBuffer(sData->yesNoWindowId, PIXEL_FILL(1));
    AddTextPrinterParameterized(sData->yesNoWindowId, FONT_NORMAL, gText_YesNo, 8, 1, TEXT_SKIP_DRAW, NULL);
    InitMenuInUpperLeftCornerNormal(sData->yesNoWindowId, 2, 0);

    sData->mainState = STATE_CHOOSE_CONFIRM_COMMIT;
}

static void CommitChooseConfirm(void)
{
    if (IsDma3ManagerBusyWithBgCopy())
        return;

    CloseSwatchWindow(FALSE);
    if (sData->swatchPage == ADMG_TRAINER_CARD_PAGE_COLOURS)
        PreviewCurrentLook();

    DrawDialogueFrame(WIN_MSG, FALSE);
    if (sData->yesNoWindowId != WINDOW_NONE)
    {
        DrawTextBorderOuter(sData->yesNoWindowId, STD_WINDOW_BASE_TILE_NUM, ADMG_TRAINER_CARD_PAL_SWATCH_FRAME);
        PutWindowTilemap(sData->yesNoWindowId);
    }
    CopyBgTilemapBufferToVram(1);
    sData->mainState = STATE_CHOOSE_CONFIRM;
}

static void EnterAnimationMenu(void)
{
    sData->swatchDesignIndex = 0;
    sData->swatchDesignScroll = 0;
    BeginOpenSwatchWindow(ADMG_TRAINER_CARD_PAGE_ANIMATIONS, TRUE);
}

static void StartChooseAnimationFlow(void)
{
    const u8 *prompt = ADMG_TrainerCardText(ADMG_TRAINER_CARD_TEXT_ANIMATION_PROMPT);

    if (prompt != NULL && prompt[0] != EOS)
    {
        CloseYesNoWindow(FALSE);
        FillWindowPixelBuffer(WIN_MSG, PIXEL_FILL(1));
        AddTextPrinterParameterized3(WIN_MSG, FONT_NORMAL, 0, 1, sTrainerCardTextColors, TEXT_SKIP_DRAW, prompt);
        CopyWindowToVram(WIN_MSG, COPYWIN_FULL);
        sData->mainState = STATE_CHOOSE_ANIMATION_PROMPT;
    }
    else
    {
        EnterAnimationMenu();
    }
}

static void HandleChoosePromptInput(void)
{
    UpdateChooseLookTimeColon();
    if (JOY_NEW(A_BUTTON | B_BUTTON))
    {
        PlaySE(SE_SELECT);
        EnterSwatchMenu();
    }
}

static void HandleChooseAnimationPromptInput(void)
{
    UpdateChooseLookTimeColon();
    if (JOY_NEW(A_BUTTON | B_BUTTON))
    {
        PlaySE(SE_SELECT);
        EnterAnimationMenu();
    }
}

static void HandleChooseSwatchInput(void)
{
    u32 colourCount;
    u32 designCount;

    UpdateChooseLookTimeColon();

    if (sData->swatchPage == ADMG_TRAINER_CARD_PAGE_ANIMATIONS)
    {
        u32 animCount = ADMG_TrainerCardLookCount(ADMG_TRAINER_CARD_PAGE_ANIMATIONS);

        if (animCount == 0)
        {
            if (JOY_NEW(A_BUTTON | B_BUTTON))
            {
                CloseSwatchWindow(TRUE);
                BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, sData->blendColor);
                sData->mainState = STATE_CLOSE_CARD;
            }
            return;
        }
        if (JOY_NEW(A_BUTTON))
        {
            PlaySE(SE_SELECT);
            EnterChooseConfirm();
            return;
        }
        if (JOY_REPEAT(DPAD_UP))
        {
            if (sData->swatchDesignIndex > 0)
            {
                PlaySE(SE_SELECT);
                sData->swatchDesignIndex--;
                PreviewCurrentLook();
                RenderSwatchWindowPixels();
                CopyWindowToVram(sData->swatchWindowId, COPYWIN_GFX);
            }
        }
        else if (JOY_REPEAT(DPAD_DOWN))
        {
            if (sData->swatchDesignIndex + 1 < animCount)
            {
                PlaySE(SE_SELECT);
                sData->swatchDesignIndex++;
                PreviewCurrentLook();
                RenderSwatchWindowPixels();
                CopyWindowToVram(sData->swatchWindowId, COPYWIN_GFX);
            }
        }
        return;
    }

    colourCount = ADMG_TrainerCardLookCount(ADMG_TRAINER_CARD_PAGE_COLOURS);
    designCount = ADMG_TrainerCardLookCount(ADMG_TRAINER_CARD_PAGE_DESIGNS);

    if (colourCount > SWATCH_GRID_MAX)
        colourCount = SWATCH_GRID_MAX;

    if (colourCount == 0 && designCount == 0)
    {
        if (JOY_NEW(A_BUTTON | B_BUTTON))
        {
            gSpecialVar_Result = 0xFFFF;
            BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, sData->blendColor);
            sData->mainState = STATE_CLOSE_CARD;
        }
        return;
    }

    if (sData->swatchPage == ADMG_TRAINER_CARD_PAGE_COLOURS)
    {
        u32 idx = sData->swatchColourIndex;

        if (JOY_NEW(A_BUTTON) && colourCount > 0)
        {
            PlaySE(SE_SELECT);
            EnterChooseConfirm();
            return;
        }
        if (JOY_REPEAT(DPAD_LEFT))
        {
            if ((idx % SWATCH_GRID_COLS) > 0)
                idx--;
        }
        else if (JOY_REPEAT(DPAD_RIGHT))
        {
            if ((idx % SWATCH_GRID_COLS) + 1 < SWATCH_GRID_COLS && idx + 1 < colourCount)
            {
                idx++;
            }
            else if (designCount > 0)
            {
                PlaySE(SE_SELECT);
                SwitchSwatchPage(ADMG_TRAINER_CARD_PAGE_DESIGNS);
                return;
            }
        }
        else if (JOY_REPEAT(DPAD_UP))
        {
            if (idx >= SWATCH_GRID_COLS)
                idx -= SWATCH_GRID_COLS;
        }
        else if (JOY_REPEAT(DPAD_DOWN))
        {
            if (idx + SWATCH_GRID_COLS < colourCount)
                idx += SWATCH_GRID_COLS;
        }

        if (idx != sData->swatchColourIndex)
        {
            PlaySE(SE_SELECT);
            sData->swatchColourIndex = idx;
            PreviewCurrentLook();
            LoadSwatchGridPalettes();
            RenderSwatchWindowPixels();
            CopyWindowToVram(sData->swatchWindowId, COPYWIN_GFX);
        }
    }
    else
    {
        if (JOY_NEW(A_BUTTON) && designCount > 0)
        {
            PlaySE(SE_SELECT);
            EnterChooseConfirm();
            return;
        }
        if (JOY_REPEAT(DPAD_LEFT) && colourCount > 0)
        {
            PlaySE(SE_SELECT);
            SwitchSwatchPage(ADMG_TRAINER_CARD_PAGE_COLOURS);
            return;
        }
        else if (JOY_REPEAT(DPAD_UP))
        {
            if (sData->swatchDesignIndex > 0)
            {
                PlaySE(SE_SELECT);
                sData->swatchDesignIndex--;
                PreviewCurrentLook();
                RenderSwatchWindowPixels();
                CopyWindowToVram(sData->swatchWindowId, COPYWIN_GFX);
            }
        }
        else if (JOY_REPEAT(DPAD_DOWN))
        {
            if (sData->swatchDesignIndex + 1 < designCount)
            {
                PlaySE(SE_SELECT);
                sData->swatchDesignIndex++;
                PreviewCurrentLook();
                RenderSwatchWindowPixels();
                CopyWindowToVram(sData->swatchWindowId, COPYWIN_GFX);
            }
        }
    }
}

static void HandleChooseConfirmInput(void)
{
    s8 choice;

    UpdateChooseLookTimeColon();
    choice = Menu_ProcessInputNoWrap();
    switch (choice)
    {
    case 0: // YES
    {
        u32 index = GetSelectedLookIndex();

        gSpecialVar_Result = ((u16)sData->swatchPage << 8) | (index & 0xFF);
        ADMG_TrainerCardLookChosen(sData->swatchPage, index);
        if (sData->swatchPage != ADMG_TRAINER_CARD_PAGE_ANIMATIONS
         && ADMG_TrainerCardLookCount(ADMG_TRAINER_CARD_PAGE_ANIMATIONS) > 0)
        {
            StartChooseAnimationFlow();
            break;
        }
        CloseYesNoWindow(FALSE);
        ClearDialogWindowAndFrameToTransparent(WIN_MSG, FALSE);
        PutWindowTilemap(WIN_CARD_TEXT);
        CopyBgTilemapBufferToVram(1);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, sData->blendColor);
        sData->mainState = STATE_CLOSE_CARD;
        break;
    }
    case MENU_B_PRESSED:
        PlaySE(SE_SELECT);
        [[fallthrough]];
    case 1: // NO
        BeginOpenSwatchWindow(sData->swatchPage, FALSE);
        break;
    }
}

NOINLINE ADMG_NATIVE_ENTRY void ADMG_ShowTrainerCardChooseLook(void (*callback)(void))
{
    sData = AllocZeroed(sizeof(*sData));
    sData->callback2 = callback;
    sData->blendColor = RGB_BLACK;
    sData->isLink = FALSE;
    sData->isChooseLook = TRUE;
    sData->language = GAME_LANGUAGE;
    TrainerCard_GenerateCardForPlayer(&sData->trainerCard);
    SetMainCallback2(CB2_InitTrainerCard);
}

ADMG_RETAIN_FUNCTION(ADMG_ShowTrainerCardChooseLook);
