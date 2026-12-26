#include "global.h"
#include "test/battle.h"

WILD_BATTLE_TEST("An item given by the player to the wild mon is not duplicated if the mon is caught")
{
    GIVEN {
        ASSUME(GetMoveEffect(MOVE_TRICK) == EFFECT_TRICK);
        WITH_CONFIG(B_STEAL_WILD_ITEMS, GEN_9);
        PLAYER(SPECIES_WOBBUFFET) { Item(ITEM_SUPER_POTION); }
        OPPONENT(SPECIES_WOBBUFFET) { Item(ITEM_HYPER_POTION); }
    } WHEN {
        TURN { MOVE(player, MOVE_TRICK); }
        TURN { USE_ITEM(player, ITEM_MASTER_BALL); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_TRICK, player);
    } THEN {
        EXPECT_EQ(FALSE, CheckBagHasItem(ITEM_HYPER_POTION, 1));
        EXPECT_EQ(FALSE, CheckBagHasItem(ITEM_SUPER_POTION, 1));
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][1], MON_DATA_HELD_ITEM), ITEM_HYPER_POTION);
    }
}

WILD_BATTLE_TEST("Empty party slots are left empty when stats are recalculated at the end of a battle")
{
    GIVEN {
        WITH_CONFIG(B_RECALCULATE_STATS, GEN_5);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH); }
    } SCENE {
        HP_BAR(opponent, hp: 0);
    } THEN {
        for (enum PartySlot i = PARTY_SLOT_1; i < PARTY_SIZE; i++)
        {
            struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];
            EXPECT_EQ(GetMonData(mon, MON_DATA_SPECIES), SPECIES_NONE);
            EXPECT_EQ(GetMonData(mon, MON_DATA_HP), 0);
            EXPECT_EQ(GetMonData(mon, MON_DATA_MAX_HP), 0);
            EXPECT_EQ(GetMonData(mon, MON_DATA_ATK), 0);
            EXPECT_EQ(GetMonData(mon, MON_DATA_DEF), 0);
            EXPECT_EQ(GetMonData(mon, MON_DATA_SPEED), 0);
            EXPECT_EQ(GetMonData(mon, MON_DATA_SPATK), 0);
            EXPECT_EQ(GetMonData(mon, MON_DATA_SPDEF), 0);
        }
    }
}
