#include "global.h"
#include "admg_feature_settings.h"
#include "admg_state.h"
#include "event_data.h"
#include "field_move.h"
#include "config/overworld.h"
#include "constants/field_move.h"
#include "constants/flags.h"
#include "constants/maps.h"
#include "test/kanto.h"
#include "test/test.h"

TEST("HM badge check in Kanto respects ADMG_SETTING_KANTO_HM_BADGES")
{
    TEST_STAND_ON_MAP(MAP_PALLET_TOWN);
    TEST_INIT_KANTO();

    // KANTO_HM_BADGES_KANTO requires Kanto Badge 2.
    TEST_FEATURE_SETTING(ADMG_SETTING_KANTO_HM_BADGES, KANTO_HM_BADGES_KANTO);
    EXPECT(!IsFieldMoveUnlocked(FIELD_MOVE_CUT));
    FlagSet(FLAG_BADGE01_GET);
    EXPECT(!IsFieldMoveUnlocked(FIELD_MOVE_CUT));
    FlagSet(ADMG_KANTO_FLAG_BADGE01_GET);
    EXPECT(!IsFieldMoveUnlocked(FIELD_MOVE_CUT));
    FlagSet(ADMG_KANTO_FLAG_BADGE02_GET);
    EXPECT(IsFieldMoveUnlocked(FIELD_MOVE_CUT));

    // KANTO_HM_BADGES_EITHER accepts either Kanto Badge 2 or Hoenn Badge 1.
    TEST_FEATURE_SETTING(ADMG_SETTING_KANTO_HM_BADGES, KANTO_HM_BADGES_EITHER);
    FlagClear(ADMG_KANTO_FLAG_BADGE02_GET);
    FlagSet(FLAG_BADGE01_GET);
    EXPECT(IsFieldMoveUnlocked(FIELD_MOVE_CUT));
    FlagClear(FLAG_BADGE01_GET);
    FlagSet(ADMG_KANTO_FLAG_BADGE02_GET);
    EXPECT(IsFieldMoveUnlocked(FIELD_MOVE_CUT));

    // KANTO_HM_BADGES_HOENN uses Hoenn's badge order only.
    TEST_FEATURE_SETTING(ADMG_SETTING_KANTO_HM_BADGES, KANTO_HM_BADGES_HOENN);
    FlagClear(FLAG_BADGE01_GET);
    FlagSet(ADMG_KANTO_FLAG_BADGE02_GET);
    EXPECT(!IsFieldMoveUnlocked(FIELD_MOVE_CUT));
    FlagSet(FLAG_BADGE01_GET);
    EXPECT(IsFieldMoveUnlocked(FIELD_MOVE_CUT));
}

TEST("HM badge check in Hoenn uses Hoenn badges regardless of Kanto badges")
{
    TEST_STAND_ON_MAP(MAP_LITTLEROOT_TOWN);

    FlagSet(ADMG_KANTO_FLAG_BADGE02_GET);
    EXPECT(!IsFieldMoveUnlocked(FIELD_MOVE_CUT));

    FlagSet(FLAG_BADGE01_GET);
    EXPECT(IsFieldMoveUnlocked(FIELD_MOVE_CUT));
}
