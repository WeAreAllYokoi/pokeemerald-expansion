#ifndef ADMG_FEATURE_POLICIES_H
#define ADMG_FEATURE_POLICIES_H

#include "admg_native.h"

/* Stable feature IDs used by ADMG_GetFeaturePolicy. Mods refer to these numeric values. */
enum ADMG_FeaturePolicyId
{
    ADMG_POLICY_FISHING_CHAIN = 1,
    ADMG_POLICY_SUMMARY_MOVE_RELEARNER = 19,
    ADMG_POLICY_SUMMARY_NATURE_COLORS = 20,
    ADMG_POLICY_SUMMARY_RENAME = 21,
    ADMG_POLICY_CONTEST_INFORMATION = 22,
    ADMG_POLICY_DYNAMIC_MOVE_TYPES = 23,

    ADMG_POLICY_FORGET_HIDDEN_MOVES = 2,
    ADMG_POLICY_HGSS_POKEDEX = 3,
    ADMG_POLICY_SUMMARY_IV_EV = 4,
    ADMG_POLICY_BERRY_MUTATIONS = 5,
    ADMG_POLICY_FAKE_RTC = 6,
    ADMG_POLICY_NPC_FOLLOWERS = 7,
    ADMG_POLICY_ENEMY_HP_PERCENTAGE = 8,
    ADMG_POLICY_DEXNAV = 9,
    ADMG_POLICY_DEXNAV_SEARCH_LEVELS = 11,
    ADMG_POLICY_OVERWORLD_ENCOUNTERS = 10,
    ADMG_POLICY_TIME_ENCOUNTERS = 24,
    ADMG_POLICY_DISABLE_TIME_ENCOUNTER_FALLBACK = 25,
    ADMG_POLICY_MAP_PREVIEWS = 26,
    ADMG_POLICY_BERRY_MOISTURE = 12,
    ADMG_POLICY_BERRY_ALWAYS_WATERABLE = 13,
    ADMG_POLICY_BERRY_MULCH = 14,
    ADMG_POLICY_BERRY_WEEDS = 15,
    ADMG_POLICY_BERRY_PESTS = 16,
    ADMG_POLICY_BERRY_SIX_STAGES = 17,
    ADMG_POLICY_BERRY_IMMORTAL = 18,
    ADMG_POLICY_BATTLE_INFO = 27,
};

struct ScriptContext;

ADMG_NATIVE_ENTRY ADMG_Word ADMG_GetFeaturePolicy(ADMG_Word policy);
#if TESTING
void ADMG_TestTurnOnFeaturePolicy(u32 policy); // One at a time, until the test ends
void ADMG_TestTurnOffFeaturePolicy(u32 policy); // One at a time, until the test ends
void ADMG_TestIgnoreRegionTimes(void); // Until the test ends, Johto's wild lists go by OW_TIME_OF_DAY_ENCOUNTERS
bool32 ADMG_TestAreRegionTimesIgnored(void);
void ADMG_TestClearFeaturePolicies(void);
#endif
ADMG_NATIVE_ENTRY ADMG_Word ADMG_GetFeaturePolicyDefault(ADMG_Word policy);
ADMG_NATIVE_ENTRY ADMG_Word ADMG_IsFeaturePolicyKnown(ADMG_Word policy);
// Script command: callnative ADMG_ScriptTestFeaturePolicy, requests_effects=1 followed by .4byte <policy>; the comparison
// result is EQUAL when the policy is on (goto_if_eq / goto_if_ne <destination>).
void ADMG_ScriptTestFeaturePolicy(struct ScriptContext *ctx);

#endif
