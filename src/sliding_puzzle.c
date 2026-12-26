#include "global.h"
#include "sliding_puzzle.h"
#include "bg.h"
#include "decompress.h"
#include "event_data.h"
#include "gpu_regs.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "overworld.h"
#include "palette.h"
#include "scanline_effect.h"
#include "script.h"
#include "sound.h"
#include "sprite.h"
#include "task.h"
#include "text.h"
#include "text_window.h"
#include "window.h"
#include "constants/rgb.h"
#include "constants/songs.h"

// The picture puzzles in the Ruins of Alph, from Pokémon Heart & Soul. The player picks up loose pieces, turns them and
// puts them where they belong. The pictures are in src/data/sliding_puzzles.h

#define TAG_CURSOR 244
#define TAG_PIECES 245

#define NO_SPRITE  MAX_SPRITES

enum
{
    HELP_NONE,
    HELP_MOVE,
    HELP_PICK_UP,
    HELP_PLACE,
    HELP_SWAP,
    HELP_ROTATE,
    HELP_CONTINUE,
};

struct SlidingPuzzleScreen
{
    enum SlidingPuzzleId puzzleId;
    bool8 solved;
    u8 cursorSpriteId;
    u8 heldSpriteId;
    u8 help;
    u8 spriteIds[SLIDING_PUZZLE_ROWS][SLIDING_PUZZLE_COLS];
};

static EWRAM_DATA struct SlidingPuzzleScreen *sScreen = NULL;

static void CB2_LoadSlidingPuzzle(void);
static void Task_WaitFadeIn(u8 taskId);
static void Task_HandleInput(u8 taskId);
static void Task_Glow(u8 taskId);
static void Task_WaitContinue(u8 taskId);
static void Task_Exit(u8 taskId);
static void SpriteCB_Cursor(struct Sprite *sprite);

#include "data/sliding_puzzles.h"

static const u32 sBg_Gfx[] = INCGFX_U32("graphics/sliding_puzzle/bg.png", ".4bpp.smol");
static const u32 sBg_Tilemap[] = INCGFX_U32("graphics/sliding_puzzle/map.bin", ".smolTM");
static const u16 sBg_Pal[] = INCGFX_U16("graphics/sliding_puzzle/bg.pal", ".gbapal");
static const u32 sCursor_Gfx[] = INCGFX_U32("graphics/sliding_puzzle/cursor.png", ".4bpp.smol");
static const u16 sSprites_Pal[] = INCGFX_U16("graphics/sliding_puzzle/cursor_tiles.pal", ".gbapal");

static const struct WindowTemplate sWindowTemplates[] =
{
    {
        .bg = 0,
        .tilemapLeft = 0,
        .tilemapTop = 0,
        .width = 30,
        .height = 2,
        .paletteNum = 13,
        .baseBlock = 1,
    },
    DUMMY_WIN_TEMPLATE,
};

static const struct BgTemplate sBgTemplates[] =
{
    {
        .bg = 0,
        .charBaseIndex = 1,
        .mapBaseIndex = 29,
        .priority = 3,
    },
    {
        .bg = 1,
        .charBaseIndex = 0,
        .mapBaseIndex = 7,
        .priority = 3,
    },
};

static const u8 sColumnX[SLIDING_PUZZLE_COLS] = {32, 72, 104, 136, 168, 208};
static const u8 sRowY[SLIDING_PUZZLE_ROWS] = {40, 72, 104, 136};

static const struct SpritePalette sSpritePalette = {sSprites_Pal, TAG_CURSOR};
static const struct CompressedSpriteSheet sCursorSpriteSheet = {sCursor_Gfx, 0x200, TAG_CURSOR};

static const struct OamData sCursorOam =
{
    .shape = SPRITE_SHAPE(32x32),
    .size = SPRITE_SIZE(32x32),
    .priority = 2,
};

static const struct OamData sPieceOam =
{
    .affineMode = ST_OAM_AFFINE_NORMAL,
    .shape = SPRITE_SHAPE(32x32),
    .size = SPRITE_SIZE(32x32),
    .priority = 2,
};

static const struct SpriteTemplate sCursorSpriteTemplate =
{
    .tileTag = TAG_CURSOR,
    .paletteTag = TAG_CURSOR,
    .oam = &sCursorOam,
    .callback = SpriteCB_Cursor,
};

