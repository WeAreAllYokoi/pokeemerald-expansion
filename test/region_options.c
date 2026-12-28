#include "global.h"
#include "admg_feature_policies.h"
#include "admg_region.h"
#include "event_data.h"
#include "field_move.h"
#include "pokeblock.h"
#include "pokemon.h"
#include "region_johto.h"
#include "safari_zone.h"
#include "sound.h"
#include "wild_encounter.h"
#include "constants/field_move.h"
#include "constants/safaris.h"
#include "constants/songs.h"
#include "test/kanto.h"
#include "test/test.h"

TEST("OW_REGION_HM_BADGES picks whose badges count in Johto and changes nothing in Hoenn")
{
    u32 setting, region, hoenn;
    PARAMETRIZE { setting = REGION_HM_BADGES_REGION; region = TRUE;  hoenn = FALSE; }
    PARAMETRIZE { setting = REGION_HM_BADGES_EITHER; region = TRUE;  hoenn = TRUE;  }
    PARAMETRIZE { setting = REGION_HM_BADGES_HOENN;  region = FALSE; hoenn = TRUE;  }

    ADMG_InitRegionalEventData();
    FlagClear(FLAG_BADGE02_GET); // Set by the last setting's run
    TEST_FEATURE_SETTING(ADMG_SETTING_REGION_HM_BADGES, setting);

    TEST_STAND_ON_MAP(MAP_ROUTE29_HNS);
    EXPECT(!IsFieldMoveUnlocked(FIELD_MOVE_FLASH));
    FlagSet(FLAG_JOHTO_BADGE01_GET);
    EXPECT_EQ(IsFieldMoveUnlocked(FIELD_MOVE_FLASH), region);
    TEST_STAND_ON_MAP(MAP_ROUTE101);
    EXPECT(!IsFieldMoveUnlocked(FIELD_MOVE_FLASH));

    FlagClear(FLAG_JOHTO_BADGE01_GET);
    FlagSet(FLAG_BADGE02_GET);
    EXPECT(IsFieldMoveUnlocked(FIELD_MOVE_FLASH));
    TEST_STAND_ON_MAP(MAP_ROUTE29_HNS);
    EXPECT_EQ(IsFieldMoveUnlocked(FIELD_MOVE_FLASH), hoenn);
}

TEST("OW_REGION_HM_BADGES picks whose seventh badge lets the player cross whirlpools")
{
    u32 setting, region, hoenn;
    PARAMETRIZE { setting = REGION_HM_BADGES_REGION; region = TRUE;  hoenn = FALSE; }
    PARAMETRIZE { setting = REGION_HM_BADGES_EITHER; region = TRUE;  hoenn = TRUE;  }
    PARAMETRIZE { setting = REGION_HM_BADGES_HOENN;  region = FALSE; hoenn = TRUE;  }

    ADMG_InitRegionalEventData();
    FlagClear(FLAG_BADGE07_GET); // Set by the last setting's run
    TEST_FEATURE_SETTING(ADMG_SETTING_REGION_HM_BADGES, setting);

    TEST_STAND_ON_MAP(MAP_ROUTE29_HNS);
    EXPECT(!HasWhirlpoolBadge());
    FlagSet(FLAG_JOHTO_BADGE07_GET);
    EXPECT_EQ(HasWhirlpoolBadge(), region);
    FlagClear(FLAG_JOHTO_BADGE07_GET);
    FlagSet(FLAG_BADGE07_GET);
    EXPECT_EQ(HasWhirlpoolBadge(), hoenn);
}

TEST("OW_REGION_HM_BADGES changes nothing in Kanto")
{
    u32 setting;
    PARAMETRIZE { setting = REGION_HM_BADGES_REGION; }
    PARAMETRIZE { setting = REGION_HM_BADGES_EITHER; }
    PARAMETRIZE { setting = REGION_HM_BADGES_HOENN; }

    TEST_INIT_KANTO();
    FlagClear(FLAG_BADGE02_GET);
    TEST_FEATURE_SETTING(ADMG_SETTING_REGION_HM_BADGES, setting);
    TEST_FEATURE_SETTING(ADMG_SETTING_KANTO_HM_BADGES, KANTO_HM_BADGES_KANTO);
    TEST_STAND_ON_MAP(MAP_PALLET_TOWN);
    FlagSet(FLAG_BADGE02_GET);
    EXPECT(!IsFieldMoveUnlocked(FIELD_MOVE_FLASH));
    FlagSet(ADMG_KANTO_FLAG_BADGE01_GET);
    EXPECT(IsFieldMoveUnlocked(FIELD_MOVE_FLASH));
}

