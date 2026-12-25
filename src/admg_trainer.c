#include "global.h"
#include "data.h"
#include "admg_region.h"
#include "admg_state.h"
#include "admg_trainer.h"
#include "constants/battle.h"
#include "constants/flags.h"
#include "admg_extended.h"

_Static_assert(TRAINERS_COUNT_EMERALD <= MAX_TRAINERS_COUNT_EMERALD, "more trainers than MAX_TRAINERS_COUNT_EMERALD has defeat flags for");
_Static_assert(FLAGS_COUNT <= ADMG_REGION_HIDDEN_ITEM_FLAGS_FIRST, "the flags in flags.h run into the added regions' hidden item flags");
_Static_assert(VARS_END < ADMG_STATE_KANTO_NATIVE_VARS_FIRST, "the variables in vars.h run into Kanto's variables");
_Static_assert(TRAINER_PARTNER(PARTNER_COUNT) <= ADMG_KANTO_TRAINER_FIRST, "the trainers and partners run into Kanto's trainers");
_Static_assert(ADMG_KANTO_TRAINER_LAST < ADMG_REGION_TRAINERS_FIRST && ADMG_REGION_TRAINERS_LAST < TRAINER_SECRET_BASE, "the added regions' trainers run into other trainers");

const struct Trainer gADMG_AddedTrainers[DIFFICULTY_COUNT] = {0};

static bool8 ADMG_RejectTrainer(u32 identifier, const char *operation)
{
    ADMG_StateAccessRejected(identifier, operation);
    return FALSE;
}

static bool32 IsAddedRegionTrainerId(u32 trainerId)
{
    u32 index = trainerId - ADMG_REGION_TRAINERS_FIRST;
    if (trainerId < ADMG_REGION_TRAINERS_FIRST || trainerId > ADMG_REGION_TRAINERS_LAST)
        return FALSE;
    return index % ADMG_REGION_TRAINERS != 0
        && index % ADMG_REGION_TRAINERS < gADMG_Regions[index / ADMG_REGION_TRAINERS].trainersCount;
}

bool32 ADMG_IsRegionTrainerId(u32 trainerId)
{
    return (trainerId > ADMG_KANTO_TRAINER_FIRST && trainerId < ADMG_KANTO_TRAINER_FIRST + ADMG_KANTO_TRAINERS_COUNT)
        || IsAddedRegionTrainerId(trainerId);
}

ADMG_NATIVE_ENTRY bool8 ADMG_TryResolveTrainer(u32 trainerId, struct ADMG_TrainerRef *ref)
{
    struct ADMG_TrainerRef resolved;
    if (ref == NULL)
        return ADMG_RejectTrainer(trainerId, __func__);
    resolved.canonicalId = trainerId;
    if (trainerId >= FIRST_ADDED_TRAINER && trainerId - FIRST_ADDED_TRAINER < RUNTIME_ADDED_TRAINERS_COUNT)
    {
        resolved.owner = ADMG_TRAINER_ADDED;
        resolved.nativeIndex = trainerId - FIRST_ADDED_TRAINER;
    }
    else if (trainerId < TRAINERS_COUNT_EMERALD)
    {
        resolved.owner = ADMG_TRAINER_HOENN;
        resolved.nativeIndex = trainerId;
    }
    else if (trainerId > ADMG_KANTO_TRAINER_FIRST
          && trainerId < ADMG_KANTO_TRAINER_FIRST + ADMG_KANTO_TRAINERS_COUNT)
    {
        resolved.owner = ADMG_TRAINER_KANTO;
        resolved.nativeIndex = trainerId - ADMG_KANTO_TRAINER_FIRST;
    }
    else if (IsAddedRegionTrainerId(trainerId))
    {
        resolved.owner = ADMG_TRAINER_REGION;
        resolved.nativeIndex = trainerId - ADMG_REGION_TRAINERS_FIRST;
    }
    else if (trainerId > MAX_TRAINERS_COUNT_EMERALD + PARTNER_NONE
          && trainerId < MAX_TRAINERS_COUNT_EMERALD + PARTNER_COUNT)
    {
        resolved.owner = ADMG_TRAINER_PARTNER;
        resolved.nativeIndex = trainerId - MAX_TRAINERS_COUNT_EMERALD;
    }
    else
        return ADMG_RejectTrainer(trainerId, __func__);
    *ref = resolved;
    return TRUE;
}

