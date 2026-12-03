#ifndef GUARD_BATTLE_STATUS_MENU_H
#define GUARD_BATTLE_STATUS_MENU_H

#include "gba/io_reg.h"
#include "config/battle.h"

void CB2_BattleInfoFromBattle(void);

// The button that opens the Battle Info menu: R_BUTTON, or L_BUTTON for any other B_BATTLE_INFO_BUTTON value, since the
// menu only has graphics for those two
static inline u32 GetBattleInfoButton(void)
{
    return B_BATTLE_INFO_BUTTON == R_BUTTON ? R_BUTTON : L_BUTTON;
}

#endif // GUARD_BATTLE_STATUS_MENU_H
