#include "global.h"
#include "admg_battle_intro.h"
#include "admg_character.h"
#include "battle.h"
#include "battle_anim.h"
#include "battle_bg.h"
#include "battle_main.h"
#include "bg.h"
#include "data.h"
#include "decompress.h"
#include "gpu_regs.h"
#include "graphics.h"
#include "link.h"
#include "malloc.h"
#include "menu.h"
#include "overworld.h"
#include "palette.h"
#include "scanline_effect.h"
#include "sound.h"
#include "sprite.h"
#include "task.h"
#include "test_runner.h"
#include "text.h"
#include "trig.h"
#include "window.h"
#include "constants/rgb.h"
#include "constants/songs.h"

// BG0 holds the battle's text box and BG3 its field, which load behind the scene. The scene has BG1, BG2 and sprites.
#define TEXT_MAP   ((u16 *)BG_SCREEN_ADDR(28))
#define SCENE_MAP  ((u16 *)BG_SCREEN_ADDR(30))
#define TILES      (BG_CHAR_ADDR(1))
#define MAP_WIDTH  32
#define MAP_HEIGHT 20

// In TILES. The VS screen's frame comes first.
#define TILE_FRAME_BALLS  1 // by condition
#define TILE_FRAME_CORNER 5
#define TILE_BALLS        32 // the same without their white corners
#define TILE_PANELS       40 // PANEL_BANDS for each side
#define TILE_DISC         64
#define TILE_BANNER       96
#define TILE_TEXT         128 // each text has its own tiles

#define PAL_FRAME 6
#define PAL_SCENE 8
#define PAL_TEXT  9

#define TAG_CHARACTER_BODY 10010 // and the next one
#define TAG_CHARACTER_HEAD 10012

#define CARD_WIDTH  10
#define CARD_HEIGHT 14
#define CARD_TOP    2
#define PANEL_BANDS 5

enum
{
    PLAYER,
    OPPONENT,
    SIDE_COUNT,
};

struct Scene
{
    u16 timer;
    u16 ballTimer;
    u16 parties[SIDE_COUNT];
    u16 textTile;
    s16 slideX[SIDE_COUNT];
    s16 speed[SIDE_COUNT];
    u8 characters[SIDE_COUNT];
    u8 heads[SIDE_COUNT];
    bool8 hasParties;
    bool8 areLettersOut;
};

EWRAM_DATA struct ADMG_BattleIntro gADMG_BattleIntro = {0};
static EWRAM_DATA struct Scene sScene = {0};
static EWRAM_DATA struct LinkPlayer sPlayers[SIDE_COUNT] = {0}; // the link replaces its own copy when the battle links again

static const u32 sBanner_Gfx[] = INCGFX_U32("graphics/battle_transitions/elite_four_bg.png", ".4bpp");
static const u16 sBanner_Tilemap[] = INCBIN_U16("graphics/battle_transitions/elite_four_bg_map.bin");

#define RAMP(r1, g1, b1, r2, g2, b2)                                       \
    {                                                                      \
        RGB2GBA(r1, g1, b1),                                               \
        RGB2GBA((r1 * 3 + r2) / 4, (g1 * 3 + g2) / 4, (b1 * 3 + b2) / 4),  \
        RGB2GBA((r1 + r2) / 2, (g1 + g2) / 2, (b1 + b2) / 2),              \
        RGB2GBA((r1 + r2 * 3) / 4, (g1 + g2 * 3) / 4, (b1 + b2 * 3) / 4),  \
        RGB2GBA(r2, g2, b2),                                               \
    }

static const u16 sTeamColors[][PANEL_BANDS] =
{
    RAMP(131, 16, 24, 246, 90, 65),
    RAMP(0, 32, 123, 65, 148, 238),
    RAMP(123, 0, 123, 222, 65, 222),
    RAMP(0, 90, 41, 74, 189, 98),
    RAMP(156, 32, 74, 246, 123, 156),
    RAMP(148, 98, 0, 246, 205, 65),
};