ADMG_NATIVE_ENTRY bool8 ADMG_TryGetOwnedTrainer(u32 owner, u32 index, u32 difficulty, const struct Trainer **trainer)
{
    const struct Trainer *selected;
    if (trainer == NULL || difficulty >= DIFFICULTY_COUNT)
        return ADMG_RejectTrainer(difficulty, __func__);
    switch (owner)
    {
    case ADMG_TRAINER_HOENN:
        if (index >= TRAINERS_COUNT_EMERALD)
            return ADMG_RejectTrainer(index, __func__);
        selected = &gADMG_HoennTrainers[difficulty][index];
        break;
    case ADMG_TRAINER_KANTO:
        if (index >= ADMG_KANTO_TRAINERS_COUNT)
            return ADMG_RejectTrainer(index, __func__);
        selected = &gADMG_KantoTrainers[difficulty][index];
        break;
    case ADMG_TRAINER_PARTNER:
        if (index >= PARTNER_COUNT)
            return ADMG_RejectTrainer(index, __func__);
        selected = &gBattlePartners[difficulty][index];
        break;
    case ADMG_TRAINER_ADDED:
        if (index >= RUNTIME_ADDED_TRAINERS_COUNT)
            return ADMG_RejectTrainer(index, __func__);
        selected = &gADMG_AddedTrainers[difficulty * RUNTIME_ADDED_TRAINERS_COUNT + index];
        break;
    case ADMG_TRAINER_REGION:
    {
        const struct ADMG_RegionContent *content;
        if (!IsAddedRegionTrainerId(ADMG_REGION_TRAINERS_FIRST + index))
            return ADMG_RejectTrainer(index, __func__);
        content = &gADMG_Regions[index / ADMG_REGION_TRAINERS];
        selected = &content->trainers[difficulty * content->trainersCount + index % ADMG_REGION_TRAINERS];
        break;
    }
    default:
        return ADMG_RejectTrainer(owner, __func__);
    }
    *trainer = selected;
    return TRUE;
}

ADMG_NATIVE_ENTRY bool8 ADMG_TryGetTrainerRow(u32 trainerId, u32 difficulty, const struct Trainer **trainer)
{
    struct ADMG_TrainerRef ref;
    if (!ADMG_TryResolveTrainer(trainerId, &ref))
        return FALSE;
    if (trainer == NULL || difficulty >= DIFFICULTY_COUNT)
        return ADMG_RejectTrainer(difficulty, __func__);
    /* Preserve the existing TESTING override for legacy named accessors.
     * Explicit owned queries can still inspect the complete original table. */
    if (ref.owner == ADMG_TRAINER_HOENN)
    {
        *trainer = &gTrainers[difficulty][ref.nativeIndex];
        return TRUE;
    }
    return ADMG_TryGetOwnedTrainer(ref.owner, ref.nativeIndex, difficulty, trainer);
}

ADMG_NATIVE_ENTRY bool8 ADMG_TryGetTrainerStruct(u32 trainerId, const struct Trainer **trainer)
{
    struct ADMG_TrainerRef ref;
    const struct Trainer *selected;
    u32 difficulty;
    u64 generation;
    if (trainer == NULL)
        return ADMG_RejectTrainer(trainerId, __func__);
    if (!ADMG_TryResolveTrainer(trainerId, &ref))
        return FALSE;
    if (gIsDebugBattle)
    {
        selected = GetDebugAiTrainer();
        if (selected == NULL)
            return ADMG_RejectTrainer(trainerId, __func__);
        *trainer = selected;
        return TRUE;
    }
    generation = ADMG_BeginStateAccessCheck();
    if (ref.owner == ADMG_TRAINER_PARTNER)
        difficulty = GetBattlePartnerDifficultyLevel(trainerId);
    else
        difficulty = GetTrainerDifficultyLevel(trainerId);
    if (!ADMG_TryGetTrainerRow(trainerId, difficulty, &selected)
     || !ADMG_EndStateAccessCheck(generation))
        return FALSE;
    *trainer = selected;
    return TRUE;
}

ADMG_NATIVE_ENTRY bool8 ADMG_TryGetTrainerDefeatFlagId(u32 trainerId, u32 *flagId)
{
    u32 first, index, count;
    u16 baseFlagId;
    if (flagId == NULL)
        return ADMG_RejectTrainer(trainerId, __func__);
    if (trainerId >= FIRST_ADDED_TRAINER)
    {
        /* An added trainer's defeat flag is in the extended flag range (admg_extended.h). */
        if (trainerId - FIRST_ADDED_TRAINER >= RUNTIME_ADDED_TRAINERS_COUNT)
            return ADMG_RejectTrainer(trainerId, __func__);
        *flagId = ADMG_ADDED_TRAINER_FLAGS_START + (trainerId - FIRST_ADDED_TRAINER);
        return TRUE;
    }
    if (trainerId < MAX_TRAINERS_COUNT_EMERALD)
    {
        first = TRAINER_FLAGS_START;
        index = trainerId;
        count = MAX_TRAINERS_COUNT_EMERALD;
    }
    else if (trainerId > ADMG_KANTO_TRAINER_FIRST && trainerId <= ADMG_KANTO_TRAINER_LAST)
    {
        first = ADMG_KANTO_DEFEAT_FLAG_FIRST;
        index = trainerId - ADMG_KANTO_TRAINER_FIRST;
        count = ADMG_KANTO_DEFEAT_FLAG_COUNT;
    }
    else if (IsAddedRegionTrainerId(trainerId))
    {
        u32 slot = (trainerId - ADMG_REGION_TRAINERS_FIRST) / ADMG_REGION_TRAINERS;
        first = ADMG_REGION_FLAGS_FIRST + slot * ADMG_REGION_FLAGS + ADMG_REGION_STORY_FLAGS;
        index = (trainerId - ADMG_REGION_TRAINERS_FIRST) % ADMG_REGION_TRAINERS;
        count = ADMG_REGION_TRAINERS;
    }
    else
        return ADMG_RejectTrainer(trainerId, __func__);
    if (!ADMG_TryGetIndexedFlagId(first, index, count, 1, &baseFlagId))
        return FALSE;
    *flagId = baseFlagId;
    return TRUE;
}
