#include "global.h"
#include "admg_registry.h"
#include "field_weather.h"
#include "palette.h"
#include "random.h"
#include "sprite.h"
#include "trig.h"
#include "constants/rgb.h"

// Weathers a hack adds in its own source, by their WEATHER_ constant. docs/tutorials/how_to_new_weather.md has an example
static const struct ADMG_AddedWeather sSourceWeathers[] =
{
    [WEATHER_NONE] = {0},
};

#if TESTING
EWRAM_DATA const struct ADMG_AddedWeather *gTestAddedWeathers = NULL;
EWRAM_DATA u32 gTestAddedWeathersCount = 0;
#endif

// A weather that a row describes, from this source or a mod. NULL for the game's own weathers and unused numbers
const struct ADMG_AddedWeather *ADMG_GetAddedWeather(u32 weather)
{
    const struct ADMG_AddedWeather *row = NULL;

    if (weather < ARRAY_COUNT(sSourceWeathers))
    {
        row = &sSourceWeathers[weather];
    }
    else if (weather >= FIRST_ADDED_WEATHER && weather <= LAST_ADDED_WEATHER && weather - FIRST_ADDED_WEATHER < RUNTIME_ADDED_WEATHERS_COUNT)
    {
        row = &gADMG_AddedWeathers[weather - FIRST_ADDED_WEATHER];
    }
#if TESTING
    else if (weather >= FIRST_ADDED_WEATHER && weather - FIRST_ADDED_WEATHER < gTestAddedWeathersCount)
    {
        row = &gTestAddedWeathers[weather - FIRST_ADDED_WEATHER];
    }
#endif

    if (row == NULL || row->tiles == NULL || row->palette == NULL)
        return NULL;

    return row;
}

// The game weather whose rules apply: battles, forms, evolutions and followers ask for this, not for what is drawn
u32 ADMG_GetWeatherRules(u32 weather)
{
    const struct ADMG_AddedWeather *row = ADMG_GetAddedWeather(weather);

    if (row == NULL)
        return weather;
    if (ADMG_GetAddedWeather(row->countsAs) != NULL)
        return WEATHER_NONE;

    return ADMG_GetLiveWeather(row->countsAs);
}

#define PIECE_CREATE_DELAY     12
// Fast enough to remove every piece in the 120 frames Defog waits
#define PIECE_DESTROY_DELAY    4
// In 1/256 pixels a frame. Slower pieces would stay bunched at the edge for many seconds, so they appear all over the screen
#define MIN_SPEED_FROM_EDGE    64
#define MAX_PIECE_FRAMES       8
#define MAX_PIECE_SWAY         32
#define MIST_BLEND_DELAY       2
#define MIST_TILES_SIZE        (64 * 64 / 2)
#define DARK_COLOR_MAP         3 // As in rain

enum
{
    STEP_LOAD,
    STEP_APPEAR,
    STEP_DONE,
};

static void UpdatePieceSprite(struct Sprite *);
static void UpdateMistSprite(struct Sprite *);

#define PIECE_OAM(size_)                    \
{                                           \
    .shape = SPRITE_SHAPE(size_),           \
    .size = SPRITE_SIZE(size_),             \
    .priority = 1,                          \
}

static const struct OamData sPieceOamData[ADMG_WEATHER_PIECE_SIZES] =
{
    [ADMG_WEATHER_PIECE_8x8]   = PIECE_OAM(8x8),
    [ADMG_WEATHER_PIECE_16x16] = PIECE_OAM(16x16),
    [ADMG_WEATHER_PIECE_32x32] = PIECE_OAM(32x32),
};

// The palette is set after creating the sprite, because a weather that glows has another tag
#define PIECE_TEMPLATE(size_)               \
{                                           \
    .tileTag = GFXTAG_ADDED_WEATHER,        \
    .paletteTag = TAG_NONE,                 \
    .oam = &sPieceOamData[size_],           \
    .anims = gDummySpriteAnimTable,         \
    .affineAnims = gDummySpriteAffineAnimTable, \
    .callback = UpdatePieceSprite,          \
}

