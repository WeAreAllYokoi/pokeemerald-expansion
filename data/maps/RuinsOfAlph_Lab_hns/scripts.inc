RuinsOfAlph_Lab_hns_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, RuinsOfAlph_Lab_OnTransition
	.byte 0

@ A fossil is ready when the player comes back
RuinsOfAlph_Lab_OnTransition:
	call_if_eq VAR_RUINS_OF_ALPH_FOSSIL_STATE, 1, RuinsOfAlph_Lab_EventScript_FinishFossil
	end

RuinsOfAlph_Lab_EventScript_FinishFossil::
	setvar VAR_RUINS_OF_ALPH_FOSSIL_STATE, 2
	return

RuinsOfAlph_Lab_EventScript_Scientist1::
	msgbox RuinsOfAlph_Lab_Text_Scientist1, MSGBOX_NPC
	end

RuinsOfAlph_Lab_EventScript_Scientist2::
	msgbox RuinsOfAlph_Lab_Text_Scientist2, MSGBOX_NPC
	end

RuinsOfAlph_Lab_EventScript_Fossils::
	msgbox RuinsOfAlph_Lab_Text_Fossils, MSGBOX_SIGN
	end

RuinsOfAlph_Lab_EventScript_FossilScientist::
	lock
	faceplayer
	goto_if_eq VAR_RUINS_OF_ALPH_FOSSIL_STATE, 2, RuinsOfAlph_Lab_EventScript_FossilReady
	goto_if_eq VAR_RUINS_OF_ALPH_FOSSIL_STATE, 1, RuinsOfAlph_Lab_EventScript_StillRegenerating
	msgbox RuinsOfAlph_Lab_Text_DevelopDeviceToResurrectFossils, MSGBOX_DEFAULT
	call RuinsOfAlph_Lab_EventScript_CountFossils
	goto_if_eq VAR_TEMP_1, 0, RuinsOfAlph_Lab_EventScript_Done
	closemessage
	playse SE_PIN
	applymovement LOCALID_RUINS_OF_ALPH_FOSSIL_SCIENTIST, Common_Movement_ExclamationMark
	waitmovement 0
	applymovement LOCALID_RUINS_OF_ALPH_FOSSIL_SCIENTIST, Common_Movement_Delay48
	waitmovement 0
	msgbox RuinsOfAlph_Lab_Text_WantToBringFossilBackToLife, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, RuinsOfAlph_Lab_EventScript_DeclineGiveFossil
	call_if_ge VAR_TEMP_1, 2, RuinsOfAlph_Lab_EventScript_ChooseFossil
	goto_if_eq VAR_TEMP_2, ITEM_NONE, RuinsOfAlph_Lab_EventScript_Done
	goto RuinsOfAlph_Lab_EventScript_GiveFossil
	end

RuinsOfAlph_Lab_EventScript_Done::
	release
	end

RuinsOfAlph_Lab_EventScript_DeclineGiveFossil::
	msgbox RuinsOfAlph_Lab_Text_OhIsThatSo, MSGBOX_DEFAULT
	release
	end

RuinsOfAlph_Lab_EventScript_StillRegenerating::
	msgbox RuinsOfAlph_Lab_Text_FossilRegeneratorTakesTime, MSGBOX_DEFAULT
	release
	end

@ VAR_TEMP_1 is how many kinds the player has, and VAR_TEMP_2 is the last of them
RuinsOfAlph_Lab_EventScript_CountFossils::
	setvar VAR_TEMP_1, 0
	setvar VAR_TEMP_2, ITEM_NONE
	checkitem ITEM_ROOT_FOSSIL
	call_if_eq VAR_RESULT, TRUE, RuinsOfAlph_Lab_EventScript_HasRootFossil
	checkitem ITEM_CLAW_FOSSIL
	call_if_eq VAR_RESULT, TRUE, RuinsOfAlph_Lab_EventScript_HasClawFossil
	checkitem ITEM_HELIX_FOSSIL
	call_if_eq VAR_RESULT, TRUE, RuinsOfAlph_Lab_EventScript_HasHelixFossil
	checkitem ITEM_DOME_FOSSIL
	call_if_eq VAR_RESULT, TRUE, RuinsOfAlph_Lab_EventScript_HasDomeFossil
	checkitem ITEM_OLD_AMBER
	call_if_eq VAR_RESULT, TRUE, RuinsOfAlph_Lab_EventScript_HasOldAmber
	return

