#include "global.h"
#include "admg_trainer_actor.h"
#include "admg_state.h"
#include "admg_trainer.h"
#include "battle.h"
#include "battle_ai_switch.h"
#include "battle_ai_util.h"
#include "battle_anim.h"
#include "battle_controllers.h"
#include "battle_message.h"
#include "battle_interface.h"
#include "battle_setup.h"
#include "battle_tower.h"
#include "battle_z_move.h"
#include "bg.h"
#include "data.h"
#include "frontier_util.h"
#include "item_use.h"
#include "link.h"
#include "main.h"
#include "m4a.h"
#include "palette.h"
#include "party_menu.h"
#include "pokeball.h"
#include "pokemon.h"
#include "reshow_battle_screen.h"
#include "sound.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "trainer.h"
#include "util.h"
#include "window.h"
#include "constants/battle_anim.h"
#include "constants/battle_partner.h"
#include "constants/songs.h"
#include "constants/party_menu.h"
#include "constants/trainers.h"
#include "test/battle.h"

static void PlayerPartnerHandleDrawTrainerPic(enum BattlerId battler);
static void PlayerPartnerHandleTrainerSlide(enum BattlerId battler);
static void PlayerPartnerHandleTrainerSlideBack(enum BattlerId battler);
static void PlayerPartnerHandleChooseAction(enum BattlerId battler);
static void PlayerPartnerHandleChooseMove(enum BattlerId battler);
static void PlayerPartnerHandleChoosePokemon(enum BattlerId battler);
static void PlayerPartnerHandleIntroTrainerBallThrow(enum BattlerId battler);
static void PlayerPartnerHandleDrawPartyStatusSummary(enum BattlerId battler);
static void PlayerPartnerHandleEndLinkBattle(enum BattlerId battler);

static void PlayerPartnerBufferRunCommand(enum BattlerId battler);

static void (*const sPlayerPartnerBufferCommands[CONTROLLER_CMDS_COUNT])(enum BattlerId battler) =
{
    [CONTROLLER_GETMONDATA]               = BtlController_HandleGetMonData,
    [CONTROLLER_GETRAWMONDATA]            = BtlController_Empty,
    [CONTROLLER_SETMONDATA]               = BtlController_HandleSetMonData,
    [CONTROLLER_SETRAWMONDATA]            = BtlController_HandleSetRawMonData,
    [CONTROLLER_LOADMONSPRITE]            = BtlController_HandleLoadMonSprite,
    [CONTROLLER_SWITCHINANIM]             = BtlController_HandleSwitchInAnim,
    [CONTROLLER_RETURNMONTOBALL]          = BtlController_HandleReturnMonToBall,
    [CONTROLLER_DRAWTRAINERPIC]           = PlayerPartnerHandleDrawTrainerPic,
    [CONTROLLER_TRAINERSLIDE]             = PlayerPartnerHandleTrainerSlide,
    [CONTROLLER_TRAINERSLIDEBACK]         = PlayerPartnerHandleTrainerSlideBack,
    [CONTROLLER_FAINTANIMATION]           = BtlController_HandleFaintAnimation,
    [CONTROLLER_PALETTEFADE]              = BtlController_Empty,
    [CONTROLLER_BALLTHROWANIM]            = BtlController_Empty,
    [CONTROLLER_PAUSE]                    = BtlController_Empty,
    [CONTROLLER_MOVEANIMATION]            = BtlController_HandleMoveAnimation,
    [CONTROLLER_PRINTSTRING]              = BtlController_HandlePrintString,
    [CONTROLLER_PRINTSTRINGPLAYERONLY]    = BtlController_Empty,
    [CONTROLLER_CHOOSEACTION]             = PlayerPartnerHandleChooseAction,
    [CONTROLLER_YESNOBOX]                 = BtlController_Empty,
    [CONTROLLER_CHOOSEMOVE]               = PlayerPartnerHandleChooseMove,
    [CONTROLLER_OPENBAG]                  = BtlController_Empty,
    [CONTROLLER_CHOOSEPOKEMON]            = PlayerPartnerHandleChoosePokemon,
    [CONTROLLER_23]                       = BtlController_Empty,
    [CONTROLLER_HEALTHBARUPDATE]          = BtlController_HandleHealthBarUpdate,
    [CONTROLLER_EXPUPDATE]                = PlayerHandleExpUpdate, // Partner's player gets experience the same way as the player.
    [CONTROLLER_STATUSICONUPDATE]         = BtlController_HandleStatusIconUpdate,
    [CONTROLLER_STATUSANIMATION]          = BtlController_HandleStatusAnimation,
    [CONTROLLER_STATUSXOR]                = BtlController_Empty,
    [CONTROLLER_DATATRANSFER]             = BtlController_Empty,
    [CONTROLLER_DMA3TRANSFER]             = BtlController_Empty,
    [CONTROLLER_PLAYBGM]                  = BtlController_Empty,
    [CONTROLLER_32]                       = BtlController_Empty,
    [CONTROLLER_TWORETURNVALUES]          = BtlController_Empty,
    [CONTROLLER_CHOSENMONRETURNVALUE]     = BtlController_Empty,
    [CONTROLLER_ONERETURNVALUE]           = BtlController_Empty,
    [CONTROLLER_ONERETURNVALUE_DUPLICATE] = BtlController_Empty,
    [CONTROLLER_HITANIMATION]             = BtlController_HandleHitAnimation,
    [CONTROLLER_CANTSWITCH]               = BtlController_Empty,
    [CONTROLLER_PLAYSE]                   = BtlController_HandlePlaySE,
    [CONTROLLER_PLAYFANFAREORBGM]         = BtlController_HandlePlayFanfareOrBGM,
    [CONTROLLER_FAINTINGCRY]              = BtlController_HandleFaintingCry,
    [CONTROLLER_INTROSLIDE]               = BtlController_HandleIntroSlide,
    [CONTROLLER_INTROTRAINERBALLTHROW]    = PlayerPartnerHandleIntroTrainerBallThrow,
    [CONTROLLER_DRAWPARTYSTATUSSUMMARY]   = PlayerPartnerHandleDrawPartyStatusSummary,
    [CONTROLLER_HIDEPARTYSTATUSSUMMARY]   = BtlController_HandleHidePartyStatusSummary,
    [CONTROLLER_ENDBOUNCE]                = BtlController_Empty,
    [CONTROLLER_SPRITEINVISIBILITY]       = BtlController_HandleSpriteInvisibility,
    [CONTROLLER_BATTLEANIMATION]          = BtlController_HandleBattleAnimation,
    [CONTROLLER_LINKSTANDBYMSG]           = BtlController_Empty,
    [CONTROLLER_RESETACTIONMOVESELECTION] = BtlController_Empty,
    [CONTROLLER_ENDLINKBATTLE]            = PlayerPartnerHandleEndLinkBattle,
    [CONTROLLER_DEBUGMENU]                = BtlController_Empty,
    [CONTROLLER_TERMINATOR_NOP]           = BtlController_TerminatorNop
};