static const struct SpriteTemplate sPieceTemplates[ADMG_WEATHER_PIECE_SIZES] =
{
    [ADMG_WEATHER_PIECE_8x8]   = PIECE_TEMPLATE(ADMG_WEATHER_PIECE_8x8),
    [ADMG_WEATHER_PIECE_16x16] = PIECE_TEMPLATE(ADMG_WEATHER_PIECE_16x16),
    [ADMG_WEATHER_PIECE_32x32] = PIECE_TEMPLATE(ADMG_WEATHER_PIECE_32x32),
};

static const struct OamData sMistOamData =
{
    .objMode = ST_OAM_OBJ_BLEND,
    .shape = SPRITE_SHAPE(64x64),
    .size = SPRITE_SIZE(64x64),
    .priority = 2,
};

static const struct SpriteTemplate sMistTemplate =
{
    .tileTag = GFXTAG_ADDED_WEATHER,
    .paletteTag = TAG_NONE,
    .oam = &sMistOamData,
    .anims = gDummySpriteAnimTable,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = UpdateMistSprite,
};

static u32 GetPieceSize(const struct ADMG_AddedWeather *row)
{
    return min(row->pieceSize, ADMG_WEATHER_PIECE_SIZES - 1);
}

static u32 GetPieceWidth(const struct ADMG_AddedWeather *row)
{
    return 8 << GetPieceSize(row);
}

static u32 GetPieceTiles(const struct ADMG_AddedWeather *row)
{
    return 1 << (2 * GetPieceSize(row));
}

static u32 GetPieceFrames(const struct ADMG_AddedWeather *row)
{
    return max(1, min(row->frameCount, MAX_PIECE_FRAMES));
}

static bool32 LoadGraphics(const struct ADMG_AddedWeather *row)
{
    if (GetSpriteTileStartByTag(GFXTAG_ADDED_WEATHER) == 0xFFFF)
    {
        struct SpriteSheet sheet = {.data = row->tiles, .tag = GFXTAG_ADDED_WEATHER};
        if (row->kind == ADMG_WEATHER_MIST)
        {
            sheet.size = MIST_TILES_SIZE;
        }
        else
        {
            sheet.size = GetPieceFrames(row) * GetPieceTiles(row) * TILE_SIZE_4BPP;
        }

        LoadSpriteSheet(&sheet);
        if (GetSpriteTileStartByTag(GFXTAG_ADDED_WEATHER) == 0xFFFF)
            return FALSE;
    }

    struct SpritePalette palette = {.data = row->palette, .tag = row->glows ? PALTAG_ADDED_WEATHER_GLOW : PALTAG_ADDED_WEATHER};
    u32 index = LoadSpritePalette(&palette);
    if (index == 0xFF)
        return FALSE;

    UpdateSpritePaletteWithWeather(index, FALSE);
    gWeatherPtr->addedPaletteNum = index;
    return TRUE;
}

static void FreeGraphics(void)
{
    FreeSpriteTilesByTag(GFXTAG_ADDED_WEATHER);
    FreeSpritePaletteByTag(PALTAG_ADDED_WEATHER);
    FreeSpritePaletteByTag(PALTAG_ADDED_WEATHER_GLOW);
}

#define tFractionX  data[0]
#define tFractionY  data[1]
#define tSpeedX     data[2]
#define tSpeedY     data[3]
#define tSwayIndex  data[4]
#define tSwayStep   data[5]
#define tFrame      data[6]
#define tFrameTimer data[7]

// How far off the screen a piece goes before it comes back on the other side
struct PieceEdges
{
    s32 left;
    s32 right;
    s32 top;
    s32 bottom;
};

static struct PieceEdges GetPieceEdges(const struct ADMG_AddedWeather *row)
{
    s32 width = GetPieceWidth(row);
    s32 swayX = min(row->swayX, MAX_PIECE_SWAY);
    s32 swayY = min(row->swayY, MAX_PIECE_SWAY);

    return (struct PieceEdges)
    {
        .left = -(width + swayX),
        .right = DISPLAY_WIDTH + swayX,
        .top = -(width + swayY),
        .bottom = DISPLAY_HEIGHT + swayY,
    };
}

static s16 GetPieceScreenX(struct Sprite *sprite)
{
    return sprite->x + sprite->centerToCornerVecX + gSpriteCoordOffsetX;
}

static s16 GetPieceScreenY(struct Sprite *sprite)
{
    return sprite->y + sprite->centerToCornerVecY + gSpriteCoordOffsetY;
}