RuinsOfAlph_Lab_EventScript_HasRootFossil::
	addvar VAR_TEMP_1, 1
	setvar VAR_TEMP_2, ITEM_ROOT_FOSSIL
	return

RuinsOfAlph_Lab_EventScript_HasClawFossil::
	addvar VAR_TEMP_1, 1
	setvar VAR_TEMP_2, ITEM_CLAW_FOSSIL
	return

RuinsOfAlph_Lab_EventScript_HasHelixFossil::
	addvar VAR_TEMP_1, 1
	setvar VAR_TEMP_2, ITEM_HELIX_FOSSIL
	return

RuinsOfAlph_Lab_EventScript_HasDomeFossil::
	addvar VAR_TEMP_1, 1
	setvar VAR_TEMP_2, ITEM_DOME_FOSSIL
	return

RuinsOfAlph_Lab_EventScript_HasOldAmber::
	addvar VAR_TEMP_1, 1
	setvar VAR_TEMP_2, ITEM_OLD_AMBER
	return

@ Lists the ones the player has
RuinsOfAlph_Lab_EventScript_ChooseFossil::
	message RuinsOfAlph_Lab_Text_TwoFossilsPickOne
	waitmessage
	checkitem ITEM_ROOT_FOSSIL
	call_if_eq VAR_RESULT, TRUE, RuinsOfAlph_Lab_EventScript_ListRootFossil
	checkitem ITEM_CLAW_FOSSIL
	call_if_eq VAR_RESULT, TRUE, RuinsOfAlph_Lab_EventScript_ListClawFossil
	checkitem ITEM_HELIX_FOSSIL
	call_if_eq VAR_RESULT, TRUE, RuinsOfAlph_Lab_EventScript_ListHelixFossil
	checkitem ITEM_DOME_FOSSIL
	call_if_eq VAR_RESULT, TRUE, RuinsOfAlph_Lab_EventScript_ListDomeFossil
	checkitem ITEM_OLD_AMBER
	call_if_eq VAR_RESULT, TRUE, RuinsOfAlph_Lab_EventScript_ListOldAmber
	dynmultipush gText_Exit, MULTI_B_PRESSED
	dynmultistack 17, 0, FALSE, 6, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	copyvar VAR_TEMP_2, VAR_RESULT
	call_if_eq VAR_RESULT, MULTI_B_PRESSED, RuinsOfAlph_Lab_EventScript_ChooseNone
	closemessage
	return

RuinsOfAlph_Lab_EventScript_ChooseNone::
	setvar VAR_TEMP_2, ITEM_NONE
	return

RuinsOfAlph_Lab_EventScript_ListRootFossil::
	dynmultipush RuinsOfAlph_Lab_Text_RootFossil, ITEM_ROOT_FOSSIL
	return

RuinsOfAlph_Lab_EventScript_ListClawFossil::
	dynmultipush RuinsOfAlph_Lab_Text_ClawFossil, ITEM_CLAW_FOSSIL
	return

RuinsOfAlph_Lab_EventScript_ListHelixFossil::
	dynmultipush RuinsOfAlph_Lab_Text_HelixFossil, ITEM_HELIX_FOSSIL
	return

RuinsOfAlph_Lab_EventScript_ListDomeFossil::
	dynmultipush RuinsOfAlph_Lab_Text_DomeFossil, ITEM_DOME_FOSSIL
	return

RuinsOfAlph_Lab_EventScript_ListOldAmber::
	dynmultipush RuinsOfAlph_Lab_Text_OldAmber, ITEM_OLD_AMBER
	return

