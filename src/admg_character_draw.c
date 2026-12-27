#include "global.h"
#include "admg_character.h"
#include "malloc.h"
#include "constants/rgb.h"

// The parts' pictures are drawn in marker colors, which stand for a shade of the color the player chose
enum CharacterMarker
{
    MARKER_SKIN,
    MARKER_HAIR = 5,
    MARKER_IRIS = 9,
    MARKER_EYE_WHITE = 11,
    MARKER_CLOTH = 13,
    MARKER_COUNT = 29,
};

#define CLOTH_GROUPS 4 // the colors one piece of clothing can have
#define CLOTH_SHADES 4

enum
{
    CLOTHES_PANTS,
    CLOTHES_SHOES,
    CLOTHES_SHIRT,
    CLOTHES_GI,
    CLOTHES_DRESS,
};

enum
{
    HAIR_BACK,
    HAIR_MAIN,
    HAIR_FRONT,
    HAIR_LAYER_COUNT,
};

enum
{
    HAT_MASK, // where hair would stick out around the hat, so it isn't drawn
    HAT_MAIN,
    HAT_LAYER_COUNT,
};

struct CharacterPart
{
    const u32 *tiles; // NULL if the part has nothing on this layer
    const u16 *palette;
    u16 width;
};

#include "data/admg_character_colors.h"
#include "data/admg_character_parts.h"

// The parts' sheets have a row for each direction (facing right is facing left, flipped) and a column for each pose.
// The heads' sheets have a column for each direction instead.
enum
{
    DOWN,
    LEFT,
    UP = 3,
    HEAD_LOWERED,
};

// The cells of the props' sheet, plus one
enum
{
    PROP_NONE,
    PROP_CAN_FRONT,
    PROP_CAN_FRONT_POURING,
    PROP_CAN_BACK,
    PROP_CAN_BACK_POURING,
    PROP_CAN_SIDE,
    PROP_CAN_SIDE_POURING,
    PROP_BALL_HELD,
    PROP_BALL_RAISED,
    PROP_BALL_UP,
    PROP_WHEEL,
    PROP_SURF_FRONT,
    PROP_SURF_BACK,
    PROP_SURF_SIDE,
};

// How the riding pose is bent for the Acro Bike's tricks, in pixels
struct Bend
{
    u8 up;      // the bike is this far off the ground
    u8 squash;  // the rider is this much lower on the bike
    u8 stretch; // the rider is this much higher on the bike
    u8 shine;   // this many rows at the bottom have a lighter outline
    u8 front;   // the front wheel is up. With this or the next, the others don't apply
    u8 rear;
};

struct Pose
{
    u8 direction;
    u8 column;
    u8 head;
    s8 headX;
    s8 headY;
    u8 prop;
    struct Bend bend;
};

#define POSES_WALK       0
#define POSES_BIKE       (POSES_WALK + CHARACTER_WALK_FRAMES)
#define POSES_WATERING   (POSES_BIKE + CHARACTER_BIKE_FRAMES)
#define POSES_SURF       (POSES_WATERING + CHARACTER_WATERING_FRAMES)
#define POSES_FISHING    (POSES_SURF + CHARACTER_SURF_FRAMES)
#define POSES_FIELD_MOVE (POSES_FISHING + CHARACTER_FISHING_FRAMES)
#define POSES_DIVE       (POSES_FIELD_MOVE + CHARACTER_FIELD_MOVE_FRAMES)
#define POSES_COUNT      (POSES_DIVE + CHARACTER_DIVE_FRAMES)

static const struct Pose sPoses[POSES_COUNT] =
{
    // Standing
    {DOWN, 1, DOWN, 0, 2}, {UP, 1, UP, 0, 4}, {LEFT, 1, LEFT, 0, 3},
    // Walking
    {DOWN, 0, DOWN, 0, 3}, {DOWN, 2, DOWN, 0, 3},
    {UP, 0, UP, 0, 5}, {UP, 2, UP, 0, 5},
    {LEFT, 0, LEFT, 0, 4}, {LEFT, 2, LEFT, 0, 4},
    // Running
    {DOWN, 4, HEAD_LOWERED, 0, 2}, {UP, 4, UP, 0, 3}, {LEFT, 4, LEFT, 0, 3},
    {DOWN, 3, HEAD_LOWERED, 0, 3}, {DOWN, 5, HEAD_LOWERED, 0, 3},
    {UP, 3, UP, 0, 4}, {UP, 5, UP, 0, 4},
    {LEFT, 3, LEFT, 0, 4}, {LEFT, 5, LEFT, 0, 4},

    [POSES_BIKE] =
    {DOWN, 7, DOWN, 0, 1}, {UP, 7, UP, 0, 2}, {LEFT, 7, LEFT, 0, 1},
    {DOWN, 6, DOWN, -1, 1}, {DOWN, 8, DOWN, 1, 1},
    {UP, 6, UP, -1, 2}, {UP, 8, UP, 1, 2},
    {LEFT, 6, LEFT, -1, 1}, {LEFT, 8, LEFT, 1, 1},
    // The Acro Bike's tricks
    {DOWN, 7, DOWN, 0, 0, .bend = {.up = 1}},
    {DOWN, 7, DOWN, 0, -3, .bend = {.up = 3, .stretch = 1, .shine = 3}},
    {DOWN, 7, DOWN, 0, 2, .bend = {.squash = 1}},
    {DOWN, 7, DOWN, 0, 2, PROP_WHEEL, {.up = 1, .squash = 2}},
    {UP, 7, UP, 0, 1, .bend = {.up = 1}},
    {UP, 7, UP, 0, 0, .bend = {.up = 2}},
    {UP, 7, UP, 0, 2, .bend = {.up = 1, .squash = 1}},
    {UP, 7, UP, 0, 3, .bend = {.up = 1, .squash = 2}},
    {LEFT, 7, LEFT, 1, 0, .bend = {.front = 2}},
    {LEFT, 7, LEFT, 0, -1, .bend = {.front = 4}},
    {LEFT, 7, LEFT, -1, 0, .bend = {.rear = 2}},
    {LEFT, 7, LEFT, -2, -1, .bend = {.rear = 4}},
    {DOWN, 6, DOWN, -1, -3, .bend = {.up = 3, .stretch = 1, .shine = 3}},
    {DOWN, 8, DOWN, 1, -3, .bend = {.up = 3, .stretch = 1, .shine = 3}},
    {UP, 6, UP, -1, 0, .bend = {.up = 2}},
    {UP, 8, UP, 1, 0, .bend = {.up = 2}},
    {LEFT, 6, LEFT, -1, -1, .bend = {.front = 4}},
    {LEFT, 8, LEFT, 1, -1, .bend = {.front = 4}},

    [POSES_WATERING] =
    {DOWN, 1, DOWN, 0, 2, PROP_CAN_FRONT}, {DOWN, 1, DOWN, 0, 2, PROP_CAN_FRONT_POURING},
    {UP, 1, UP, 0, 4, PROP_CAN_BACK}, {UP, 1, UP, 0, 4, PROP_CAN_BACK_POURING},
    {LEFT, 1, LEFT, 0, 3, PROP_CAN_SIDE}, {LEFT, 1, LEFT, 0, 3, PROP_CAN_SIDE_POURING},

    [POSES_SURF] =
    {DOWN, 13, DOWN, 0, -2}, {UP, 13, UP, 0, 0}, {LEFT, 13, LEFT, 1, -1},

    [POSES_FISHING] =
    {LEFT, 9, LEFT, 3, 4}, {LEFT, 10, LEFT, 2, 3}, {LEFT, 11, LEFT, 1, 4}, {LEFT, 12, LEFT, 2, 3},
    {UP, 9, UP, -1, 3}, {UP, 10, UP, -1, 3}, {UP, 11, UP, 0, 3}, {UP, 12, UP, 0, 2},
    {DOWN, 9, DOWN, 1, -4}, {DOWN, 10, DOWN, 1, -4}, {DOWN, 11, DOWN, 1, -3}, {DOWN, 12, DOWN, 0, -4},

    [POSES_FIELD_MOVE] =
    {DOWN, 15, DOWN, 0, 2},
    {DOWN, 16, DOWN, -1, 2, PROP_BALL_HELD}, {DOWN, 16, DOWN, -1, 2, PROP_BALL_HELD},
    {DOWN, 17, DOWN, 0, 2, PROP_BALL_RAISED}, {DOWN, 18, DOWN, 0, 1, PROP_BALL_UP},

    [POSES_DIVE] =
    {DOWN, 13, DOWN, 0, -2, PROP_SURF_FRONT}, {UP, 13, UP, 0, 0, PROP_SURF_BACK}, {LEFT, 13, LEFT, 1, -1, PROP_SURF_SIDE},
};