static const union AnimCmd sPieceAnims[SLIDING_PUZZLE_PIECES][2] =
{
#define PIECE_ANIM(n) {ANIMCMD_FRAME((n) * 16, 30), ANIMCMD_END}
    PIECE_ANIM(0),  PIECE_ANIM(1),  PIECE_ANIM(2),  PIECE_ANIM(3),
    PIECE_ANIM(4),  PIECE_ANIM(5),  PIECE_ANIM(6),  PIECE_ANIM(7),
    PIECE_ANIM(8),  PIECE_ANIM(9),  PIECE_ANIM(10), PIECE_ANIM(11),
    PIECE_ANIM(12), PIECE_ANIM(13), PIECE_ANIM(14), PIECE_ANIM(15),
#undef PIECE_ANIM
};

static const union AnimCmd *const sPieceAnimTable[SLIDING_PUZZLE_PIECES] =
{
    sPieceAnims[0],  sPieceAnims[1],  sPieceAnims[2],  sPieceAnims[3],
    sPieceAnims[4],  sPieceAnims[5],  sPieceAnims[6],  sPieceAnims[7],
    sPieceAnims[8],  sPieceAnims[9],  sPieceAnims[10], sPieceAnims[11],
    sPieceAnims[12], sPieceAnims[13], sPieceAnims[14], sPieceAnims[15],
};

// Turning by 64 is a quarter turn, and a negative turn is clockwise
#define TURNED(angle)            {AFFINEANIMCMD_FRAME(0x100, 0x100, angle, 0), AFFINEANIMCMD_END}
#define TURNING(from, direction) {AFFINEANIMCMD_FRAME(0x100, 0x100, from, 0), AFFINEANIMCMD_FRAME(0, 0, direction, 8), AFFINEANIMCMD_END}

static const union AffineAnimCmd sTurned[][2] = {TURNED(0), TURNED(-64), TURNED(-128), TURNED(64)};
static const union AffineAnimCmd sTurningClockwise[][3] = {TURNING(0, -8), TURNING(-64, -8), TURNING(-128, -8), TURNING(64, -8)};
static const union AffineAnimCmd sTurningBack[][3] = {TURNING(0, 8), TURNING(-64, 8), TURNING(-128, 8), TURNING(64, 8)};

#undef TURNED
#undef TURNING

// Add how far the piece is turned, in quarter turns
#define ANIM_TURNED            0
#define ANIM_TURNING_CLOCKWISE 4
#define ANIM_TURNING_BACK      8

static const union AffineAnimCmd *const sPieceAffineAnimTable[] =
{
    sTurned[0], sTurned[1], sTurned[2], sTurned[3],
    sTurningClockwise[0], sTurningClockwise[1], sTurningClockwise[2], sTurningClockwise[3],
    sTurningBack[0], sTurningBack[1], sTurningBack[2], sTurningBack[3],
};

static const struct SpriteTemplate sPieceSpriteTemplate =
{
    .tileTag = TAG_PIECES,
    .paletteTag = TAG_CURSOR,
    .oam = &sPieceOam,
    .anims = sPieceAnimTable,
    .affineAnims = sPieceAffineAnimTable,
    .callback = SpriteCallbackDummy,
};

static const u8 *const sHelpTexts[] =
{
    [HELP_MOVE]     = COMPOUND_STRING("{DPAD_NONE} Move {B_BUTTON} Quit"),
    [HELP_PICK_UP]  = COMPOUND_STRING("{DPAD_NONE} Move {A_BUTTON} Pick up {B_BUTTON} Quit"),
    [HELP_PLACE]    = COMPOUND_STRING("{DPAD_NONE} Move {A_BUTTON} Place {L_BUTTON}{R_BUTTON} Rotate {B_BUTTON} Quit"),
    [HELP_SWAP]     = COMPOUND_STRING("{DPAD_NONE} Move {A_BUTTON} Swap {L_BUTTON}{R_BUTTON} Rotate {B_BUTTON} Quit"),
    [HELP_ROTATE]   = COMPOUND_STRING("{DPAD_NONE} Move {L_BUTTON}{R_BUTTON} Rotate {B_BUTTON} Quit"),
    [HELP_CONTINUE] = COMPOUND_STRING("{A_BUTTON}{B_BUTTON} Continue"),
};

// Sprites' data
#define sTimer data[0]
#define sBlink data[1]
#define sRow   data[2]
#define sCol   data[3]
#define sPiece data[4]
#define sTurns data[5]

