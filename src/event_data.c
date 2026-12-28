#include "global.h"
#include "vs_seeker.h"
#include "event_data.h"
#include "admg_state.h"
#include "pokedex.h"

#define SPECIAL_FLAGS_SIZE  (NUM_SPECIAL_FLAGS / 8)  // 8 flags per byte
#define TEMP_FLAGS_SIZE     (NUM_TEMP_FLAGS / 8)
#define DAILY_FLAGS_SIZE    (NUM_DAILY_FLAGS / 8)
#define TEMP_VARS_SIZE      (NUM_TEMP_VARS * 2)      // 1/2 var per byte

EWRAM_DATA u32 gSpecialVar_0x8000 = 0;
EWRAM_DATA u32 gSpecialVar_0x8001 = 0;
EWRAM_DATA u32 gSpecialVar_0x8002 = 0;
EWRAM_DATA u32 gSpecialVar_0x8003 = 0;
EWRAM_DATA u32 gSpecialVar_0x8004 = 0;
EWRAM_DATA u32 gSpecialVar_0x8005 = 0;
EWRAM_DATA u32 gSpecialVar_0x8006 = 0;
EWRAM_DATA u32 gSpecialVar_0x8007 = 0;
EWRAM_DATA u32 gSpecialVar_0x8008 = 0;
EWRAM_DATA u32 gSpecialVar_0x8009 = 0;
EWRAM_DATA u32 gSpecialVar_0x800A = 0;
EWRAM_DATA u32 gSpecialVar_0x800B = 0;
EWRAM_DATA u32 gSpecialVar_Result = 0;
EWRAM_DATA u32 gSpecialVar_LastTalked = 0;
EWRAM_DATA u32 gSpecialVar_Facing = 0;
EWRAM_DATA u32 gSpecialVar_MonBoxId = 0;
EWRAM_DATA u32 gSpecialVar_MonBoxPos = 0;
EWRAM_DATA u32 gSpecialVar_Unused_0x8014 = 0;
EWRAM_DATA static u8 sSpecialFlags[SPECIAL_FLAGS_SIZE] = {0};

#if TESTING
#define TEST_FLAGS_SIZE     1
#define TEST_VARS_SIZE      8
EWRAM_DATA static u8 sTestFlags[TEST_FLAGS_SIZE] = {0};
EWRAM_DATA static u32 sTestVars[TEST_VARS_SIZE] = {0}; // vars are 32-bit, like SaveBlock1's
#endif // TESTING

extern u32 *const gSpecialVars[];

const u16 gBadgeFlags[NUM_BADGES] =
{
    FLAG_BADGE01_GET,
    FLAG_BADGE02_GET,
    FLAG_BADGE03_GET,
    FLAG_BADGE04_GET,
    FLAG_BADGE05_GET,
    FLAG_BADGE06_GET,
    FLAG_BADGE07_GET,
    FLAG_BADGE08_GET,
};

void InitEventData(void)
{
    memset(gSaveBlock1Ptr->flags, 0, sizeof(gSaveBlock1Ptr->flags));
    memset(gSaveBlock1Ptr->vars, 0, sizeof(gSaveBlock1Ptr->vars));
    memset(sSpecialFlags, 0, sizeof(sSpecialFlags));
    ADMG_InitRegionalEventData();
    ADMG_InitializeNativeRematchGameState();
}

void ClearTempFieldEventData(void)
{
    memset(&gSaveBlock1Ptr->flags[TEMP_FLAGS_START / 8], 0, TEMP_FLAGS_SIZE);
    memset(&gSaveBlock1Ptr->vars[TEMP_VARS_START - VARS_START], 0, TEMP_VARS_SIZE);
    FlagClear(FLAG_SYS_ENC_UP_ITEM);
    FlagClear(FLAG_SYS_ENC_DOWN_ITEM);
    FlagClear(FLAG_SYS_USE_STRENGTH);
    FlagClear(FLAG_SYS_CTRL_OBJ_DELETE);
    FlagClear(FLAG_NURSE_UNION_ROOM_REMINDER);
    VarSet(VAR_RADIO_MUSIC, 0);
}

void ClearDailyFlags(void)
{
    memset(&gSaveBlock1Ptr->flags[DAILY_FLAGS_START / 8], 0, DAILY_FLAGS_SIZE);
    ADMG_ClearRegionalDailyFlags();
}

