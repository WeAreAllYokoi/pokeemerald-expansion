#include "global.h"
#include "admg_region.h"
#include "data.h"
#include "pokemon.h"
#include "test/test.h"

static bool32 CanHaveAbility(enum Species species, enum Ability ability)
{
    for (u32 i = 0; i < NUM_ABILITY_SLOTS; i++)
    {
        if (gSpeciesInfo[species].abilities[i] == ability)
            return TRUE;
    }
    return FALSE;
}

// Names every Pokémon with an ability its species can't have, and returns how many there are
static u32 CountWrongAbilities(const struct Trainer *trainers, u32 count)
{
    u32 wrong = 0;

    for (u32 i = 0; i < count; i++)
    {
        // With a pool, the party is picked from poolSize Pokémon
        u32 size = max(trainers[i].partySize, trainers[i].poolSize);

        for (u32 j = 0; trainers[i].party != NULL && j < size; j++)
        {
            const struct TrainerMon *mon = &trainers[i].party[j];

            if (mon->ability == ABILITY_NONE || CanHaveAbility(mon->species, mon->ability))
                continue;
            Test_MgbaPrintf("%S's %S can't have %S", trainers[i].trainerName, gSpeciesInfo[mon->species].speciesName, gAbilitiesInfo[mon->ability].name);
            wrong++;
        }
    }
    return wrong;
}

TEST("Every trainer's Pokémon has an ability its species can have")
{
    u32 wrong = CountWrongAbilities(gADMG_HoennTrainers[0], DIFFICULTY_COUNT * TRAINERS_COUNT_EMERALD);

    wrong += CountWrongAbilities(gADMG_KantoTrainers[0], DIFFICULTY_COUNT * TRAINERS_COUNT_FRLG);
    wrong += CountWrongAbilities(gBattlePartners[0], DIFFICULTY_COUNT * PARTNER_COUNT);
    for (u32 slot = 0; slot < ADMG_REGION_SLOTS; slot++)
    {
        if (gADMG_Regions[slot].trainers != NULL)
            wrong += CountWrongAbilities(gADMG_Regions[slot].trainers, DIFFICULTY_COUNT * gADMG_Regions[slot].trainersCount);
    }
    EXPECT_EQ(wrong, 0);
}