// The big picture's bodies share this palette, so a pixel's value says which part of the body it is
enum
{
    BODY_BLACK = 1,
    BODY_TOP,
    BODY_TOP_SHADE,
    BODY_PANTS,
    BODY_PANTS_SHADE,
    BODY_SHOES,
    BODY_SKIN,
    BODY_BAG = BODY_SKIN + 4,
    BODY_BAG_SHADE,
    BODY_WHITE,
    BODY_RED,
    BODY_RED_SHADE,
};

#define FRAME_SIZE   40 // frames are drawn at this size, then cropped
#define HEAD_SIZE    20
#define PICTURE_SIZE 64
#define MAX_COLORS   128
#define COLOR_SHINE  RGB(7, 7, 15)
#define CANT_MERGE   (~(u64)0)

// How a color can be merged into others
#define COLOR_IS_SKIN (1 << 0) // into other skin colors, if it can
#define COLOR_IS_KEPT (1 << 1) // not at all

struct LoadedPart
{
    const u32 *tiles;
    u32 width; // in tiles
    u8 colors[16];
};

enum
{
    PART_BODY,
    PART_CLOTHES,
    PART_HEAD = PART_CLOTHES + 3,
    PART_EYES,
    PART_HAIR,
    PART_HAT = PART_HAIR + HAIR_LAYER_COUNT,
    PART_PROPS = PART_HAT + HAT_LAYER_COUNT,
    PART_COUNT,
};

// The color that one would show the least as
struct Merge
{
    u64 cost;
    u32 distance;
    u8 into;
    u8 order; // among the counted colors
    s16 red;
    s16 green;
    s16 blue;
};

// Pixels are indexes into colors here, and 0 is transparent
struct Drawing
{
    const struct CharacterLook *look;
    struct LoadedPart parts[PART_COUNT];
    u16 colors[MAX_COLORS];
    u32 colorCount;
    ALIGNED(4) u8 layer[FRAME_SIZE * FRAME_SIZE];
    ALIGNED(4) u8 frames[POSES_COUNT][FRAME_SIZE * FRAME_SIZE];
    ALIGNED(4) u8 picture[PICTURE_SIZE * PICTURE_SIZE];
    u8 body[PICTURE_SIZE * PICTURE_SIZE]; // which part of the picture's body each pixel is
    // For merging colors until they fit a palette
    u32 counts[MAX_COLORS];
    u8 flags[MAX_COLORS];
    u8 mergedInto[MAX_COLORS];
    u8 left[MAX_COLORS];
    u32 leftCount;
    struct Merge merges[MAX_COLORS]; // by the color that would be gone
};

static const u8 sChoiceCounts[CHARACTER_CHOICE_COUNT] =
{
    [CHARACTER_GENDER]         = GENDER_COUNT,
    [CHARACTER_SKIN]           = CHARACTER_SKIN_COUNT,
    [CHARACTER_EYES]           = CHARACTER_EYES_COUNT,
    [CHARACTER_EYE_COLOR]      = CHARACTER_EYE_COLOR_COUNT,
    [CHARACTER_HAIR]           = CHARACTER_HAIR_COUNT,
    [CHARACTER_HAIR_COLOR]     = CHARACTER_HAIR_COLOR_COUNT,
    [CHARACTER_HAT]            = CHARACTER_HAT_COUNT,
    [CHARACTER_HAT_COLOR]      = CHARACTER_CLOTH_COLOR_COUNT,
    [CHARACTER_CLOTHES]        = CHARACTER_CLOTHES_COUNT,
    [CHARACTER_TOP_COLOR]      = CHARACTER_CLOTH_COLOR_COUNT,
    [CHARACTER_PANTS_COLOR]    = CHARACTER_CLOTH_COLOR_COUNT,
    [CHARACTER_SHOES_COLOR]    = CHARACTER_CLOTH_COLOR_COUNT,
    [CHARACTER_HAIR_TIE_COLOR] = CHARACTER_CLOTH_COLOR_COUNT,
    [CHARACTER_HAT_TRIM_COLOR] = CHARACTER_CLOTH_COLOR_COUNT,
    [CHARACTER_TRIM_COLOR]     = CHARACTER_CLOTH_COLOR_COUNT,
    [CHARACTER_GLOVES_COLOR]   = CHARACTER_CLOTH_COLOR_COUNT,
    [CHARACTER_BAG_COLOR]      = CHARACTER_CLOTH_COLOR_COUNT,
    [CHARACTER_IS_ORIGINAL]    = 2,
};