// The buttons themselves, because L turns a piece even when the options make it press A
static bool32 IsPressed(u32 button)
{
    return (gMain.newKeysRaw & button) != 0;
}

// The piece that belongs in a space, or NO_PIECE outside the picture
u32 GetSlidingPuzzlePieceForSpace(u32 row, u32 col)
{
    if (col == 0 || col == SLIDING_PUZZLE_COLS - 1)
        return NO_PIECE;
    return row * (SLIDING_PUZZLE_COLS - 2) + col;
}

void ScrCmd_slidingpuzzle(struct ScriptContext *ctx)
{
    enum SlidingPuzzleId puzzleId = ScriptReadHalfword(ctx);
    bool32 solved = ScriptReadByte(ctx);

    Script_RequestEffects(SCREFF_V1 | SCREFF_HARDWARE);
    Script_RequestWriteVar(VAR_RESULT);

    sScreen = AllocZeroed(sizeof(*sScreen));
    sScreen->puzzleId = puzzleId;
    sScreen->solved = solved;
    sScreen->cursorSpriteId = NO_SPRITE;
    sScreen->heldSpriteId = NO_SPRITE;
    SetMainCallback2(CB2_LoadSlidingPuzzle);
    gMain.savedCallback = CB2_ReturnToFieldContinueScriptPlayMapMusic;
}

static void DrawHelp(u32 help)
{
    static const u8 color[] = {TEXT_DYNAMIC_COLOR_6, TEXT_COLOR_WHITE, TEXT_COLOR_DARK_GRAY};

    if (help == sScreen->help)
        return;
    sScreen->help = help;
    FillWindowPixelBuffer(0, PIXEL_FILL(15));
    AddTextPrinterParameterized3(0, FONT_SMALL, 2, 1, color, 0, sHelpTexts[help]);
    PutWindowTilemap(0);
    CopyWindowToVram(0, COPYWIN_FULL);
}

static void CreatePieces(void)
{
    for (u32 row = 0; row < SLIDING_PUZZLE_ROWS; row++)
    {
        for (u32 col = 0; col < SLIDING_PUZZLE_COLS; col++)
        {
            u32 start = sScreen->solved ? GetSlidingPuzzlePieceForSpace(row, col) : gSlidingPuzzles[sScreen->puzzleId].pieces[row][col];
            struct Sprite *sprite;
            u32 spriteId;

            sScreen->spriteIds[row][col] = NO_SPRITE;
            if (start == NO_PIECE)
                continue;
            spriteId = CreateSprite(&sPieceSpriteTemplate, sColumnX[col], sRowY[row], 2);
            if (spriteId == MAX_SPRITES)
                continue;
            sprite = &gSprites[spriteId];
            sprite->sRow = row;
            sprite->sCol = col;
            sprite->sPiece = start & PUZZLE_PIECE_MASK;
            sprite->sTurns = PUZZLE_TURNS(start);
            StartSpriteAnim(sprite, sprite->sPiece - 1);
            StartSpriteAffineAnim(sprite, ANIM_TURNED + sprite->sTurns);
            sScreen->spriteIds[row][col] = spriteId;
        }
    }
}

