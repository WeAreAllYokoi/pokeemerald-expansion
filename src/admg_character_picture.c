#include "global.h"
#include "admg_character.h"
#include "battle.h"
#include "battle_anim.h"
#include "battle_gfx_sfx_util.h"
#include "event_object_movement.h"
#include "malloc.h"
#include "palette.h"
#include "pokemon.h"
#include "sprite.h"
#include "window.h"
#include "constants/event_objects.h"

#define PICTURE_SIZE (64 * 64 / 2)
#define ICON_TOP     8 // the head is in rows 8 to 23 of the map character
#define ICON_CHIN    14 // the shoulders are beside it
#define ICON_SIZE    (16 * 16 / 2)
#define HEAD_SIZE    (64 * CHARACTER_PICTURE_HEAD_HEIGHT / 2)

static EWRAM_DATA ALIGNED(4) u8 sHeadTiles[PICTURE_SIZE] = {0};

static const struct OamData sOam_Head = {.shape = SPRITE_SHAPE(64x64), .size = SPRITE_SIZE(64x64)};
static const struct SpriteFrameImage sImages_Head[] = {{.data = sHeadTiles, .size = PICTURE_SIZE}};

static const union AnimCmd sAnim_Head[] =
{
    ANIMCMD_FRAME(0, 1),
    ANIMCMD_END,
};

static const union AnimCmd *const sAnims_Head[] = {sAnim_Head};

static void SpriteCB_FollowBody(struct Sprite *sprite);

static const struct SpriteTemplate sSpriteTemplate_Head =
{
    .tileTag = TAG_NONE,
    .paletteTag = TAG_NONE,
    .oam = &sOam_Head,
    .anims = sAnims_Head,
    .images = sImages_Head,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCB_FollowBody,
};

#define sBodySpriteId data[0]
#define sBodyPalette  data[1]

static void SpriteCB_FollowBody(struct Sprite *sprite)
{
    const struct Sprite *body = &gSprites[sprite->sBodySpriteId];

    if (!body->inUse)
    {
        DestroySprite(sprite);
        return;
    }
    sprite->x = body->x;
    sprite->y = body->y;
    sprite->x2 = body->x2;
    sprite->y2 = body->y2;
    sprite->centerToCornerVecX = body->centerToCornerVecX;
    sprite->centerToCornerVecY = body->centerToCornerVecY;
    sprite->invisible = body->invisible;
    sprite->subpriority = body->subpriority;
    sprite->oam.priority = body->oam.priority;
    if (body->oam.paletteNum != sprite->sBodyPalette) // the Battle Dome turns a beaten trainer gray
        sprite->oam.paletteNum = body->oam.paletteNum;
    sprite->oam.objMode = body->oam.objMode;
    sprite->oam.affineMode = body->oam.affineMode;
    sprite->oam.matrixNum = body->oam.matrixNum;
    sprite->oam.shape = body->oam.shape;
    sprite->oam.size = body->oam.size;
}

bool32 ADMG_IsPlayerCustom(void)
{
    return OW_CHARACTER_CREATION && !IS_FRLG && !ADMG_GetCharacterChoice(&gSaveBlock2Ptr->characterLook, CHARACTER_IS_ORIGINAL);
}

// Free it after use
static struct CharacterPicture *DrawPicture(const struct CharacterLook *look, u32 gender)
{
    struct CharacterPicture *picture = Alloc(sizeof(*picture));
    struct CharacterLook copy = *look;

    copy.choices[CHARACTER_GENDER] = gender;
    ADMG_DrawCharacterPicture(&copy, picture);
    return picture;
}

static struct CharacterPicture *DrawPlayerPicture(void)
{
    return DrawPicture(&gSaveBlock2Ptr->characterLook, gSaveBlock2Ptr->playerGender);
}

static void SetSpriteTiles(struct Sprite *sprite, const u8 *tiles)
{
    if (sprite->images != NULL) // its first frame is copied from here when its animation starts
        memcpy((u8 *)sprite->images[0].data, tiles, PICTURE_SIZE);
    CpuCopy32(tiles, (void *)(OBJ_VRAM0 + sprite->oam.tileNum * TILE_SIZE_4BPP), PICTURE_SIZE);
}

void ADMG_SplitCharacterPicture(const struct CharacterPicture *picture, u8 *headTiles, u8 *bodyTiles)
{
    memset(headTiles, 0, PICTURE_SIZE);
    memset(bodyTiles, 0, PICTURE_SIZE);
    memcpy(headTiles, picture->tiles, HEAD_SIZE);
    memcpy(&bodyTiles[HEAD_SIZE], &picture->tiles[HEAD_SIZE], PICTURE_SIZE - HEAD_SIZE);
}

u32 ADMG_AllocHeadPalette(void)
{
    u32 slot;

    if (!ADMG_IsPlayerCustom())
        return 0xFF;
    slot = IndexOfSpritePaletteTag(OBJ_EVENT_PAL_TAG_CHARACTER_HEAD);
    return slot != 0xFF ? slot : AllocSpritePalette(OBJ_EVENT_PAL_TAG_CHARACTER_HEAD);
}