static void SetPieceScreenX(struct Sprite *sprite, s32 x)
{
    sprite->x = x - (gSpriteCoordOffsetX + sprite->centerToCornerVecX);
}

static void SetPieceScreenY(struct Sprite *sprite, s32 y)
{
    sprite->y = y - (gSpriteCoordOffsetY + sprite->centerToCornerVecY);
}

static s32 RandomBetween(s32 low, s32 high)
{
    return low + Random() % (high - low + 1);
}

// Within a quarter of the row's speed, so that pieces don't move as one
static s16 VarySpeed(s32 speed)
{
    speed += speed * RandomBetween(-32, 32) / 128;
    return max(-0x7FFF, min(speed, 0x7FFF));
}

static bool32 CreatePiece(const struct ADMG_AddedWeather *row, bool32 anywhere)
{
    u32 spriteId = CreateSpriteAtEndUnchecked(&sPieceTemplates[GetPieceSize(row)], 0, 0, 78);
    if (spriteId == MAX_SPRITES)
        return FALSE;

    struct Sprite *sprite = &gSprites[spriteId];
    struct PieceEdges edges = GetPieceEdges(row);
    s32 x = RandomBetween(edges.left, edges.right);
    s32 y = RandomBetween(edges.top, edges.bottom);

    if (!anywhere && max(abs(row->speedX), abs(row->speedY)) >= MIN_SPEED_FROM_EDGE)
    {
        if (abs(row->speedY) >= abs(row->speedX))
        {
            y = row->speedY > 0 ? edges.top : edges.bottom;
        }
        else
        {
            x = row->speedX > 0 ? edges.left : edges.right;
        }
    }

    sprite->oam.paletteNum = gWeatherPtr->addedPaletteNum;
    sprite->coordOffsetEnabled = TRUE;
    SetPieceScreenX(sprite, x);
    SetPieceScreenY(sprite, y);
    sprite->tSpeedX = VarySpeed(row->speedX);
    sprite->tSpeedY = VarySpeed(row->speedY);
    sprite->tSwayIndex = Random() & 0xFF;
    sprite->tSwayStep = (Random() & 1) ? row->swaySpeed : -row->swaySpeed;
    sprite->tFrame = Random() % GetPieceFrames(row);
    gWeatherPtr->sprites.s1.rainSprites[gWeatherPtr->addedSpriteCount++] = sprite;
    UpdatePieceSprite(sprite);
    return TRUE;
}

static void UpdatePieceSprite(struct Sprite *sprite)
{
    const struct ADMG_AddedWeather *row = ADMG_GetAddedWeather(gWeatherPtr->addedWeather);
    struct PieceEdges edges = GetPieceEdges(row);
    s32 fraction;

    fraction = sprite->tFractionX + sprite->tSpeedX;
    sprite->x += fraction >> 8;
    sprite->tFractionX = fraction & 0xFF;
    fraction = sprite->tFractionY + sprite->tSpeedY;
    sprite->y += fraction >> 8;
    sprite->tFractionY = fraction & 0xFF;

    if (GetPieceScreenX(sprite) < edges.left)
    {
        SetPieceScreenX(sprite, edges.right);
    }
    else if (GetPieceScreenX(sprite) > edges.right)
    {
        SetPieceScreenX(sprite, edges.left);
    }

    if (GetPieceScreenY(sprite) < edges.top)
    {
        SetPieceScreenY(sprite, edges.bottom);
        SetPieceScreenX(sprite, RandomBetween(edges.left, edges.right));
    }
    else if (GetPieceScreenY(sprite) > edges.bottom)
    {
        SetPieceScreenY(sprite, edges.top);
        SetPieceScreenX(sprite, RandomBetween(edges.left, edges.right));
    }

    sprite->tSwayIndex = (sprite->tSwayIndex + sprite->tSwayStep) & 0xFF;
    sprite->x2 = gSineTable[sprite->tSwayIndex] * min(row->swayX, MAX_PIECE_SWAY) / 256;
    sprite->y2 = gSineTable[sprite->tSwayIndex + 64] * min(row->swayY, MAX_PIECE_SWAY) / 256;

    if (++sprite->tFrameTimer >= max(1, row->frameDelay))
    {
        sprite->tFrameTimer = 0;
        sprite->tFrame = (sprite->tFrame + 1) % GetPieceFrames(row);
    }
    sprite->oam.tileNum = sprite->sheetTileStart + sprite->tFrame * GetPieceTiles(row);
}

