#include "global.h"
#include "config/overworld.h"
#include "config/wild_encounter.h"
#include "config/summary_screen.h"
#include "admg_feature_settings.h"
#include "constants/rtc.h"
#include "admg_feature_state.h"
#include "admg_retention.h"
#include "script.h"

#if TESTING
#define ADMG_TEST_FEATURE_SETTING_OVERRIDES_MAX 16

struct ADMG_TestFeatureSettingOverride
{
    u32 setting;
    u32 value;
};

static struct ADMG_TestFeatureSettingOverride sTestFeatureSettingOverrides[ADMG_TEST_FEATURE_SETTING_OVERRIDES_MAX];
static u32 sTestFeatureSettingOverrideCount;

void ADMG_TestSetFeatureSetting(u32 setting, u32 value)
{
    for (u32 i = 0; i < sTestFeatureSettingOverrideCount; i++)
    {
        if (sTestFeatureSettingOverrides[i].setting == setting)
        {
            sTestFeatureSettingOverrides[i].value = value;
            return;
        }
    }
    if (sTestFeatureSettingOverrideCount < ADMG_TEST_FEATURE_SETTING_OVERRIDES_MAX)
    {
        sTestFeatureSettingOverrides[sTestFeatureSettingOverrideCount].setting = setting;
        sTestFeatureSettingOverrides[sTestFeatureSettingOverrideCount].value = value;
        sTestFeatureSettingOverrideCount++;
    }
    else
    {
        Test_ExitWithResult(TEST_RESULT_ERROR, __LINE__, "ADMG_TestSetFeatureSetting: override table full");
    }
}

void ADMG_TestClearFeatureSettings(void)
{
    sTestFeatureSettingOverrideCount = 0;
}
#endif