static void VBlankCB_SlidingPuzzle(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

static void CB2_SlidingPuzzle(void)
{
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    DoScheduledBgTilemapCopiesToVram();
    UpdatePaletteFade();
}

static void CB2_LoadSlidingPuzzle(void)
{
    struct CompressedSpriteSheet pieces;

    switch (gMain.state)
    {
    case 0:
        SetVBlankCallback(NULL);
        CleanupOverworldWindowsAndTilemaps();
        SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
        SetGpuReg(REG_OFFSET_BLDCNT, 0);
        SetGpuReg(REG_OFFSET_BLDALPHA, 0);
        SetGpuReg(REG_OFFSET_BLDY, 0);
        ScanlineEffect_Stop();
        ResetTasks();
        ResetSpriteData();
        FreeAllSpritePalettes();
        ResetPaletteFade();
        break;
    case 1:
        CpuFill32(0, (void *)VRAM, VRAM_SIZE);
        ResetBgsAndClearDma3BusyFlags(0);
        InitBgsFromTemplates(0, sBgTemplates, ARRAY_COUNT(sBgTemplates));
        for (u32 bg = 0; bg < ARRAY_COUNT(sBgTemplates); bg++)
        {
            ChangeBgX(bg, 0, BG_COORD_SET);
            ChangeBgY(bg, 0, BG_COORD_SET);
        }
        InitWindows(sWindowTemplates);
        break;
    case 2:
        LoadPalette(sBg_Pal, BG_PLTT_ID(0), PLTT_SIZE_4BPP);
        LoadPalette(GetTextWindowPalette(2), BG_PLTT_ID(13), PLTT_SIZE_4BPP);
        DecompressDataWithHeaderVram(sBg_Gfx, (void *)BG_CHAR_ADDR(0));
        DecompressDataWithHeaderVram(sBg_Tilemap, (void *)BG_SCREEN_ADDR(7));
        DrawHelp(sScreen->solved ? HELP_CONTINUE : HELP_MOVE);
        break;
    case 3:
        pieces.data = gSlidingPuzzles[sScreen->puzzleId].gfx;
        pieces.size = SLIDING_PUZZLE_PIECES * 16 * TILE_SIZE_4BPP;
        pieces.tag = TAG_PIECES;
        LoadSpritePalette(&sSpritePalette);
        LoadCompressedSpriteSheet(&sCursorSpriteSheet);
        LoadCompressedSpriteSheet(&pieces);
        if (!sScreen->solved)
        {
            sScreen->cursorSpriteId = CreateSprite(&sCursorSpriteTemplate, sColumnX[0], sRowY[0], 1);
            gSprites[sScreen->cursorSpriteId].sBlink = TRUE;
        }
        CreatePieces();
        break;
    default:
        ShowBg(0);
        ShowBg(1);
        BlendPalettes(PALETTES_ALL, 16, RGB_BLACK);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
        CreateTask(Task_WaitFadeIn, 0);
        SetVBlankCallback(VBlankCB_SlidingPuzzle);
        SetMainCallback2(CB2_SlidingPuzzle);
        return;
    }
    gMain.state++;
}

static void Task_WaitFadeIn(u8 taskId)
{
    if (!gPaletteFade.active)
        gTasks[taskId].func = sScreen->solved ? Task_WaitContinue : Task_HandleInput;
}

static void MoveSprite(u32 spriteId, s32 deltaX, s32 deltaY)
{
    struct Sprite *sprite = &gSprites[spriteId];

    sprite->sCol = (sprite->sCol + deltaX + SLIDING_PUZZLE_COLS) % SLIDING_PUZZLE_COLS;
    sprite->sRow = (sprite->sRow + deltaY + SLIDING_PUZZLE_ROWS) % SLIDING_PUZZLE_ROWS;
    sprite->x = sColumnX[sprite->sCol];
    sprite->y = sRowY[sprite->sRow];
}

static void MoveCursor(s32 deltaX, s32 deltaY)
{
    MoveSprite(sScreen->cursorSpriteId, deltaX, deltaY);
    gSprites[sScreen->cursorSpriteId].invisible = FALSE;
    gSprites[sScreen->cursorSpriteId].sTimer = 0;
    if (sScreen->heldSpriteId != NO_SPRITE)
    {
        MoveSprite(sScreen->heldSpriteId, deltaX, deltaY);
        PlaySE(SE_BALL_TRAY_ENTER);
    }
}

static bool32 IsSolved(void)
{
    for (u32 row = 0; row < SLIDING_PUZZLE_ROWS; row++)
    {
        for (u32 col = 0; col < SLIDING_PUZZLE_COLS; col++)
        {
            u32 spriteId = sScreen->spriteIds[row][col];
            u32 piece = spriteId == NO_SPRITE ? NO_PIECE : gSprites[spriteId].sPiece;

            if (piece != GetSlidingPuzzlePieceForSpace(row, col))
                return FALSE;
            if (piece != NO_PIECE && gSprites[spriteId].sTurns != 0)
                return FALSE;
        }
    }
    return TRUE;
}

// Puts down the piece the player holds, if any, and picks up the one that was there, if any
static void SwapHeldPiece(u8 *space)
{
    u32 pickedUp = *space;

    if (sScreen->heldSpriteId != NO_SPRITE)
        gSprites[sScreen->heldSpriteId].subpriority = 2;
    if (pickedUp != NO_SPRITE)
        gSprites[pickedUp].subpriority = 0;
    *space = sScreen->heldSpriteId;
    sScreen->heldSpriteId = pickedUp;
    gSprites[sScreen->cursorSpriteId].sBlink = pickedUp == NO_SPRITE;
    PlaySE(SE_SELECT);
    sScreen->solved = IsSolved();
}

static void TurnHeldPiece(bool32 clockwise)
{
    struct Sprite *sprite = &gSprites[sScreen->heldSpriteId];

    StartSpriteAffineAnim(sprite, (clockwise ? ANIM_TURNING_CLOCKWISE : ANIM_TURNING_BACK) + sprite->sTurns);
    sprite->sTurns = (sprite->sTurns + (clockwise ? 1 : 3)) % 4;
}

static void StartExit(u8 taskId)
{
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    gTasks[taskId].func = Task_Exit;
}

static void Task_HandleInput(u8 taskId)
{
    struct Sprite *cursor = &gSprites[sScreen->cursorSpriteId];
    bool32 isHolding = sScreen->heldSpriteId != NO_SPRITE;
    bool32 isFixed;
    u8 *space;

    if (isHolding && !gSprites[sScreen->heldSpriteId].affineAnimEnded)
        return;

    if (IsPressed(B_BUTTON))
    {
        StartExit(taskId);
        return;
    }
    if (IsPressed(DPAD_LEFT))
        MoveCursor(-1, 0);
    else if (IsPressed(DPAD_RIGHT))
        MoveCursor(1, 0);
    else if (IsPressed(DPAD_UP))
        MoveCursor(0, -1);
    else if (IsPressed(DPAD_DOWN))
        MoveCursor(0, 1);

    space = &sScreen->spriteIds[cursor->sRow][cursor->sCol];
    isFixed = (gSlidingPuzzles[sScreen->puzzleId].pieces[cursor->sRow][cursor->sCol] & PUZZLE_PIECE_FIXED) != 0;
    if (IsPressed(A_BUTTON) && !isFixed && (isHolding || *space != NO_SPRITE))
    {
        SwapHeldPiece(space);
        if (sScreen->solved)
        {
            gTasks[taskId].func = Task_Glow;
            return;
        }
        isHolding = sScreen->heldSpriteId != NO_SPRITE;
    }
    else if (isHolding && IsPressed(L_BUTTON | R_BUTTON))
    {
        TurnHeldPiece(IsPressed(R_BUTTON));
    }

    if (isFixed)
        DrawHelp(isHolding ? HELP_ROTATE : HELP_MOVE);
    else if (*space != NO_SPRITE)
        DrawHelp(isHolding ? HELP_SWAP : HELP_PICK_UP);
    else
        DrawHelp(isHolding ? HELP_PLACE : HELP_MOVE);
}

// The picture's light color turns white and goes back
#define COLOR_GLOW    (OBJ_PLTT_ID(0) + 3)
#define GLOW_START    22
#define GLOW_END      31
#define tState        data[0]
#define tTimer        data[1]
#define tGlow         data[2]

static void Task_Glow(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    u16 color;

    switch (tState)
    {
    case 0:
        DrawHelp(HELP_CONTINUE);
        DestroySprite(&gSprites[sScreen->cursorSpriteId]);
        sScreen->cursorSpriteId = NO_SPRITE;
        PlayFanfare(MUS_LEVEL_UP);
        tGlow = GLOW_START;
        tState++;
        break;
    case 1:
    case 2:
        if (++tTimer % 4 != 0)
            break;
        tGlow += tState == 1 ? 1 : -1;
        color = RGB(tGlow, tGlow, tGlow);
        if (tState == 2 && tGlow == GLOW_START)
            color = sSprites_Pal[3];
        LoadPalette(&color, COLOR_GLOW, sizeof(color));
        if (tGlow == GLOW_END || tGlow == GLOW_START)
            tState++;
        break;
    default:
        if (IsFanfareTaskInactive())
            gTasks[taskId].func = Task_WaitContinue;
        break;
    }
}

#undef tState
#undef tTimer
#undef tGlow

static void Task_WaitContinue(u8 taskId)
{
    if (IsPressed(A_BUTTON | B_BUTTON))
        StartExit(taskId);
}

static void Task_Exit(u8 taskId)
{
    if (gPaletteFade.active)
        return;

    gSpecialVar_Result = sScreen->solved;
    DestroyTask(taskId);
    FreeAllWindowBuffers();
    TRY_FREE_AND_SET_NULL(sScreen);
    SetMainCallback2(gMain.savedCallback);
}

static void SpriteCB_Cursor(struct Sprite *sprite)
{
    if (++sprite->sTimer % 16 == 0)
    {
        sprite->sTimer = 0;
        sprite->invisible = sprite->sBlink ? !sprite->invisible : FALSE;
    }
}
