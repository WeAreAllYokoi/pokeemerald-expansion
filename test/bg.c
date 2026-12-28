#include "global.h"
#include "bg.h"
#include "test/test.h"

TEST("Tiles are loaded only into a background that is set up")
{
    static const u32 sTiles[8] = {0};
    static const struct BgTemplate sTemplate = {.bg = 3, .charBaseIndex = 3, .mapBaseIndex = 31, .priority = 3};

    ResetBgsAndClearDma3BusyFlags(0);
    EXPECT_EQ(LoadBgTiles(3, sTiles, sizeof(sTiles), 0), 0xFFFF);
    InitBgFromTemplate(&sTemplate);
    EXPECT_NE(LoadBgTiles(3, sTiles, sizeof(sTiles), 0), 0xFFFF);
    HideBg(3);
    EXPECT_NE(LoadBgTiles(3, sTiles, sizeof(sTiles), 0), 0xFFFF);
    EXPECT_EQ(LoadBgTiles(4, sTiles, sizeof(sTiles), 0), 0xFFFF);
    ResetBgsAndClearDma3BusyFlags(0);
}