void SetControllerToPlayerPartner(enum BattlerId battler)
{
    gBattlerBattleController[battler] = BATTLE_CONTROLLER_PLAYER_PARTNER;
    gBattlerControllerEndFuncs[battler] = PlayerPartnerBufferExecCompleted;
    gBattlerControllerFuncs[battler] = PlayerPartnerBufferRunCommand;
}

static void PlayerPartnerBufferRunCommand(enum BattlerId battler)
{
    if (IsBattleControllerActiveOnLocal(battler))
    {
        if (gBattleResources->bufferA[battler][0] < ARRAY_COUNT(sPlayerPartnerBufferCommands))
            sPlayerPartnerBufferCommands[gBattleResources->bufferA[battler][0]](battler);
        else
            BtlController_Complete(battler);
    }
}

static void Intro_WaitForHealthbox(enum BattlerId battler)
{
    bool32 finished = FALSE;

    if (!IsDoubleBattle() || HasAnyBattleFlags(BATTLE_TYPE_MULTI))
    {
        if (gSprites[gHealthboxSpriteIds[battler]].callback == SpriteCallbackDummy)
            finished = TRUE;
    }
    else
    {
        if (gSprites[gHealthboxSpriteIds[battler]].callback == SpriteCallbackDummy
            && gSprites[gHealthboxSpriteIds[GetPartnerBattler(battler)]].callback == SpriteCallbackDummy)
        {
            finished = TRUE;
        }
    }

    if (IsCryPlayingOrClearCrySongs())
        finished = FALSE;

    if (finished)
    {
        gBattleSpritesDataPtr->healthBoxesData[battler].introEndDelay = 3;
        gBattlerControllerFuncs[battler] = BtlController_Intro_DelayAndEnd;
    }
}

