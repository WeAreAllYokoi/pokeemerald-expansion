#include "global.h"
#include "test/test.h"
#include "test/overworld_script.h"
#include "event_data.h"
#include "script.h"
#include "constants/decorations.h"
#include "constants/field_move.h"
#include "constants/moves.h"
#include "constants/event_objects.h"
#include "constants/vars.h"

TEST("Script_HasNoEffect control flow")
{
    const u8 *script = OVERWORLD_SCRIPT(
        nop;
        nop1;
        checkflag FLAG_TEMP_1;
        checktrainerflag 0;
        compare VAR_TEMP_0, 0;
        goto_if_eq GoneTo;
      GoneTo:
        call Sub;
        call_if_eq Sub;
        end;

      Sub:
        goto SubRet;
      SubRet:
        return;
    );
    EXPECT(Script_HasNoEffect(script));
}

TEST("Script_HasNoEffect variables")
{
    // Writes to special variables are not considered player-visible
    // because their values are indeterminate if the player has control.
    const u8 *writeSpecial = OVERWORLD_SCRIPT(
        setvar VAR_0x8000, 1;
        addvar VAR_0x8000, 1;
        subvar VAR_0x8000, VAR_TEMP_0;
        copyvar VAR_0x8000, VAR_TEMP_0;
        setorcopyvar VAR_0x8000, VAR_TEMP_0;
        specialvar VAR_RESULT, GetPlayerFacingDirection;
        getplayerxy VAR_0x8000, VAR_0x8001;
        getpartysize;
        checkitemspace ITEM_POTION, 1;
        checkitem ITEM_POTION, 1;
        checkitemtype ITEM_POTION;
        checkpcitem ITEM_POTION, 1;
        checkdecorspace DECOR_SNORLAX_DOLL;
        checkdecor DECOR_SNORLAX_DOLL;
        checkfieldmove 0, TRUE; // doesn't work with enums currently
        random 2;
        checkmoney 5000;
        getpokenewsactive POKENEWS_LILYCOVE;
        checkplayergender;
        checkcoins VAR_RESULT;
        checkmodernfatefulencounter 0;
        end;
    );

    // Writes to other variables are considered player-visible because
    // their values are preserved even while the player has control.
    const u8 *setVariable = OVERWORLD_SCRIPT(
        setvar VAR_TEMP_0, 1;
        end;
    );

    const u8 *addVariable = OVERWORLD_SCRIPT(
        addvar VAR_TEMP_0, 1;
        end;
    );

    const u8 *subVariable = OVERWORLD_SCRIPT(
        subvar VAR_TEMP_0, 1;
        end;
    );

    const u8 *copyVariable = OVERWORLD_SCRIPT(
        copyvar VAR_TEMP_0, VAR_RESULT;
        end;
    );

    const u8 *setorcopyVariable = OVERWORLD_SCRIPT(
        setorcopyvar VAR_TEMP_0, VAR_RESULT;
        end;
    );

    const u8 *specialvarVariable = OVERWORLD_SCRIPT(
        specialvar VAR_TEMP_0, GetPlayerFacingDirection;
        end;
    );

    const u8 *getPlayerXYVariable1 = OVERWORLD_SCRIPT(
        getplayerxy VAR_TEMP_0, VAR_RESULT;
        end;
    );

    const u8 *getPlayerXYVariable2 = OVERWORLD_SCRIPT(
        getplayerxy VAR_RESULT, VAR_TEMP_0;
        end;
    );

    const u8 *checkCoinsVariable = OVERWORLD_SCRIPT(
        checkcoins VAR_TEMP_0;
        end;
    );

    EXPECT(Script_HasNoEffect(writeSpecial));
    EXPECT(!Script_HasNoEffect(setVariable));
    EXPECT(!Script_HasNoEffect(addVariable));
    EXPECT(!Script_HasNoEffect(subVariable));
    EXPECT(!Script_HasNoEffect(copyVariable));
    EXPECT(!Script_HasNoEffect(setorcopyVariable));
    EXPECT(!Script_HasNoEffect(specialvarVariable));
    EXPECT(!Script_HasNoEffect(getPlayerXYVariable1));
    EXPECT(!Script_HasNoEffect(getPlayerXYVariable2));
    EXPECT(!Script_HasNoEffect(checkCoinsVariable));
}

TEST("addvar subtracts a negative number")
{
    VarSet(VAR_TEMP_0, 3);
    VarSet(VAR_TEMP_1, 0x20000);
    VarSet(VAR_TEMP_2, 1);
    RUN_OVERWORLD_SCRIPT(
        addvar VAR_TEMP_0, -1;
        addvar VAR_TEMP_1, -0x8000;
        addvar VAR_TEMP_2, 0x7FFF;
        addvar VAR_TEMP_2, 0x7FFF;
        addvar VAR_TEMP_2, 1;
    );
    EXPECT_EQ(VarGet(VAR_TEMP_0), 2);
    EXPECT_EQ(VarGet(VAR_TEMP_1), 0x18000);
    EXPECT_EQ(VarGet(VAR_TEMP_2), 0x10000);
}

TEST("Script comparisons with -1 still match after addvar goes below 0")
{
    VarSet(VAR_TEMP_0, 0);
    VarSet(VAR_TEMP_1, 0);
    RUN_OVERWORLD_SCRIPT(
        addvar VAR_TEMP_0, -1;
        goto_if_ne VAR_TEMP_0, -1, Done;
        setvar VAR_TEMP_1, 1;
      Done:
        end;
    );
    EXPECT_EQ(VarGet(VAR_TEMP_0), 0xFFFFFFFF);
    EXPECT_EQ(VarGet(VAR_TEMP_1), 1);
}

TEST("A script goes on after it moves someone who isn't on the map")
{
    const u8 *moveAbsent = OVERWORLD_SCRIPT(
        applymovement OBJ_EVENT_ID_FOLLOWER, Common_Movement_WalkUp;
        end;
    );

    EXPECT(Script_HasNoEffect(moveAbsent));
    VarSet(VAR_RESULT, 0);
    RUN_OVERWORLD_SCRIPT(
        applymovement OBJ_EVENT_ID_FOLLOWER, Common_Movement_WalkUp;
        setvar VAR_RESULT, 1;
    );
    EXPECT_EQ(VarGet(VAR_RESULT), 1);
}