// A value has to fit in the byte a save keeps for it, below the one for a choice not made yet
STATIC_ASSERT(CHARACTER_SKIN_COUNT <= CHARACTER_COLOR_AUTO, CharacterSkinReachesAuto);
STATIC_ASSERT(CHARACTER_EYES_COUNT <= CHARACTER_COLOR_AUTO, CharacterEyesReachAuto);
STATIC_ASSERT(CHARACTER_EYE_COLOR_COUNT <= CHARACTER_COLOR_AUTO, CharacterEyeColorReachesAuto);
STATIC_ASSERT(CHARACTER_HAIR_COUNT <= CHARACTER_COLOR_AUTO, CharacterHairReachesAuto);
STATIC_ASSERT(CHARACTER_HAIR_COLOR_COUNT <= CHARACTER_COLOR_AUTO, CharacterHairColorReachesAuto);
STATIC_ASSERT(CHARACTER_HAT_COUNT <= CHARACTER_COLOR_AUTO, CharacterHatReachesAuto);
STATIC_ASSERT(CHARACTER_CLOTHES_COUNT <= CHARACTER_COLOR_AUTO, CharacterClothesReachAuto);
STATIC_ASSERT(CHARACTER_CLOTH_COLOR_COUNT <= CHARACTER_COLOR_AUTO, CharacterClothColorReachesAuto);

static u32 NextClothColor(u32 color, u32 steps)
{
    return (color + steps * 3) % CHARACTER_CLOTH_COLOR_COUNT;
}

static bool32 IsTopGreen(const struct CharacterLook *look)
{
    u32 color = ADMG_GetCharacterChoice(look, CHARACTER_TOP_COLOR);

    return color == CHARACTER_CLOTH_COLOR_GREEN || color == CHARACTER_CLOTH_COLOR_OLIVE;
}

u32 ADMG_GetCharacterChoice(const struct CharacterLook *look, enum CharacterChoice choice)
{
    u32 value = look->choices[choice];
    bool32 isGirl = look->choices[CHARACTER_GENDER] == FEMALE;

    if (value < sChoiceCounts[choice])
        return value;

    // Not picked yet
    switch (choice)
    {
    case CHARACTER_HAIR:
        return isGirl ? CHARACTER_HAIR_PONYTAIL : CHARACTER_HAIR_ANIME;
    case CHARACTER_TOP_COLOR:
        return isGirl ? CHARACTER_CLOTH_COLOR_RED : CHARACTER_CLOTH_COLOR_BLUE;
    case CHARACTER_PANTS_COLOR:
        return CHARACTER_CLOTH_COLOR_DARK_GRAY;
    case CHARACTER_SHOES_COLOR:
        return look->choices[CHARACTER_CLOTHES] == CHARACTER_CLOTHES_DRESS ? CHARACTER_CLOTH_COLOR_DARK_GRAY : CHARACTER_CLOTH_COLOR_RED;
    case CHARACTER_HAIR_TIE_COLOR:
        return CHARACTER_CLOTH_COLOR_GREEN;
    case CHARACTER_HAT_TRIM_COLOR:
        return NextClothColor(ADMG_GetCharacterChoice(look, CHARACTER_HAT_COLOR), 1);
    case CHARACTER_TRIM_COLOR:
        return NextClothColor(ADMG_GetCharacterChoice(look, CHARACTER_TOP_COLOR), 1);
    case CHARACTER_GLOVES_COLOR:
        return ADMG_GetCharacterChoice(look, CHARACTER_TOP_COLOR);
    case CHARACTER_BAG_COLOR:
        return IsTopGreen(look) ? CHARACTER_CLOTH_COLOR_RED : CHARACTER_CLOTH_COLOR_GREEN;
    default:
        return 0;
    }
}

static bool32 IsShoeColorPicked(const struct CharacterLook *look)
{
    return look->choices[CHARACTER_SHOES_COLOR] < sChoiceCounts[CHARACTER_SHOES_COLOR];
}

// The gi is worn barefoot until the player picks a shoe color, which all the clothes share
bool32 ADMG_IsCharacterBarefoot(const struct CharacterLook *look)
{
    return ADMG_GetCharacterChoice(look, CHARACTER_CLOTHES) == CHARACTER_CLOTHES_GI && !IsShoeColorPicked(look);
}

u32 ADMG_GetCharacterChoiceCount(enum CharacterChoice choice)
{
    return sChoiceCounts[choice];
}

u32 ADMG_GetCharacterColor(enum CharacterChoice choice, u32 value)
{
    switch (choice)
    {
    case CHARACTER_SKIN:
        return sSkinColors[value][0];
    case CHARACTER_EYE_COLOR:
        return sIrisColors[value][0];
    case CHARACTER_HAIR_COLOR:
        return sHairColors[value][0];
    default:
        return sClothColors[value][0][0];
    }
}

static u32 FindColor(struct Drawing *drawing, u32 color)
{
    u32 i;

    for (i = 1; i <= drawing->colorCount; i++)
    {
        if (drawing->colors[i] == color)
            return i;
    }
    assertf(i < MAX_COLORS, "character has over %d colors", MAX_COLORS - 1)
    {
        return 1;
    }
    drawing->colors[i] = color;
    drawing->colorCount = i;
    return i;
}

// What a color in a part's picture becomes. Clothing's first color is firstCloth, and its others start from nextCloth.
static u32 PaintColor(const struct CharacterLook *look, u32 color, u32 firstCloth, u32 nextCloth)
{
    u32 marker, group;

    for (marker = 0; marker < MARKER_COUNT; marker++)
    {
        if (sMarkerColors[marker] == color)
            break;
    }
    if (marker == MARKER_COUNT)
        return color;
    if (marker < MARKER_HAIR)
        return sSkinColors[ADMG_GetCharacterChoice(look, CHARACTER_SKIN)][marker - MARKER_SKIN];
    if (marker < MARKER_IRIS)
        return sHairColors[ADMG_GetCharacterChoice(look, CHARACTER_HAIR_COLOR)][marker - MARKER_HAIR];
    if (marker < MARKER_EYE_WHITE)
        return sIrisColors[ADMG_GetCharacterChoice(look, CHARACTER_EYE_COLOR)][marker - MARKER_IRIS];
    if (marker < MARKER_CLOTH)
        return sEyeWhiteColors[marker - MARKER_EYE_WHITE];

    group = (marker - MARKER_CLOTH) / CLOTH_SHADES;
    if (group != 0)
        firstCloth = NextClothColor(nextCloth, group - 1);
    return sClothColors[firstCloth][group][(marker - MARKER_CLOTH) % CLOTH_SHADES];
}

static void LoadPart(struct Drawing *drawing, u32 id, const struct CharacterPart *source, u32 firstCloth, u32 nextCloth)
{
    struct LoadedPart *part = &drawing->parts[id];
    u32 i;

    if (source->tiles == NULL)
        return;
    part->tiles = source->tiles;
    part->width = source->width / 8;
    for (i = 1; i < ARRAY_COUNT(part->colors); i++)
        part->colors[i] = FindColor(drawing, PaintColor(drawing->look, source->palette[i], firstCloth, nextCloth));
}