static const u16 sGenderColors[GENDER_COUNT][PANEL_BANDS] =
{
    [MALE]   = RAMP(106, 180, 213, 172, 246, 255),
    [FEMALE] = RAMP(230, 123, 139, 255, 189, 205),
};

static const u16 sGrays[] = {RGB2GBA(115, 115, 115), RGB2GBA(148, 148, 148), RGB2GBA(180, 180, 180), RGB2GBA(213, 213, 213)};
static const u8 sLightText[] = {TEXT_COLOR_TRANSPARENT, 1, 2};
static const u8 sCardText[] = {2, 1, 3}; // in the frame's palette

static const struct OamData sOam_Character = {.shape = SPRITE_SHAPE(64x64), .size = SPRITE_SIZE(64x64)};

static const struct ScanlineEffectParams sWaveParams = {&REG_WIN0H, SCANLINE_EFFECT_DMACNT_16BIT, 1};

static void Task_ADMG_BattleIntro(u8 taskId);

// Battles that skip their intro slide have no scene either
bool32 ADMG_IsBattleIntroActive(void)
{
    return gADMG_BattleIntro.style != ADMG_BATTLE_INTRO_NONE && !B_FAST_INTRO_NO_SLIDE && !gTestRunnerHeadless;
}

static bool32 IsShowdown(void)
{
    return gADMG_BattleIntro.style == ADMG_BATTLE_INTRO_SHOWDOWN;
}

void ADMG_RememberIntroPlayers(void)
{
    u32 side;

    for (side = 0; side < SIDE_COUNT; side++)
        sPlayers[side] = gLinkPlayers[(gLocalLinkPlayerId & 1) ^ side];
}

static bool32 IsOpponentCustom(void)
{
    return gADMG_BattleIntro.hasOpponentLook && OW_CHARACTER_CREATION && !IS_FRLG
        && !ADMG_GetCharacterChoice(&gADMG_BattleIntro.opponentLook, CHARACTER_IS_ORIGINAL);
}

static u32 GetGender(u32 side)
{
    if (side == PLAYER)
        return gSaveBlock2Ptr->playerGender;
    return sPlayers[side].gender == MALE ? MALE : FEMALE;
}

static void SetTile(u16 *map, s32 x, s32 y, u32 tile, u32 palette)
{
    if (x >= 0 && x < 30 && y >= 0 && y < MAP_HEIGHT)
        map[y * MAP_WIDTH + x] = tile | (palette << 12);
}

static u32 MeasureText(const u8 *text)
{
    return GetStringWidth(FONT_NORMAL, text, 0);
}

// Draws text into tiles of its own and returns the first
static u32 DrawText(const u8 *text, u32 x, u32 y, u32 width, u32 height, const u8 *colors, u32 fill)
{
    struct WindowTemplate template = {.bg = 1, .width = width, .height = height, .paletteNum = PAL_TEXT};
    u32 tile = sScene.textTile;
    u32 windowId = AddWindow(&template);

    sScene.textTile += width * height;
    if (windowId == WINDOW_NONE)
        return 0;
    FillWindowPixelBuffer(windowId, PIXEL_FILL(fill));
    AddTextPrinterParameterized4(windowId, FONT_NORMAL, x, y, 0, 0, colors, TEXT_SKIP_DRAW, text);
    CpuCopy32((void *)GetWindowAttribute(windowId, WINDOW_TILE_DATA), (u8 *)TILES + tile * TILE_SIZE_4BPP, width * height * TILE_SIZE_4BPP);
    RemoveWindow(windowId);
    return tile;
}

static void PutText(const u8 *text, u32 x, u32 y, bool32 isRightAligned)
{
    u32 textWidth = MeasureText(text);
    u32 width, height, tile, i, j;

    if (isRightAligned)
        x -= textWidth;
    width = (x % 8 + textWidth + 7) / 8;
    height = (y % 8 + 16 + 7) / 8;
    tile = DrawText(text, x % 8, y % 8, width, height, sLightText, 0);
    if (tile == 0)
        return;
    for (i = 0; i < height; i++)
    {
        for (j = 0; j < width; j++)
            SetTile(TEXT_MAP, x / 8 + j, y / 8 + i, tile++, PAL_TEXT);
    }
}

