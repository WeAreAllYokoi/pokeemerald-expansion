#include "global.h"
#include "admg_registry.h"
#include "battle_main.h"
#include "event_data.h"
#include "field_weather.h"
#include "overworld.h"
#include "palette.h"
#include "sprite.h"
#include "task.h"
#include "constants/rgb.h"
#include "constants/weather.h"
#include "test/test.h"

#define TEST_PIECES     FIRST_ADDED_WEATHER
#define TEST_MIST       (FIRST_ADDED_WEATHER + 1)
#define TEST_NO_PICTURE (FIRST_ADDED_WEATHER + 2)
#define TEST_CHAIN      (FIRST_ADDED_WEATHER + 3)
#define TEST_BAD_ROW    (FIRST_ADDED_WEATHER + 4)
#define TEST_SLOW       (FIRST_ADDED_WEATHER + 5)
#define TEST_SIDEWAYS   (FIRST_ADDED_WEATHER + 6)
#define TEST_GLOW_DARK  (FIRST_ADDED_WEATHER + 7)
#define TEST_NO_ROW     (FIRST_ADDED_WEATHER + 8)

static const u8 ALIGNED(4) sTestTiles[8 * 32 * 32 / 2] = {0x11};
static const u16 ALIGNED(4) sTestPalette[16] = {0, RGB_WHITE};

static const struct ADMG_AddedWeather sTestWeathers[] =
{
    [TEST_PIECES - FIRST_ADDED_WEATHER] =
    {
        .tiles = sTestTiles,
        .palette = sTestPalette,
        .kind = ADMG_WEATHER_PIECES,
        .countsAs = WEATHER_RAIN,
        .pieceSize = ADMG_WEATHER_PIECE_16x16,
        .pieceCount = 10,
        .frameCount = 4,
        .frameDelay = 8,
        .speedX = -64,
        .speedY = 160,
        .swayX = 8,
        .swaySpeed = 2,
        .darkens = TRUE,
    },
    [TEST_MIST - FIRST_ADDED_WEATHER] =
    {
        .tiles = sTestTiles,
        .palette = sTestPalette,
        .kind = ADMG_WEATHER_MIST,
        .countsAs = WEATHER_FOG_HORIZONTAL,
        .speedX = 48,
        .strength = 16,
    },
    [TEST_NO_PICTURE - FIRST_ADDED_WEATHER] = {.palette = sTestPalette, .countsAs = WEATHER_RAIN},
    [TEST_CHAIN - FIRST_ADDED_WEATHER] =
    {
        .tiles = sTestTiles,
        .palette = sTestPalette,
        .countsAs = TEST_PIECES,
        .pieceCount = 3,
        .speedY = -200,
        .glows = TRUE,
    },
    // Every number past its limit
    [TEST_BAD_ROW - FIRST_ADDED_WEATHER] =
    {
        .tiles = sTestTiles,
        .palette = sTestPalette,
        .countsAs = WEATHER_DYNAMIC,
        .pieceSize = 200,
        .pieceCount = 255,
        .frameCount = 255,
        .speedX = 32000,
        .speedY = -32000,
        .swayX = 255,
        .swayY = 255,
        .swaySpeed = 255,
    },
    [TEST_SLOW - FIRST_ADDED_WEATHER] = {.tiles = sTestTiles, .palette = sTestPalette, .pieceCount = 24, .speedY = -20},
    [TEST_SIDEWAYS - FIRST_ADDED_WEATHER] = {.tiles = sTestTiles, .palette = sTestPalette, .pieceCount = 24, .speedX = 400, .speedY = 20},
    [TEST_GLOW_DARK - FIRST_ADDED_WEATHER] = {.tiles = sTestTiles, .palette = sTestPalette, .pieceCount = 3, .glows = TRUE, .darkens = TRUE},
};

