#ifndef GUARD_TEXT_WINDOW_H
#define GUARD_TEXT_WINDOW_H

// The frames that OPTION offers for text boxes, where the first one is TYPE1. Saves hold these numbers in 5 bits, so add
// new ones just before the count, up to 32 in all, and never move or remove one.
enum WindowFrame
{
    WINDOW_FRAME_TYPE_1 = 0,
    WINDOW_FRAME_TYPE_2 = 1,
    WINDOW_FRAME_TYPE_3 = 2,
    WINDOW_FRAME_TYPE_4 = 3,
    WINDOW_FRAME_TYPE_5 = 4,
    WINDOW_FRAME_TYPE_6 = 5,
    WINDOW_FRAME_TYPE_7 = 6,
    WINDOW_FRAME_TYPE_8 = 7,
    WINDOW_FRAME_TYPE_9 = 8,
    WINDOW_FRAME_TYPE_10 = 9,
    WINDOW_FRAME_TYPE_11 = 10,
    WINDOW_FRAME_TYPE_12 = 11,
    WINDOW_FRAME_TYPE_13 = 12,
    WINDOW_FRAME_TYPE_14 = 13,
    WINDOW_FRAME_TYPE_15 = 14,
    WINDOW_FRAME_TYPE_16 = 15,
    WINDOW_FRAME_TYPE_17 = 16,
    WINDOW_FRAME_TYPE_18 = 17,
    WINDOW_FRAME_TYPE_19 = 18,
    WINDOW_FRAME_TYPE_20 = 19,
    WINDOW_FRAMES_COUNT,
};

struct TilesPal
{
    const u8 *tiles;
    const u16 *pal;
};

extern const u8 gTextWindowFrame1_Gfx[];
extern const u16 gTextWindowFrame1_Pal[];

const struct TilesPal *GetWindowFrameTilesPal(u8 id);
void LoadMessageBoxGfx(u8 windowId, u16 destOffset, u8 palOffset);
void LoadStdWindowGfx(u8 windowId, u16 tileStart, u8 palette);
void LoadSignBoxGfx(u8 windowId, u16 destOffset, u8 palOffset);
void LoadWindowGfx(u8 windowId, u8 frameId, u16 destOffset, u8 palOffset);
void LoadUserWindowBorderGfx(u8 windowId, u16 destOffset, u8 palOffset);
void LoadUserWindowBorderGfx_(u8 windowId, u16 destOffset, u8 palOffset);
void LoadUserWindowBorderGfxOnBg(u8 bg, u16 destOffset, u8 palOffset);
void DrawTextBorderOuter(u8 windowId, u16 tileNum, u8 palNum);
void DrawTextBorderInner(u8 windowId, u16 tileNum, u8 palNum);
void rbox_fill_rectangle(u8 windowId);
const u16 *GetTextWindowPalette(u8 id);
const u16 *GetOverworldTextboxPalettePtr(void);
void LoadSignPostWindowFrameGfx(void);
void LoadDexNavWindowGfx(u8 windowId, u16 destOffset, u8 palOffset);

#endif // GUARD_TEXT_WINDOW_H
