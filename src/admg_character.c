#include "global.h"
#include "admg_character.h"
#include "event_object_movement.h"
#include "field_effect_helpers.h"
#include "field_weather.h"
#include "palette.h"
#include "constants/event_objects.h"
#include "constants/rgb.h"

extern const u16 gObjectEventPic_SurfBlob[];
extern const struct ObjectEventGraphicsInfo *const gObjectEventGraphicsInfoPointers[];

// Which frame of a character's sprites each image is, where the game doesn't use them in order
static const u8 sSurfingFrames[] = {0, 1, 2, 0, 0, 1, 1, 2, 2, 0, 1, 2};
static const u8 sUnderwaterFrames[] = {0, 1, 2, 0, 0, 1, 1, 2, 2};
static const u8 sWateringFrames[] = {0, 2, 4, 1, 1, 3, 3, 5, 5};

static const struct
{
    u16 graphicsIds[GENDER_COUNT];
    u16 tiles; // in CharacterSprites
    u16 size;
    const u8 *frames;
    u8 frameCount;
} sGraphics[CHARACTER_GFX_COUNT] =
{
#define SPRITES(name) offsetof(struct CharacterSprites, name), sizeof(((struct CharacterSprites *)NULL)->name[0])
    [CHARACTER_GFX_NORMAL]     = {{OBJ_EVENT_GFX_BRENDAN_NORMAL,     OBJ_EVENT_GFX_MAY_NORMAL},     SPRITES(walk)},
    [CHARACTER_GFX_MACH_BIKE]  = {{OBJ_EVENT_GFX_BRENDAN_MACH_BIKE,  OBJ_EVENT_GFX_MAY_MACH_BIKE},  SPRITES(bike)},
    [CHARACTER_GFX_ACRO_BIKE]  = {{OBJ_EVENT_GFX_BRENDAN_ACRO_BIKE,  OBJ_EVENT_GFX_MAY_ACRO_BIKE},  SPRITES(bike)},
    [CHARACTER_GFX_SURFING]    = {{OBJ_EVENT_GFX_BRENDAN_SURFING,    OBJ_EVENT_GFX_MAY_SURFING},    SPRITES(surf), sSurfingFrames, ARRAY_COUNT(sSurfingFrames)},
    [CHARACTER_GFX_UNDERWATER] = {{OBJ_EVENT_GFX_BRENDAN_UNDERWATER, OBJ_EVENT_GFX_MAY_UNDERWATER}, SPRITES(dive), sUnderwaterFrames, ARRAY_COUNT(sUnderwaterFrames)},
    [CHARACTER_GFX_FIELD_MOVE] = {{OBJ_EVENT_GFX_BRENDAN_FIELD_MOVE, OBJ_EVENT_GFX_MAY_FIELD_MOVE}, SPRITES(fieldMove)},
    [CHARACTER_GFX_FISHING]    = {{OBJ_EVENT_GFX_BRENDAN_FISHING,    OBJ_EVENT_GFX_MAY_FISHING},    SPRITES(fishing)},
    [CHARACTER_GFX_WATERING]   = {{OBJ_EVENT_GFX_BRENDAN_WATERING,   OBJ_EVENT_GFX_MAY_WATERING},   SPRITES(watering), sWateringFrames, ARRAY_COUNT(sWateringFrames)},
    [CHARACTER_GFX_DECORATING] = {{OBJ_EVENT_GFX_BRENDAN_DECORATING, OBJ_EVENT_GFX_MAY_DECORATING}, offsetof(struct CharacterSprites, walk[2]), sizeof(((struct CharacterSprites *)NULL)->walk[2])},
#undef SPRITES
};

static NATIVE_DATA struct CharacterGraphics sPlayerGraphics = {0};

// The surfing pose was drawn for FireRed's surf Pokémon. The light patch on its back has the color around it here, because
// it would show from under the rider.
const u16 gCharacterSurfBlobPalette[16] =
{
    [6] = RGB(7, 7, 15),
    [7] = RGB(7, 7, 15),
    [9] = RGB(29, 29, 31),
    [10] = RGB(22, 22, 26),
};

static const struct SpriteFrameImage sSurfBlobImages[] =
{
    {.data = gObjectEventPic_SurfBlob, .size = 32 * 32 / 2, .relativeFrames = TRUE},
};

static const union AnimCmd sSurfBlobAnim_South[] =
{
    ANIMCMD_FRAME(0, 16),
    ANIMCMD_FRAME(1, 16),
    ANIMCMD_JUMP(0),
};

static const union AnimCmd sSurfBlobAnim_North[] =
{
    ANIMCMD_FRAME(2, 16),
    ANIMCMD_FRAME(3, 16),
    ANIMCMD_JUMP(0),
};

static const union AnimCmd sSurfBlobAnim_West[] =
{
    ANIMCMD_FRAME(4, 16),
    ANIMCMD_FRAME(5, 16),
    ANIMCMD_JUMP(0),
};

