#ifndef GUARD_WEATHER_H
#define GUARD_WEATHER_H

#include "palette.h"
#include "sprite.h"
#include "constants/field_weather.h"
#include "constants/weather.h"

#define TAG_WEATHER_START 0x1200
enum {
    GFXTAG_CLOUD = TAG_WEATHER_START,
    GFXTAG_FOG_H,
    GFXTAG_ASH,
    GFXTAG_FOG_D,
    GFXTAG_SANDSTORM,
    GFXTAG_BUBBLE,
    GFXTAG_RAIN,
    GFXTAG_LEAVES,
    GFXTAG_LEAVES_ORANGE,
    GFXTAG_LEAVES_YELLOW,
    GFXTAG_ADDED_WEATHER,
};
enum {
    PALTAG_WEATHER = TAG_WEATHER_START,
    PALTAG_WEATHER_2
};
#define PALTAG_ADDED_WEATHER      GFXTAG_ADDED_WEATHER
// The time of day and dark weathers leave this one alone, so its colors stay bright at night
#define PALTAG_ADDED_WEATHER_GLOW (GFXTAG_ADDED_WEATHER | BLEND_IMMUNE_FLAG)

#define NUM_WEATHER_COLOR_MAPS 19

struct Weather
{
    union
    {
        struct
        {
            struct Sprite *rainSprites[MAX_RAIN_SPRITES];
            struct Sprite *snowflakeSprites[101];
            struct Sprite *cloudSprites[NUM_CLOUD_SPRITES];
        } s1;
        struct
        {
            struct Sprite *fogHSprites[NUM_FOG_HORIZONTAL_SPRITES];
            struct Sprite *ashSprites[NUM_ASH_SPRITES];
            struct Sprite *fogDSprites[NUM_FOG_DIAGONAL_SPRITES];
            struct Sprite *sandstormSprites1[NUM_SANDSTORM_SPRITES];
            struct Sprite *sandstormSprites2[NUM_SWIRL_SANDSTORM_SPRITES];
        } s2;
    } sprites;
    s8 colorMapIndex;
    s8 targetColorMapIndex;
    u8 colorMapStepDelay;
    u8 colorMapStepCounter;
    u16 fadeDestColor:15;
    u16 noShadows:1; // Certain weathers require blend coeffs that do not work nice with shadows
    u8 palProcessingState;
    u8 fadeScreenCounter;
    bool8 readyForInit;
    u8 taskId;
    u8 fadeInFirstFrame;
    u8 fadeInTimer;
    u16 initStep;
    u16 finishStep;
    u8 currWeather;
    u8 nextWeather;
    u8 weatherGfxLoaded;
    bool8 weatherChangeComplete;
    u8 weatherPicSpritePalIndex;
    u8 contrastColorMapSpritePalIndex;
    // Rain
    u16 rainSpriteVisibleCounter;
    u8 curRainSpriteIndex;
    u8 targetRainSpriteCount;
    u8 rainSpriteCount;
    u8 rainSpriteVisibleDelay;
    u8 isDownpour;
    u8 rainStrength;
    u8 cloudSpritesCreated;
    // Snow
    u16 snowflakeVisibleCounter;
    u16 snowflakeTimer;
    u8 snowflakeSpriteCount;
    u8 targetSnowflakeSpriteCount;
    // Thunderstorm
    u16 thunderTimer;        // general-purpose timer for state transitions
    u16 thunderSETimer;      // timer for thunder sound effect
    bool8 thunderAllowEnd;
    bool8 thunderLongBolt;   // true if this cycle will end in a long lightning bolt
    u8 thunderShortBolts;    // the number of short bolts this cycle
    bool8 thunderEnqueued;
    // Horizontal fog
    u16 fogHScrollPosX;
    u16 fogHScrollCounter;
    u16 fogHScrollOffset;
    u8 lightenedFogSpritePals[6];
    u8 lightenedFogSpritePalsCount;
    u8 fogHSpritesCreated;
    // Ash
    u16 ashBaseSpritesX;
    u16 ashUnused;
    u8 ashSpritesCreated;
    // Sandstorm
    u32 sandstormXOffset;
    u32 sandstormYOffset;
    u16 sandstormUnused;
    u16 sandstormBaseSpritesX;
    u16 sandstormPosY;
    u16 sandstormWaveIndex;
    u16 sandstormWaveCounter;
    u8 sandstormSpritesCreated;
    u8 sandstormSwirlSpritesCreated;
    // Diagonal fog
    u16 fogDBaseSpritesX;
    u16 fogDPosY;
    u16 fogDScrollXCounter;
    u16 fogDScrollYCounter;
    u16 fogDXOffset;
    u16 fogDYOffset;
    u8 fogDSpritesCreated;
    // Bubbles
    u16 bubblesDelayCounter;
    u16 bubblesDelayIndex;
    u16 bubblesCoordsIndex;
    u16 bubblesSpriteCount;
    u8 bubblesSpritesCreated;