#undef tFractionX
#undef tFractionY
#undef tSpeedX
#undef tSpeedY
#undef tSwayIndex
#undef tSwayStep
#undef tFrame
#undef tFrameTimer

static u32 GetPieceCount(const struct ADMG_AddedWeather *row)
{
    return min(row->pieceCount, MAX_RAIN_SPRITES);
}

static void PiecesMain(const struct ADMG_AddedWeather *row)
{
    switch (gWeatherPtr->initStep)
    {
    case STEP_LOAD:
        gWeatherPtr->initStep = LoadGraphics(row) ? STEP_APPEAR : STEP_DONE;
        break;
    case STEP_APPEAR:
        if (gWeatherPtr->addedSpriteCount >= GetPieceCount(row))
        {
            gWeatherPtr->weatherGfxLoaded = TRUE;
            gWeatherPtr->initStep = STEP_DONE;
        }
        else if (++gWeatherPtr->addedTimer >= PIECE_CREATE_DELAY)
        {
            gWeatherPtr->addedTimer = 0;
            CreatePiece(row, FALSE);
        }
        break;
    }
}

static bool32 PiecesFinish(void)
{
    if (gWeatherPtr->finishStep == 0)
    {
        gWeatherPtr->addedTimer = 0;
        gWeatherPtr->finishStep++;
    }

    if (gWeatherPtr->addedSpriteCount)
    {
        if (++gWeatherPtr->addedTimer >= PIECE_DESTROY_DELAY)
        {
            gWeatherPtr->addedTimer = 0;
            DestroySprite(gWeatherPtr->sprites.s1.rainSprites[--gWeatherPtr->addedSpriteCount]);
        }
        return TRUE;
    }

    FreeGraphics();
    return FALSE;
}

#define tColumn data[0]

// Five columns of four cover the screen at any scroll. An object's Y wraps at 256, so the rows need no wrapping here
static void UpdateMistSprite(struct Sprite *sprite)
{
    s32 scrollX = (gSpriteCoordOffsetX + (gWeatherPtr->addedScrollX >> 8)) & 0xFF;

    sprite->y2 = (u8)(gSpriteCoordOffsetY + (gWeatherPtr->addedScrollY >> 8));
    sprite->x = scrollX + 32 + sprite->tColumn * 64;
    if (sprite->x >= DISPLAY_WIDTH + 32)
    {
        sprite->x = (DISPLAY_WIDTH * 2 + scrollX - (4 - sprite->tColumn) * 64) & 0x1FF;
    }
}

static void CreateMist(void)
{
    if (gWeatherPtr->addedSpriteCount)
    {
        return;
    }

    for (u32 i = 0; i < NUM_FOG_HORIZONTAL_SPRITES; i++)
    {
        u32 spriteId = CreateSpriteAtEndUnchecked(&sMistTemplate, 0, (i / 5) * 64 + 32, 0xFF);
        if (spriteId == MAX_SPRITES)
        {
            break;
        }

        gSprites[spriteId].tColumn = i % 5;
        gSprites[spriteId].oam.paletteNum = gWeatherPtr->addedPaletteNum;
        UpdateMistSprite(&gSprites[spriteId]);
        gWeatherPtr->sprites.s2.fogHSprites[gWeatherPtr->addedSpriteCount++] = &gSprites[spriteId];
    }
}

#undef tColumn

static u32 GetMistStrength(const struct ADMG_AddedWeather *row)
{
    return min(row->strength, 16);
}

// How much of the map stays. Strength 12 gives 8, as in the game's fog
static u32 GetMistMapShare(const struct ADMG_AddedWeather *row)
{
    return 16 - GetMistStrength(row) * 2 / 3;
}

static void ScrollMist(const struct ADMG_AddedWeather *row)
{
    gWeatherPtr->addedScrollX += row->speedX;
    gWeatherPtr->addedScrollY += row->speedY;
}