static const union AnimCmd sSurfBlobAnim_East[] =
{
    ANIMCMD_FRAME(4, 16, .hFlip = TRUE),
    ANIMCMD_FRAME(5, 16, .hFlip = TRUE),
    ANIMCMD_JUMP(0),
};

static const union AnimCmd *const sSurfBlobAnims[] =
{
    sSurfBlobAnim_South,
    sSurfBlobAnim_North,
    sSurfBlobAnim_West,
    sSurfBlobAnim_East,
};

const struct SpriteTemplate gCharacterSurfBlobTemplate =
{
    .tileTag = TAG_NONE,
    .paletteTag = TAG_NONE,
    .oam = &gObjectEventBaseOam_32x32,
    .anims = sSurfBlobAnims,
    .images = sSurfBlobImages,
    .callback = UpdateSurfBlobFieldEffect,
};

static void InitGraphicsInfo(struct CharacterGraphics *graphics, u32 id, u32 gender, u32 paletteTag)
{
    const u8 *tiles = (const u8 *)&graphics->sprites + sGraphics[id].tiles;
    struct SpriteFrameImage *images = graphics->images[id];
    u32 i, size = sGraphics[id].size;

    if (sGraphics[id].frames == NULL)
        images[0] = (struct SpriteFrameImage){.data = tiles, .size = size, .relativeFrames = TRUE};
    for (i = 0; i < sGraphics[id].frameCount; i++)
        images[i] = (struct SpriteFrameImage){.data = &tiles[sGraphics[id].frames[i] * size], .size = size};

    graphics->info[id] = *gObjectEventGraphicsInfoPointers[sGraphics[id].graphicsIds[gender]];
    graphics->info[id].images = images;
    if (id != CHARACTER_GFX_UNDERWATER) // drawn in the palette it already has
        graphics->info[id].paletteTag = paletteTag;
}

void ADMG_UpdateCharacterGraphics(struct CharacterGraphics *graphics, const struct CharacterLook *look, u32 paletteTag)
{
    u32 i, slot;

    if (graphics->isDrawn && memcmp(&graphics->look, look, sizeof(*look)) == 0)
        return;
    graphics->look = *look;
    graphics->isDrawn = TRUE;
    ADMG_DrawCharacterSprites(look, &graphics->sprites);
    graphics->palette = (struct SpritePalette){.data = graphics->sprites.palette, .tag = paletteTag};
    for (i = 0; i < CHARACTER_GFX_COUNT; i++)
        InitGraphicsInfo(graphics, i, ADMG_GetCharacterChoice(look, CHARACTER_GENDER), paletteTag);

    // The last look's colors may be on screen
    slot = IndexOfSpritePaletteTag(paletteTag);
    if (slot != 0xFF)
    {
        LoadPalette(graphics->palette.data, OBJ_PLTT_ID(slot), PLTT_SIZE_4BPP);
        UpdateSpritePaletteWithWeather(slot, FALSE);
    }
}

static void UpdatePlayerGraphics(void)
{
    struct CharacterLook look = gSaveBlock2Ptr->characterLook;

    look.choices[CHARACTER_GENDER] = gSaveBlock2Ptr->playerGender;
    ADMG_UpdateCharacterGraphics(&sPlayerGraphics, &look, OBJ_EVENT_PAL_TAG_PLAYER_CHARACTER);
}

const struct ObjectEventGraphicsInfo *ADMG_GetPlayerCharacterGraphicsInfo(u32 graphicsId)
{
    u32 i;

    for (i = 0; i < CHARACTER_GFX_COUNT; i++)
    {
        if (sGraphics[i].graphicsIds[gSaveBlock2Ptr->playerGender] == graphicsId)
            break;
    }
    if (i == CHARACTER_GFX_COUNT || !OW_CHARACTER_CREATION || ADMG_GetCharacterChoice(&gSaveBlock2Ptr->characterLook, CHARACTER_IS_ORIGINAL))
        return NULL;
    UpdatePlayerGraphics();
    return &sPlayerGraphics.info[i];
}

const struct SpritePalette *ADMG_GetPlayerCharacterPalette(void)
{
    UpdatePlayerGraphics();
    return &sPlayerGraphics.palette;
}

const struct CharacterSprites *ADMG_GetPlayerCharacterSprites(void)
{
    UpdatePlayerGraphics();
    return &sPlayerGraphics.sprites;
}

bool32 ADMG_IsPlayerCharacter(const struct ObjectEvent *objectEvent)
{
    return GetObjectEventGraphicsInfo(objectEvent->graphicsId)->paletteTag == OBJ_EVENT_PAL_TAG_PLAYER_CHARACTER;
}

void ADMG_ResetPlayerCharacter(void)
{
    memset(&gSaveBlock2Ptr->characterLook, CHARACTER_COLOR_AUTO, sizeof(gSaveBlock2Ptr->characterLook));
}