static void LoadHead(struct Drawing *drawing)
{
    const struct CharacterLook *look = drawing->look;
    u32 hair = ADMG_GetCharacterChoice(look, CHARACTER_HAIR);
    u32 hat = ADMG_GetCharacterChoice(look, CHARACTER_HAT);
    u32 hairTie = ADMG_GetCharacterChoice(look, CHARACTER_HAIR_TIE_COLOR);
    u32 hatColor = ADMG_GetCharacterChoice(look, CHARACTER_HAT_COLOR);
    u32 hatTrim = ADMG_GetCharacterChoice(look, CHARACTER_HAT_TRIM_COLOR);
    u32 i;

    LoadPart(drawing, PART_HEAD, &sHead, 0, 0);
    LoadPart(drawing, PART_EYES, &sEyes[ADMG_GetCharacterChoice(look, CHARACTER_EYES)], 0, 0);
    // Being bald and having no hat have rows without pictures, which LoadPart skips
    for (i = 0; i < HAIR_LAYER_COUNT; i++)
        LoadPart(drawing, PART_HAIR + i, &sHair[hair][i], hairTie, NextClothColor(hairTie, 1));
    for (i = 0; i < HAT_LAYER_COUNT; i++)
        LoadPart(drawing, PART_HAT + i, &sHats[hat][i], hatColor, hatTrim);
}

static void LoadBody(struct Drawing *drawing)
{
    const struct CharacterLook *look = drawing->look;
    u32 gender = ADMG_GetCharacterChoice(look, CHARACTER_GENDER);
    u32 top = ADMG_GetCharacterChoice(look, CHARACTER_TOP_COLOR);
    u32 pants = ADMG_GetCharacterChoice(look, CHARACTER_PANTS_COLOR);
    u32 shoes = ADMG_GetCharacterChoice(look, CHARACTER_SHOES_COLOR);
    u32 trim = ADMG_GetCharacterChoice(look, CHARACTER_TRIM_COLOR);

    LoadPart(drawing, PART_BODY, &sBodies[gender], 0, 0);
    switch (ADMG_GetCharacterChoice(look, CHARACTER_CLOTHES))
    {
    case CHARACTER_CLOTHES_SHIRT:
        LoadPart(drawing, PART_CLOTHES, &sClothes[CLOTHES_PANTS][gender], pants, 0);
        LoadPart(drawing, PART_CLOTHES + 1, &sClothes[CLOTHES_SHOES][gender], shoes, 0);
        LoadPart(drawing, PART_CLOTHES + 2, &sClothes[CLOTHES_SHIRT][gender], top, 0);
        break;
    case CHARACTER_CLOTHES_GI:
        LoadPart(drawing, PART_CLOTHES, &sClothes[CLOTHES_GI][gender], top, trim);
        break;
    case CHARACTER_CLOTHES_DRESS:
        // Girls don't wear the apron, so it gets the dress's color
        LoadPart(drawing, PART_CLOTHES, &sClothes[CLOTHES_DRESS][gender], top, gender == FEMALE ? top : trim);
        break;
    }

    // The gi and the dress are single parts, the dress's with shoes painted in, so shoes of a picked color go over them
    if (ADMG_GetCharacterChoice(look, CHARACTER_CLOTHES) != CHARACTER_CLOTHES_SHIRT && IsShoeColorPicked(look))
        LoadPart(drawing, PART_CLOTHES + 1, &sClothes[CLOTHES_SHOES][gender], shoes, 0);
}

static struct Drawing *StartDrawing(const struct CharacterLook *look)
{
    struct Drawing *drawing = AllocZeroed(sizeof(*drawing));

    drawing->look = look;
    LoadHead(drawing);
    return drawing;
}

// A bit for each pixel that isn't transparent, spread over the pixel's four
static u32 GetShownPixels(u32 pixels)
{
    pixels |= pixels >> 2;
    pixels |= pixels >> 1;
    return (pixels & 0x11111111) * 0xF;
}

// Draws part of a sheet where the mask, if there is one, is transparent. Empty pixels are skipped eight at a time.
static void DrawPart(u8 *dest, u32 destSize, const struct LoadedPart *part, const struct LoadedPart *mask,
                     u32 left, u32 top, u32 width, u32 height, s32 destX, s32 destY)
{
    u32 right = min(left + width, part->width * 8), firstTile = left / 8, lastTile = (right - 1) / 8;
    u32 firstShown = ~0u << (left % 8 * 4), lastShown = ~0u >> ((7 - (right - 1) % 8) * 4);
    const u8 *colors = part->colors;
    u32 y = destY < 0 ? -destY : 0;

    if (part->tiles == NULL || left >= right)
        return;
    height = min((s32)height, (s32)destSize - destY);
    for (; (s32)y < (s32)height; y++)
    {
        const u32 *tiles = &part->tiles[((top + y) / 8 * part->width + firstTile) * 8 + (top + y) % 8];
        u8 *row = &dest[(destY + (s32)y) * (s32)destSize + destX - (s32)(left % 8)];
        u32 tile;

        for (tile = firstTile; tile <= lastTile; tile++, tiles += 8, row += 8)
        {
            u32 pixels = *tiles;
            u8 *pixel = row;

            if (pixels == 0)
                continue;
            if (tile == firstTile)
                pixels &= firstShown;
            if (tile == lastTile)
                pixels &= lastShown;
            if (mask != NULL && tile < mask->width)
                pixels &= ~GetShownPixels(mask->tiles[((top + y) / 8 * mask->width + tile) * 8 + (top + y) % 8]);
            for (; pixels != 0; pixels >>= 4, pixel++)
            {
                u32 color = pixels & 0xF;

                if (color != 0)
                    *pixel = colors[color];
            }
        }
    }
}

static void DrawHeadLayer(struct Drawing *drawing, u8 *dest, u32 destSize, u32 id, u32 column, u32 x, u32 y)
{
    const struct LoadedPart *mask = &drawing->parts[PART_HAT + HAT_MASK];

    if (id != PART_HAIR + HAIR_MAIN || mask->tiles == NULL)
        mask = NULL;
    DrawPart(dest, destSize, &drawing->parts[id], mask, column * HEAD_SIZE, 0, HEAD_SIZE, HEAD_SIZE, x, y);
}

static void DrawHead(struct Drawing *drawing, u8 *dest, u32 destSize, u32 column, u32 x, u32 y)
{
    DrawHeadLayer(drawing, dest, destSize, PART_HEAD, column, x, y);
    DrawHeadLayer(drawing, dest, destSize, PART_EYES, column == HEAD_LOWERED ? DOWN : column, x, y);
    DrawHeadLayer(drawing, dest, destSize, PART_HAIR + HAIR_MAIN, column, x, y);
    DrawHeadLayer(drawing, dest, destSize, PART_HAT + HAT_MAIN, column, x, y);
    DrawHeadLayer(drawing, dest, destSize, PART_HAIR + HAIR_FRONT, column, x, y);
}

