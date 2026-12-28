#include "global.h"
#include "bg.h"
#include "credits_frlg.h"
#include "field_screen_effect.h"
#include "main.h"
#include "overworld.h"
#include "palette.h"
#include "text.h"
#include "window.h"
#include "constants/maps.h"
#include "test/test.h"

extern const u8 gCreditsString_Go_Ichinose[];
extern const u8 gCreditsString_Nicola_Pratt_Barlow_Shellie_Dow_Anthony_Howitt_Naoko_Saeki_Kyoko_Onishi[];

TEST("Windows get their own tiles when tile space is handed out automatically")
{
    static const struct BgTemplate sBgTemplate = { .bg = 0, .charBaseIndex = 0, .mapBaseIndex = 31 };
    static const struct WindowTemplate sWindowTemplates[] =
    {
        { .bg = 0, .width = 8, .height = 8 },
        { .bg = 0, .width = 10, .height = 10 },
        DUMMY_WIN_TEMPLATE,
    };
    u32 first, second, third;

    ResetBgsAndClearDma3BusyFlags(TRUE);
    InitBgsFromTemplates(0, &sBgTemplate, 1);
    InitWindows(sWindowTemplates);
    first = GetWindowAttribute(0, WINDOW_BASE_BLOCK);
    second = GetWindowAttribute(1, WINDOW_BASE_BLOCK);

    // Tile 0 is kept for the empty background.
    EXPECT_EQ(first, 1);
    EXPECT_EQ(second, first + 8 * 8);

    // A removed window's tiles are used again.
    RemoveWindow(0);
    third = AddWindow(&sWindowTemplates[0]);
    EXPECT_EQ(GetWindowAttribute(third, WINDOW_BASE_BLOCK), first);

    // Asking for more tiles than are left is still refused.
    EXPECT_EQ(BgTileAllocOpUnchecked(0, 0, 0x400, 0), -1);

    FreeAllWindowBuffers();
    ResetBgsAndClearDma3BusyFlags(FALSE);
}

TEST("A single free tile is found when tile space is handed out automatically")
{
    static const struct BgTemplate sBgTemplate = { .bg = 0, .charBaseIndex = 0, .mapBaseIndex = 31 };

    ResetBgsAndClearDma3BusyFlags(TRUE);
    InitBgsFromTemplates(0, &sBgTemplate, 1);

    EXPECT_EQ(BgTileAllocOpUnchecked(0, 0, 1, 0), 1);
    BgTileAllocOp(0, 1, 1, 1);
    EXPECT_EQ(BgTileAllocOpUnchecked(0, 0, 1, 0), 2);

    // Background 1 isn't set up, so it has no tiles to give.
    EXPECT_EQ(BgTileAllocOpUnchecked(1, 0, 1, 0), -1);
    EXPECT_EQ(BgTileAllocOpUnchecked(1, 0, 1, 2), 0);

    ResetBgsAndClearDma3BusyFlags(FALSE);
}

TEST("Kanto's credits scroll over the map each scene names")
{
    MapId map = MAP_UNDEFINED;
    u8 state = 0;

    PARAMETRIZE { map = MAP_ROUTE25; }
    PARAMETRIZE { map = MAP_VERMILION_CITY; }
    PARAMETRIZE { map = MAP_LITTLEROOT_TOWN; }
    PARAMETRIZE { map = FIRST_ADDED_MAP; }

    const struct CreditsOverworldCmd script[] =
    {
        CREDITSOVWLDLOADMAP(map, 9, 7, 1),
        CREDITSOVWLDSCROLL(1, -1, 0x0500),
        CREDITSOVWLDEND,
    };

    EXPECT(script[2].unk_2 < 0);
    Overworld_DoScrollSceneForCredits(&state, script);
    Overworld_DoScrollSceneForCredits(&state, script);
    gFieldCallback2 = NULL;
    gPaletteFade.bufferTransferDisabled = FALSE;

    EXPECT_EQ(gSaveBlock1Ptr->location.mapId, map);
    EXPECT_EQ(gSaveBlock1Ptr->pos.x, 9);
    EXPECT_EQ(gSaveBlock1Ptr->pos.y, 7);
}

TEST("The longest lists of names fit in Kanto's credits")
{
    const u32 bandHeight = 86; // from the first line down to the end of the dark band
    const u32 lineHeight = GetFontAttribute(FONT_NORMAL, FONTATTR_MAX_LETTER_HEIGHT);

    EXPECT_EQ(GetCreditsLineSpacing(gCreditsString_Go_Ichinose), 0);
    EXPECT_LE(6 * (lineHeight + GetCreditsLineSpacing(gCreditsString_Nicola_Pratt_Barlow_Shellie_Dow_Anthony_Howitt_Naoko_Saeki_Kyoko_Onishi)), bandHeight);
}