// Also used by the link partner.
void Controller_PlayerPartnerShowIntroHealthbox(enum BattlerId battler)
{
    if (!gBattleSpritesDataPtr->healthBoxesData[battler].ballAnimActive
        && !gBattleSpritesDataPtr->healthBoxesData[GetPartnerBattler(battler)].ballAnimActive
        && gSprites[gBattleControllerData[battler]].callback == SpriteCallbackDummy
        && gSprites[gBattlerSpriteIds[battler]].callback == SpriteCallbackDummy
        && ++gBattleSpritesDataPtr->healthBoxesData[battler].introEndDelay != 1)
    {
        gBattleSpritesDataPtr->healthBoxesData[battler].introEndDelay = 0;
        TryShinyAnimation(battler, GetBattlerMon(battler));

        if (IsDoubleBattle() && !HasAnyBattleFlags(BATTLE_TYPE_MULTI))
        {
            DestroySprite(&gSprites[gBattleControllerData[GetPartnerBattler(battler)]]);
            UpdateHealthboxAttribute(gHealthboxSpriteIds[GetPartnerBattler(battler)], GetBattlerMon(GetPartnerBattler(battler)), HEALTHBOX_ALL);
            StartHealthboxSlideIn(GetPartnerBattler(battler));
            SetHealthboxSpriteVisible(gHealthboxSpriteIds[GetPartnerBattler(battler)]);
        }

        DestroySprite(&gSprites[gBattleControllerData[battler]]);
        UpdateHealthboxAttribute(gHealthboxSpriteIds[battler], GetBattlerMon(battler), HEALTHBOX_ALL);
        StartHealthboxSlideIn(battler);
        SetHealthboxSpriteVisible(gHealthboxSpriteIds[battler]);

        gBattleSpritesDataPtr->animationData->introAnimActive = FALSE;

        gBattlerControllerFuncs[battler] = Intro_WaitForHealthbox;
    }
}

void PlayerPartnerBufferExecCompleted(enum BattlerId battler)
{
    gBattlerControllerFuncs[battler] = PlayerPartnerBufferRunCommand;
    if (HasAnyBattleFlags(BATTLE_TYPE_LINK))
    {
        u8 playerId = GetMultiplayerId();

        PrepareBufferDataTransferLink(battler, B_COMM_CONTROLLER_IS_DONE, 4, &playerId);
        gBattleResources->bufferA[battler][0] = CONTROLLER_TERMINATOR_NOP;
    }
    else
    {
        MarkBattleControllerIdleOnLocal(battler);
    }
}

static enum TrainerPicID PlayerPartnerGetTrainerBackPicId(enum DifficultyLevel difficulty)
{
    const struct Trainer *trainer;
    if (HasAnyBattleFlags(BATTLE_TYPE_INGAME_PARTNER))
    {
        if (!IsPartnerTrainerId(gPartnerTrainerId))
        {
            if (IsAiVsAiBattle() || ADMG_IsKantoPartnerActor(gBattleTypeFlags, gPartnerTrainerId))
            {
                if (!ADMG_TryGetTrainerStruct(gPartnerTrainerId, &trainer)) return TRAINER_PIC_NONE;
                return trainer->trainerPic;
            }
            /* Raw facility partners use the retained front-picture provider. */
            return GetFrontierTrainerFrontSpriteId(gPartnerTrainerId);
        }

        if (!IsPartnerTrainerId(gPartnerTrainerId)
         || !ADMG_TryGetTrainerRow(gPartnerTrainerId, difficulty, &trainer))
        {
            ADMG_StateAccessRejected(gPartnerTrainerId, __func__);
            return TRAINER_PIC_NONE;
        }
        return trainer->trainerPic;
    }
    if (gSaveBlock2Ptr == NULL)
    {
        ADMG_StateAccessRejected(gPartnerTrainerId, __func__);
        return TRAINER_PIC_NONE;
    }
    return GetPlayerTrainerPic(gSaveBlock2Ptr->playerGender, GAME_VERSION);
}