// The frame's balls are drawn on a white card
static void MakeBalls(void)
{
    u32 ball, row, column;

    for (ball = 0; ball < 4; ball++)
    {
        const vu32 *source = (const vu32 *)((u8 *)TILES + (TILE_FRAME_BALLS + ball) * TILE_SIZE_4BPP);
        vu32 *dest = (vu32 *)((u8 *)TILES + (TILE_BALLS + ball) * TILE_SIZE_4BPP);

        for (row = 0; row < 8; row++)
        {
            u32 pixels = source[row];

            for (column = 0; column < 8 && ((pixels >> (column * 4)) & 0xF) == 2; column++)
                pixels &= ~(0xF << (column * 4));
            for (column = 8; column > 0 && ((pixels >> (column * 4 - 4)) & 0xF) == 2; column--)
                pixels &= ~(0xF << (column * 4 - 4));
            for (column = 0; ball == 0 && column < 8; column++)
            {
                if (((pixels >> (column * 4)) & 0xF) == 2)
                    pixels &= ~(0xF << (column * 4));
            }
            dest[row] = pixels;
        }
    }
}

static void FillTile(u32 tile, u32 color)
{
    CpuFill32(color * 0x11111111, (u8 *)TILES + tile * TILE_SIZE_4BPP, TILE_SIZE_4BPP);
}

static void MakeDisc(void)
{
    u32 x, y;

    for (y = 0; y < 32; y++)
    {
        for (x = 0; x < 32; x += 8)
        {
            u32 pixels = 0, i;

            for (i = 0; i < 8; i++)
            {
                s32 dx = (x + i) * 2 - 31, dy = y * 2 - 31;

                pixels |= (dx * dx + dy * dy < 29 * 29 ? 2 : 1) << (i * 4);
            }
            *(vu32 *)((u8 *)TILES + (TILE_DISC + y / 8 * 4 + x / 8) * TILE_SIZE_4BPP + y % 8 * 4) = pixels;
        }
    }
}

static void LoadScenePalettes(void)
{
    static const u16 sTextColors[] = {RGB_WHITE, RGB2GBA(65, 65, 82)};
    u32 side;

    LoadPalette(gBattleVSFrame_Pal, BG_PLTT_ID(PAL_FRAME), PLTT_SIZE_4BPP);
    LoadPalette(sTextColors, BG_PLTT_ID(PAL_TEXT) + 1, sizeof(sTextColors));
    if (IsShowdown())
    {
        LoadPalette(sGrays, BG_PLTT_ID(PAL_SCENE) + 1, sizeof(sGrays));
        for (side = 0; side < SIDE_COUNT; side++)
        {
            u32 color = gADMG_BattleIntro.teamColors[side] % ARRAY_COUNT(sTeamColors);

            LoadPalette(sTeamColors[color], BG_PLTT_ID(PAL_SCENE) + (side == OPPONENT ? 5 : 10), sizeof(sTeamColors[color]));
        }
        LoadPalette(sTextColors, BG_PLTT_ID(PAL_SCENE) + 15, PLTT_SIZEOF(1));
    }
    else
    {
        static const u16 sBackground[] = {RGB2GBA(16, 24, 57), RGB2GBA(32, 49, 98)};

        LoadPalette(sBackground, BG_PLTT_ID(PAL_SCENE) + 1, sizeof(sBackground));
        for (side = 0; side < SIDE_COUNT; side++)
            LoadPalette(sGenderColors[GetGender(side)], BG_PLTT_ID(PAL_SCENE) + 3 + side * PANEL_BANDS, sizeof(sGenderColors[0]));
    }
}