    u16 currBlendEVA;
    u16 currBlendEVB;
    u16 targetBlendEVA;
    u16 targetBlendEVB;
    u8 blendUpdateCounter;
    u8 blendFrameCounter;
    u8 blendDelay;
    // Drought
    s16 droughtBrightnessStage;
    s16 droughtLastBrightnessStage;
    s16 droughtTimer;
    s16 droughtState;
    u8 loadDroughtPalsIndex;
    u8 loadDroughtPalsOffset;
    // Leaves
    u8 targetLeafSpriteCount;
    u8 leafVisibleCounter;
    u8 leafSpriteCount;
    // Weathers added by a row
    u8 addedWeather;
    u8 addedPaletteNum;
    u8 addedSpriteCount;
    u8 addedTimer;
    u16 addedScrollX; // In 1/256 pixels
    u16 addedScrollY;
};

enum ADMG_AddedWeatherKind
{
    ADMG_WEATHER_PIECES, // Small sprites that move over the screen, such as petals
    ADMG_WEATHER_MIST,   // One see-through picture, repeated over the screen
};

enum ADMG_WeatherPieceSize
{
    ADMG_WEATHER_PIECE_8x8,
    ADMG_WEATHER_PIECE_16x16,
    ADMG_WEATHER_PIECE_32x32,
    ADMG_WEATHER_PIECE_SIZES,
};

// A weather drawn from a row, with no code of its own
struct ADMG_AddedWeather
{
    const u8 *tiles;     // Uncompressed 4bpp tiles: a piece's frames one after another, or a mist's 64x64 picture
    const u16 *palette;  // 16 colors
    u8 kind;             // enum ADMG_AddedWeatherKind
    u8 countsAs;         // The game weather whose rules it follows in battles, evolutions and forms
    u8 pieceSize;        // enum ADMG_WeatherPieceSize
    u8 pieceCount;       // Pieces on the screen, up to MAX_RAIN_SPRITES
    u8 frameCount;       // Frames of a piece, up to 8
    u8 frameDelay;       // Game frames each one stays
    s16 speedX;          // In 1/256 pixels a frame, to the right
    s16 speedY;          // In 1/256 pixels a frame, downward
    u8 swayX;            // How many pixels a piece swings to each side, up to 32
    u8 swayY;            // The same up and down
    u8 swaySpeed;        // In 1/256 of a full swing a frame
    u8 strength;         // How thick a mist is, 1 to 16; the game's fog is 12
    bool8 darkens;       // Darkens the map as rain does
    bool8 glows;         // Keeps its colors at night and when the weather darkens
};

// field_weather.c
extern struct Weather gWeather;
extern struct Weather *const gWeatherPtr;
extern const u16 gFogPalette[];
u32 ADMG_GetLiveWeather(u32 weather);

// admg_weather.c
extern const struct ADMG_AddedWeather gADMG_AddedWeathers[];
#if TESTING
extern const struct ADMG_AddedWeather *gTestAddedWeathers;
extern u32 gTestAddedWeathersCount;
#endif
const struct ADMG_AddedWeather *ADMG_GetAddedWeather(u32 weather);
u32 ADMG_GetWeatherRules(u32 weather);
void AddedWeather_InitVars(void);
void AddedWeather_Main(void);
void AddedWeather_InitAll(void);
bool8 AddedWeather_Finish(void);

// field_weather_effect.c
extern const u8 gWeatherFogHorizontalTiles[];

