#include "global.h"
#include "admg_native.h"
#include "admg_retention.h"
#include "admg_region.h"
#include "admg_feature_settings.h"
#include "event_data.h"
#include "admg_state.h"
#include "field_move.h"
#include "fldeff.h"
#include "fldeff_misc.h"
#include "party_menu.h"
#include "strings.h"
#include "config/overworld.h"
#include "constants/field_move.h"
#include "constants/moves.h"
#include "constants/party_menu.h"

const struct FieldMoveInfo *FieldMove_GetInfo(enum FieldMove fieldMove)
{
    if ((u32)fieldMove >= FIELD_MOVES_COUNT)
    {
        ADMG_StateAccessRejected((u32)fieldMove, __func__);
        return NULL;
    }
    return &gFieldMoveInfo[fieldMove];
}

static bool32 IsAlwaysFalse(enum FieldMove fieldMove)
{
    return FALSE;
}

static bool32 IsAlwaysTrue(enum FieldMove fieldMove)
{
    return TRUE;
}

#define FLAG_TO_BADGE(flag) flag - FLAG_BADGE01_GET
#define NO_BADGE_INDEX 0xFFFFFFFF

// FireRed unlocks these HMs with a different badge from Hoenn.
static u32 GetKantoBadgeIndex(enum FieldMove fieldMove)
{
    switch (fieldMove)
    {
    case FIELD_MOVE_CUT:        return FLAG_TO_BADGE(FLAG_BADGE02_GET);
    case FIELD_MOVE_FLASH:      return FLAG_TO_BADGE(FLAG_BADGE01_GET);
    case FIELD_MOVE_ROCK_SMASH: return FLAG_TO_BADGE(FLAG_BADGE06_GET);
    case FIELD_MOVE_FLY:        return FLAG_TO_BADGE(FLAG_BADGE03_GET);
    case FIELD_MOVE_WATERFALL:  return FLAG_TO_BADGE(FLAG_BADGE07_GET);
    default:                    return NO_BADGE_INDEX;
    }
}

static bool32 HasBadge(u32 firstFlag, u32 index)
{
    u16 flagId;
    bool8 unlocked;

    return ADMG_TryGetIndexedFlagId(firstFlag, index, NUM_BADGES, 1, &flagId)
        && ADMG_TryReadFlag(flagId, &unlocked) && unlocked;
}

// By OW_REGION_HM_BADGES, in an added region with badges of its own. Anywhere else, by Hoenn's. Badges count from 0
bool32 HasBadgeForRegionHm(u32 regionBadge, u32 hoennBadge)
{
    const struct ADMG_RegionContent *region = ADMG_GetCurrentAddedRegion();
    u32 setting = REGION_HM_BADGES_HOENN;

    if (region != NULL && region->badgeFlag != 0)
    {
        setting = ADMG_GetFeatureSetting(ADMG_SETTING_REGION_HM_BADGES);
        if (setting != REGION_HM_BADGES_HOENN && HasBadge(region->badgeFlag, regionBadge))
            return TRUE;
    }
    return (setting == REGION_HM_BADGES_HOENN || setting == REGION_HM_BADGES_EITHER)
        && HasBadge(FLAG_BADGE01_GET, hoennBadge);
}

static bool32 HasBadgeForFieldMove(enum FieldMove fieldMove)
{
    const struct FieldMoveInfo *info = FieldMove_GetInfo(fieldMove);
    const struct ADMG_RegionContent *region;
    if (info == NULL)
        return FALSE;

    region = ADMG_GetCurrentAddedRegion();
    if (region != NULL)
    {
        u32 badge = region->fieldMoveBadges != NULL ? region->fieldMoveBadges[fieldMove] : 0;
        return HasBadgeForRegionHm(badge != 0 ? badge - 1 : info->arg, info->arg);
    }

    if (ADMG_IsFrlgContext())
    {
        u32 setting = ADMG_GetFeatureSetting(ADMG_SETTING_KANTO_HM_BADGES);

        // Kanto's badge order, which a setting can replace or supplement with Hoenn's.
        if (setting != KANTO_HM_BADGES_HOENN)
        {
            u32 kantoIndex = GetKantoBadgeIndex(fieldMove);
            if (kantoIndex == NO_BADGE_INDEX)
                kantoIndex = info->arg;
            if (HasBadge(ADMG_KANTO_FLAG_BADGE01_GET, kantoIndex))
                return TRUE;
            if (setting == KANTO_HM_BADGES_KANTO)
                return FALSE;
        }
    }

    return HasBadge(FLAG_BADGE01_GET, info->arg);
}