// Tasks, sprites and rows left over would reach the next test
static void StopWeather(void)
{
    ResetTasks();
    ResetSpriteData();
    FreeAllSpritePalettes();
    ResetPaletteFade();
    gSpriteCoordOffsetX = 0;
    gSpriteCoordOffsetY = 0;
    gWeather.currWeather = WEATHER_NONE;
    gWeather.nextWeather = WEATHER_NONE;
    gTestAddedWeathers = NULL;
    gTestAddedWeathersCount = 0;
}

static void PrepareWeather(void)
{
    StopWeather();
    gTestAddedWeathers = sTestWeathers;
    gTestAddedWeathersCount = ARRAY_COUNT(sTestWeathers);
    StartWeather();
}

static void StartWithWeather(u32 weather)
{
    PrepareWeather();
    SetCurrentAndNextWeatherNoDelay(weather);
    RunTasks();
}

static void RunFrames(u32 frames)
{
    for (u32 i = 0; i < frames; i++)
    {
        RunTasks();
        AnimateSprites();
    }
}

static u32 CountSprites(void)
{
    u32 count = 0;

    for (u32 i = 0; i < MAX_SPRITES; i++)
    {
        if (gSprites[i].inUse)
        {
            count++;
        }
    }

    return count;
}

static bool32 HasAddedGraphics(void)
{
    return GetSpriteTileStartByTag(GFXTAG_ADDED_WEATHER) != 0xFFFF
        || IndexOfSpritePaletteTag(PALTAG_ADDED_WEATHER) != 0xFF
        || IndexOfSpritePaletteTag(PALTAG_ADDED_WEATHER_GLOW) != 0xFF;
}

TEST("Added weather: a number without a usable row draws no weather")
{
    u32 weather = 0;
    PARAMETRIZE { weather = TEST_NO_PICTURE; }
    PARAMETRIZE { weather = TEST_NO_ROW; }
    PARAMETRIZE { weather = LAST_ADDED_WEATHER; }
    PARAMETRIZE { weather = WEATHER_COUNT; }
    PARAMETRIZE { weather = WEATHER_DYNAMIC; }

    StartWithWeather(weather);
    EXPECT_EQ(gWeather.currWeather, WEATHER_NONE);
    EXPECT_EQ(CountSprites(), 0);

    StopWeather();
}

TEST("Added weather: every number up to 255 is drawn or falls back to no weather")
{
    StartWithWeather(WEATHER_NONE);
    for (u32 weather = 0; weather <= 0xFF; weather++)
    {
        u32 live = ADMG_GetLiveWeather(weather);
        EXPECT(live == weather || live == WEATHER_NONE);
        EXPECT(ADMG_GetWeatherRules(live) < WEATHER_COUNT);
        EXPECT(GetWeatherName(weather) != NULL);
    }
    EXPECT_EQ(ADMG_GetLiveWeather(256), WEATHER_NONE);

    StopWeather();
}

TEST("Added weather: follows the rules of the weather it counts as")
{
    StartWithWeather(TEST_PIECES);
    EXPECT_EQ(gWeather.currWeather, TEST_PIECES);
    EXPECT_EQ(GetCurrentWeather(), WEATHER_RAIN);
    EXPECT(!IsWeatherAlphaBlend());

    StartWithWeather(TEST_MIST);
    EXPECT_EQ(GetCurrentWeather(), WEATHER_FOG_HORIZONTAL);
    EXPECT(IsWeatherAlphaBlend());

    // One added weather can't stand for another, and WEATHER_DYNAMIC has no rules
    StartWithWeather(TEST_CHAIN);
    EXPECT_EQ(GetCurrentWeather(), WEATHER_NONE);
    StartWithWeather(TEST_BAD_ROW);
    EXPECT_EQ(GetCurrentWeather(), WEATHER_NONE);

    StopWeather();
}

TEST("Added weather: a map that starts with it has all its sprites at once")
{
    StartWithWeather(TEST_PIECES);
    EXPECT_EQ(CountSprites(), 10);
    EXPECT_EQ(gWeather.targetColorMapIndex, 3);
    StartWithWeather(TEST_MIST);
    EXPECT_EQ(CountSprites(), NUM_FOG_HORIZONTAL_SPRITES);
    EXPECT_EQ(gWeather.currBlendEVA, 16);

    StopWeather();
}