// some explanation here
// in emerald it's possible to have a tag battle in the battle frontier facilities with AI
// which use the front sprite for both the player and the partner as opposed to any other battles (including the one with Steven) that use the back pic as well as animate it
static void PlayerPartnerHandleDrawTrainerPic(enum BattlerId battler)
{
    bool32 isFrontPic;
    s16 xPos, yPos;
    enum TrainerPicID trainerPicId;

    const struct Trainer *trainer;
    enum DifficultyLevel difficulty = DIFFICULTY_NORMAL;
    u64 generation = ADMG_BeginStateAccessCheck();
    if ((u32)battler >= MAX_BATTLERS_COUNT
     || (!ADMG_IsPartnerPictureIdentity(gPartnerTrainerId, FALSE)
      && !(IsAiVsAiBattle() && ADMG_IsPartnerPictureIdentity(gPartnerTrainerId, TRUE))))
    { ADMG_StateAccessRejected(gPartnerTrainerId, __func__); return; }

    if (!TESTING && IsPartnerTrainerId(gPartnerTrainerId))
    {
        difficulty = GetBattlePartnerDifficultyLevel(gPartnerTrainerId);
        if (!ADMG_TryGetTrainerRow(gPartnerTrainerId, difficulty, &trainer)
         || !ADMG_EndStateAccessCheck(generation))
            return;
    }
    else if (!TESTING && (IsAiVsAiBattle() || ADMG_IsKantoPartnerActor(gBattleTypeFlags, gPartnerTrainerId)))
    {
        if (!ADMG_TryGetTrainerStruct(gPartnerTrainerId, &trainer))
            return;
    }

    if (TESTING)
    {
        trainerPicId = TRAINER_PIC_STEVEN;
        xPos = 90;
        yPos = (8 - GetTrainerBackPicCoords(trainerPicId)->size) * 4 + 80;
    }
    else if (IsPartnerTrainerId(gPartnerTrainerId))
    {
        trainerPicId = PlayerPartnerGetTrainerBackPicId(difficulty);
        xPos = 90;
        yPos = (8 - GetTrainerBackPicCoords(trainerPicId)->size) * 4 + 80;
    }
    else if ((IsAiVsAiBattle() || ADMG_IsKantoPartnerActor(gBattleTypeFlags, gPartnerTrainerId)))
    {
        trainerPicId = GetTrainerPicFromId(gPartnerTrainerId);
        xPos = 60;
        yPos = 80;
    }
    else
    {
        if (gPartnerTrainerId > TRAINER_FRONTIER_BRAIN || gSaveBlock2Ptr == NULL)
        {
            ADMG_StateAccessRejected(gPartnerTrainerId, __func__);
            return;
        }
        trainerPicId = GetFrontierTrainerFrontSpriteId(gPartnerTrainerId);
        xPos = 32;
        yPos = 80;
    }

    // Use back pic only if the partner Steven or is custom.
    if (IsPartnerTrainerId(gPartnerTrainerId))
        isFrontPic = FALSE;
    else
        isFrontPic = TRUE;

    if (!ADMG_EndStateAccessCheck(generation))
        return;
    BtlController_HandleDrawTrainerPic(battler, trainerPicId, isFrontPic, xPos, yPos, -1);
}

static void PlayerPartnerHandleTrainerSlide(enum BattlerId battler)
{
    if ((u32)battler >= MAX_BATTLERS_COUNT) { ADMG_StateAccessRejected((u32)battler, __func__); return; }
    u64 generation = ADMG_BeginStateAccessCheck();
    enum DifficultyLevel difficulty = DIFFICULTY_NORMAL;
    enum TrainerPicID trainerPicId;
    if (gBattleTypeFlags & BATTLE_TYPE_INGAME_PARTNER && IsPartnerTrainerId(gPartnerTrainerId))
        difficulty = GetBattlePartnerDifficultyLevel(gPartnerTrainerId);
    trainerPicId = PlayerPartnerGetTrainerBackPicId(difficulty);
    if (!ADMG_EndStateAccessCheck(generation))
        return;
    BtlController_HandleTrainerSlide(battler, trainerPicId);
}

static void PlayerPartnerHandleTrainerSlideBack(enum BattlerId battler)
{
    BtlController_HandleTrainerSlideBack(battler, 35, FALSE);
}

static void PlayerPartnerHandleChooseAction(enum BattlerId battler)
{
    AI_TrySwitchOrUseItem(battler);
    BtlController_Complete(battler);
}

static void PlayerPartnerHandleChooseMove(enum BattlerId battler)
{
    SetFinalChosenTarget(battler, TRUE);
    BtlController_Complete(battler);
}