TEST("An added region with FireRed's kind of layouts goes by Hoenn's badges, not Kanto's, when Hoenn's count there")
{
    struct MapLayout layout;

    TEST_INIT_KANTO();
    FlagClear(FLAG_BADGE02_GET);
    TEST_FEATURE_SETTING(ADMG_SETTING_REGION_HM_BADGES, REGION_HM_BADGES_HOENN);
    TEST_STAND_ON_MAP(MAP_ROUTE29_HNS);
    layout = *gMapHeader.mapLayout;
    layout.isFrlg = TRUE;
    gMapHeader.mapLayout = &layout;
    FlagSet(ADMG_KANTO_FLAG_BADGE01_GET);
    EXPECT(!IsFieldMoveUnlocked(FIELD_MOVE_FLASH));
    FlagSet(FLAG_BADGE02_GET);
    EXPECT(IsFieldMoveUnlocked(FIELD_MOVE_FLASH));
    TEST_STAND_ON_MAP(MAP_ROUTE29_HNS);
}

TEST("OW_REGION_TIME_ENCOUNTERS can make Johto follow OW_TIME_OF_DAY_ENCOUNTERS")
{
    u32 setting, whenOff;
    PARAMETRIZE { setting = REGION_TIME_ENCOUNTERS_ALWAYS; whenOff = TRUE;  }
    PARAMETRIZE { setting = REGION_TIME_ENCOUNTERS_FOLLOW; whenOff = FALSE; }

    ADMG_TestClearFeaturePolicies(); // Turned off by the last setting's run
    ADMG_TestTurnOnFeaturePolicy(ADMG_POLICY_TIME_ENCOUNTERS);
    TEST_FEATURE_SETTING(ADMG_SETTING_REGION_TIME_ENCOUNTERS, setting);
    EXPECT(ADMG_MapHasTimeEncounters(MAP_ROUTE29_HNS));
    EXPECT(!ADMG_MapHasTimeEncounters(MAP_ROUTE101));
    ADMG_TestTurnOffFeaturePolicy(ADMG_POLICY_TIME_ENCOUNTERS);
    EXPECT_EQ(ADMG_MapHasTimeEncounters(MAP_ROUTE29_HNS), whenOff);
    EXPECT(!ADMG_MapHasTimeEncounters(MAP_ROUTE101));
}

TEST("OW_REGION_CREDITS picks Johto's credits or Emerald's, with their music")
{
    TEST_STAND_ON_MAP(MAP_ROUTE29_HNS);
    TEST_FEATURE_SETTING(ADMG_SETTING_REGION_CREDITS, REGION_CREDITS_REGION);
    EXPECT(ADMG_GetRegionWithCredits() == ADMG_GetCurrentAddedRegion());
    EXPECT_EQ(ADMG_GetCreditsSong(ADMG_REGION_SONG_CREDITS, MUS_CREDITS), ADMG_GetRegionSong(ADMG_REGION_SONG_CREDITS, MUS_CREDITS));
    EXPECT_NE(ADMG_GetCreditsSong(ADMG_REGION_SONG_CREDITS, MUS_CREDITS), MUS_CREDITS);

    TEST_FEATURE_SETTING(ADMG_SETTING_REGION_CREDITS, REGION_CREDITS_EMERALD);
    EXPECT(ADMG_GetRegionWithCredits() == NULL);
    EXPECT_EQ(ADMG_GetCreditsSong(ADMG_REGION_SONG_CREDITS, MUS_CREDITS), MUS_CREDITS);
    EXPECT_EQ(ADMG_GetCreditsSong(ADMG_REGION_SONG_THE_END, MUS_END), MUS_END);
    EXPECT_NE(ADMG_GetRegionSong(ADMG_REGION_SONG_VS_WILD, MUS_VS_WILD), MUS_VS_WILD); // Only the credits change
}

TEST("OW_RADIO_REGIONS lets the radio play in Hoenn and Kanto too")
{
    u32 setting, elsewhere;
    PARAMETRIZE { setting = RADIO_REGIONS_JOHTO; elsewhere = FALSE; }
    PARAMETRIZE { setting = RADIO_REGIONS_ALL;   elsewhere = TRUE;  }

    TEST_FEATURE_SETTING(ADMG_SETTING_RADIO_REGIONS, setting);
    TEST_STAND_ON_MAP(MAP_ROUTE29_HNS);
    EXPECT(IsRadioInRange());
    TEST_STAND_ON_MAP(MAP_ROUTE101);
    EXPECT_EQ(IsRadioInRange(), elsewhere);
    TEST_STAND_ON_MAP(MAP_PALLET_TOWN);
    EXPECT_EQ(IsRadioInRange(), elsewhere);
}