void ADMG_StartBattleIntro(void)
{
    u32 side, i;

    sScene = (struct Scene){.textTile = TILE_TEXT, .characters = {MAX_SPRITES, MAX_SPRITES}, .heads = {MAX_SPRITES, MAX_SPRITES}};
    DecompressDataWithHeaderVram(gBattleVSFrame_Gfx, (void *)TILES);
    LoadScenePalettes();
    SetBgAttribute(1, BG_ATTR_SCREENSIZE, 1);
    SetGpuReg(REG_OFFSET_BG1CNT, BGCNT_PRIORITY(0) | BGCNT_CHARBASE(1) | BGCNT_16COLOR | BGCNT_SCREENBASE(28) | BGCNT_TXT512x256);
    gBattle_BG1_X = gBattle_BG1_Y = gBattle_BG2_X = gBattle_BG2_Y = 0;
    SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_BG1 | WININ_WIN0_BG2 | WININ_WIN0_OBJ | WININ_WIN0_CLR);
    SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WIN01_BG1 | WINOUT_WIN01_BG2 | WINOUT_WIN01_OBJ | WINOUT_WIN01_CLR);

    if (IsShowdown())
    {
        CpuCopy32(sBanner_Gfx, (u8 *)TILES + TILE_BANNER * TILE_SIZE_4BPP, sizeof(sBanner_Gfx));
        MakeBalls();
        ScanlineEffect_Clear();
        ScanlineEffect_SetParams(sWaveParams);
        gBattle_WIN0V = WIN_RANGE(0, DISPLAY_HEIGHT);
        SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WIN01_BG1 | WINOUT_WIN01_OBJ | WINOUT_WIN01_CLR);
        sScene.slideX[PLAYER] = DISPLAY_WIDTH + 64;
        sScene.slideX[OPPONENT] = -64;
        sScene.speed[PLAYER] = -12;
        sScene.speed[OPPONENT] = 12;
    }
    else
    {
        for (side = 0; side < SIDE_COUNT; side++)
        {
            for (i = 0; i < PANEL_BANDS; i++)
                FillTile(TILE_PANELS + side * PANEL_BANDS + i, 3 + side * PANEL_BANDS + i);
        }
        MakeDisc();
        for (i = 0; i < 64 * 32; i++)
        {
            u32 x = i % 32 + (i >= 32 * 32 ? 32 : 0), y = i / 32 % 32;
            bool32 isDisc = ((x / 4 + y / 4) % 2) == 0;

            SCENE_MAP[i] = (isDisc ? TILE_DISC + y % 4 * 4 + x % 4 : TILE_DISC + 16) | (PAL_SCENE << 12);
        }
        FillTile(TILE_DISC + 16, 1);
        sScene.slideX[PLAYER] = -CARD_WIDTH;
        sScene.slideX[OPPONENT] = 30;
    }
    CreateTask(Task_ADMG_BattleIntro, 0);
}

void ADMG_SetBattleIntroParties(u32 player, u32 opponent)
{
    sScene.parties[PLAYER] = player;
    sScene.parties[OPPONENT] = opponent;
    sScene.hasParties = TRUE;
}

// The ball's condition as the link sends it, or none until its turn
static u32 GetBall(u32 side, u32 ball)
{
    if (!sScene.hasParties || ball * 5 >= sScene.ballTimer)
        return 0;
    return (sScene.parties[side] >> (ball * 2)) & 3;
}