static void PlayerPartnerHandleChoosePokemon(enum BattlerId battler)
{
    enum PartySlot chosenMonId;
    // Choosing Revival Blessing target
    if (gBattleResources->bufferA[battler][1] == PARTY_ACTION_CHOOSE_FAINTED_MON)
    {
        chosenMonId = gSelectedMonPartyId = GetFirstFaintedPartyIndex(battler);
    }
    // Switching out
    else if (gBattleStruct->monToSwitchIntoId[battler] >= PARTY_SLOT_NONE || !IsMonValidAndAliveForBattle(&gParties[B_TRAINER_PARTNER][gBattleStruct->monToSwitchIntoId[battler]]))
    {
        chosenMonId = GetMostSuitableMonToSwitchInto(battler, SWITCH_AFTER_KO);
        if (chosenMonId == PARTY_SLOT_NONE || !IsMonValidAndAliveForBattle(&gParties[B_TRAINER_PARTNER][chosenMonId])) // just switch to the next mon
        {
            enum BattlerId battler1 = GetBattlerAtPosition(B_POSITION_PLAYER_LEFT);
            enum BattlerId battler2 = IsDoubleBattle() ? GetBattlerAtPosition(B_POSITION_PLAYER_RIGHT) : battler1;

            for (chosenMonId = PARTY_SLOT_0; chosenMonId < PARTY_SIZE; chosenMonId++)
            {
                if (GetMonData(&gParties[B_TRAINER_PARTNER][chosenMonId], MON_DATA_HP) != 0
                    && !(chosenMonId == gBattlerPartyIndexes[battler1] && BattlersShareParty(battler, battler1))
                    && !(chosenMonId == gBattlerPartyIndexes[battler2] && BattlersShareParty(battler, battler2)))
                {
                    break;
                }
            }
        }
        gBattleStruct->monToSwitchIntoId[battler] = chosenMonId;
    }
    else // Mon to switch out has been already chosen.
    {
        chosenMonId = gBattleStruct->monToSwitchIntoId[battler];
        gBattleStruct->AI_monToSwitchIntoId[battler] = PARTY_SLOT_NONE;
        gBattleStruct->monToSwitchIntoId[battler] = chosenMonId;
    }
    #if TESTING
    TestRunner_Battle_CheckSwitch(battler, chosenMonId);
    #endif
    BtlController_EmitChosenMonReturnValue(battler, B_COMM_TO_ENGINE, chosenMonId, NULL);
    BtlController_Complete(battler);
}

static void PlayerPartnerHandleIntroTrainerBallThrow(enum BattlerId battler)
{
    const u16 *trainerPal;
    const struct Trainer *trainer;
    enum DifficultyLevel difficulty = DIFFICULTY_NORMAL;
    u64 generation = ADMG_BeginStateAccessCheck();
    if ((u32)battler >= MAX_BATTLERS_COUNT
     || (!ADMG_IsPartnerPictureIdentity(gPartnerTrainerId, FALSE)
      && !(IsAiVsAiBattle() && ADMG_IsPartnerPictureIdentity(gPartnerTrainerId, TRUE))))
    { ADMG_StateAccessRejected(gPartnerTrainerId, __func__); return; }

    if (IsPartnerTrainerId(gPartnerTrainerId))
    {
        difficulty = GetBattlePartnerDifficultyLevel(gPartnerTrainerId);
        if (!ADMG_TryGetTrainerRow(gPartnerTrainerId, difficulty, &trainer)
         || !ADMG_EndStateAccessCheck(generation))
            return;
    }
    else if ((IsAiVsAiBattle() || ADMG_IsKantoPartnerActor(gBattleTypeFlags, gPartnerTrainerId)))
    {
        if (!ADMG_TryGetTrainerStruct(gPartnerTrainerId, &trainer))
            return;
    }

    if (IsPartnerTrainerId(gPartnerTrainerId))
        trainerPal = GetTrainerBackPicPalette(trainer->trainerPic);
    else if ((IsAiVsAiBattle() || ADMG_IsKantoPartnerActor(gBattleTypeFlags, gPartnerTrainerId)))
        trainerPal = GetTrainerFrontPicPalette(GetTrainerPicFromId(gPartnerTrainerId));
    else
    {
        if (gPartnerTrainerId > TRAINER_FRONTIER_BRAIN || gSaveBlock2Ptr == NULL)
        {
            ADMG_StateAccessRejected(gPartnerTrainerId, __func__);
            return;
        }
        trainerPal = GetTrainerFrontPicPalette(GetFrontierTrainerFrontSpriteId(gPartnerTrainerId));
    } // 2 vs 2 multi battle in Battle Frontier, load front sprite and pal.

    if (!ADMG_EndStateAccessCheck(generation))
        return;
    BtlController_HandleIntroTrainerBallThrow(battler, 0xD6F9, trainerPal, 24, Controller_PlayerPartnerShowIntroHealthbox);
}

static void PlayerPartnerHandleDrawPartyStatusSummary(enum BattlerId battler)
{
    BtlController_HandleDrawPartyStatusSummary(battler, B_SIDE_PLAYER, TRUE);
}

static void PlayerPartnerHandleEndLinkBattle(enum BattlerId battler)
{
    gBattleOutcome = gBattleResources->bufferA[battler][1];
    FadeOutMapMusic(5);
    BeginFastPaletteFade(3);
    BtlController_Complete(battler);
    gBattlerControllerFuncs[battler] = SetBattleEndCallbacks;
}