void DisableNationalPokedex(void)
{
    if (gSaveBlock2Ptr == NULL)
        return;
    u32 *nationalDexVar = ADMG_REQUIRE_VAR_SPAN(VAR_NATIONAL_DEX, 1);
    gSaveBlock2Ptr->pokedex.nationalMagic = 0;
    *nationalDexVar = 0;
    FlagClear(FLAG_SYS_NATIONAL_DEX);
    ResetPokedexScrollPositions();
}

void EnableNationalPokedex(void)
{
    if (gSaveBlock2Ptr == NULL)
        return;
    u32 *nationalDexVar = ADMG_REQUIRE_VAR_SPAN(VAR_NATIONAL_DEX, 1);
    gSaveBlock2Ptr->pokedex.nationalMagic = 0xDA;
    *nationalDexVar = 0x302;
    FlagSet(FLAG_SYS_NATIONAL_DEX);
    gSaveBlock2Ptr->pokedex.mode = DEX_MODE_NATIONAL;
    gSaveBlock2Ptr->pokedex.order = 0;
    ResetPokedexScrollPositions();
}

// Whether the player may use the National Pokédex. A script that wants to know whether a professor has given the upgrade
// asks HasNationalPokedexUpgrade instead
bool32 IsNationalPokedexEnabled(void)
{
    return P_NATIONAL_DEX_FROM_START || HasNationalPokedexUpgrade();
}

// Special for scripts whose words depend on the option
bool32 IsNationalPokedexFromStart(void)
{
    return P_NATIONAL_DEX_FROM_START;
}

// Whether a professor has upgraded the Pokédex, whichever region it was in. Oak's scene in Kanto goes by
// VAR_MAP_SCENE_PALLET_TOWN_PROFESSOR_OAKS_LAB, since Birch may have given the upgrade before
bool32 HasNationalPokedexUpgrade(void)
{
    if (gSaveBlock2Ptr->pokedex.nationalMagic == 0xDA && VarGet(VAR_NATIONAL_DEX) == 0x302 && FlagGet(FLAG_SYS_NATIONAL_DEX))
        return TRUE;
    else
        return FALSE;
}

bool32 IsMysteryEventEnabled(void)
{
    return FlagGet(FLAG_SYS_MYSTERY_EVENT_ENABLE);
}

bool32 IsMysteryGiftEnabled(void)
{
    return FlagGet(FLAG_SYS_MYSTERY_GIFT_ENABLE);
}

void ClearMysteryGiftFlags(void)
{
    FlagClear(FLAG_MYSTERY_GIFT_DONE);
    FlagClear(FLAG_MYSTERY_GIFT_1);
    FlagClear(FLAG_MYSTERY_GIFT_2);
    FlagClear(FLAG_MYSTERY_GIFT_3);
    FlagClear(FLAG_MYSTERY_GIFT_4);
    FlagClear(FLAG_MYSTERY_GIFT_5);
    FlagClear(FLAG_MYSTERY_GIFT_6);
    FlagClear(FLAG_MYSTERY_GIFT_7);
    FlagClear(FLAG_MYSTERY_GIFT_8);
    FlagClear(FLAG_MYSTERY_GIFT_9);
    FlagClear(FLAG_MYSTERY_GIFT_10);
    FlagClear(FLAG_MYSTERY_GIFT_11);
    FlagClear(FLAG_MYSTERY_GIFT_12);
    FlagClear(FLAG_MYSTERY_GIFT_13);
    FlagClear(FLAG_MYSTERY_GIFT_14);
    FlagClear(FLAG_MYSTERY_GIFT_15);
}

void ClearMysteryGiftVars(void)
{
    VarSet(VAR_GIFT_PICHU_SLOT, 0);
    VarSet(VAR_GIFT_UNUSED_1, 0);
    VarSet(VAR_GIFT_UNUSED_2, 0);
    VarSet(VAR_GIFT_UNUSED_3, 0);
    VarSet(VAR_GIFT_UNUSED_4, 0);
    VarSet(VAR_GIFT_UNUSED_5, 0);
    VarSet(VAR_GIFT_UNUSED_6, 0);
    VarSet(VAR_GIFT_UNUSED_7, 0);
}

void DisableResetRTC(void)
{
    VarSet(VAR_RESET_RTC_ENABLE, 0);
    FlagClear(FLAG_SYS_RESET_RTC_ENABLE);
}