TEST("Added weather: numbers past a row's limits are held to them")
{
    StartWithWeather(TEST_BAD_ROW);
    EXPECT_EQ(CountSprites(), MAX_RAIN_SPRITES);
    // The limits are the screen's, wherever the map has scrolled to
    gSpriteCoordOffsetX = 40;
    gSpriteCoordOffsetY = -300;
    RunFrames(600);
    for (u32 i = 0; i < gWeather.addedSpriteCount; i++)
    {
        struct Sprite *sprite = gWeather.sprites.s1.rainSprites[i];
        s32 x = sprite->x + sprite->centerToCornerVecX + gSpriteCoordOffsetX;
        s32 y = sprite->y + sprite->centerToCornerVecY + gSpriteCoordOffsetY;
        EXPECT(x >= -64 && x <= DISPLAY_WIDTH + 32);
        EXPECT(y >= -64 && y <= DISPLAY_HEIGHT + 32);
        // Its own speed, which would turn round past 16 bits
        EXPECT_GT(sprite->data[2], 0);
        EXPECT_LT(sprite->data[3], 0);
    }

    StopWeather();
}

TEST("Added weather: changes to and from every weather, and leaves nothing behind")
{
    u32 added = 0;
    u32 other = 0;
    for (u32 i = 0; i <= WEATHER_LEAVES; i++)
    {
        if (i > WEATHER_UNDERWATER_BUBBLES && i != WEATHER_LEAVES)
        {
            continue;
        }
        PARAMETRIZE { added = TEST_PIECES; other = i; }
        PARAMETRIZE { added = TEST_MIST; other = i; }
    }
    PARAMETRIZE { added = TEST_PIECES; other = TEST_MIST; }
    PARAMETRIZE { added = TEST_PIECES; other = TEST_CHAIN; }
    PARAMETRIZE { added = TEST_CHAIN; other = TEST_MIST; }

    StartWithWeather(other);
    SetNextWeather(added);
    RunFrames(1500);
    EXPECT_EQ(gWeather.currWeather, added);
    EXPECT_EQ(gWeather.palProcessingState, WEATHER_PAL_STATE_IDLE);
    EXPECT_EQ(CountSprites(), gWeather.addedSpriteCount);
    EXPECT_NE(gWeather.addedSpriteCount, 0);

    SetNextWeather(other);
    RunFrames(1500);
    EXPECT_EQ(gWeather.currWeather, other);
    SetNextWeather(WEATHER_SUNNY);
    RunFrames(1500);
    EXPECT_EQ(gWeather.currWeather, WEATHER_SUNNY);
    EXPECT_EQ(CountSprites(), 0);
    EXPECT(!HasAddedGraphics());

    StopWeather();
}

TEST("Added weather: slow and sideways pieces don't bunch at the top or bottom after a change")
{
    u32 weather, upper = 0, lower = 0;

    PARAMETRIZE { weather = TEST_SLOW; }
    PARAMETRIZE { weather = TEST_SIDEWAYS; }

    StartWithWeather(WEATHER_NONE);
    SetNextWeather(weather);
    RunFrames(420);

    for (u32 i = 0; i < MAX_SPRITES; i++)
    {
        if (!gSprites[i].inUse)
        {
            continue;
        }
        if (gSprites[i].y + gSpriteCoordOffsetY < DISPLAY_HEIGHT / 2)
        {
            upper++;
        }
        else
        {
            lower++;
        }
    }
    EXPECT_EQ(upper + lower, 24);
    EXPECT_GE(upper, 3);
    EXPECT_GE(lower, 3);
    StopWeather();
}