static void CreateCharacter(u32 side)
{
    u32 gender = GetGender(side);
    enum TrainerPicID picture = PlayerGenderToFrontTrainerPicId(gender);
    struct CompressedSpriteSheet sheet = {GetTrainerFrontPicData(picture), TRAINER_PIC_SIZE, TAG_CHARACTER_BODY + side};
    struct SpriteTemplate template =
    {
        .tileTag = TAG_CHARACTER_BODY + side,
        .paletteTag = TAG_CHARACTER_BODY + side,
        .oam = &sOam_Character,
        .anims = gDummySpriteAnimTable,
        .affineAnims = gDummySpriteAffineAnimTable,
        .callback = SpriteCallbackDummy,
    };
    const struct CharacterLook *look = NULL;
    u32 spriteId;

    if (LoadCompressedSpriteSheetUsingHeap(&sheet))
        return;
    if (LoadSpritePaletteWithTag(GetTrainerFrontPicPalette(picture), TAG_CHARACTER_BODY + side) == 0xFF)
        return;
    spriteId = CreateSprite(&template, -64, 0, 1);
    if (spriteId == MAX_SPRITES)
        return;
    sScene.characters[side] = spriteId;
    gSprites[spriteId].oam.priority = IsShowdown() ? 1 : 0;

    if (IsShowdown())
    {
        u32 matrix = AllocOamMatrix();

        if (matrix != 0xFF)
        {
            struct Sprite *sprite = &gSprites[spriteId];

            sprite->oam.affineMode = ST_OAM_AFFINE_DOUBLE;
            sprite->oam.matrixNum = matrix;
            sprite->oam.shape = SPRITE_SHAPE(64x32);
            sprite->oam.size = SPRITE_SIZE(64x32);
            CalcCenterToCornerVec(sprite, SPRITE_SHAPE(64x32), SPRITE_SIZE(64x32), ST_OAM_AFFINE_DOUBLE);
            SetOamMatrixRotationScaling(matrix, side == PLAYER ? -512 : 512, 512, 0);
        }
    }
    else
    {
        gSprites[spriteId].oam.matrixNum = side == PLAYER ? ST_OAM_HFLIP : 0;
    }

    if (side == OPPONENT && IsOpponentCustom())
        look = &gADMG_BattleIntro.opponentLook;
    else if (side == PLAYER && ADMG_IsPlayerCustom())
        look = &gSaveBlock2Ptr->characterLook;
    if (look != NULL)
        sScene.heads[side] = ADMG_ShowLookOnSprite(look, gender, spriteId, AllocSpritePalette(TAG_CHARACTER_HEAD + side));
}

static void MoveCharacter(u32 side)
{
    struct Sprite *sprite = &gSprites[sScene.characters[side]];
    s32 x = sScene.slideX[side];

    if (sScene.characters[side] == MAX_SPRITES)
        return;
    if (IsShowdown())
    {
        sprite->x = x;
        sprite->y = side == PLAYER ? 106 : 42;
    }
    else
    {
        sprite->x = (x + 1) * 8 + 32;
        sprite->y = (CARD_TOP + 1) * 8 + 32;
    }
}

// As the Elite Four's pictures do
static void SlideMugshot(u32 side)
{
    s32 x = sScene.slideX[side];
    bool32 isSlowing = side == PLAYER ? x < 133 : x > 103;

    if (isSlowing && sScene.speed[side] != 0)
        sScene.speed[side] += side == PLAYER ? 1 : -1;
    sScene.slideX[side] += sScene.speed[side];
}

static void DrawBanners(void)
{
    u32 x, y;

    for (y = 0; y < MAP_HEIGHT; y++)
    {
        u32 offset = y < MAP_HEIGHT / 2 ? -sScene.timer : sScene.timer;

        for (x = 0; x < MAP_WIDTH; x++)
            SCENE_MAP[y * MAP_WIDTH + x] = (sBanner_Tilemap[y * MAP_WIDTH + (x + offset) % MAP_WIDTH] + TILE_BANNER) | (PAL_SCENE << 12);
    }
}

static void OpenBanners(void)
{
    u32 y;
    s32 reach = sScene.timer * 8;
    u16 *lines = gScanlineEffectRegBuffers[gScanlineEffect.srcBuffer];

    for (y = 0; y < DISPLAY_HEIGHT; y++)
    {
        s32 edge = reach + Sin((sScene.timer * 16 + y * 16) & 0xFF, 16);

        edge = min(max(edge, 0), DISPLAY_WIDTH);
        lines[y] = y < DISPLAY_HEIGHT / 2 ? edge : WIN_RANGE(DISPLAY_WIDTH - edge, DISPLAY_WIDTH);
    }
    if (reach < DISPLAY_WIDTH + 16)
        return;
    ADMG_PrepareIntroSlideScanlines();
    gBattle_WIN0V = WIN_RANGE(DISPLAY_HEIGHT / 2, DISPLAY_HEIGHT / 2 + 1);
    SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WIN01_BG1 | WINOUT_WIN01_BG2 | WINOUT_WIN01_OBJ | WINOUT_WIN01_CLR);
}