static bool32 LoadMist(const struct ADMG_AddedWeather *row)
{
    if (!LoadGraphics(row))
        return FALSE;

    CreateMist();
    // Shadows use the same blending as the mist. Black ones would be too dark in a strong mist
    UpdateShadowColor(GetMistStrength(row) >= 8 ? RGB_GRAY : RGB_BLACK);
    return TRUE;
}

static void MistMain(const struct ADMG_AddedWeather *row)
{
    ScrollMist(row);
    switch (gWeatherPtr->initStep)
    {
    case STEP_LOAD:
        if (LoadMist(row))
        {
            Weather_SetTargetBlendCoeffs(GetMistStrength(row), GetMistMapShare(row), MIST_BLEND_DELAY);
            gWeatherPtr->initStep = STEP_APPEAR;
        }
        else
        {
            Weather_SetBlendCoeffs(8, BASE_SHADOW_INTENSITY);
            gWeatherPtr->initStep = STEP_DONE;
        }
        break;
    case STEP_APPEAR:
        if (Weather_UpdateBlend())
        {
            gWeatherPtr->weatherGfxLoaded = TRUE;
            gWeatherPtr->initStep = STEP_DONE;
        }
        break;
    }
}

static bool32 MistFinish(const struct ADMG_AddedWeather *row)
{
    ScrollMist(row);
    switch (gWeatherPtr->finishStep)
    {
    case 0:
        Weather_SetTargetBlendCoeffs(0, 16, MIST_BLEND_DELAY);
        gWeatherPtr->finishStep++;
        return TRUE;
    case 1:
        if (Weather_UpdateBlend())
        {
            gWeatherPtr->finishStep++;
        }
        return TRUE;
    }

    while (gWeatherPtr->addedSpriteCount)
    {
        DestroySprite(gWeatherPtr->sprites.s2.fogHSprites[--gWeatherPtr->addedSpriteCount]);
    }
    FreeGraphics();
    UpdateShadowColor(RGB_BLACK);
    return FALSE;
}

// These read addedWeather, which SetWeatherToInit sets. currWeather is still the last weather when a change calls InitVars
void AddedWeather_InitVars(void)
{
    const struct ADMG_AddedWeather *row = ADMG_GetAddedWeather(gWeatherPtr->addedWeather);

    gWeatherPtr->initStep = STEP_LOAD;
    gWeatherPtr->weatherGfxLoaded = FALSE;
    gWeatherPtr->targetColorMapIndex = row->darkens ? DARK_COLOR_MAP : 0;
    gWeatherPtr->colorMapStepDelay = 20;
    gWeatherPtr->addedTimer = 0;
    gWeatherPtr->noShadows = FALSE;
    if (row->kind != ADMG_WEATHER_MIST)
    {
        Weather_SetBlendCoeffs(8, BASE_SHADOW_INTENSITY);
    }
    else if (!gWeatherPtr->addedSpriteCount)
    {
        Weather_SetBlendCoeffs(0, 16);
    }
}

void AddedWeather_InitAll(void)
{
    const struct ADMG_AddedWeather *row = ADMG_GetAddedWeather(gWeatherPtr->addedWeather);

    AddedWeather_InitVars();
    if (row->kind == ADMG_WEATHER_MIST)
    {
        if (LoadMist(row))
        {
            Weather_SetBlendCoeffs(GetMistStrength(row), GetMistMapShare(row));
        }
        else
        {
            Weather_SetBlendCoeffs(8, BASE_SHADOW_INTENSITY);
        }
    }
    else if (LoadGraphics(row))
    {
        while (gWeatherPtr->addedSpriteCount < GetPieceCount(row) && CreatePiece(row, TRUE));
    }

    gWeatherPtr->weatherGfxLoaded = TRUE;
    gWeatherPtr->initStep = STEP_DONE;
}

void AddedWeather_Main(void)
{
    const struct ADMG_AddedWeather *row = ADMG_GetAddedWeather(gWeatherPtr->addedWeather);

    if (row->kind == ADMG_WEATHER_MIST)
    {
        MistMain(row);
    }
    else
    {
        PiecesMain(row);
    }
}

bool8 AddedWeather_Finish(void)
{
    const struct ADMG_AddedWeather *row = ADMG_GetAddedWeather(gWeatherPtr->addedWeather);

    if (row->kind == ADMG_WEATHER_MIST)
        return MistFinish(row);

    return PiecesFinish();
}