RuinsOfAlph_Lab_EventScript_GiveFossil::
	bufferitemname STR_VAR_1, VAR_TEMP_2
	msgbox RuinsOfAlph_Lab_Text_HandedFossilToResearcher, MSGBOX_DEFAULT
	removeitem VAR_TEMP_2
	setvar VAR_RUINS_OF_ALPH_FOSSIL_STATE, 1
	call_if_eq VAR_TEMP_2, ITEM_ROOT_FOSSIL, RuinsOfAlph_Lab_EventScript_ReviveLileep
	call_if_eq VAR_TEMP_2, ITEM_CLAW_FOSSIL, RuinsOfAlph_Lab_EventScript_ReviveAnorith
	call_if_eq VAR_TEMP_2, ITEM_HELIX_FOSSIL, RuinsOfAlph_Lab_EventScript_ReviveOmanyte
	call_if_eq VAR_TEMP_2, ITEM_DOME_FOSSIL, RuinsOfAlph_Lab_EventScript_ReviveKabuto
	call_if_eq VAR_TEMP_2, ITEM_OLD_AMBER, RuinsOfAlph_Lab_EventScript_ReviveAerodactyl
	release
	end

RuinsOfAlph_Lab_EventScript_ReviveLileep::
	setvar VAR_RUINS_OF_ALPH_FOSSIL_SPECIES, SPECIES_LILEEP
	return

RuinsOfAlph_Lab_EventScript_ReviveAnorith::
	setvar VAR_RUINS_OF_ALPH_FOSSIL_SPECIES, SPECIES_ANORITH
	return

RuinsOfAlph_Lab_EventScript_ReviveOmanyte::
	setvar VAR_RUINS_OF_ALPH_FOSSIL_SPECIES, SPECIES_OMANYTE
	return

RuinsOfAlph_Lab_EventScript_ReviveKabuto::
	setvar VAR_RUINS_OF_ALPH_FOSSIL_SPECIES, SPECIES_KABUTO
	return

RuinsOfAlph_Lab_EventScript_ReviveAerodactyl::
	setvar VAR_RUINS_OF_ALPH_FOSSIL_SPECIES, SPECIES_AERODACTYL
	return

RuinsOfAlph_Lab_EventScript_FossilReady::
	bufferspeciesname STR_VAR_2, VAR_RUINS_OF_ALPH_FOSSIL_SPECIES
	msgbox RuinsOfAlph_Lab_Text_FossilizedMonBroughtBackToLife, MSGBOX_DEFAULT
	copyvar VAR_TEMP_TRANSFERRED_SPECIES, VAR_RUINS_OF_ALPH_FOSSIL_SPECIES
	setvar VAR_TEMP_2, 20
	call_if_eq VAR_RUINS_OF_ALPH_FOSSIL_SPECIES, SPECIES_KABUTO, RuinsOfAlph_Lab_EventScript_KabutoLevel
	givemon VAR_RUINS_OF_ALPH_FOSSIL_SPECIES, VAR_TEMP_2
	goto_if_eq VAR_RESULT, MON_GIVEN_TO_PARTY, RuinsOfAlph_Lab_EventScript_ReceiveParty
	goto_if_eq VAR_RESULT, MON_GIVEN_TO_PC, RuinsOfAlph_Lab_EventScript_ReceivePC
	goto Common_EventScript_NoMoreRoomForPokemon
	end

@ Kabuto's is the only fossil in Johto a player can reach without Surf
RuinsOfAlph_Lab_EventScript_KabutoLevel::
	goto_if_set FLAG_JOHTO_BADGE04_GET, RuinsOfAlph_Lab_EventScript_KabutoLevel_End
	setvar VAR_TEMP_2, 5
RuinsOfAlph_Lab_EventScript_KabutoLevel_End::
	return

RuinsOfAlph_Lab_EventScript_ReceiveParty::
	call RuinsOfAlph_Lab_EventScript_ReceivedFanfare
	msgbox gText_NicknameThisPokemon, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, RuinsOfAlph_Lab_EventScript_FinishReceiving
	call Common_EventScript_GetGiftMonPartySlot
	call Common_EventScript_NameReceivedPartyMon
	goto RuinsOfAlph_Lab_EventScript_FinishReceiving
	end

RuinsOfAlph_Lab_EventScript_ReceivePC::
	call RuinsOfAlph_Lab_EventScript_ReceivedFanfare
	msgbox gText_NicknameThisPokemon, MSGBOX_YESNO
	call_if_eq VAR_RESULT, YES, Common_EventScript_NameReceivedBoxMon
	call Common_EventScript_TransferredToPC
	goto RuinsOfAlph_Lab_EventScript_FinishReceiving
	end

