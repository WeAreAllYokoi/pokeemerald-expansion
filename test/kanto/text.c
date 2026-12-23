#include "global.h"
#include "admg_state.h"
#include "battle_message.h"
#include "event_data.h"
#include "string_util.h"
#include "strings.h"
#include "constants/characters.h"
#include "constants/flags.h"
#include "constants/maps.h"
#include "test/kanto.h"
#include "test/test.h"

TEST("RIVAL placeholder uses Kanto rival name or GREEN/RED in Kanto")
{
    TEST_STAND_ON_MAP(MAP_PALLET_TOWN);

    gSaveBlock2Ptr->playerGender = MALE;
    ADMG_RIVAL_NAME[0] = EOS;
    StringExpandPlaceholders(gStringVar4, COMPOUND_STRING("{RIVAL}"));
    EXPECT_EQ(StringCompare(gStringVar4, COMPOUND_STRING("GREEN")), 0);

    gSaveBlock2Ptr->playerGender = FEMALE;
    StringExpandPlaceholders(gStringVar4, COMPOUND_STRING("{RIVAL}"));
    EXPECT_EQ(StringCompare(gStringVar4, COMPOUND_STRING("RED")), 0);

    StringCopy_PlayerName(ADMG_RIVAL_NAME, COMPOUND_STRING("BLUE"));
    StringExpandPlaceholders(gStringVar4, COMPOUND_STRING("{RIVAL}"));
    EXPECT_EQ(StringCompare(gStringVar4, COMPOUND_STRING("BLUE")), 0);
}

TEST("RIVAL placeholder uses GREEN in a Kanto that has just been initialized")
{
    TEST_INIT_KANTO();
    TEST_STAND_ON_MAP(MAP_PALLET_TOWN);
    gSaveBlock2Ptr->playerGender = MALE;
    StringExpandPlaceholders(gStringVar4, COMPOUND_STRING("{RIVAL}"));
    EXPECT_EQ(StringCompare(gStringVar4, COMPOUND_STRING("GREEN")), 0);
}

TEST("RIVAL placeholder uses MAY/BRENDAN in Hoenn")
{
    TEST_STAND_ON_MAP(MAP_LITTLEROOT_TOWN);
    StringCopy_PlayerName(ADMG_RIVAL_NAME, COMPOUND_STRING("BLUE"));

    gSaveBlock2Ptr->playerGender = MALE;
    StringExpandPlaceholders(gStringVar4, COMPOUND_STRING("{RIVAL}"));
    EXPECT_EQ(StringCompare(gStringVar4, COMPOUND_STRING("MAY")), 0);

    gSaveBlock2Ptr->playerGender = FEMALE;
    StringExpandPlaceholders(gStringVar4, COMPOUND_STRING("{RIVAL}"));
    EXPECT_EQ(StringCompare(gStringVar4, COMPOUND_STRING("BRENDAN")), 0);
}

TEST("REGION placeholder expands to KANTO in Kanto and HOENN in Hoenn")
{
    TEST_STAND_ON_MAP(MAP_PALLET_TOWN);
    StringExpandPlaceholders(gStringVar4, COMPOUND_STRING("{REGION}"));
    EXPECT_EQ(StringCompare(gStringVar4, gText_Kanto), 0);

    TEST_STAND_ON_MAP(MAP_LITTLEROOT_TOWN);
    StringExpandPlaceholders(gStringVar4, COMPOUND_STRING("{REGION}"));
    EXPECT_EQ(StringCompare(gStringVar4, gText_Hoenn), 0);
}

TEST("PC creator placeholder uses Bill in Kanto and Lanette in Hoenn")
{
    static const u8 sPcCreatorSrc[] = { PLACEHOLDER_BEGIN, B_TXT_PC_CREATOR_NAME, EOS };
    u8 buf[32];

    TEST_STAND_ON_MAP(MAP_PALLET_TOWN);
    FlagClear(ADMG_KANTO_FLAG_SYS_PC_LANETTE);
    FlagSet(FLAG_SYS_PC_LANETTE);
    BattleStringExpandPlaceholders(sPcCreatorSrc, buf, sizeof(buf));
    EXPECT_EQ(StringCompare(buf, COMPOUND_STRING("someone's")), 0);

    FlagSet(ADMG_KANTO_FLAG_SYS_PC_LANETTE);
    BattleStringExpandPlaceholders(sPcCreatorSrc, buf, sizeof(buf));
    EXPECT_EQ(StringCompare(buf, COMPOUND_STRING("BILL's")), 0);

    TEST_STAND_ON_MAP(MAP_LITTLEROOT_TOWN);
    FlagClear(FLAG_SYS_PC_LANETTE);
    FlagSet(ADMG_KANTO_FLAG_SYS_PC_LANETTE);
    BattleStringExpandPlaceholders(sPcCreatorSrc, buf, sizeof(buf));
    EXPECT_EQ(StringCompare(buf, COMPOUND_STRING("someone's")), 0);

    FlagSet(FLAG_SYS_PC_LANETTE);
    BattleStringExpandPlaceholders(sPcCreatorSrc, buf, sizeof(buf));
    EXPECT_EQ(StringCompare(buf, COMPOUND_STRING("LANETTE's")), 0);
}
