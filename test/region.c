#include "global.h"
#include "admg_region.h"
#include "admg_state.h"
#include "admg_trainer.h"
#include "battle_setup.h"
#include "data.h"
#include "event_data.h"
#include "item.h"
#include "string_util.h"
#include "constants/characters.h"
#include "constants/flags.h"
#include "constants/items.h"
#include "constants/vars.h"
#include "test/kanto.h"
#include "test/overworld_script.h"
#include "test/region.h"
#include "test/test.h"

asm(".pushsection .rodata\n"
    ".global ADMG_TestRegion_ResetScript\n"
    "ADMG_TestRegion_ResetScript:\n"
    "setflag " STR(FLAG_TEST_REGION_HIDE_RIVAL) "\n"
    "end\n"
    ".popsection\n");

#define FLAG_OTHER_REGION   ADMG_REGION_FLAG(0, 1)
#define VAR_OTHER_REGION    ADMG_REGION_VAR(0, 0)

TEST("A region a hack adds is set up once per save")
{
    ADMG_InitRegionalEventData();
    EXPECT(!FlagGet(FLAG_TEST_REGION_HIDE_RIVAL));
    EXPECT_EQ(ADMG_InitRegionalContent(REGION_PALDEA), ADMG_REGION_INITIALIZED);
    EXPECT(ADMG_IsRegionInitialized(REGION_PALDEA));
    EXPECT(FlagGet(FLAG_TEST_REGION_HIDE_RIVAL));
    FlagClear(FLAG_TEST_REGION_HIDE_RIVAL);
    EXPECT_EQ(ADMG_InitRegionalContent(REGION_PALDEA), ADMG_REGION_ALREADY_INITIALIZED);
    EXPECT(!FlagGet(FLAG_TEST_REGION_HIDE_RIVAL));
}

TEST("A region without a slot can't be set up or started over")
{
    EXPECT_EQ(ADMG_GetRegionSlot(REGION_NONE), ADMG_REGION_SLOTS);
    EXPECT_EQ(ADMG_InitRegionalContent(REGION_GALAR), ADMG_REGION_INIT_REFUSED);
    EXPECT_EQ(ADMG_RestartRegionalContent(REGION_GALAR), ADMG_REGION_INIT_REFUSED);
}

TEST("Each region has at most one slot, and Hoenn and Kanto have none")
{
    for (u32 slot = 0; slot < ADMG_REGION_SLOTS; slot++)
    {
        if (gADMG_Regions[slot].region != REGION_NONE)
            EXPECT_EQ(ADMG_GetRegionSlot(gADMG_Regions[slot].region), slot);
    }
    EXPECT_EQ(ADMG_GetRegionSlot(REGION_HOENN), ADMG_REGION_SLOTS);
    EXPECT_EQ(ADMG_GetRegionSlot(REGION_KANTO), ADMG_REGION_SLOTS);
}

TEST("Starting an added region over leaves every other region alone")
{
    TEST_INIT_KANTO();
    EXPECT_EQ(ADMG_InitRegionalContent(REGION_PALDEA), ADMG_REGION_INITIALIZED);
    FlagSet(FLAG_BADGE01_GET);
    FlagSet(ADMG_KANTO_FLAG_BADGE01_GET);
    FlagSet(FLAG_OTHER_REGION);
    VarSet(VAR_OTHER_REGION, 7);
    FlagSet(FLAG_TEST_REGION_MET_RIVAL);
    FlagSet(FLAG_TEST_REGION_HIDDEN);
    VarSet(VAR_TEST_REGION_STORY, 0x12345);
    SetTrainerFlag(TRAINER_TEST_REGION_RIVAL);
    StringCopy_PlayerName(gADMG_RegionStates[ADMG_TEST_REGION_SLOT].rivalName, COMPOUND_STRING("SILVER"));
    EXPECT(AddBagItem(ITEM_LETTER, 1));

    EXPECT_EQ(ADMG_RestartRegionalContent(REGION_PALDEA), ADMG_REGION_INITIALIZED);

    EXPECT(ADMG_IsRegionInitialized(REGION_PALDEA));
    EXPECT(FlagGet(FLAG_TEST_REGION_HIDE_RIVAL));
    EXPECT(!FlagGet(FLAG_TEST_REGION_MET_RIVAL));
    EXPECT(!FlagGet(FLAG_TEST_REGION_HIDDEN));
    EXPECT_EQ(VarGet(VAR_TEST_REGION_STORY), 0);
    EXPECT(!HasTrainerBeenFought(TRAINER_TEST_REGION_RIVAL));
    EXPECT_EQ(gADMG_RegionStates[ADMG_TEST_REGION_SLOT].rivalName[0], EOS);
    EXPECT(!CheckBagHasItem(ITEM_LETTER, 1));

    EXPECT(ADMG_IsRegionInitialized(REGION_KANTO));
    EXPECT(FlagGet(FLAG_BADGE01_GET));
    EXPECT(FlagGet(ADMG_KANTO_FLAG_BADGE01_GET));
    EXPECT(FlagGet(FLAG_OTHER_REGION));
    EXPECT_EQ(VarGet(VAR_OTHER_REGION), 7);
}