u32 ADMG_ShowLookOnSprite(const struct CharacterLook *look, u32 gender, u32 spriteId, u32 headPaletteSlot)
{
    struct CharacterPicture *picture;
    u8 *bodyTiles;
    u32 headSpriteId;

    if (headPaletteSlot == 0xFF)
        return MAX_SPRITES;

    headSpriteId = CreateSprite(&sSpriteTemplate_Head, 0, 0, 0);
    if (headSpriteId == MAX_SPRITES)
        return MAX_SPRITES;
    picture = DrawPicture(look, gender);
    bodyTiles = Alloc(PICTURE_SIZE);
    ADMG_SplitCharacterPicture(picture, sHeadTiles, bodyTiles);
    SetSpriteTiles(&gSprites[spriteId], bodyTiles);
    LoadPalette(picture->bodyPalette, OBJ_PLTT_ID(gSprites[spriteId].oam.paletteNum), PLTT_SIZE_4BPP);
    LoadPalette(picture->headPalette, OBJ_PLTT_ID(headPaletteSlot), PLTT_SIZE_4BPP);
    Free(bodyTiles);
    Free(picture);

    gSprites[headSpriteId].oam.paletteNum = headPaletteSlot;
    gSprites[headSpriteId].sBodySpriteId = spriteId;
    gSprites[headSpriteId].sBodyPalette = gSprites[spriteId].oam.paletteNum;
    gSprites[headSpriteId].affineAnimPaused = TRUE; // the body's animation scales both
    SpriteCB_FollowBody(&gSprites[headSpriteId]);
    return headSpriteId;
}

void ADMG_ShowPlayerOnSprite(u32 spriteId, u32 headPaletteSlot)
{
    if (ADMG_IsPlayerCustom())
        ADMG_ShowLookOnSprite(&gSaveBlock2Ptr->characterLook, gSaveBlock2Ptr->playerGender, spriteId, headPaletteSlot);
}

void ADMG_ShowPlayerSilhouetteOnSprite(u32 spriteId)
{
    struct CharacterPicture *picture;

    if (!ADMG_IsPlayerCustom())
        return;
    picture = DrawPlayerPicture();
    SetSpriteTiles(&gSprites[spriteId], picture->tiles);
    Free(picture);
}

void ADMG_HideCharacterInBattle(u32 spriteId)
{
    if (ADMG_IsPlayerCustom() && spriteId < MAX_SPRITES)
        gSprites[spriteId].invisible = TRUE;
}

#define sTrainerSpriteId data[0]

static void SpriteCB_FollowTrainer(struct Sprite *sprite)
{
    sprite->x2 = gSprites[sprite->sTrainerSpriteId].x2; // it slides in when the battle starts
}

void ADMG_ShowPokemonInSafari(enum BattlerId battler)
{
    struct Pokemon *mon = GetFirstLiveMon();
    enum Species species;
    u32 spriteId;

    if (!ADMG_IsPlayerCustom())
        return;
    ADMG_HideCharacterInBattle(gBattlerSpriteIds[battler]);
    if (mon == NULL)
        return;

    species = GetMonData(mon, MON_DATA_SPECIES);
    gBattleStruct->illusion[battler].state = ILLUSION_OFF; // show the Pokémon itself
    BattleLoadMonSpriteGfx(mon, battler);
    SetMultiuseSpriteTemplateToPokemon(species, GetBattlerPosition(battler));
    spriteId = CreateSprite(&gMultiuseSpriteTemplate, GetBattlerSpriteCoord(battler, BATTLER_COORD_X_2),
                            GetBattlerSpriteFinal_Y(battler, species, FALSE), GetBattlerSpriteSubpriority(battler));
    if (spriteId == MAX_SPRITES)
        return;
    gSprites[spriteId].oam.paletteNum = battler;
    gSprites[spriteId].sTrainerSpriteId = gBattlerSpriteIds[battler];
    gSprites[spriteId].callback = SpriteCB_FollowTrainer;
    StartSpriteAnim(&gSprites[spriteId], 0);
    SpriteCB_FollowTrainer(&gSprites[spriteId]);
}

void ADMG_ShowPlayerIconOnSprite(u32 spriteId)
{
    ALIGNED(4) u8 icon[ICON_SIZE];
    const struct CharacterSprites *sprites = ADMG_GetPlayerCharacterSprites();
    u32 x, y;

    for (y = 0; y < 16; y++)
    {
        for (x = 0; x < 2; x++)
        {
            const u8 *row = &sprites->walk[0][(y + ICON_TOP) / 8 * 2 * TILE_SIZE_4BPP + x * TILE_SIZE_4BPP + (y + ICON_TOP) % 8 * 4];

            memcpy(&icon[y / 8 * 2 * TILE_SIZE_4BPP + x * TILE_SIZE_4BPP + y % 8 * 4], row, 4);
        }
    }
    for (y = ICON_CHIN; y < 16; y++)
    {
        memset(&icon[2 * TILE_SIZE_4BPP + y % 8 * 4], 0, 2);
        memset(&icon[3 * TILE_SIZE_4BPP + y % 8 * 4 + 2], 0, 2);
    }
    icon[2 * TILE_SIZE_4BPP + 7 * 4 + 2] = 0; // and the shirt, beside the neck in the last row
    icon[3 * TILE_SIZE_4BPP + 7 * 4 + 1] &= 0xF;
    CpuCopy32(icon, (void *)(OBJ_VRAM0 + gSprites[spriteId].oam.tileNum * TILE_SIZE_4BPP), ICON_SIZE);
    LoadPalette(sprites->palette, OBJ_PLTT_ID(gSprites[spriteId].oam.paletteNum), PLTT_SIZE_4BPP);
}

void ADMG_DrawPlayerOnWindow(u32 windowId, u32 x, u32 y, u32 headPalette, u32 bodyPalette)
{
    struct CharacterPicture *picture = DrawPlayerPicture();

    BlitBitmapRectToWindow(windowId, picture->tiles, 0, 0, 64, 64, x, y, 64, 64);
    LoadPalette(picture->headPalette, BG_PLTT_ID(headPalette), PLTT_SIZE_4BPP);
    LoadPalette(picture->bodyPalette, BG_PLTT_ID(bodyPalette), PLTT_SIZE_4BPP);
    Free(picture);
}
