#ifndef GUARD_SAFARI_ZONE_H
#define GUARD_SAFARI_ZONE_H

#include "constants/safaris.h"

extern const u8 SafariZone_EventScript_TimesUp[];
extern const u8 SafariZone_EventScript_RetirePrompt[];
extern const u8 SafariZone_EventScript_OutOfBallsMidBattle[];
extern const u8 SafariZone_EventScript_OutOfBalls[];
extern const u8 *const gBattlescriptsForSafariActions[];

enum SafariActions
{
    SAFARI_ACTIONS_RSE,
    SAFARI_ACTIONS_FRLG,
};

// The Safari in progress, in ADMG_SAVE_SECTION_SAFARI. Upstream keeps it in SaveBlock3, which would change the save's
// layout with the option
struct ADMG_SafariState
{
    u8 activeSafari; // enum SafariEvents
    u8 numSafariBalls;
    u8 safariZoneCaughtMons;
    u8 safariZonePkblkUses;
    u16 safariZoneStepCounter;
    struct PokeblockFeeder pokeblockFeeders[NUM_POKEBLOCK_FEEDERS];
};

struct ADMG_SaveRegion;
// Fills in the section to save. It has no Safari in it unless OW_ALLOW_SAFARI_SAVING is on
void ADMG_GetSafariSaveRegion(struct ADMG_SaveRegion *region);
// Loads the section, or no Safari from a save without one. Takes and returns the slot's status
u8 ADMG_LoadSafari(u8 slotStatus);
// Clears the Safari in progress, its counts and its feeders. A new game starts without those of the save loaded before it
void ADMG_ResetSafari(void);

bool32 GetSafariZoneFlag(void);
void ResetSafariZoneFlag(void);

void SetSafariWarpState(u32 state);
void ClearSafariWarpState(void);
void EnterSafariMode(enum SafariEvents safariId);
struct Pokeblock *SafariZoneGetActivePokeblock(void);
void SetSafariExitWarp(void);
void ExitSafariMode(void);
bool32 ShouldRetireFromSafariOnWhiteout(void);
void SetSafariWhiteoutWarp(void);
bool32 CannotEscapeSafari(void);

bool8 SafariZoneTakeStep(void);
void SafariZoneRetirePrompt(void);

void IncrementSafariValuesPostBattle(u32 pokeblocksUsed, bool32 wasMonCaught);

void SafariZoneActivatePokeblockFeeder(u8 pkblId);
u32 GetPokeblockFeederNature(void);

bool32 IsSafariEnding(void);
void PrepareStartMenuSafariString();
bool32 DoesSafariUsePlayerPokemon(void);

u32 GetSafariBallCount(void);
u32 GetSafariZoneBallMultiplier(void);
enum SafariActions GetSafariActions(void);
void DecrementSafariBalls(void);

#endif // GUARD_SAFARI_ZONE_H