TEST("Added weather: turning back halfway through a change keeps it whole")
{
    u32 weather = 0;
    u32 sprites = 0;
    PARAMETRIZE { weather = TEST_PIECES; sprites = 10; }
    PARAMETRIZE { weather = TEST_MIST; sprites = NUM_FOG_HORIZONTAL_SPRITES; }

    StartWithWeather(weather);
    SetNextWeather(TEST_CHAIN);
    RunFrames(20);
    SetNextWeather(weather);
    RunFrames(600);
    EXPECT_EQ(gWeather.currWeather, weather);
    EXPECT_EQ(CountSprites(), sprites);
    EXPECT(HasAddedGraphics());

    StopWeather();
}

TEST("Added weather: is gone within the 120 frames Defog waits")
{
    u32 weather = 0;
    PARAMETRIZE { weather = TEST_MIST; }
    PARAMETRIZE { weather = TEST_BAD_ROW; }

    StartWithWeather(weather);
    SetNextWeather(WEATHER_NONE);
    RunFrames(120);
    EXPECT_EQ(gWeather.currWeather, WEATHER_NONE);
    EXPECT_EQ(CountSprites(), 0);
    EXPECT(!HasAddedGraphics());

    StopWeather();
}

// The free ones are the lowest. Slot 15 is also what a missing palette's 0xFF becomes in a sprite
static void FillPalettes(u32 free)
{
    for (u32 tag = 0x5000; AllocSpritePalette(tag) != 0xFF; tag++);
    for (u32 i = 0; i < free; i++)
    {
        FreeSpritePaletteByTag(0x5000 + i);
    }
}

TEST("Weather: added ones and leaves start and end without a free sprite, or without a free palette")
{
    u32 weather = 0;
    bool32 noSprite = FALSE;
    for (u32 i = 0; i < 2; i++)
    {
        PARAMETRIZE { weather = TEST_PIECES; noSprite = i; }
        PARAMETRIZE { weather = TEST_MIST; noSprite = i; }
        PARAMETRIZE { weather = WEATHER_LEAVES; noSprite = i; }
    }

    PrepareWeather();
    if (noSprite)
    {
        for (u32 i = 0; i < MAX_SPRITES; i++)
        {
            CreateSprite(&gDummySpriteTemplate, 0, 0, 0);
        }
    }
    else
    {
        FillPalettes(0);
    }
    u32 others = CountSprites();
    EXPECT_EQ(others, noSprite ? MAX_SPRITES : 0);

    // First as the map's own weather, then after a change
    SetCurrentAndNextWeatherNoDelay(weather);
    for (u32 i = 0; i < 2; i++)
    {
        RunFrames(600);
        EXPECT_EQ(gWeather.currWeather, weather);
        EXPECT_EQ(gWeather.addedSpriteCount, 0);
        EXPECT_EQ(gWeather.leafSpriteCount, 0);
        EXPECT_EQ(CountSprites(), others);
        SetNextWeather(WEATHER_SUNNY);
        RunFrames(600);
        EXPECT_EQ(gWeather.currWeather, WEATHER_SUNNY);
        EXPECT(!HasAddedGraphics());
        SetNextWeather(weather);
    }

    StopWeather();
}

TEST("Weather: leaves use the colors that have a palette")
{
    PrepareWeather();
    FillPalettes(1);
    SetCurrentAndNextWeatherNoDelay(WEATHER_LEAVES);
    RunFrames(600);
    u32 index = IndexOfSpritePaletteTag(GFXTAG_LEAVES);
    EXPECT_LT(index, 15);
    EXPECT_EQ(IndexOfSpritePaletteTag(GFXTAG_LEAVES_ORANGE), 0xFF);
    EXPECT_EQ(gWeather.leafSpriteCount, 12);
    for (u32 i = 0; i < gWeather.leafSpriteCount; i++)
    {
        u32 paletteNum = gWeather.sprites.s1.rainSprites[i]->oam.paletteNum;
        EXPECT_EQ(paletteNum, index);
    }

    StopWeather();
}

