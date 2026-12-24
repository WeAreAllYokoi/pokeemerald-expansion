#ifndef GUARD_CONFIG_CHANGES_H
#define GUARD_CONFIG_CHANGES_H

#include "constants/config_changes.h"
#include "config/battle.h"
#include "config/pokerus.h"
#include "config/ai.h"

#define UNPACK_CONFIG_STRUCT(_name, _field, _typeMaxValue, ...) INVOKE_WITH_(UNPACK_CONFIG_STRUCT_, _field, UNPACK_B(_typeMaxValue));
#define UNPACK_CONFIG_STRUCT_(_field, _type, ...) _type FIRST(__VA_OPT__(_field:BIT_SIZE(FIRST(__VA_ARGS__)),) _field)

struct ConfigChanges
{
    BATTLE_CONFIG_DEFINITIONS(UNPACK_CONFIG_STRUCT)
    POKEMON_CONFIG_DEFINITIONS(UNPACK_CONFIG_STRUCT)
    AI_CONFIG_DEFINITIONS(UNPACK_CONFIG_STRUCT)
    // Expands to:
    // u32 critChance:4;
    // u32 critMultiplier:4;
    // ...
};

#if TESTING
extern struct ConfigChanges *gConfigChangesTestOverride;
#define GET_CONFIG_VALUE(_tag, _field, _default) (gConfigChangesTestOverride == NULL ? (_default) : gConfigChangesTestOverride->_field)

#define UNPACK_BATTLE_CONFIG_GETTER(_name, _field, ...) SHARED_INLINE u32 GetConfig_##_name(void) { return GET_CONFIG_VALUE(CONFIG_##_name, _field, _name); }
#define UNPACK_POKEMON_CONFIG_GETTER(_name, _field, ...) SHARED_INLINE u32 GetConfig_##_name(void) { return GET_CONFIG_VALUE(CONFIG_##_name, _field, P_##_name); }

BATTLE_CONFIG_DEFINITIONS(UNPACK_BATTLE_CONFIG_GETTER)
POKEMON_CONFIG_DEFINITIONS(UNPACK_POKEMON_CONFIG_GETTER)
AI_CONFIG_DEFINITIONS(UNPACK_BATTLE_CONFIG_GETTER)

#undef UNPACK_BATTLE_CONFIG_GETTER
#undef UNPACK_POKEMON_CONFIG_GETTER
#undef GET_CONFIG_VALUE

#define GetConfig(name) GetConfig_##name()
#else
#include "admg_native.h"
// GetConfig and GetConfigInternal read through here outside test builds
// This implementation returns the defaults from sConfigChanges
ADMG_NATIVE_ENTRY ADMG_Word ADMG_GetConfig(ADMG_Word tag);
ADMG_NATIVE_ENTRY ADMG_Word ADMG_GetConfigDefault(ADMG_Word tag);
ADMG_NATIVE_ENTRY ADMG_Word ADMG_GetConfigMaximum(ADMG_Word tag);
ADMG_NATIVE_ENTRY ADMG_Word ADMG_IsConfigKnown(ADMG_Word tag);

// Each option check is this one call, with no function between it and the host
#define GetConfig(name) ADMG_GetConfig(CONFIG_##name)
#endif

ARM_FUNC u32 GetConfigInternal(enum ConfigTag configTag);
void SetConfig(enum ConfigTag configTag, u32 value);

#if TESTING
void TestInitConfigData(void);
void TestFreeConfigData(void);
#endif

#endif // GUARD_CONFIG_CHANGES_H