void EnableResetRTC(void)
{
    VarSet(VAR_RESET_RTC_ENABLE, 0x920);
    FlagSet(FLAG_SYS_RESET_RTC_ENABLE);
}

bool32 CanResetRTC(void)
{
    if (FlagGet(FLAG_SYS_RESET_RTC_ENABLE) && VarGet(VAR_RESET_RTC_ENABLE) == 0x920)
        return TRUE;
    else
        return FALSE;
}

u32 *GetVarPointer(u16 id)
{
    if (id >= VARS_START && id <= VARS_END)
        return gSaveBlock1Ptr != NULL ? &gSaveBlock1Ptr->vars[id - VARS_START] : NULL;
    if (id >= SPECIAL_VARS_START && id <= SPECIAL_VARS_END)
        return gSpecialVars[id - SPECIAL_VARS_START];
#if TESTING
    if (id >= TESTING_VARS_START && id < TESTING_VARS_START + TEST_VARS_SIZE)
        return &sTestVars[id - TESTING_VARS_START];
#endif
    return ADMG_GetRegionalVarPointer(id);
}

u32 VarGet(u16 id)
{
    u32 *ptr = GetVarPointer(id);
    if (!ptr)
    {
        if (id < VARS_START)
            return id;
        ADMG_StateAccessRejected(id, "VarGet");
        return 65535;
    }
    return *ptr;
}

u32 VarGetIfExist(u16 id)
{
    u32 *ptr = GetVarPointer(id);
    if (!ptr)
    {
        if (id >= VARS_START)
            ADMG_StateAccessRejected(id, "VarGetIfExist");
        return 65535;
    }
    return *ptr;
}

bool8 VarSet(u16 id, u32 value)
{
    u32 *ptr = GetVarPointer(id);
    if (!ptr)
    {
        if (id >= VARS_START)
            ADMG_StateAccessRejected(id, "VarSet");
        return FALSE;
    }
    *ptr = value;
    return TRUE;
}

u32 VarGetObjectEventGraphicsId(u8 id)
{
    if (id >= 16)
    {
        ADMG_StateAccessRejected(id, "object graphics slot");
        return 65535;
    }
    return VarGet(VAR_OBJ_GFX_ID_0 + id);
}

u8 *GetFlagPointer(u32 id)
{
    if (id == 0)
        return NULL;
    if (id > 0xFFFF)
        return ADMG_GetExtendedFlagPointer(id);
    if (id < FLAGS_COUNT)
        return gSaveBlock1Ptr != NULL ? &gSaveBlock1Ptr->flags[id / 8] : NULL;
    if (id >= SPECIAL_FLAGS_START && id <= SPECIAL_FLAGS_END)
        return &sSpecialFlags[(id - SPECIAL_FLAGS_START) / 8];
#if TESTING
    if (id >= TESTING_FLAGS_START && id < TESTING_FLAGS_START + TEST_FLAGS_SIZE * 8)
        return &sTestFlags[(id - TESTING_FLAGS_START) / 8];
#endif
    return ADMG_GetRegionalFlagPointer(id);
}

u8 FlagSet(u32 id)
{
    u8 *ptr = GetFlagPointer(id);
    if (ptr)
        *ptr |= 1 << (id & 7);
    else if (id != 0)
        ADMG_StateAccessRejected(id, "FlagSet");
    return 0;
}

u8 FlagToggle(u32 id)
{
    u8 *ptr = GetFlagPointer(id);
    if (ptr)
        *ptr ^= 1 << (id & 7);
    else if (id != 0)
        ADMG_StateAccessRejected(id, "FlagToggle");
    return 0;
}

u8 FlagClear(u32 id)
{
    u8 *ptr = GetFlagPointer(id);
    if (ptr)
        *ptr &= ~(1 << (id & 7));
    else if (id != 0)
        ADMG_StateAccessRejected(id, "FlagClear");
    return 0;
}

bool8 FlagGet(u32 id)
{
    u8 *ptr = GetFlagPointer(id);

    if (!ptr)
    {
        if (id != 0)
            ADMG_StateAccessRejected(id, "FlagGet");
        return FALSE;
    }

    if (!(((*ptr) >> (id & 7)) & 1))
        return FALSE;

    return TRUE;
}