// A tile is written once, because the screen may be showing it
static u32 GetCardTile(u32 side, u32 x, u32 y)
{
    bool32 isInside = x > 0 && x < CARD_WIDTH - 1;

    if (isInside && y >= 1 && y < 9)
        return (TILE_PANELS + side * PANEL_BANDS + (y - 1) * PANEL_BANDS / 8) | (PAL_SCENE << 12);
    if (isInside && y >= 9 && y < 11)
        return (TILE_TEXT + side * 16 + (y - 9) * 8 + x - 1) | (PAL_FRAME << 12);
    if (y == 11 && x >= 2 && x < 2 + PARTY_SIZE)
        return (TILE_FRAME_BALLS + GetBall(side, x - 2)) | (PAL_FRAME << 12);
    return (TILE_FRAME_CORNER + (y == 0 ? 0 : y == CARD_HEIGHT - 1 ? 6 : 3) + (x == 0 ? 0 : x == CARD_WIDTH - 1 ? 2 : 1)) | (PAL_FRAME << 12);
}

static void DrawCard(u32 side)
{
    s32 left = sScene.slideX[side];
    u32 x, y;

    for (y = 0; y < CARD_HEIGHT; y++)
    {
        for (x = 0; x < CARD_WIDTH; x++)
            SetTile(TEXT_MAP, left + x, CARD_TOP + y, GetCardTile(side, x, y), 0);
        SetTile(TEXT_MAP, side == PLAYER ? left - 1 : left + CARD_WIDTH, CARD_TOP + y, 0, 0); // where it was
    }
}

static void RunCards(void)
{
    u32 side;

    if (sScene.timer == 1)
    {
        for (side = 0; side < SIDE_COUNT; side++)
        {
            const u8 *name = sPlayers[side].name;

            DrawText(name, (64 - MeasureText(name)) / 2, 0, 8, 2, sCardText, 2);
        }
    }
    if (sScene.timer >= 12 && sScene.slideX[PLAYER] < 3)
    {
        if (sScene.slideX[PLAYER] == -CARD_WIDTH)
            PlaySE(SE_MUGSHOT);
        sScene.slideX[PLAYER]++;
        sScene.slideX[OPPONENT]--;
    }
    for (side = 0; side < SIDE_COUNT; side++)
        DrawCard(side);
    if (sScene.timer % 2 == 0)
    {
        gBattle_BG2_X--;
        gBattle_BG2_Y--;
    }
}

static void PutTeamsAndNames(void)
{
    PutText(sPlayers[OPPONENT].name, 10, 40, FALSE);
    PutText(sPlayers[PLAYER].name, 230, 103, TRUE);
    PutText(gADMG_BattleIntro.teamNames[OPPONENT], 10, 2, FALSE);
    PutText(gADMG_BattleIntro.teamNames[PLAYER], 230, 143, TRUE);
}

static void RunShowdown(void)
{
    u32 i;

    DrawBanners();
    if (sScene.timer * 8 < DISPLAY_WIDTH + 24)
        OpenBanners();
    if (sScene.timer == 30)
        PlaySE(SE_MUGSHOT);
    if (sScene.timer >= 30)
        SlideMugshot(OPPONENT);
    if (sScene.timer >= 60)
        SlideMugshot(PLAYER);
    if (sScene.timer == 92)
        PutTeamsAndNames();
    for (i = 0; sScene.hasParties && i < PARTY_SIZE; i++)
    {
        SetTile(TEXT_MAP, 21 + i, 1, TILE_BALLS + GetBall(OPPONENT, i), PAL_FRAME);
        SetTile(TEXT_MAP, 1 + i, 18, TILE_BALLS + GetBall(PLAYER, i), PAL_FRAME);
    }
}