RuinsOfAlph_Lab_EventScript_ReceivedFanfare::
	bufferspeciesname STR_VAR_2, VAR_RUINS_OF_ALPH_FOSSIL_SPECIES
	playfanfare MUS_OBTAIN_ITEM
	message RuinsOfAlph_Lab_Text_ReceivedMonFromResearcher
	waitmessage
	waitfanfare
	bufferspeciesname STR_VAR_1, VAR_RUINS_OF_ALPH_FOSSIL_SPECIES
	return

RuinsOfAlph_Lab_EventScript_FinishReceiving::
	setvar VAR_RUINS_OF_ALPH_FOSSIL_STATE, 0
	release
	end

RuinsOfAlph_Lab_Text_Scientist1:
	.string "The RUINS are about 1500 years old.\p"
	.string "But it's not known why they were\n"
	.string "built--or by whom.$"

RuinsOfAlph_Lab_Text_Scientist2:
	.string "There are odd patterns drawn on\n"
	.string "the walls of the RUINS.\p"
	.string "They must be the keys for\n"
	.string "unraveling the RUINS' mystery.$"

RuinsOfAlph_Lab_Text_Fossils:
	.string "Fossils found within the RUINS.\n"
	.string "Maybe there are more somewhere...$"

RuinsOfAlph_Lab_Text_DevelopDeviceToResurrectFossils:
	.string "I've been trying to develop a device\n"
	.string "that resurrects POKéMON from fossils…\p"
	.string "And, it's working!$"

RuinsOfAlph_Lab_Text_WantToBringFossilBackToLife:
	.string "Wait! That thing you have there…\n"
	.string "Is that a POKéMON fossil?\p"
	.string "Would you like to bring that POKéMON\n"
	.string "back to life?\p"
	.string "I can with my newly developed\n"
	.string "FOSSIL REGENERATOR.$"

RuinsOfAlph_Lab_Text_OhIsThatSo:
	.string "Oh, is that so?\p"
	.string "My technological expertise\n"
	.string "is outstanding, I tell you.$"

RuinsOfAlph_Lab_Text_TwoFossilsPickOne:
	.string "Oh, now that's a surprise!\n"
	.string "You have more than one fossil?\p"
	.string "Unfortunately, my machine can only\n"
	.string "regenerate one POKéMON at a time.\p"
	.string "Which fossil would you like to\n"
	.string "regenerate?$"

RuinsOfAlph_Lab_Text_HandedFossilToResearcher:
	.string "Excellent!\n"
	.string "Let's do this right away.\p"
	.string "{PLAYER} handed the {STR_VAR_1} to\n"
	.string "the RUINS RESEARCHER.$"

RuinsOfAlph_Lab_Text_FossilRegeneratorTakesTime:
	.string "The FOSSIL REGENERATOR, which I made,\n"
	.string "is incredible.\p"
	.string "But it has one drawback--it takes\n"
	.string "a long time to work.\p"
	.string "So, uh… How about you go for a stroll\n"
	.string "and look around for a while?$"

RuinsOfAlph_Lab_Text_FossilizedMonBroughtBackToLife:
	.string "Thanks for waiting!\p"
	.string "Your fossilized POKéMON has been\n"
	.string "brought back to life!\p"
	.string "The fossil was an ancient POKéMON.\n"
	.string "{STR_VAR_2}, it was!$"

RuinsOfAlph_Lab_Text_ReceivedMonFromResearcher:
	.string "{PLAYER} received {STR_VAR_2} from\n"
	.string "the RESEARCHER.$"

RuinsOfAlph_Lab_Text_RootFossil:
	.string "ROOT FOSSIL$"

RuinsOfAlph_Lab_Text_ClawFossil:
	.string "CLAW FOSSIL$"

RuinsOfAlph_Lab_Text_HelixFossil:
	.string "HELIX FOSSIL$"

RuinsOfAlph_Lab_Text_DomeFossil:
	.string "DOME FOSSIL$"

RuinsOfAlph_Lab_Text_OldAmber:
	.string "OLD AMBER$"