TEST("The radio stops when the player leaves the map, and leaves the map's own variables alone")
{
    ADMG_InitRegionalEventData();
    VarSet(VAR_TEMP_F, 5);
    VarSet(VAR_RADIO_MUSIC, MUS_HG_RADIO_MARCH);
    EXPECT_EQ(VarGet(VAR_TEMP_F), 5);
    EXPECT_EQ(VarGet(VAR_RADIO_MUSIC), MUS_HG_RADIO_MARCH);
    ClearTempFieldEventData();
    EXPECT_EQ(VarGet(VAR_RADIO_MUSIC), 0);
}

TEST("OW_HEADBUTT_TREES lets trees outside Johto be headbutted, without Johto's lesson")
{
    u32 setting, elsewhere;
    PARAMETRIZE { setting = HEADBUTT_TREES_JOHTO; elsewhere = FALSE; }
    PARAMETRIZE { setting = HEADBUTT_TREES_ALL;   elsewhere = TRUE;  }

    ADMG_InitRegionalEventData();
    TEST_FEATURE_SETTING(ADMG_SETTING_HEADBUTT_TREES, setting);
    ZeroPlayerPartyMons();
    CreateMon(&gParties[B_TRAINER_PLAYER][0], SPECIES_WOBBUFFET, 5, 0, OTID_STRUCT_PLAYER_ID);
    SetMonMoveSlot(&gParties[B_TRAINER_PLAYER][0], MOVE_HEADBUTT, 0);

    TEST_STAND_ON_MAP(MAP_ROUTE101);
    EXPECT_EQ(AreHeadbuttTreesHere(), elsewhere);
    EXPECT_EQ(GetHeadbuttUser(), 0);

    TEST_STAND_ON_MAP(MAP_ROUTE29_HNS);
    EXPECT(AreHeadbuttTreesHere());
    EXPECT_EQ(GetHeadbuttUser(), PARTY_SIZE);
    FlagSet(FLAG_JOHTO_LEARNED_HEADBUTT);
    EXPECT_EQ(GetHeadbuttUser(), 0);
}

TEST("OW_SAFARI_FEEDER_BONUS picks the Safari Zones whose feeders give perfect IVs")
{
    u32 setting, mapId, event, perfect;
    PARAMETRIZE { setting = SAFARI_FEEDER_BONUS_JOHTO; mapId = MAP_SAFARI_ZONE_SOUTH; event = SAFARI_EVENT_HOENN; perfect = FALSE; }
    PARAMETRIZE { setting = SAFARI_FEEDER_BONUS_JOHTO; mapId = MAP_ROUTE29_HNS;       event = SAFARI_EVENT_JOHTO; perfect = TRUE;  }
    PARAMETRIZE { setting = SAFARI_FEEDER_BONUS_ALL;   mapId = MAP_SAFARI_ZONE_SOUTH; event = SAFARI_EVENT_HOENN; perfect = TRUE;  }
    PARAMETRIZE { setting = SAFARI_FEEDER_BONUS_ALL;   mapId = MAP_ROUTE29_HNS;       event = SAFARI_EVENT_JOHTO; perfect = TRUE;  }
    PARAMETRIZE { setting = SAFARI_FEEDER_BONUS_NONE;  mapId = MAP_SAFARI_ZONE_SOUTH; event = SAFARI_EVENT_HOENN; perfect = FALSE; }
    PARAMETRIZE { setting = SAFARI_FEEDER_BONUS_NONE;  mapId = MAP_ROUTE29_HNS;       event = SAFARI_EVENT_JOHTO; perfect = FALSE; }

    struct Pokemon *mon = &gParties[B_TRAINER_OPPONENT_A][0];
    u32 perfectIvs = 0;

    ASSUME(!OW_DISABLE_POKEFEEDERS);
    ASSUME(GetSpeciesAbility(SPECIES_PIKACHU, 2) != ABILITY_NONE);
    TEST_FEATURE_SETTING(ADMG_SETTING_SAFARI_FEEDER_BONUS, setting);
    TEST_STAND_ON_MAP(mapId);
    gSaveBlock1Ptr->pokeblocks[0] = (struct Pokeblock){.color = PBLOCK_CLR_RED, .spicy = 50, .feel = 20};
    ADMG_ResetSafari();
    EnterSafariMode(event);
    SafariZoneActivatePokeblockFeeder(0);

    // Only the bonus gives the Hidden Ability, so no Pokémon can count without it
    for (u32 i = 0; i < 4; i++)
    {
        CreateWildMon(SPECIES_PIKACHU, 20);
        if (GetMonData(mon, MON_DATA_HP_IV) == MAX_PER_STAT_IVS && GetMonData(mon, MON_DATA_ATK_IV) == MAX_PER_STAT_IVS
         && GetMonData(mon, MON_DATA_SPEED_IV) == MAX_PER_STAT_IVS && GetMonData(mon, MON_DATA_ABILITY_NUM) == 2)
            perfectIvs++;
    }
    ADMG_ResetSafari();
    EXPECT_EQ(perfectIvs, perfect ? 4 : 0);
}