// Draws part of the pose's cell, moved up
static void DrawMoved(u8 *frame, const struct LoadedPart *part, const struct Pose *pose, u32 left, u32 top, u32 width, u32 height, s32 up)
{
    DrawPart(frame, FRAME_SIZE, part, NULL, pose->column * FRAME_SIZE + left, pose->direction * FRAME_SIZE + top, width, height, left, (s32)top - up);
}

// How far the rider moves at this column when a wheel is up
static s32 GetLean(const struct Bend *bend, s32 x)
{
    s32 toRear = min(max(x - 13, 0), 12);
    s32 twelfths = bend->front * (12 - toRear) + bend->rear * toRear;
    s32 up = (twelfths + 6) / 12;

    if (twelfths % 12 == 6 && up % 2 != 0) // halves round to even numbers
        up--;
    return up;
}

static void DrawWheelUp(u8 *frame, const struct LoadedPart *part, const struct Pose *pose)
{
    u32 x, end;

    DrawMoved(frame, part, pose, 0, 28, 19, 12, pose->bend.front);
    DrawMoved(frame, part, pose, 19, 28, 21, 12, pose->bend.rear);
    for (x = 8; x < 31; x = end)
    {
        s32 up = GetLean(&pose->bend, x);

        for (end = x + 1; end < 31 && GetLean(&pose->bend, end) == up; end++)
            ;
        DrawMoved(frame, part, pose, x, 0, end - x, 29, up);
    }
}

static void DrawBothWheelsUp(u8 *frame, const struct LoadedPart *part, const struct Pose *pose)
{
    const struct Bend *bend = &pose->bend;
    u32 i;

    DrawMoved(frame, part, pose, 0, 31, FRAME_SIZE, 9, bend->up);
    DrawMoved(frame, part, pose, 0, 0, FRAME_SIZE, 31, bend->up - bend->squash + bend->stretch);
    for (i = 1; i <= bend->stretch; i++)
        DrawMoved(frame, part, pose, 0, 31, FRAME_SIZE, 1, bend->up + i);
}

// The last rows' outline is lighter, which needs a layer of its own
static void DrawShining(struct Drawing *drawing, u8 *frame, const struct LoadedPart *part, const struct Pose *pose)
{
    u32 black = FindColor(drawing, RGB_BLACK), shine = FindColor(drawing, COLOR_SHINE);
    u32 i, bottom;

    memset(drawing->layer, 0, sizeof(drawing->layer));
    DrawBothWheelsUp(drawing->layer, part, pose);
    for (i = FRAME_SIZE * FRAME_SIZE; i > 0 && drawing->layer[i - 1] == 0; i--)
        ;
    bottom = (i + FRAME_SIZE - 1) / FRAME_SIZE;
    for (i = 0; i < bottom * FRAME_SIZE; i++)
    {
        if (drawing->layer[i] == black && i >= (bottom - min(bottom, pose->bend.shine)) * FRAME_SIZE)
            frame[i] = shine;
        else if (drawing->layer[i] != 0)
            frame[i] = drawing->layer[i];
    }
}

static void DrawBodyLayer(struct Drawing *drawing, u8 *frame, u32 id, const struct Pose *pose)
{
    const struct LoadedPart *part = &drawing->parts[id];

    if (part->tiles == NULL)
        return;
    if (pose->bend.front != 0 || pose->bend.rear != 0)
        DrawWheelUp(frame, part, pose);
    else if (pose->bend.shine != 0)
        DrawShining(drawing, frame, part, pose);
    else if (pose->bend.up != 0 || pose->bend.squash != 0)
        DrawBothWheelsUp(frame, part, pose);
    else
        DrawMoved(frame, part, pose, 0, 0, FRAME_SIZE, FRAME_SIZE, 0);
}

static void DrawProp(struct Drawing *drawing, u8 *frame, const struct Pose *pose, u32 first, u32 last)
{
    if (pose->prop >= first && pose->prop <= last)
        DrawPart(frame, FRAME_SIZE, &drawing->parts[PART_PROPS], NULL, (pose->prop - 1) * FRAME_SIZE, 0, FRAME_SIZE, FRAME_SIZE, 0, 0);
}

static void DrawFrame(struct Drawing *drawing, u8 *frame, const struct Pose *pose)
{
    u32 headX = 10 + pose->headX, headY = 10 + pose->headY;
    u32 i;

    DrawHeadLayer(drawing, frame, FRAME_SIZE, PART_HAIR + HAIR_BACK, pose->head, headX, headY);
    DrawProp(drawing, frame, pose, PROP_WHEEL, PROP_SURF_SIDE);
    for (i = PART_BODY; i < PART_HEAD; i++)
        DrawBodyLayer(drawing, frame, i, pose);
    DrawProp(drawing, frame, pose, PROP_CAN_FRONT, PROP_CAN_SIDE_POURING);
    DrawHead(drawing, frame, FRAME_SIZE, pose->head, headX, headY);
    DrawProp(drawing, frame, pose, PROP_BALL_HELD, PROP_BALL_UP);
}

static void CountColor(struct Drawing *drawing, u32 color, u32 weight)
{
    if (color == 0)
        return;
    if (drawing->counts[color] == 0)
    {
        drawing->left[drawing->leftCount++] = color;
        drawing->mergedInto[color] = color;
    }
    drawing->counts[color] += weight;
}

// count ^ 0.35, times 2 ^ 24
static u32 GetPictureWeight(u32 count)
{
    u32 bit = 31 - __builtin_clz(count);
    u32 fraction = (count << (16 - bit)) - (1 << 16);
    const u32 *weights = &sWeightFractions[fraction >> 10];
    u32 weight = weights[0] + (((weights[1] - weights[0]) * (fraction & 0x3FF)) >> 10);

    return ((u64)weight * sWeightPowers[bit]) >> 8;
}

static u32 GetColorDistance(struct Drawing *drawing, u32 into, u32 gone)
{
    const struct Merge *a = &drawing->merges[into], *b = &drawing->merges[gone];
    s32 red = a->red - b->red, green = a->green - b->green, blue = a->blue - b->blue;
    u32 distance = 2 * red * red + 4 * green * green + 3 * blue * blue;

    if ((drawing->flags[gone] & COLOR_IS_SKIN) && !(drawing->flags[into] & COLOR_IS_SKIN))
        distance *= 9;
    return distance;
}

// Makes this the color to merge another one into, if it's the closest so far. Colors only go into ones that
// are at least as common, or kept.
static void TryMerge(struct Drawing *drawing, u32 into, u32 gone, bool32 isPicture)
{
    struct Merge *merge = &drawing->merges[gone];
    u32 count = drawing->counts[gone], distance;

    if (into == gone || (count > drawing->counts[into] && !(drawing->flags[into] & COLOR_IS_KEPT)))
        return;
    distance = GetColorDistance(drawing, into, gone);
    if (distance > merge->distance || (distance == merge->distance && drawing->merges[into].order > drawing->merges[merge->into].order))
        return;
    merge->distance = distance;
    merge->into = into;
    // How much the change would show
    merge->cost = isPicture ? (u64)distance * GetPictureWeight(count) : (u64)distance * distance * count;
}