const struct FieldMoveUnlock gFieldMoveUnlocks[FIELD_MOVE_UNLOCK_COUNT] =
{
    [CANT_UNLOCK] =
    {
        .isUnlockedFunc = IsAlwaysFalse,
        .lockedMessage = gText_EmptyString2,
    },
    [ALWAYS_UNLOCKED] =
    {
        .isUnlockedFunc = IsAlwaysTrue,
        .lockedMessage = gText_EmptyString2,
    },
    [BADGE_UNLOCK] =
    {
        .isUnlockedFunc = HasBadgeForFieldMove,
        .lockedMessage = gText_CantUseUntilNewBadge,
    },
};

const struct FieldMoveInfo gFieldMoveInfo[FIELD_MOVES_COUNT] =
{
    [FIELD_MOVE_CUT] =
    {
        .fieldMoveFunc = SetUpFieldMove_Cut,
        .unlockType = BADGE_UNLOCK,
        .moveID = MOVE_CUT,
        .partyMsgID = PARTY_MSG_NOTHING_TO_CUT,
        .arg = FLAG_TO_BADGE(FLAG_BADGE01_GET),
    },

    [FIELD_MOVE_FLASH] =
    {
        .fieldMoveFunc = SetUpFieldMove_Flash,
        .unlockType = BADGE_UNLOCK,
        .moveID = MOVE_FLASH,
        .partyMsgID = PARTY_MSG_CANT_USE_HERE,
        .arg = FLAG_TO_BADGE(FLAG_BADGE02_GET),
    },

    [FIELD_MOVE_ROCK_SMASH] =
    {
        .fieldMoveFunc = SetUpFieldMove_RockSmash,
        .unlockType = BADGE_UNLOCK,
        .moveID = MOVE_ROCK_SMASH,
        .partyMsgID = PARTY_MSG_CANT_USE_HERE,
        .arg = FLAG_TO_BADGE(FLAG_BADGE03_GET),
    },

    [FIELD_MOVE_STRENGTH] =
    {
        .fieldMoveFunc = SetUpFieldMove_Strength,
        .unlockType = BADGE_UNLOCK,
        .moveID = MOVE_STRENGTH,
        .partyMsgID = PARTY_MSG_CANT_USE_HERE,
        .arg = FLAG_TO_BADGE(FLAG_BADGE04_GET),
    },

    [FIELD_MOVE_SURF] =
    {
        .fieldMoveFunc = SetUpFieldMove_Surf,
        .unlockType = BADGE_UNLOCK,
        .moveID = MOVE_SURF,
        .partyMsgID = PARTY_MSG_CANT_SURF_HERE,
        .arg = FLAG_TO_BADGE(FLAG_BADGE05_GET),
    },

    [FIELD_MOVE_FLY] =
    {
        .fieldMoveFunc = SetUpFieldMove_Fly,
        .unlockType = BADGE_UNLOCK,
        .moveID = MOVE_FLY,
        .partyMsgID = PARTY_MSG_CANT_USE_HERE,
        .arg = FLAG_TO_BADGE(FLAG_BADGE06_GET),
    },

    [FIELD_MOVE_DIVE] =
    {
        .fieldMoveFunc = SetUpFieldMove_Dive,
        .unlockType = BADGE_UNLOCK,
        .moveID = MOVE_DIVE,
        .partyMsgID = PARTY_MSG_CANT_USE_HERE,
        .arg = FLAG_TO_BADGE(FLAG_BADGE07_GET),
    },

    [FIELD_MOVE_WATERFALL] =
    {
        .fieldMoveFunc = SetUpFieldMove_Waterfall,
        .unlockType = BADGE_UNLOCK,
        .moveID = MOVE_WATERFALL,
        .partyMsgID = PARTY_MSG_CANT_USE_HERE,
        .arg = FLAG_TO_BADGE(FLAG_BADGE08_GET),
    },

    [FIELD_MOVE_TELEPORT] =
    {
        .fieldMoveFunc = SetUpFieldMove_Teleport,
        .unlockType = ALWAYS_UNLOCKED,
        .moveID = MOVE_TELEPORT,
        .partyMsgID = PARTY_MSG_CANT_USE_HERE,
    },

    [FIELD_MOVE_DIG] =
    {
        .fieldMoveFunc = SetUpFieldMove_Dig,
        .unlockType = ALWAYS_UNLOCKED,
        .moveID = MOVE_DIG,
        .partyMsgID = PARTY_MSG_CANT_USE_HERE,
    },

    [FIELD_MOVE_SECRET_POWER] =
    {
        .fieldMoveFunc = SetUpFieldMove_SecretPower,
        .unlockType = ALWAYS_UNLOCKED,
        .moveID = MOVE_SECRET_POWER,
        .partyMsgID = PARTY_MSG_CANT_USE_HERE,
    },

    [FIELD_MOVE_MILK_DRINK] =
    {
        .fieldMoveFunc = SetUpFieldMove_SoftBoiled,
        .unlockType = ALWAYS_UNLOCKED,
        .moveID = MOVE_MILK_DRINK,
        .partyMsgID = PARTY_MSG_NOT_ENOUGH_HP,
    },

    [FIELD_MOVE_SOFT_BOILED] =
    {
        .fieldMoveFunc = SetUpFieldMove_SoftBoiled,
        .unlockType = ALWAYS_UNLOCKED,
        .moveID = MOVE_SOFT_BOILED,
        .partyMsgID = PARTY_MSG_NOT_ENOUGH_HP,
    },

    [FIELD_MOVE_SWEET_SCENT] =
    {
        .fieldMoveFunc = SetUpFieldMove_SweetScent,
        .unlockType = ALWAYS_UNLOCKED,
        .moveID = MOVE_SWEET_SCENT,
        .partyMsgID = PARTY_MSG_CANT_USE_HERE,
    },
    [FIELD_MOVE_ROCK_CLIMB] =
    {
        .fieldMoveFunc = SetUpFieldMove_RockClimb,
#if ADMG_DEFAULT_OW_ROCK_CLIMB_FIELD_MOVE // Store the default here; FieldMove_UnlockType reads the runtime setting
        .unlockType = ALWAYS_UNLOCKED,
#else
        .unlockType = CANT_UNLOCK,
#endif
        .moveID = MOVE_ROCK_CLIMB,
        .partyMsgID = PARTY_MSG_CANT_USE_HERE,
        .hideIfLocked = TRUE,
    },
    [FIELD_MOVE_DEFOG] =
    {
        .fieldMoveFunc = SetUpFieldMove_Defog,
#if ADMG_DEFAULT_OW_DEFOG_FIELD_MOVE // Store the default here; FieldMove_UnlockType reads the runtime setting
        .unlockType = ALWAYS_UNLOCKED,
#else
        .unlockType = CANT_UNLOCK,
#endif
        .moveID = MOVE_DEFOG,
        .partyMsgID = PARTY_MSG_CANT_USE_HERE,
        .hideIfLocked = TRUE,
    },
};

// Expose the inline IsFieldMoveUnlocked check to native callers, rejecting out-of-range IDs
// Rock Climb and Defog follow OW_ROCK_CLIMB_FIELD_MOVE and OW_DEFOG_FIELD_MOVE at runtime
ADMG_NATIVE_ENTRY ADMG_Word ADMG_IsFieldMoveUnlocked(ADMG_Word fieldMove)
{
    return fieldMove < FIELD_MOVES_COUNT && IsFieldMoveUnlocked(fieldMove);
}

ADMG_RETAIN_FUNCTION(ADMG_IsFieldMoveUnlocked);