ADMG_NATIVE_ENTRY ADMG_Word ADMG_GetFeatureSetting(ADMG_Word setting)
{
#if TESTING
    for (u32 i = 0; i < sTestFeatureSettingOverrideCount; i++)
    {
        if (sTestFeatureSettingOverrides[i].setting == setting)
            return sTestFeatureSettingOverrides[i].value;
    }
#endif
    return ADMG_GetFeatureSettingDefault(setting);
}
ADMG_NATIVE_ENTRY ADMG_Word ADMG_GetFeatureSettingDefault(ADMG_Word setting)
{
    switch (setting)
    {
    case ADMG_SETTING_SUMMARY_IV_PRESENTATION: return P_SUMMARY_SCREEN_IV_EV_VALUES;
    case ADMG_SETTING_ITEM_DESCRIPTION_MODE: return OW_SHOW_ITEM_DESCRIPTIONS;
    case ADMG_SETTING_VANILLA_RANDOM: return WE_VANILLA_RANDOM;
    case ADMG_SETTING_OWE_SPECIAL_ONLY: return WE_OWE_SPECIAL_ONLY;
    case ADMG_SETTING_OWE_BATTLE_PIKE: return WE_OWE_BATTLE_PIKE;
    case ADMG_SETTING_OWE_BATTLE_PYRAMID: return WE_OWE_BATTLE_PYRAMID;
    case ADMG_SETTING_OWE_RESTRICT_METATILE: return WE_OWE_RESTRICT_METATILE;
    case ADMG_SETTING_OWE_RESTRICT_MAP: return WE_OWE_RESTRICT_MAP;
    case ADMG_SETTING_OWE_UNRESTRICT_SIGHT: return WE_OWE_UNRESTRICT_SIGHT;
    case ADMG_SETTING_OWE_SPAWN_REPLACEMENT: return WE_OWE_SPAWN_REPLACEMENT;
    case ADMG_SETTING_OWE_FLEE_DESPAWN: return WE_OWE_FLEE_DESPAWN;
    case ADMG_SETTING_OWE_SHINY_SPARKLE: return WE_OWE_SHINY_SPARKLE;
    case ADMG_SETTING_OWE_FEEBAS_SPOTS: return WE_OWE_FEEBAS_SPOTS;
    case ADMG_SETTING_OWE_DESPAWN_SOUND: return WE_OWE_DESPAWN_SOUND;
    case ADMG_SETTING_OWE_APPROACH_FOR_BATTLE: return WE_OWE_APPROACH_FOR_BATTLE;
    case ADMG_SETTING_OWE_PREVENT_SHINY_DESPAWN: return WE_OWE_PREVENT_SHINY_DESPAWN;
    case ADMG_SETTING_OWE_PREVENT_FEEBAS_DESPAWN: return WE_OWE_PREVENT_FEEBAS_DESPAWN;
    case ADMG_SETTING_OWE_PREVENT_SPECIAL_MOVEMENT_DESPAWN: return WE_OWE_PREVENT_SPECIAL_MOVEMENT_DESPAWN;
    case ADMG_SETTING_OWE_DESPAWN_ON_ENTER_TOWN: return WE_OWE_DESPAWN_ON_ENTER_TOWN;
    case ADMG_SETTING_OWE_NO_REPEL_DEXNAV_COLLISION: return WE_OWE_NO_REPEL_DEXNAV_COLLISION;

    case ADMG_SETTING_TIME_ENCOUNTER_FALLBACK: return OW_TIME_OF_DAY_FALLBACK;
    case ADMG_SETTING_KANTO_VERSION: return OW_KANTO_VERSION;
    case ADMG_SETTING_KANTO_HM_BADGES: return OW_KANTO_HM_BADGES;
    case ADMG_SETTING_KANTO_FAN_CLUB: return OW_KANTO_FAN_CLUB;
    case ADMG_SETTING_KANTO_MAP_PREVIEWS: return OW_KANTO_MAP_PREVIEWS;
    case ADMG_SETTING_KANTO_CREDITS: return OW_KANTO_CREDITS;
    case ADMG_SETTING_KANTO_ROAMER: return OW_KANTO_ROAMER;
    case ADMG_SETTING_MENU_REGIONS: return OW_MENU_REGIONS;
    case ADMG_SETTING_BADGE_REGIONS: return OW_BADGE_REGIONS;
    case ADMG_SETTING_REGION_HM_BADGES: return OW_REGION_HM_BADGES;
    case ADMG_SETTING_REGION_TIME_ENCOUNTERS: return OW_REGION_TIME_ENCOUNTERS;
    case ADMG_SETTING_REGION_CREDITS: return OW_REGION_CREDITS;
    case ADMG_SETTING_RADIO_REGIONS: return OW_RADIO_REGIONS;
    case ADMG_SETTING_HEADBUTT_TREES: return OW_HEADBUTT_TREES;
    case ADMG_SETTING_SAFARI_FEEDER_BONUS: return OW_SAFARI_FEEDER_BONUS;
    case ADMG_SETTING_BERRY_GROWTH_RATE: return OW_BERRY_GROWTH_RATE;
    case ADMG_SETTING_BERRY_YIELD_RATE: return OW_BERRY_YIELD_RATE;
    case ADMG_SETTING_BERRY_DRAIN_RATE: return OW_BERRY_DRAIN_RATE;
    case ADMG_SETTING_BERRY_MUTATION_CHANCE: return OW_BERRY_MUTATION_CHANCE;
    case ADMG_SETTING_BERRY_COLORS: return OW_BERRY_COLORS;
    default: return 0;
    }
}
ADMG_NATIVE_ENTRY ADMG_Word ADMG_IsFeatureSettingKnown(ADMG_Word setting)
{
    return setting == ADMG_SETTING_SUMMARY_IV_PRESENTATION
        || setting == ADMG_SETTING_ITEM_DESCRIPTION_MODE
        || (setting >= ADMG_SETTING_VANILLA_RANDOM && setting <= ADMG_SETTING_BERRY_COLORS)
        || setting == ADMG_SETTING_TIME_ENCOUNTER_FALLBACK
        || setting == ADMG_SETTING_KANTO_VERSION
        || setting == ADMG_SETTING_KANTO_HM_BADGES
        || setting == ADMG_SETTING_KANTO_FAN_CLUB
        || setting == ADMG_SETTING_KANTO_MAP_PREVIEWS
        || setting == ADMG_SETTING_KANTO_CREDITS
        || setting == ADMG_SETTING_KANTO_ROAMER
        || setting == ADMG_SETTING_MENU_REGIONS
        || setting == ADMG_SETTING_BADGE_REGIONS
        || (setting >= ADMG_SETTING_REGION_HM_BADGES && setting <= ADMG_SETTING_SAFARI_FEEDER_BONUS);
}
ADMG_NATIVE_ENTRY ADMG_Word ADMG_GetKantoVersion(void)
{
    ADMG_Word version = ADMG_GetFeatureSetting(ADMG_SETTING_KANTO_VERSION);
    return version == KANTO_VERSION_LEAFGREEN ? KANTO_VERSION_LEAFGREEN : KANTO_VERSION_FIRERED;
}
u16 ADMG_ScriptGetKantoVersion(void)
{
    return ADMG_GetKantoVersion();
}
ADMG_NATIVE_ENTRY ADMG_Word ADMG_ItemDescriptionsEnabled(void)
{
    u32 mode = ADMG_GetFeatureSetting(ADMG_SETTING_ITEM_DESCRIPTION_MODE);
    if (mode == OW_ITEM_DESCRIPTIONS_ALWAYS)
        return TRUE;
    return mode == OW_ITEM_DESCRIPTIONS_FIRST_TIME && ADMG_GetFeatureStateBridgeVersion() == 1
        && ADMG_GetFeatureState(ADMG_FEATURE_STATE_ITEMS_SEEN) != 0;
}
void ADMG_ScriptTestItemDescriptions(struct ScriptContext *ctx)
{
    Script_RequestEffects(SCREFF_V1);
    ctx->comparisonResult = ADMG_ItemDescriptionsEnabled() != 0 ? 1 : 0;
}
ADMG_RETAIN_FUNCTION(ADMG_GetFeatureSetting);
ADMG_RETAIN_FUNCTION(ADMG_GetFeatureSettingDefault);
ADMG_RETAIN_FUNCTION(ADMG_IsFeatureSettingKnown);
ADMG_RETAIN_FUNCTION(ADMG_GetKantoVersion);
ADMG_RETAIN_FUNCTION(ADMG_ScriptGetKantoVersion);
ADMG_RETAIN_FUNCTION(ADMG_ItemDescriptionsEnabled);