static void FindMerge(struct Drawing *drawing, u32 gone, bool32 isPicture)
{
    struct Merge *merge = &drawing->merges[gone];
    u32 i;

    merge->cost = CANT_MERGE;
    merge->distance = ~0u;
    merge->into = 0;
    if (drawing->flags[gone] & COLOR_IS_KEPT)
        return;
    for (i = 0; i < drawing->leftCount; i++)
        TryMerge(drawing, drawing->left[i], gone, isPicture);
}

static void StartMerging(struct Drawing *drawing, bool32 isPicture)
{
    u32 i;

    for (i = 0; i < drawing->leftCount; i++)
    {
        u32 color = drawing->colors[drawing->left[i]];
        struct Merge *merge = &drawing->merges[drawing->left[i]];

        merge->order = i;
        merge->red = GET_R(color) * 255 / 31;
        merge->green = GET_G(color) * 255 / 31;
        merge->blue = GET_B(color) * 255 / 31;
    }
    for (i = 0; i < drawing->leftCount; i++)
        FindMerge(drawing, drawing->left[i], isPicture);
}

static void MergeClosestColors(struct Drawing *drawing, bool32 isPicture)
{
    const struct Merge *merges = drawing->merges;
    u32 i, j, into, gone = drawing->left[0];

    for (i = 1; i < drawing->leftCount; i++)
    {
        u32 color = drawing->left[i];

        if (merges[color].cost < merges[gone].cost
         || (merges[color].cost == merges[gone].cost && merges[merges[color].into].order < merges[merges[gone].into].order))
            gone = color;
    }
    into = merges[gone].into;

    drawing->counts[into] += drawing->counts[gone];
    drawing->mergedInto[gone] = into;
    for (i = 0, j = 0; i < drawing->leftCount; i++)
    {
        if (drawing->left[i] != gone)
            drawing->left[j++] = drawing->left[i];
    }
    drawing->leftCount = j;

    for (i = 0; i < drawing->leftCount; i++)
    {
        u32 color = drawing->left[i];

        if (color == into || merges[color].into == gone)
            FindMerge(drawing, color, isPicture);
        else if (!(drawing->flags[color] & COLOR_IS_KEPT))
            TryMerge(drawing, into, color, isPicture);
    }
}

// Merges the counted colors until they fit a palette. Afterwards mergedInto holds each color's place in it.
static void MakePalette(struct Drawing *drawing, u16 *palette, bool32 isPicture)
{
    u8 counted[MAX_COLORS], places[MAX_COLORS];
    u32 i, j, countedCount = drawing->leftCount;

    memcpy(counted, drawing->left, countedCount);
    if (countedCount > 15)
        StartMerging(drawing, isPicture);
    while (drawing->leftCount > 15)
        MergeClosestColors(drawing, isPicture);

    memset(palette, 0, PLTT_SIZE_4BPP);
    for (i = 0; i < drawing->leftCount; i++)
    {
        u32 color = drawing->colors[drawing->left[i]];

        for (j = i; j > 0 && palette[j] > color; j--)
            palette[j + 1] = palette[j];
        palette[j + 1] = color;
    }
    for (i = 0; i < countedCount; i++)
    {
        u32 color = counted[i];

        while (drawing->mergedInto[color] != color)
            color = drawing->mergedInto[color];
        for (j = 1; j < drawing->leftCount && palette[j] != drawing->colors[color]; j++)
            ;
        places[i] = j;
    }
    for (i = 0; i < countedCount; i++)
        drawing->mergedInto[counted[i]] = places[i];

    memset(drawing->counts, 0, sizeof(drawing->counts));
    drawing->leftCount = 0;
}

static u32 PackPixels(const u8 *mergedInto, u32 pixels)
{
    return mergedInto[pixels & 0xFF] | (mergedInto[(pixels >> 8) & 0xFF] << 4)
         | (mergedInto[(pixels >> 16) & 0xFF] << 8) | (mergedInto[pixels >> 24] << 12);
}

static void WriteTiles(struct Drawing *drawing, u8 *tiles, const u8 *source, u32 sourceWidth, u32 width, u32 height)
{
    u32 x, y;

    for (y = 0; y < height; y++)
    {
        const u32 *pixels = (const u32 *)&source[y * sourceWidth];
        u32 *row = (u32 *)&tiles[y / 8 * width * 4 + y % 8 * 4];

        for (x = 0; x < width; x += 8, pixels += 2, row += 8)
        {
            if ((pixels[0] | pixels[1]) == 0)
                *row = 0;
            else
                *row = PackPixels(drawing->mergedInto, pixels[0]) | (PackPixels(drawing->mergedInto, pixels[1]) << 16);
        }
    }
}

// Makes mergedInto each color's closest shade in the underwater palette
static void UseUnderwaterPalette(struct Drawing *drawing)
{
    static const u8 sShades[] = {8, 7, 7, 7, 6, 6, 5, 5, 9, 9};
    u32 i;

    for (i = 1; i <= drawing->colorCount; i++)
    {
        u32 color = drawing->colors[i];
        u32 brightness = GET_R(color) + GET_G(color) + GET_B(color);

        drawing->mergedInto[i] = brightness == 0 ? 15 : sShades[brightness / 10];
    }
}

static void CountFrame(struct Drawing *drawing, const u8 *frame)
{
    u32 i;

    for (i = 0; i < FRAME_SIZE * FRAME_SIZE; i += 4)
    {
        u32 pixels = *(const u32 *)&frame[i];

        for (; pixels != 0; pixels >>= 8)
            CountColor(drawing, pixels & 0xFF, 1);
    }
}

// Skin colors merge into each other where they can, so faces don't turn gray or take a hair or clothes color
static void FlagSkinColors(struct Drawing *drawing)
{
    const u16 *skin = sSkinColors[ADMG_GetCharacterChoice(drawing->look, CHARACTER_SKIN)];
    u32 i;

    // All but the last, which is the darker of the two outlines
    for (i = 0; i < ARRAY_COUNT(sSkinColors[0]) - 1; i++)
        drawing->flags[FindColor(drawing, skin[i])] |= COLOR_IS_SKIN;
}

static void WriteFrames(struct Drawing *drawing, u8 *tiles, u32 firstPose, u32 count, u32 width, u32 cropY)
{
    u32 i, cropX = width == 16 ? 12 : 4;

    for (i = 0; i < count; i++)
    {
        const u8 *frame = &drawing->frames[firstPose + i][cropY * FRAME_SIZE + cropX];

        WriteTiles(drawing, &tiles[i * width * 32 / 2], frame, FRAME_SIZE, width, 32);
    }
}