// A white flash, and in a showdown the screen shakes
static void RunImpact(u32 time)
{
    static const s8 sShake[] = {3, -3, 2, -2, 1, -1};
    s32 offset = IsShowdown() && time / 2 < ARRAY_COUNT(sShake) ? sShake[time / 2] : 0;
    u32 side;

    if (time > 12)
        return;
    SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT1_ALL | BLDCNT_EFFECT_LIGHTEN);
    SetGpuReg(REG_OFFSET_BLDY, time < 10 ? 13 - time * 13 / 10 : 0);
    if (time == 12)
        SetGpuReg(REG_OFFSET_BLDCNT, 0);
    if (!IsShowdown())
        return;
    gBattle_BG1_Y = gBattle_BG2_Y = offset;
    for (side = 0; side < SIDE_COUNT; side++)
    {
        if (sScene.characters[side] != MAX_SPRITES)
            gSprites[sScene.characters[side]].y2 = -offset;
    }
}

// The letters are far apart while they're big
static void SpreadVsLetters(u32 time)
{
    s32 spread = (8 - time) * (IsShowdown() ? 3 : 4);

    gSprites[gBattleStruct->linkBattleVsSpriteId_V].x2 = -spread;
    gSprites[gBattleStruct->linkBattleVsSpriteId_S].x2 = spread;
}

static void Task_ADMG_BattleIntro(u8 taskId)
{
    u32 slam = IsShowdown() ? 116 : 60;

    sScene.timer++;
    if (sScene.hasParties)
        sScene.ballTimer++;
    if (sScene.timer == 2) // drawing a character takes a while, and the two share a buffer
        CreateCharacter(PLAYER);
    else if (sScene.timer == 6)
        CreateCharacter(OPPONENT);

    if (IsShowdown())
        RunShowdown();
    else
        RunCards();
    MoveCharacter(PLAYER);
    MoveCharacter(OPPONENT);

    if (sScene.timer == slam)
    {
        ADMG_ShowVsLetters(IsShowdown());
        sScene.areLettersOut = TRUE;
    }
    if (sScene.timer >= slam && sScene.timer <= slam + 8)
        SpreadVsLetters(sScene.timer - slam);
    if (sScene.timer == slam + 8)
        PlaySE(SE_M_HARDEN);
    if (sScene.timer >= slam + 8)
        RunImpact(sScene.timer - slam - 8);
}

static void EndBattleIntro(void)
{
    u32 side;

    DestroyTask(FindTaskIdByFunc(Task_ADMG_BattleIntro));
    for (side = 0; side < SIDE_COUNT; side++)
    {
        struct Sprite *sprite = &gSprites[sScene.characters[side]];

        if (sScene.characters[side] != MAX_SPRITES)
        {
            if (sprite->oam.affineMode != ST_OAM_AFFINE_OFF)
                FreeOamMatrix(sprite->oam.matrixNum);
            DestroySprite(sprite);
        }
        if (sScene.heads[side] != MAX_SPRITES)
            DestroySprite(&gSprites[sScene.heads[side]]);
        FreeSpriteTilesByTag(TAG_CHARACTER_BODY + side);
        FreeSpritePaletteByTag(TAG_CHARACTER_BODY + side);
        FreeSpritePaletteByTag(TAG_CHARACTER_HEAD + side);
    }
    CpuFill32(0, TEXT_MAP, BG_SCREEN_SIZE * 4);
    gBattle_BG1_X = gBattle_BG1_Y = gBattle_BG2_X = gBattle_BG2_Y = 0;
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDY, 0);
    gADMG_BattleIntro.style = ADMG_BATTLE_INTRO_NONE;
}

#define tState    data[0]
#define tTimer    data[2]
#define tFieldX   data[2]
#define tSprites  data[3]