TEST("Added weather: Defog brings back the light that a dark one took")
{
    StartWithWeather(TEST_PIECES);
    RunFrames(100);
    ApplyWeatherColorMapIfIdle(3);
    EXPECT_EQ(gWeather.colorMapIndex, 3);

    // As Defog does
    SetWeatherScreenFadeOut();
    SetNextWeather(WEATHER_NONE);
    RunFrames(120);
    ClearFinishedWeather();
    RunFrames(100);
    EXPECT_EQ(gWeather.currWeather, WEATHER_NONE);
    EXPECT_EQ(gWeather.colorMapIndex, 0);
    EXPECT_EQ(gWeather.palProcessingState, WEATHER_PAL_STATE_IDLE);

    StopWeather();
}

TEST("Added weather: a glowing one that darkens has its exact colors after the screen fades in")
{
    const struct Tileset tileset = {0};
    const struct MapLayout layout = {.primaryTileset = &tileset, .secondaryTileset = &tileset};
    const struct MapLayout *lastLayout = gMapHeader.mapLayout;
    u32 lastType = gMapHeader.mapType;
    u32 color = 0;
    PARAMETRIZE { color = FADE_FROM_BLACK; }
    PARAMETRIZE { color = FADE_FROM_WHITE; }

    gMapHeader.mapLayout = &layout;
    gMapHeader.mapType = MAP_TYPE_ROUTE;
    StartWithWeather(TEST_GLOW_DARK);
    FadeScreen(color, 0);
    RunFrames(60);
    u32 state = gWeather.palProcessingState;
    u32 index = IndexOfSpritePaletteTag(PALTAG_ADDED_WEATHER_GLOW);
    u32 white = gPlttBufferFaded[OBJ_PLTT_ID(index) + 1];
    u32 black = gPlttBufferFaded[OBJ_PLTT_ID(index) + 2];
    gMapHeader.mapLayout = lastLayout;
    gMapHeader.mapType = lastType;

    EXPECT_EQ(state, WEATHER_PAL_STATE_IDLE);
    EXPECT_NE(index, 0xFF);
    EXPECT_EQ(white, sTestPalette[1]);
    EXPECT_EQ(black, sTestPalette[2]);

    StopWeather();
}

TEST("Added weather: a glowing one keeps its colors when the map darkens")
{
    StartWithWeather(TEST_CHAIN);
    u32 index = IndexOfSpritePaletteTag(PALTAG_ADDED_WEATHER_GLOW);
    EXPECT_NE(index, 0xFF);
    ApplyWeatherColorMapIfIdle(3);
    EXPECT_EQ(gPlttBufferFaded[OBJ_PLTT_ID(index) + 1], sTestPalette[1]);

    StopWeather();
}

TEST("Added weather: a save keeps its number, and one without its mod has no weather")
{
    gTestAddedWeathers = sTestWeathers;
    gTestAddedWeathersCount = ARRAY_COUNT(sTestWeathers);
    SetSavedWeather(TEST_PIECES);
    EXPECT_EQ(GetSavedWeather(), TEST_PIECES);
    gTestAddedWeathersCount = 0;
    EXPECT_EQ(ADMG_GetLiveWeather(GetSavedWeather()), WEATHER_NONE);

    StopWeather();
}

TEST("Weather: leaves fall after a change to them, and are removed afterwards")
{
    StartWithWeather(WEATHER_SUNNY);
    SetNextWeather(WEATHER_LEAVES);
    RunFrames(600);
    EXPECT_EQ(gWeather.currWeather, WEATHER_LEAVES);
    EXPECT_EQ(CountSprites(), 12);
    EXPECT_NE(GetSpriteTileStartByTag(GFXTAG_LEAVES), 0xFFFF);
    EXPECT_NE(IndexOfSpritePaletteTag(GFXTAG_LEAVES_ORANGE), 0xFF);

    SetNextWeather(WEATHER_SUNNY);
    RunFrames(600);
    EXPECT_EQ(gWeather.currWeather, WEATHER_SUNNY);
    EXPECT_EQ(CountSprites(), 0);
    EXPECT_EQ(GetSpriteTileStartByTag(GFXTAG_LEAVES), 0xFFFF);
    EXPECT_EQ(IndexOfSpritePaletteTag(GFXTAG_LEAVES), 0xFF);

    StopWeather();
}