TEST("Starting Hoenn or Kanto over leaves an added region alone")
{
    enum Region region;
    PARAMETRIZE { region = REGION_HOENN; }
    PARAMETRIZE { region = REGION_KANTO; }

    TEST_INIT_KANTO();
    EXPECT_EQ(ADMG_InitRegionalContent(REGION_PALDEA), ADMG_REGION_INITIALIZED);
    FlagSet(FLAG_TEST_REGION_MET_RIVAL);
    VarSet(VAR_TEST_REGION_STORY, 3);
    SetTrainerFlag(TRAINER_TEST_REGION_LEADER);

    EXPECT_EQ(ADMG_RestartRegionalContent(region), ADMG_REGION_INITIALIZED);

    EXPECT(ADMG_IsRegionInitialized(REGION_PALDEA));
    EXPECT(FlagGet(FLAG_TEST_REGION_MET_RIVAL));
    EXPECT_EQ(VarGet(VAR_TEST_REGION_STORY), 3);
    EXPECT(HasTrainerBeenFought(TRAINER_TEST_REGION_LEADER));
}

TEST("Starting Hoenn over takes the PokéNav only if no added region is set up")
{
    bool32 setUp;
    PARAMETRIZE { setUp = FALSE; }
    PARAMETRIZE { setUp = TRUE; }

    TEST_INIT_KANTO();
    if (setUp)
        EXPECT_EQ(ADMG_InitRegionalContent(REGION_PALDEA), ADMG_REGION_INITIALIZED);
    FlagSet(FLAG_SYS_POKENAV_GET);

    EXPECT_EQ(ADMG_RestartRegionalContent(REGION_HOENN), ADMG_REGION_INITIALIZED);

    EXPECT_EQ(FlagGet(FLAG_SYS_POKENAV_GET), setUp);
}

TEST("A new day clears only an added region's daily flags")
{
    ADMG_InitRegionalEventData();
    FlagSet(FLAG_TEST_REGION_DAILY);
    FlagSet(ADMG_REGION_DAILY_FLAG(ADMG_TEST_REGION_SLOT, ADMG_REGION_DAILY_FLAGS - 1));
    FlagSet(FLAG_TEST_REGION_HIDE_RIVAL);

    ClearDailyFlags();

    EXPECT(!FlagGet(FLAG_TEST_REGION_DAILY));
    EXPECT(!FlagGet(ADMG_REGION_DAILY_FLAG(ADMG_TEST_REGION_SLOT, ADMG_REGION_DAILY_FLAGS - 1)));
    EXPECT(FlagGet(FLAG_TEST_REGION_HIDE_RIVAL));
}