void StartWeather(void);
void SetNextWeather(u8 weather);
void SetCurrentAndNextWeather(u8 weather);
void SetCurrentAndNextWeatherNoDelay(u8 weather);
void ApplyWeatherColorMapIfIdle(s8 colorMapIndex);
void ApplyWeatherColorMapIfIdle_Gradual(u8 colorMapIndex, u8 targetColorMapIndex, u8 colorMapStepDelay);
void FadeScreen(u8 mode, s8 delay);
void FadeSelectedPals(u8 mode, s8 delay, u32 selectedPalettes);
void FadeScreenHardware(u32 mode, s32 delay);
bool8 IsWeatherNotFadingIn(void);
void UpdateSpritePaletteWithWeather(u8 spritePaletteIndex, bool8 allowFog);
void ApplyWeatherColorMapToPals(u8 startPalIndex, u8 numPalettes);
void LoadCustomWeatherSpritePalette(const u16 *palette);
void ResetDroughtWeatherPaletteLoading(void);
bool8 LoadDroughtWeatherPalettes(void);
void DroughtStateInit(void);
void DroughtStateRun(void);
void Weather_SetBlendCoeffs(u8 eva, u8 evb);
void Weather_SetTargetBlendCoeffs(u8 eva, u8 evb, int delay);
bool8 Weather_UpdateBlend(void);
u8 GetCurrentWeather(void);
void SetRainStrengthFromSoundEffect(u16 soundEffect);
void PlayRainStoppingSoundEffect(void);
u8 IsWeatherChangeComplete(void);
void SetWeatherScreenFadeOut(void);
void ClearFinishedWeather(void);
void SetWeatherPalStateIdle(void);
const u8 *SetPaletteColorMapType(u8 paletteIndex, enum ColorMapType colorMapType);
void PreservePaletteInWeather(u8 preservedPalIndex);
void ResetPaletteColorMapType(u8 paletteIndex);
void ResetPreservedPalettesInWeather(void);
bool32 IsWeatherAlphaBlend(void);

// Field weather requests and providers for map weather, dynamic pools and aliases
enum ADMG_WeatherRequestResult
{
    ADMG_WEATHER_REQUEST_STARTED,
    ADMG_WEATHER_REQUEST_INVALID,
    ADMG_WEATHER_REQUEST_FIELD_NOT_IDLE,
};
#define ADMG_WEATHER_REQUEST_PERSIST 1
#define ADMG_WEATHER_CYCLE_LENGTH 4 // Steps in the Route 119/123 cycles, tracked by weatherCycleStage
u32 ADMG_IsFieldWeatherRunning(void);
u32 ADMG_GetMapWeather(u32 mapId, u32 headerWeather);
const u8 *ADMG_GetRegisteredDynamicWeatherPool(u32 mapSec, u32 mapId, u32 *count);
u32 ADMG_TranslateRegisteredWeather(u32 weather, u32 day, u32 hash);
u32 ADMG_TranslateWeather(u32 weather);
u32 ADMG_RequestFieldWeather(u32 weather, u32 flags);

// field_weather_effect.c
void Clouds_InitVars(void);
void Clouds_Main(void);
void Clouds_InitAll(void);
bool8 Clouds_Finish(void);
void Sunny_InitVars(void);
void Sunny_Main(void);
void Sunny_InitAll(void);
bool8 Sunny_Finish(void);
void Rain_InitVars(void);
void Rain_Main(void);
void Rain_InitAll(void);
bool8 Rain_Finish(void);
void Snow_InitVars(void);
void Snow_Main(void);
void Snow_InitAll(void);
bool8 Snow_Finish(void);
void Thunderstorm_InitVars(void);
void Thunderstorm_Main(void);
void Thunderstorm_InitAll(void);
bool8 Thunderstorm_Finish(void);
void FogHorizontal_InitVars(void);
u8 UpdateShadowColor(u16 color);
void FogHorizontal_Main(void);
void FogHorizontal_InitAll(void);
bool8 FogHorizontal_Finish(void);
void Ash_InitVars(void);
void Ash_Main(void);
void Ash_InitAll(void);
bool8 Ash_Finish(void);
void Sandstorm_InitVars(void);
void Sandstorm_Main(void);
void Sandstorm_InitAll(void);
bool8 Sandstorm_Finish(void);
void FogDiagonal_InitVars(void);
void FogDiagonal_Main(void);
void FogDiagonal_InitAll(void);
bool8 FogDiagonal_Finish(void);
void Shade_InitVars(void);
void Shade_Main(void);
void Shade_InitAll(void);
bool8 Shade_Finish(void);
void Drought_InitVars(void);
void Drought_Main(void);
void Drought_InitAll(void);
bool8 Drought_Finish(void);
void Downpour_InitVars(void);
void Downpour_InitAll(void);
void Bubbles_InitVars(void);
void Bubbles_Main(void);
void Bubbles_InitAll(void);
bool8 Bubbles_Finish(void);
void Leaves_InitVars(void);
void Leaves_Main(void);
void Leaves_InitAll(void);
bool8 Leaves_Finish(void);

u8 GetSavedWeather(void);
void SetSavedWeather(enum OverworldWeather weather);
void SetSavedWeatherFromCurrMapHeader(void);
void SetWeather(enum OverworldWeather weather);
void DoCurrentWeather(void);
void UpdateWeatherPerDay(u32 increment);
void ResumePausedWeather(void);

#endif // GUARD_WEATHER_H
