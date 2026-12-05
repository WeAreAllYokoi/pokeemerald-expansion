#ifndef GUARD_ADMG_BATTLE_INTRO_H
#define GUARD_ADMG_BATTLE_INTRO_H

// How a link battle between two players opens: a scene with both players' characters, in place of the cards with their
// names. It's for the Cable Club's single and double battles, with the same game on both sides.

#include "admg_character_look.h"

enum
{
    ADMG_BATTLE_INTRO_NONE,
    ADMG_BATTLE_INTRO_CARDS,
    ADMG_BATTLE_INTRO_SHOWDOWN, // for team battles
};

#define ADMG_TEAM_NAME_LENGTH 25

// The host fills this in before it starts the battle. The arrays have the player's first, then the opponent's.
struct ADMG_BattleIntro
{
    u8 style;
    bool8 hasOpponentLook; // or the opponent is Brendan or May
    u8 teamColors[2];
    u8 teamNames[2][ADMG_TEAM_NAME_LENGTH + 1];
    struct CharacterLook opponentLook;
};

extern struct ADMG_BattleIntro gADMG_BattleIntro;

bool32 ADMG_IsBattleIntroActive(void);
void ADMG_RememberIntroPlayers(void); // while the first link is open
void ADMG_StartBattleIntro(void);
// The party's condition, as the link sends it for the VS screen
void ADMG_SetBattleIntroParties(u32 player, u32 opponent);
void Task_ADMG_OpenBattlefield(u8 taskId);
// Created characters aren't on the battlefield
void ADMG_HideOpponentInBattle(u32 spriteId);
// With no trainer to show, the battle goes from the opening to the first Pokémon
bool32 ADMG_IsBattlefieldEmpty(void);

#endif // GUARD_ADMG_BATTLE_INTRO_H
