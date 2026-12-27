#ifndef GUARD_ADMG_CHARACTER_H
#define GUARD_ADMG_CHARACTER_H

// The pictures of a character the player put together from parts. CharacterLook is what they chose.

#include "admg_character_look.h"
#include "main.h"
#include "constants/battle.h"
#include "sprite.h"

// Values of CHARACTER_CLOTHES, which saves hold: add new ones just before the count
enum
{
    CHARACTER_CLOTHES_SHIRT,
    CHARACTER_CLOTHES_GI,
    CHARACTER_CLOTHES_DRESS, // with an apron for boys
    CHARACTER_CLOTHES_COUNT,
};

#define CHARACTER_WALK_FRAMES       18 // standing, walking and running
#define CHARACTER_STANDING_FRAMES   3
#define CHARACTER_BIKE_FRAMES       27 // riding, then the Acro Bike's tricks
#define CHARACTER_WATERING_FRAMES   6
#define CHARACTER_SURF_FRAMES       3
#define CHARACTER_DIVE_FRAMES       3
#define CHARACTER_FISHING_FRAMES    12
#define CHARACTER_FIELD_MOVE_FRAMES 5

#define CHARACTER_PICTURE_HEAD_HEIGHT 24

// The map character's 4bpp tiles, with the frames in the order of Brendan's and May's. Diving uses the game's underwater palette.
struct CharacterSprites
{
    u16 palette[16];
    ALIGNED(4) u8 walk[CHARACTER_WALK_FRAMES][16 * 32 / 2];
    u8 bike[CHARACTER_BIKE_FRAMES][32 * 32 / 2];
    u8 watering[CHARACTER_WATERING_FRAMES][32 * 32 / 2];
    u8 surf[CHARACTER_SURF_FRAMES][32 * 32 / 2];
    u8 dive[CHARACTER_DIVE_FRAMES][32 * 32 / 2];
    u8 fishing[CHARACTER_FISHING_FRAMES][32 * 32 / 2];
    u8 fieldMove[CHARACTER_FIELD_MOVE_FRAMES][32 * 32 / 2];
};

// Facing down, up and left, without the poses that only show on the map. It takes a small part of the time to draw.
struct StandingCharacter
{
    u16 palette[16];
    ALIGNED(4) u8 tiles[CHARACTER_STANDING_FRAMES][16 * 32 / 2];
};

// The 64x64 picture's 4bpp tiles. The first CHARACTER_PICTURE_HEAD_HEIGHT rows use headPalette, and the rest bodyPalette.
struct CharacterPicture
{
    u16 headPalette[16];
    u16 bodyPalette[16];
    ALIGNED(4) u8 tiles[64 * 64 / 2];
};

// A map character's graphics, in the form the game's own characters have
enum
{
    CHARACTER_GFX_NORMAL,
    CHARACTER_GFX_MACH_BIKE,
    CHARACTER_GFX_ACRO_BIKE,
    CHARACTER_GFX_SURFING,
    CHARACTER_GFX_UNDERWATER,
    CHARACTER_GFX_FIELD_MOVE,
    CHARACTER_GFX_FISHING,
    CHARACTER_GFX_WATERING,
    CHARACTER_GFX_DECORATING,
    CHARACTER_GFX_COUNT,
};

#define CHARACTER_MAX_IMAGES 12

struct CharacterGraphics
{
    struct CharacterLook look;
    bool8 isDrawn;
    struct CharacterSprites sprites;
    struct SpritePalette palette;
    struct SpriteFrameImage images[CHARACTER_GFX_COUNT][CHARACTER_MAX_IMAGES];
    struct ObjectEventGraphicsInfo info[CHARACTER_GFX_COUNT];
};

// Draws a look's graphics, unless they're already drawn. The palette must be available under paletteTag.
void ADMG_UpdateCharacterGraphics(struct CharacterGraphics *graphics, const struct CharacterLook *look, u32 paletteTag);
// The player's graphics for one of Brendan's or May's IDs, or NULL if they're the original ones
const struct ObjectEventGraphicsInfo *ADMG_GetPlayerCharacterGraphicsInfo(u32 graphicsId);
const struct SpritePalette *ADMG_GetPlayerCharacterPalette(void);
const struct CharacterSprites *ADMG_GetPlayerCharacterSprites(void);
bool32 ADMG_IsPlayerCharacter(const struct ObjectEvent *objectEvent);
void ADMG_ResetPlayerCharacter(void);

// The Pokémon that characters surf on
extern const struct SpriteTemplate gCharacterSurfBlobTemplate;
extern const u16 gCharacterSurfBlobPalette[16];

// A choice as it's drawn: always in range, and never CHARACTER_COLOR_AUTO
u32 ADMG_GetCharacterChoice(const struct CharacterLook *look, enum CharacterChoice choice);
u32 ADMG_GetCharacterChoiceCount(enum CharacterChoice choice);
// Whether a look wears the gi with no shoe color picked
bool32 ADMG_IsCharacterBarefoot(const struct CharacterLook *look);
// The color that a value of one of the color choices stands for
u32 ADMG_GetCharacterColor(enum CharacterChoice choice, u32 value);
void ADMG_DrawCharacterSprites(const struct CharacterLook *look, struct CharacterSprites *sprites);
void ADMG_DrawStandingCharacter(const struct CharacterLook *look, struct StandingCharacter *character);
void ADMG_DrawCharacterPicture(const struct CharacterLook *look, struct CharacterPicture *picture);

// Whether the player put their character together, instead of being Brendan or May
bool32 ADMG_IsPlayerCustom(void);
// Puts the head's and the body's rows in tiles of their own, so that each can have its palette
void ADMG_SplitCharacterPicture(const struct CharacterPicture *picture, u8 *headTiles, u8 *bodyTiles);
// These change Brendan's or May's picture into the player's character, if they have one. A second sprite shows the head.
void ADMG_ShowPlayerOnSprite(u32 spriteId, u32 headPaletteSlot);
// Returns the head's sprite, or MAX_SPRITES
u32 ADMG_ShowLookOnSprite(const struct CharacterLook *look, u32 gender, u32 spriteId, u32 headPaletteSlot);
u32 ADMG_AllocHeadPalette(void); // a slot for the head, or 0xFF if there's none left or the player is Brendan or May
void ADMG_ShowPlayerSilhouetteOnSprite(u32 spriteId);
// Created characters have no back picture, so battles don't show them. Front pictures are hidden too, to match. The sprite
// stays, because the battle waits for it.
void ADMG_HideCharacterInBattle(u32 spriteId);
// In the Safari Zone, the first Pokémon in the party that can battle stands in the character's place
void ADMG_ShowPokemonInSafari(enum BattlerId battler);
// The 16x16 head that maps show
void ADMG_ShowPlayerIconOnSprite(u32 spriteId);
void ADMG_DrawPlayerOnWindow(u32 windowId, u32 x, u32 y, u32 headPalette, u32 bodyPalette);
// Whether the player is in their own bedroom in Littleroot Town
bool32 ADMG_IsPlayersRoom(void);
// The screen where players put their character together. In a new game they can't leave without choosing.
void ADMG_OpenCharacterBooth(MainCallback callback, bool32 isNewGame);

#endif // GUARD_ADMG_CHARACTER_H