// BattleIntroSlideLink, but the battlefield opens over the scene instead of the cards moving aside
void Task_ADMG_OpenBattlefield(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    u32 i;

    switch (task->tState)
    {
    case 0:
        if (sScene.areLettersOut)
        {
            task->tTimer = 32;
            task->tState++;
        }
        break;
    case 1:
        if (--task->tTimer == 0)
        {
            task->tState++;
            gSprites[gBattleStruct->linkBattleVsSpriteId_V].oam.objMode = ST_OAM_OBJ_WINDOW;
            gSprites[gBattleStruct->linkBattleVsSpriteId_V].callback = SpriteCB_VsLetterInit;
            gSprites[gBattleStruct->linkBattleVsSpriteId_S].oam.objMode = ST_OAM_OBJ_WINDOW;
            gSprites[gBattleStruct->linkBattleVsSpriteId_S].callback = SpriteCB_VsLetterInit;
            SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_BG0 | WININ_WIN0_BG3);
            SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WINOBJ_BG0 | WINOUT_WINOBJ_BG3 | WINOUT_WIN01_BG1 | WINOUT_WIN01_BG2 | WINOUT_WIN01_OBJ);
            if (ADMG_IsBattlefieldEmpty())
                gIntroSlideFlags &= ~1; // the first Pokémon is announced while the field opens
        }
        break;
    case 2:
        gBattle_WIN0V -= 0xFF;
        if ((gBattle_WIN0V & 0xFF00) == 0x3000)
        {
            task->tState++;
            task->tFieldX = ADMG_IsBattlefieldEmpty() ? 0 : DISPLAY_WIDTH;
            gIntroSlideFlags &= ~1;
        }
        break;
    case 3:
        if (gBattle_WIN0V & 0xFF00)
        {
            gBattle_WIN0V -= 0x3FC;
            if (!(gBattle_WIN0V & 0xFF00)) // the scene is covered
            {
                EndBattleIntro();
                task->tSprites = 3; // until the characters are gone from the screen
            }
        }
        if (task->tSprites && --task->tSprites == 0)
        {
            SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_BG_ALL | WININ_WIN0_OBJ | WININ_WIN0_CLR);
            SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WINOBJ_BG_ALL | WINOUT_WINOBJ_OBJ | WINOUT_WINOBJ_CLR | WINOUT_WIN01_BG1 | WINOUT_WIN01_BG2);
        }
        if (task->tFieldX)
            task->tFieldX -= 2;
        for (i = 0; i < DISPLAY_HEIGHT; i++)
            gScanlineEffectRegBuffers[gScanlineEffect.srcBuffer][i] = i < DISPLAY_HEIGHT / 2 ? task->tFieldX : -task->tFieldX;
        if (task->tFieldX == 0 && task->tSprites == 0 && !(gBattle_WIN0V & 0xFF00))
        {
            gScanlineEffect.state = 3;
            task->tState++;
            SetBgAttribute(1, BG_ATTR_CHARBASEINDEX, 0);
            SetBgAttribute(2, BG_ATTR_CHARBASEINDEX, 0);
            SetGpuReg(REG_OFFSET_BG1CNT, BGCNT_PRIORITY(0) | BGCNT_CHARBASE(0) | BGCNT_16COLOR | BGCNT_SCREENBASE(28) | BGCNT_TXT256x512);
            SetGpuReg(REG_OFFSET_BG2CNT, BGCNT_PRIORITY(0) | BGCNT_CHARBASE(0) | BGCNT_16COLOR | BGCNT_SCREENBASE(30) | BGCNT_TXT512x256);
        }
        break;
    case 4:
        BattleIntroSlideEnd(taskId);
        break;
    }
}

#undef tState
#undef tTimer
#undef tFieldX
#undef tSprites

void ADMG_HideOpponentInBattle(u32 spriteId)
{
    if (IsOpponentCustom() && spriteId < MAX_SPRITES)
        gSprites[spriteId].invisible = TRUE;
}

bool32 ADMG_IsBattlefieldEmpty(void)
{
    return HasAnyBattleFlags(BATTLE_TYPE_LINK) && IsOpponentCustom() && ADMG_IsPlayerCustom()
        && !B_FAST_INTRO_NO_SLIDE && !gTestRunnerHeadless; // only after an opening
}