void ADMG_DrawStandingCharacter(const struct CharacterLook *look, struct StandingCharacter *character)
{
    struct Drawing *drawing = StartDrawing(look);
    u32 i;

    LoadBody(drawing);
    for (i = 0; i < CHARACTER_STANDING_FRAMES; i++)
    {
        DrawFrame(drawing, drawing->frames[i], &sPoses[POSES_WALK + i]);
        CountFrame(drawing, drawing->frames[i]);
    }
    FlagSkinColors(drawing);
    MakePalette(drawing, character->palette, FALSE);
    WriteFrames(drawing, character->tiles[0], POSES_WALK, CHARACTER_STANDING_FRAMES, 16, 5);
    Free(drawing);
}

void ADMG_DrawCharacterSprites(const struct CharacterLook *look, struct CharacterSprites *sprites)
{
    struct Drawing *drawing = StartDrawing(look);
    u32 i;

    LoadBody(drawing);
    LoadPart(drawing, PART_PROPS, &sProps, 0, 0);
    for (i = 0; i < POSES_COUNT; i++)
    {
        DrawFrame(drawing, drawing->frames[i], &sPoses[i]);
        if (i < POSES_DIVE)
            CountFrame(drawing, drawing->frames[i]);
    }
    FlagSkinColors(drawing);
    MakePalette(drawing, sprites->palette, FALSE);

    WriteFrames(drawing, sprites->walk[0], POSES_WALK, CHARACTER_WALK_FRAMES, 16, 5);
    WriteFrames(drawing, sprites->bike[0], POSES_BIKE, CHARACTER_BIKE_FRAMES, 32, 4);
    WriteFrames(drawing, sprites->watering[0], POSES_WATERING, CHARACTER_WATERING_FRAMES, 32, 5);
    WriteFrames(drawing, sprites->surf[0], POSES_SURF, CHARACTER_SURF_FRAMES, 32, 0);
    WriteFrames(drawing, sprites->fishing[0], POSES_FISHING, CHARACTER_FISHING_FRAMES, 32, 4);
    WriteFrames(drawing, sprites->fieldMove[0], POSES_FIELD_MOVE, CHARACTER_FIELD_MOVE_FRAMES, 32, 5);
    UseUnderwaterPalette(drawing);
    WriteFrames(drawing, sprites->dive[0], POSES_DIVE, CHARACTER_DIVE_FRAMES, 32, 7);
    Free(drawing);
}

static void LoadPictureBody(struct Drawing *drawing)
{
    const struct CharacterLook *look = drawing->look;
    u8 *colors = drawing->parts[PART_BODY].colors;
    u32 clothes = ADMG_GetCharacterChoice(look, CHARACTER_CLOTHES);
    u32 top = ADMG_GetCharacterChoice(look, CHARACTER_TOP_COLOR);
    u32 pants = clothes == CHARACTER_CLOTHES_SHIRT ? ADMG_GetCharacterChoice(look, CHARACTER_PANTS_COLOR) : top;
    u32 shoes = ADMG_GetCharacterChoice(look, CHARACTER_SHOES_COLOR);
    u32 bag = ADMG_GetCharacterChoice(look, CHARACTER_BAG_COLOR);
    u32 i;

    LoadPart(drawing, PART_BODY, &sPictureBodies[ADMG_GetCharacterChoice(look, CHARACTER_GENDER)], 0, 0);
    for (i = 0; i < 4; i++)
        colors[BODY_SKIN + i] = FindColor(drawing, sSkinColors[ADMG_GetCharacterChoice(look, CHARACTER_SKIN)][i]);
    colors[BODY_TOP] = FindColor(drawing, sClothColors[top][0][0]);
    colors[BODY_TOP_SHADE] = FindColor(drawing, sClothColors[top][0][2]);
    colors[BODY_PANTS] = FindColor(drawing, sPantsColors[pants][0]);
    colors[BODY_PANTS_SHADE] = FindColor(drawing, sPantsColors[pants][1]);
    colors[BODY_SHOES] = FindColor(drawing, sClothColors[shoes][0][0]);
    if (ADMG_IsCharacterBarefoot(look))
        colors[BODY_SHOES] = colors[BODY_SKIN];

    if (look->choices[CHARACTER_BAG_COLOR] == bag)
    {
        colors[BODY_BAG] = FindColor(drawing, sClothColors[bag][0][0]);
        colors[BODY_BAG_SHADE] = FindColor(drawing, sClothColors[bag][0][2]);
    }
    else if (IsTopGreen(look))
    {
        colors[BODY_BAG] = colors[BODY_RED];
        colors[BODY_BAG_SHADE] = colors[BODY_RED_SHADE];
    }
}

static bool32 IsTop(const struct Drawing *drawing, u32 x, u32 y)
{
    u32 pixel = drawing->body[y * PICTURE_SIZE + x];

    return pixel == BODY_TOP || pixel == BODY_TOP_SHADE;
}

static bool32 IsPants(const struct Drawing *drawing, u32 x, u32 y)
{
    u32 pixel = drawing->body[y * PICTURE_SIZE + x];

    return pixel == BODY_PANTS || pixel == BODY_PANTS_SHADE;
}

// The bodies' gloves are drawn in the top's colors
static bool32 IsGlove(const struct Drawing *drawing, u32 gender, u32 x, u32 y)
{
    if (y < 24 || y > 45 || !IsTop(drawing, x, y))
        return FALSE;
    if (gender == FEMALE)
        return (y <= 35 && x <= 15) || x >= 36;
    return (y >= 35 && x <= 21) || ((y == 31 || y == 32) && x >= 42) || (y >= 33 && y <= 37 && x >= 36);
}

static void DrawPictureBody(struct Drawing *drawing)
{
    const struct LoadedPart *body = &drawing->parts[PART_BODY];
    u32 gender = ADMG_GetCharacterChoice(drawing->look, CHARACTER_GENDER);
    const u16 *gloves = sClothColors[ADMG_GetCharacterChoice(drawing->look, CHARACTER_GLOVES_COLOR)][0];
    u32 x, y;

    for (y = 0; y < PICTURE_SIZE; y++)
    {
        for (x = 0; x < PICTURE_SIZE; x++)
        {
            u32 pixel = (body->tiles[y / 8 * PICTURE_SIZE + (x & ~7) + y % 8] >> (x % 8 * 4)) & 0xF;

            if (pixel == 0)
                continue;
            drawing->body[y * PICTURE_SIZE + x] = pixel;
            if (IsGlove(drawing, gender, x, y))
                drawing->picture[y * PICTURE_SIZE + x] = FindColor(drawing, gloves[pixel == BODY_TOP ? 0 : 2]);
            else
                drawing->picture[y * PICTURE_SIZE + x] = body->colors[pixel];
        }
    }
}

