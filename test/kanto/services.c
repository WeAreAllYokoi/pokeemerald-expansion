#include "global.h"
#include "admg_native_save.h"
#include "admg_state.h"
#include "daycare.h"
#include "event_data.h"
#include "party_menu.h"
#include "pokemon.h"
#include "constants/species.h"
#include "constants/trainer_tower.h"
#include "test/overworld_script.h"
#include "test/test.h"

void PutMonInRoute5Daycare(void);
bool8 IsThereMonInRoute5Daycare(void);

TEST("Route 5 Day Care storage is separate from Hoenn Day Care")
{
    ZeroPlayerPartyMons();
    RUN_OVERWORLD_SCRIPT(
        givemon SPECIES_PIKACHU, 10;
    );

    gPartyMenu.slotId = 0;
    PutMonInRoute5Daycare();

    EXPECT(IsThereMonInRoute5Daycare());
    EXPECT_EQ(GetBoxMonData(&ADMG_ROUTE5_DAYCARE_MON.mon, MON_DATA_SPECIES), SPECIES_PIKACHU);
    EXPECT_EQ(CountPokemonInDaycare(&gSaveBlock1Ptr->daycare), 0);
}

TEST("Hoenn Day Care storage does not overwrite Route 5 Day Care")
{
    ZeroPlayerPartyMons();
    RUN_OVERWORLD_SCRIPT(
        givemon SPECIES_EEVEE, 10;
    );

    gSpecialVar_0x8004 = 0;
    StoreSelectedPokemonInDaycare();

    EXPECT_EQ(CountPokemonInDaycare(&gSaveBlock1Ptr->daycare), 1);
    EXPECT(!IsThereMonInRoute5Daycare());
    EXPECT_EQ(GetBoxMonData(&ADMG_ROUTE5_DAYCARE_MON.mon, MON_DATA_SPECIES), SPECIES_NONE);
}

TEST("ADMG_InitRegionalEventData resets Trainer Tower bestTime fields")
{
    for (u32 i = 0; i < NUM_TOWER_CHALLENGE_TYPES; i++)
        gADMG_KantoServices.trainerTower[i].bestTime = 1234;

    ADMG_InitRegionalEventData();

    for (u32 i = 0; i < NUM_TOWER_CHALLENGE_TYPES; i++)
        EXPECT_EQ(gADMG_KantoServices.trainerTower[i].bestTime, TRAINER_TOWER_MAX_TIME);
}

TEST("ADMG_GetRegionalSaveRegions includes Kanto services with full size")
{
    struct ADMG_SaveRegion regions[ADMG_SAVE_REGIONAL_REGIONS];
    u32 count = ADMG_GetRegionalSaveRegions(regions);
    bool32 found = FALSE;

    EXPECT_EQ(count, ADMG_SAVE_REGIONAL_REGIONS);
    for (u32 i = 0; i < count; i++)
    {
        if (regions[i].section == ADMG_SAVE_SECTION_REGIONAL_KANTO_SERVICES)
        {
            found = TRUE;
            EXPECT_EQ(regions[i].data, &gADMG_KantoServices);
            EXPECT_EQ(regions[i].size, sizeof(gADMG_KantoServices));
        }
    }
    EXPECT(found);
}
