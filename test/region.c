#include "global.h"
#include "admg_feature_settings.h"
#include "admg_region.h"
#include "admg_region_menus.h"
#include "admg_state.h"
#include "admg_trainer.h"
#include "battle_setup.h"
#include "battle.h"
#include "berry.h"
#include "data.h"
#include "easy_chat.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "field_move.h"
#include "item.h"
#include "overworld.h"
#include "pokemon.h"
#include "region_map.h"
#include "regions.h"
#include "sound.h"
#include "string_util.h"
#include "task.h"
#include "constants/berry.h"
#include "constants/characters.h"
#include "constants/easy_chat.h"
#include "constants/event_objects.h"
#include "constants/flags.h"
#include "constants/heal_locations.h"
#include "constants/items.h"
#include "constants/pokedex.h"
#include "constants/region_map_sections.h"
#include "constants/songs.h"
#include "constants/species.h"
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

TEST("Starting Hoenn over resets every berry tree but Johto's")
{
    u32 noRegionsTree = BERRY_TREES_JOHTO_FIRST + BERRY_TREES_JOHTO_COUNT;

    ADMG_InitRegionalEventData();
    PlantBerryTree(BERRY_TREE_ROUTE_123_RAWST, BERRY_ID_ORAN, BERRY_STAGE_BERRIES, FALSE);
    PlantBerryTree(BERRY_TREES_JOHTO_FIRST, BERRY_ID_ORAN, BERRY_STAGE_BERRIES, FALSE);
    PlantBerryTree(noRegionsTree - 1, BERRY_ID_ORAN, BERRY_STAGE_BERRIES, FALSE);
    PlantBerryTree(noRegionsTree, BERRY_ID_ORAN, BERRY_STAGE_BERRIES, FALSE);

    EXPECT_EQ(ADMG_RestartRegionalContent(REGION_HOENN), ADMG_REGION_INITIALIZED);

    EXPECT_EQ(GetBerryTypeByBerryTreeId(BERRY_TREE_ROUTE_123_RAWST), BERRY_ID_RAWST); // Hoenn plants its own again
    EXPECT_EQ(GetStageByBerryTreeId(BERRY_TREES_JOHTO_FIRST), BERRY_STAGE_BERRIES);
    EXPECT_EQ(GetStageByBerryTreeId(noRegionsTree - 1), BERRY_STAGE_BERRIES);
    EXPECT_EQ(GetStageByBerryTreeId(noRegionsTree), BERRY_STAGE_NO_BERRY);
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

TEST("A region's places have numbers apart from the game's own and from mods'")
{
    EXPECT_EQ(MAPSEC_NONE, 209);
    EXPECT_EQ(METLOC_SPECIAL_EGG, 253);
    EXPECT_EQ(METLOC_FATEFUL_ENCOUNTER, 255);
    EXPECT_EQ(FIRST_ADDED_MAPSEC, 256);
    EXPECT_EQ(MAPSEC_NEW_BARK_TOWN, FIRST_REGION_MAPSEC);
    EXPECT_EQ(GetRegionForSectionId(MAPSEC_NEW_BARK_TOWN), REGION_JOHTO);
    EXPECT_EQ(GetRegionForSectionId(MAPSEC_ROUTE_33), REGION_JOHTO);
    EXPECT_EQ(GetRegionForSectionId(MAPSEC_PALLET_TOWN), REGION_KANTO);
    EXPECT_EQ(GetRegionForSectionId(MAPSEC_NONE), REGION_HOENN);
    EXPECT(IsMapSecNamed(MAPSEC_NEW_BARK_TOWN));
    EXPECT(!IsMapSecNamed(MAPSEC_NONE));
    EXPECT(!IsMapSecNamed(LAST_ADDED_MAPSEC));
    EXPECT(!IsMapSecNamed(REGION_MAPSECS_END));
    EXPECT_EQ(GetRegionMapLocation(MAPSEC_NEW_BARK_TOWN)->x, 19);
}

TEST("The dynamic graphics IDs keep their numbers and have no graphics of their own")
{
    EXPECT_EQ(OBJ_EVENT_GFX_VAR_0, 389);
    EXPECT_EQ(OBJ_EVENT_GFX_VAR_F, 404);
    VarSet(VAR_OBJ_GFX_ID_0, OBJ_EVENT_GFX_SILVER_HNS);
    EXPECT_EQ(GetObjectEventGraphicsInfo(OBJ_EVENT_GFX_VAR_0), GetObjectEventGraphicsInfo(OBJ_EVENT_GFX_SILVER_HNS));
    VarSet(VAR_OBJ_GFX_ID_0, OBJ_EVENT_GFX_VAR_1);
    EXPECT_EQ(GetObjectEventGraphicsInfo(OBJ_EVENT_GFX_VAR_0), GetObjectEventGraphicsInfo(OBJ_EVENT_GFX_NINJA_BOY));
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

static void PutPlayerIn(enum Region region)
{
    static struct MapHeader sHeader;
    sHeader = gMapHeader;
    sHeader.regionMapSectionId = region == REGION_JOHTO ? MAPSEC_NEW_BARK_TOWN : region == REGION_KANTO ? MAPSEC_PALLET_TOWN : MAPSEC_LITTLEROOT_TOWN;
    gMapHeader = sHeader;
}

TEST("Johto's badges stand for Hoenn's only in Johto")
{
    ADMG_InitRegionalEventData();
    PutPlayerIn(REGION_JOHTO);
    EXPECT_EQ(GetCurrentRegion(), REGION_JOHTO);
    EXPECT_EQ(ADMG_GetLocalBadgeFlag(FLAG_BADGE01_GET), FLAG_JOHTO_BADGE01_GET);
    EXPECT_EQ(ADMG_GetLocalBadgeFlag(FLAG_BADGE08_GET), FLAG_JOHTO_BADGE08_GET);
    EXPECT_EQ(ADMG_GetLocalBadgeFlag(FLAG_IS_CHAMPION), FLAG_IS_CHAMPION);
    PutPlayerIn(REGION_KANTO);
    EXPECT_EQ(ADMG_GetLocalBadgeFlag(FLAG_BADGE01_GET), FLAG_BADGE01_GET);
    PutPlayerIn(REGION_HOENN);
    EXPECT_EQ(ADMG_GetLocalBadgeFlag(FLAG_BADGE01_GET), FLAG_BADGE01_GET);
}

TEST("Badges count together, by where the player is, or only Hoenn's")
{
    // A bit for each badge
    u32 hoenn = 0, kanto = 0, johto = 0, setting = 0, map = MAP_LITTLEROOT_TOWN, region = REGION_HOENN, counted = 0, number = 0;

    PARAMETRIZE { setting = BADGE_REGIONS_ALL; }
    PARAMETRIZE { setting = BADGE_REGIONS_ALL; hoenn = 0x07; counted = 0x07; number = 3; }
    PARAMETRIZE { setting = BADGE_REGIONS_ALL; hoenn = 0x90; counted = 0x90; number = 2; } // out of order
    PARAMETRIZE { setting = BADGE_REGIONS_ALL; kanto = 0x0F; counted = 0x0F; number = 4; }
    PARAMETRIZE { setting = BADGE_REGIONS_ALL; johto = 0xFF; counted = 0xFF; number = 8; }
    PARAMETRIZE { setting = BADGE_REGIONS_ALL; hoenn = 0x03; kanto = 0x01; counted = 0x07; number = 3; }
    PARAMETRIZE { setting = BADGE_REGIONS_ALL; hoenn = 0x80; johto = 0x01; counted = 0x83; number = 2; }
    PARAMETRIZE { setting = BADGE_REGIONS_ALL; hoenn = 0xFF; kanto = 0xFF; johto = 0x01; map = MAP_NEW_BARK_TOWN_HNS; region = REGION_JOHTO; counted = 0xFF; number = 8; }
    PARAMETRIZE { setting = BADGE_REGIONS_LOCAL; hoenn = 0x07; kanto = 0x01; johto = 0x03; region = REGION_HOENN; counted = 0x07; number = 3; }
    PARAMETRIZE { setting = BADGE_REGIONS_LOCAL; hoenn = 0x07; kanto = 0x01; johto = 0x03; map = MAP_PALLET_TOWN; region = REGION_KANTO; counted = 0x01; number = 1; }
    PARAMETRIZE { setting = BADGE_REGIONS_LOCAL; hoenn = 0x07; kanto = 0x01; johto = 0x03; map = MAP_NEW_BARK_TOWN_HNS; region = REGION_JOHTO; counted = 0x03; number = 2; }
    // An added region's map can have Kanto's kind of layout
    PARAMETRIZE { setting = BADGE_REGIONS_LOCAL; hoenn = 0x07; kanto = 0x01; johto = 0x03; map = MAP_PALLET_TOWN; region = REGION_JOHTO; counted = 0x03; number = 2; }
    PARAMETRIZE { setting = BADGE_REGIONS_HOENN; hoenn = 0x07; kanto = 0x0F; map = MAP_PALLET_TOWN; region = REGION_KANTO; counted = 0x07; number = 3; }

    ADMG_InitRegionalEventData();
    TEST_STAND_ON_MAP(map);
    PutPlayerIn(region);
    EXPECT_EQ(GetCurrentRegion(), region);
    TEST_FEATURE_SETTING(ADMG_SETTING_BADGE_REGIONS, setting);
    for (u32 i = 0; i < NUM_BADGES; i++)
    {
        // Cleared too, because the last case's badges are still there
        ((hoenn & (1 << i)) ? FlagSet : FlagClear)(FLAG_BADGE01_GET + i);
        ((kanto & (1 << i)) ? FlagSet : FlagClear)(ADMG_KANTO_FLAG_BADGE01_GET + i);
        ((johto & (1 << i)) ? FlagSet : FlagClear)(FLAG_JOHTO_BADGE01_GET + i);
    }

    for (u32 i = 0; i < NUM_BADGES; i++)
        EXPECT_EQ(ADMG_IsBadgeCounted(FLAG_BADGE01_GET + i), (counted >> i) & 1);
    EXPECT_EQ(ADMG_GetCountedBadges(), number);
    EXPECT(!ADMG_IsBadgeCounted(FLAG_IS_CHAMPION));
}

TEST("Johto's Pokédex shows in Johto once the player has it")
{
    ADMG_InitRegionalEventData();
    PutPlayerIn(REGION_JOHTO);
    EXPECT(ADMG_GetShownPokedexRegion() == NULL);
    FlagSet(FLAG_JOHTO_POKEDEX_GET);
    EXPECT(ADMG_GetShownPokedexRegion() == &gADMG_Regions[ADMG_REGION_SLOT_JOHTO]);
    EXPECT(ADMG_GetShownPokedexName() == gADMG_Regions[ADMG_REGION_SLOT_JOHTO].name);
    EXPECT_EQ(SpeciesToRegionalPokedexNum(SPECIES_CHIKORITA), 1);
    EXPECT_EQ(RegionalToNationalOrder(1), NATIONAL_DEX_CHIKORITA);
    EXPECT_EQ(RegionalToNationalOrder(ADMG_GetShownPokedexSize() + 1), NATIONAL_DEX_NONE);
    FlagSet(FLAG_SYS_POKEDEX_GET);
    PutPlayerIn(REGION_HOENN);
    EXPECT(ADMG_GetShownPokedexRegion() == NULL);
    EXPECT_EQ(SpeciesToRegionalPokedexNum(SPECIES_TREECKO), 1);
}

TEST("An added region's Pokédex lists each Pokémon once")
{
    for (u32 slot = 0; slot < ADMG_REGION_SLOTS; slot++)
    {
        for (u32 i = 0; i < gADMG_Regions[slot].pokedexCount; i++)
            EXPECT_EQ(ADMG_NationalToAddedRegionOrder(&gADMG_Regions[slot], gADMG_Regions[slot].pokedexOrder[i]), i + 1);
    }
}

TEST("The PCs name Bill in Johto, and Lanette in Hoenn once the player has met her")
{
    TEST_INIT_KANTO();
    PutPlayerIn(REGION_JOHTO);
    EXPECT_EQ(ADMG_GetPcOwner(), ADMG_PC_OWNER_BILL);
    PutPlayerIn(REGION_HOENN);
    EXPECT_EQ(ADMG_GetPcOwner(), ADMG_PC_OWNER_SOMEONE);
    FlagSet(FLAG_SYS_PC_LANETTE);
    EXPECT_EQ(ADMG_GetPcOwner(), ADMG_PC_OWNER_LANETTE);
}

TEST("Each region has its own Hall of Fame flag")
{
    TEST_INIT_KANTO();
    PutPlayerIn(REGION_JOHTO);
    EXPECT(!ADMG_IsGameClear());
    FlagSet(FLAG_JOHTO_IS_CHAMPION);
    EXPECT(ADMG_IsGameClear());
    PutPlayerIn(REGION_HOENN);
    EXPECT(!ADMG_IsGameClear());
    FlagSet(FLAG_SYS_GAME_CLEAR);
    FlagClear(FLAG_JOHTO_IS_CHAMPION);
    EXPECT(ADMG_IsGameClear());
    PutPlayerIn(REGION_JOHTO);
    EXPECT(!ADMG_IsGameClear());
}

TEST("Johto has its own battle music and wild Pokémon by time of day, and Hoenn doesn't")
{
    ADMG_InitRegionalEventData();
    PutPlayerIn(REGION_JOHTO);
    EXPECT_EQ(ADMG_GetRegionSong(ADMG_REGION_SONG_VS_WILD, MUS_VS_WILD), MUS_HG_VS_WILD);
    EXPECT(ADMG_MapHasTimeEncounters(MAP_ROUTE29_HNS));
    PutPlayerIn(REGION_HOENN);
    EXPECT_EQ(ADMG_GetRegionSong(ADMG_REGION_SONG_VS_WILD, MUS_VS_WILD), MUS_VS_WILD);
    EXPECT(!ADMG_MapHasTimeEncounters(MAP_ROUTE101));
}

TEST("Team Rocket has Johto's own battle music there")
{
    ADMG_InitRegionalEventData();
    PutPlayerIn(REGION_JOHTO);
    EXPECT_EQ(ADMG_GetRegionSong(ADMG_REGION_SONG_VS_TEAM, MUS_VS_AQUA_MAGMA), MUS_HG_VS_ROCKET);
    PutPlayerIn(REGION_HOENN);
    EXPECT_EQ(ADMG_GetRegionSong(ADMG_REGION_SONG_VS_TEAM, MUS_VS_AQUA_MAGMA), MUS_VS_AQUA_MAGMA);
}

TEST("Ho-Oh, Lugia and Celebi battle to Heart & Soul's songs in Johto, and elsewhere to the game's own")
{
    enum Region region = REGION_NONE;
    enum Species species = SPECIES_NONE;
    u32 song = MUS_NONE;

    PARAMETRIZE { region = REGION_JOHTO; species = SPECIES_HO_OH; song = MUS_HG_VS_HO_OH; }
    PARAMETRIZE { region = REGION_JOHTO; species = SPECIES_LUGIA; song = MUS_HG_VS_LUGIA; }
    PARAMETRIZE { region = REGION_JOHTO; species = SPECIES_CELEBI; song = MUS_VS_MEW; }
    PARAMETRIZE { region = REGION_JOHTO; species = SPECIES_ZAPDOS; song = MUS_RG_VS_LEGEND; }
    PARAMETRIZE { region = REGION_JOHTO; species = SPECIES_RAYQUAZA; song = MUS_VS_RAYQUAZA; }
    PARAMETRIZE { region = REGION_KANTO; species = SPECIES_HO_OH; song = MUS_RG_VS_LEGEND; }
    PARAMETRIZE { region = REGION_KANTO; species = SPECIES_LUGIA; song = MUS_RG_VS_LEGEND; }
    PARAMETRIZE { region = REGION_HOENN; species = SPECIES_HO_OH; song = MUS_RG_VS_LEGEND; }
    PARAMETRIZE { region = REGION_HOENN; species = SPECIES_LUGIA; song = MUS_RG_VS_LEGEND; }

    ADMG_InitRegionalEventData();
    PutPlayerIn(region);
    CreateMon(&gParties[B_TRAINER_PLAYER][0], SPECIES_WOBBUFFET, 50, 0, OTID_STRUCT_PLAYER_ID);
    CreateMon(&gParties[B_TRAINER_OPPONENT_A][0], species, 50, 0, OTID_STRUCT_PLAYER_ID);
    ResetMapMusic();
    BattleSetup_StartLegendaryBattle();
    EXPECT_EQ(GetCurrentMapMusic(), song);

    ResetTasks();
    gBattleTypeFlags = 0;
    UnlockPlayerFieldControls();
}

TEST("The Odd Egg's question takes eleven answers, each in its own order")
{
    static const u16 sAnswers[][4] =
    {
        {EC_WORD_STATIC, EC_WORD_ELECTRIC, EC_WORD_WAAAH, EC_WORD_PLAY},
        {EC_WORD_CUTE_CHARM, EC_WORD_NORMAL, EC_WORD_EEK, EC_WORD_LOOKS},
        {EC_WORD_CUTE_CHARM, EC_WORD_NORMAL, EC_WORD_LALALA, EC_WORD_SLEEP},
        {EC_WORD_GUTS, EC_WORD_FIGHTING, EC_WORD_HIYAH, EC_WORD_TRAINS},
        {EC_WORD_OBLIVIOUS, EC_WORD_ICE, EC_WORD_EHEHE, EC_WORD_SHOW},
        {EC_WORD_STATIC, EC_WORD_ELECTRIC, EC_WORD_OI_OI_OI, EC_WORD_STORES},
        {EC_WORD_FLAME_BODY, EC_WORD_FIRE, EC_WORD_TCH, EC_WORD_ANGERS},
        {EC_WORD_SWIFT_SWIM, EC_WORD_WATER, EC_WORD_WAAAH, EC_WORD_SINK},
        {EC_WORD_STURDY, EC_WORD_ROCK, EC_WORD_URGH, EC_WORD_PRETEND},
        {EC_WORD_NATURAL_CURE, EC_WORD_NORMAL, EC_WORD_SIGH, EC_WORD_TRUST},
        {EC_WORD_SOUNDPROOF, EC_WORD_PSYCHIC, EC_WORD_HMM, EC_WORD_WORRY},
    };
    u16 words[4] = {EC_EMPTY_WORD, EC_EMPTY_WORD, EC_EMPTY_WORD, EC_EMPTY_WORD};

    EXPECT_EQ(GetOddEggAnswer(words), 0);
    for (u32 i = 0; i < ARRAY_COUNT(sAnswers); i++)
    {
        EXPECT_EQ(GetOddEggAnswer(sAnswers[i]), i + 1);
        for (u32 word = 0; word < ARRAY_COUNT(words); word++)
        {
            memcpy(words, sAnswers[i], sizeof(words));
            words[word] = EC_EMPTY_WORD;
            EXPECT_EQ(GetOddEggAnswer(words), 0);
        }
        memcpy(words, sAnswers[i], sizeof(words));
        words[0] = sAnswers[i][1];
        words[1] = sAnswers[i][0];
        EXPECT_EQ(GetOddEggAnswer(words), 0);
    }
}

TEST("Beginning in an added region starts the clock, and beginning in Kanto doesn't")
{
    enum Region region;
    PARAMETRIZE { region = REGION_JOHTO; }
    PARAMETRIZE { region = REGION_KANTO; }

    ADMG_InitRegionalEventData();
    FlagClear(FLAG_SYS_CLOCK_SET);

    EXPECT_EQ(ADMG_InitRegionalContent(region), ADMG_REGION_INITIALIZED);

    EXPECT_EQ(FlagGet(FLAG_SYS_CLOCK_SET), region == REGION_JOHTO);
}

TEST("A trainer named {RIVAL} has the name the player gave the region's rival")
{
    ADMG_InitRegionalEventData();
    PutPlayerIn(REGION_JOHTO);
    StringCopy(ADMG_GetRegionRivalName(), COMPOUND_STRING("SAM"));
    EXPECT_EQ(StringCompare(GetTrainerNameFromId(TRAINER_JOHTO_RIVAL_CYNDAQUIL_2), COMPOUND_STRING("SAM")), 0);
    EXPECT_EQ(StringCompare(GetTrainerNameFromId(TRAINER_JOHTO_BUGSY), COMPOUND_STRING("BUGSY")), 0);
}

TEST("Moves need Johto's badges in Johto and Hoenn's in Hoenn")
{
    ADMG_InitRegionalEventData();
    PutPlayerIn(REGION_JOHTO);
    FlagSet(FLAG_BADGE02_GET); // Hoenn's for Flash
    EXPECT(!IsFieldMoveUnlocked(FIELD_MOVE_FLASH));
    FlagSet(FLAG_JOHTO_BADGE01_GET);
    EXPECT(IsFieldMoveUnlocked(FIELD_MOVE_FLASH));
    EXPECT(!IsFieldMoveUnlocked(FIELD_MOVE_FLY));
    FlagSet(FLAG_JOHTO_BADGE05_GET);
    EXPECT(IsFieldMoveUnlocked(FIELD_MOVE_FLY));
    PutPlayerIn(REGION_HOENN);
    EXPECT(IsFieldMoveUnlocked(FIELD_MOVE_FLASH));
    EXPECT(!IsFieldMoveUnlocked(FIELD_MOVE_FLY));
}

TEST("A Pokémon that Johto's Pokédex leaves out has no number there")
{
    ADMG_InitRegionalEventData();
    PutPlayerIn(REGION_JOHTO);
    FlagSet(FLAG_JOHTO_POKEDEX_GET);
    EXPECT_EQ(SpeciesToPokedexNum(SPECIES_CHIKORITA), P_NATIONAL_DEX_FROM_START ? NATIONAL_DEX_CHIKORITA : 1);
    EXPECT_EQ(SpeciesToRegionalPokedexNum(SPECIES_TORCHIC), 0);
    EXPECT_EQ(SpeciesToPokedexNum(SPECIES_TORCHIC), P_NATIONAL_DEX_FROM_START ? NATIONAL_DEX_TORCHIC : 0xFFFF);
}

TEST("An added region's map has every place it can be flown to")
{
    for (u32 slot = 0; slot < ADMG_REGION_SLOTS; slot++)
    {
        const struct ADMG_RegionContent *region = &gADMG_Regions[slot];

        for (u32 i = 0; i < region->flyPlacesCount; i++)
        {
            const struct RegionMapLocation *location = GetRegionMapLocation(region->flyPlaces[i].mapSection);

            EXPECT(region->regionMapSections != NULL);
            EXPECT_EQ(region->regionMapSections[location->y * REGION_MAP_WIDTH + location->x], region->flyPlaces[i].mapSection);
            EXPECT(region->flyPlaces[i].healLocation != HEAL_LOCATION_NONE);
        }
    }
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
    EXPECT(ADMG_IsRegionTrainerId(TRAINER_JOHTO_JOEY));
    EXPECT(!ADMG_IsRegionTrainerId(ADMG_REGION_TRAINERS_FIRST));
}