TEST("Every flag and variable of the added regions has storage of its own")
{
    u32 count = 0;
    ADMG_InitRegionalEventData();
    for (u32 id = ADMG_REGION_FLAGS_FIRST; id <= ADMG_REGION_FLAGS_LAST; id++)
        FlagSet(id);
    for (u32 id = ADMG_REGION_HIDDEN_ITEM_FLAGS_FIRST; id <= ADMG_REGION_HIDDEN_ITEM_FLAGS_LAST; id++)
        FlagSet(id);
    for (u32 slot = 0; slot < ADMG_REGION_SLOTS; slot++)
    {
        for (u32 i = 0; i < ARRAY_COUNT(gADMG_RegionStates[slot].flags); i++)
            count += gADMG_RegionStates[slot].flags[i] == 0xFF;
        for (u32 i = 0; i < ARRAY_COUNT(gADMG_RegionStates[slot].hiddenItemFlags); i++)
            count += gADMG_RegionStates[slot].hiddenItemFlags[i] == 0xFF;
    }
    EXPECT_EQ(count, ADMG_REGION_SLOTS * (ADMG_REGION_FLAGS + ADMG_REGION_HIDDEN_ITEM_FLAGS) / 8);

    for (u32 id = ADMG_REGION_VARS_FIRST; id <= ADMG_REGION_VARS_LAST; id++)
        VarSet(id, id);
    for (u32 id = ADMG_REGION_VARS_FIRST; id <= ADMG_REGION_VARS_LAST; id++)
        EXPECT_EQ(VarGet(id), id);
    ADMG_InitRegionalEventData();
}

TEST("Consecutive variables can't cross from one added region into the next")
{
    EXPECT(ADMG_GetVarSpan(ADMG_REGION_VAR(0, ADMG_REGION_VARS - 2), 2) != NULL);
    EXPECT(ADMG_GetVarSpan(ADMG_REGION_VAR(0, ADMG_REGION_VARS - 2), 3) == NULL);
}

TEST("Scripts read and write an added region's flags and variables")
{
    ADMG_InitRegionalEventData();
    RUN_OVERWORLD_SCRIPT(
        setflag FLAG_TEST_REGION_MET_RIVAL;
        setvar VAR_TEST_REGION_STORY, 5;
        addvar VAR_TEST_REGION_STORY, 1;
        copyvar VAR_RESULT, VAR_TEST_REGION_STORY;
    );
    EXPECT(FlagGet(FLAG_TEST_REGION_MET_RIVAL));
    EXPECT_EQ(VarGet(VAR_RESULT), 6);
}

TEST("An added region's trainers have their own rows and defeat flags")
{
    struct ADMG_TrainerRef ref;
    u32 flagId;

    ADMG_InitRegionalEventData();
    EXPECT(ADMG_TryResolveTrainer(TRAINER_TEST_REGION_LEADER, &ref));
    EXPECT_EQ(ref.owner, ADMG_TRAINER_REGION);
    EXPECT_EQ(StringCompare(GetTrainerNameFromId(TRAINER_TEST_REGION_RIVAL), COMPOUND_STRING("RIVAL")), 0);
    EXPECT_EQ(StringCompare(GetTrainerNameFromId(TRAINER_TEST_REGION_LEADER), COMPOUND_STRING("LEADER")), 0);
    EXPECT(ADMG_TryGetTrainerDefeatFlagId(TRAINER_TEST_REGION_LEADER, &flagId));
    EXPECT_EQ(flagId, ADMG_REGION_FLAGS_FIRST + ADMG_TEST_REGION_SLOT * ADMG_REGION_FLAGS + ADMG_REGION_STORY_FLAGS + 2);

    SetTrainerFlag(TRAINER_TEST_REGION_LEADER);
    EXPECT(HasTrainerBeenFought(TRAINER_TEST_REGION_LEADER));
    EXPECT(!HasTrainerBeenFought(TRAINER_TEST_REGION_RIVAL));

    EXPECT(ADMG_IsRegionTrainerId(TRAINER_TEST_REGION_RIVAL));
    EXPECT(!ADMG_IsRegionTrainerId(TRAINER_TEST_REGION_RIVAL - 1));
    EXPECT(!ADMG_IsRegionTrainerId(TRAINER_TEST_REGION_LEADER + 1));
    EXPECT(!ADMG_IsRegionTrainerId(ADMG_REGION_TRAINER(0, 0)));
}