static void DrawBareLegs(struct Drawing *drawing, u32 y)
{
    const struct LoadedPart *body = &drawing->parts[PART_BODY];
    u32 x;

    for (x = 0; x < PICTURE_SIZE; x++)
    {
        u32 shade = drawing->body[y * PICTURE_SIZE + x] == BODY_PANTS ? 1 : 2;

        if (IsPants(drawing, x, y))
            drawing->picture[y * PICTURE_SIZE + x] = body->colors[BODY_SKIN + shade];
    }
}

// Shorts to the knee, and a belt
static void DrawGi(struct Drawing *drawing)
{
    bool32 isGirl = ADMG_GetCharacterChoice(drawing->look, CHARACTER_GENDER) == FEMALE;
    u32 trim = ADMG_GetCharacterChoice(drawing->look, CHARACTER_TRIM_COLOR);
    u32 x, y;

    for (y = isGirl ? 48 : 52; y < 58; y++)
        DrawBareLegs(drawing, y);
    for (y = 36; y < 38; y++)
    {
        for (x = 24; x < 36; x++)
        {
            if (IsTop(drawing, x, y))
                drawing->picture[y * PICTURE_SIZE + x] = FindColor(drawing, sClothColors[trim][0][0]);
        }
    }
}

// left and right are the legs' outer edges
static void DrawDressRow(struct Drawing *drawing, s32 y, s32 left, s32 right)
{
    const u8 *colors = drawing->parts[PART_BODY].colors;
    const u16 *trim = sClothColors[ADMG_GetCharacterChoice(drawing->look, CHARACTER_TRIM_COLOR)][0];
    bool32 isGirl = ADMG_GetCharacterChoice(drawing->look, CHARACTER_GENDER) == FEMALE;
    u32 black = FindColor(drawing, RGB_BLACK);
    u8 *row = &drawing->picture[y * PICTURE_SIZE];
    // In tenths of a pixel
    s32 middle = (left + right - 1) * 5;
    s32 apron = isGirl ? -90 : min(45, 20 + (y - 36) * 3); // half its width
    s32 x;

    if (row[left - 1] == 0)
        row[left - 1] = black;
    if (row[right + 1] == 0)
        row[right + 1] = black;
    for (x = left; x <= right; x++)
    {
        s32 fromMiddle = abs(x * 10 - middle);
        bool32 isFold = (y > 41 && (x == left + 2 || x == right - 4)) || x > right - 3
                     || (isGirl && y > 39 && x == left + (right - left) / 2);

        if (y == 50)
            row[x] = black;
        else if (fromMiddle <= apron && y < 47)
            row[x] = FindColor(drawing, trim[x * 10 > middle + apron - 20 || y == 46 ? 2 : 0]);
        else if (y == 49 || isFold || (fromMiddle <= apron + 10 && y < 48))
            row[x] = colors[BODY_TOP_SHADE];
        else
            row[x] = colors[BODY_TOP];
    }
}

static void DrawDress(struct Drawing *drawing)
{
    u32 left, right, y;

    for (y = 24; y < 58; y++)
    {
        for (left = 0; left < PICTURE_SIZE && !IsPants(drawing, left, y); left++)
            ;
        if (left == PICTURE_SIZE)
            continue;
        for (right = PICTURE_SIZE - 1; !IsPants(drawing, right, y); right--)
            ;
        if (y > 50)
            DrawBareLegs(drawing, y);
        else
            DrawDressRow(drawing, y, left, right);
    }
}

static void FlagPictureColors(struct Drawing *drawing, bool32 isBody)
{
    static const u8 sKept[] = {BODY_TOP, BODY_TOP_SHADE, BODY_PANTS, BODY_PANTS_SHADE, BODY_SHOES, BODY_RED};
    const u8 *colors = drawing->parts[PART_BODY].colors;
    u32 gloves = ADMG_GetCharacterChoice(drawing->look, CHARACTER_GLOVES_COLOR);
    u32 iris = ADMG_GetCharacterChoice(drawing->look, CHARACTER_EYE_COLOR);
    u32 i;

    FlagSkinColors(drawing);
    for (i = 0; i < ARRAY_COUNT(sIrisColors[iris]); i++)
        drawing->flags[FindColor(drawing, sIrisColors[iris][i])] |= COLOR_IS_SKIN;
    if (!isBody)
        return;
    for (i = 0; i < ARRAY_COUNT(sKept); i++)
        drawing->flags[colors[sKept[i]]] |= COLOR_IS_KEPT;
    drawing->flags[FindColor(drawing, sClothColors[gloves][0][0])] |= COLOR_IS_KEPT;
}

static void WritePictureRows(struct Drawing *drawing, u8 *tiles, u16 *palette, u32 top, u32 bottom)
{
    bool32 isBody = top != 0;
    u32 x, y;

    FlagPictureColors(drawing, isBody);
    for (y = top; y < bottom; y++)
    {
        for (x = 0; x < PICTURE_SIZE; x++)
        {
            bool32 isArm = isBody && y < 45 && (x < 22 || x > 35);

            // The arms are thin, so their colors count for more
            CountColor(drawing, drawing->picture[y * PICTURE_SIZE + x], isArm ? 4 : 1);
        }
    }
    MakePalette(drawing, palette, TRUE);
    WriteTiles(drawing, &tiles[top * PICTURE_SIZE / 2], &drawing->picture[top * PICTURE_SIZE], PICTURE_SIZE, PICTURE_SIZE, bottom - top);
}

void ADMG_DrawCharacterPicture(const struct CharacterLook *look, struct CharacterPicture *picture)
{
    struct Drawing *drawing = StartDrawing(look);
    u32 clothes = ADMG_GetCharacterChoice(look, CHARACTER_CLOTHES);
    u32 headX = ADMG_GetCharacterChoice(look, CHARACTER_GENDER) == FEMALE ? 18 : 20, headY = 7;

    LoadPictureBody(drawing);
    DrawHeadLayer(drawing, drawing->picture, PICTURE_SIZE, PART_HAIR + HAIR_BACK, DOWN, headX, headY);
    DrawPictureBody(drawing);
    if (clothes == CHARACTER_CLOTHES_GI)
        DrawGi(drawing);
    else if (clothes == CHARACTER_CLOTHES_DRESS)
        DrawDress(drawing);
    DrawHead(drawing, drawing->picture, PICTURE_SIZE, DOWN, headX, headY);

    WritePictureRows(drawing, picture->tiles, picture->headPalette, 0, CHARACTER_PICTURE_HEAD_HEIGHT);
    WritePictureRows(drawing, picture->tiles, picture->bodyPalette, CHARACTER_PICTURE_HEAD_HEIGHT, PICTURE_SIZE);
    Free(drawing);
}
