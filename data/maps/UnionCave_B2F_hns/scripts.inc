UnionCave_B2F_hns_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, UnionCave_B2F_OnTransition
	.byte 0

@ Lapras comes on Fridays, until the player catches it
UnionCave_B2F_OnTransition:
	setflag FLAG_HIDE_UNION_CAVE_LAPRAS
	goto_if_set FLAG_CAUGHT_UNION_CAVE_LAPRAS, UnionCave_B2F_OnTransition_End
	callnative ShowUnionCaveLaprasOnFriday
UnionCave_B2F_OnTransition_End:
	end

UnionCave_B2F_EventScript_CooltrainerNick::
	trainerbattle_single TRAINER_JOHTO_NICK, UnionCave_B2F_Text_CooltrainermNickSeen, UnionCave_B2F_Text_CooltrainermNickBeaten
	msgbox UnionCave_B2F_Text_CooltrainermNickAfter, MSGBOX_AUTOCLOSE
	end

UnionCave_B2F_EventScript_CooltrainerfGwen::
	trainerbattle_single TRAINER_JOHTO_GWEN, UnionCave_B2F_Text_CooltrainerfGwenSeen, UnionCave_B2F_Text_CooltrainerfGwenBeaten
	msgbox UnionCave_B2F_Text_CooltrainerfGwenAfter, MSGBOX_AUTOCLOSE
	end

UnionCave_B2F_EventScript_CooltrainerfEmma::
	trainerbattle_single TRAINER_JOHTO_EMMA, UnionCave_B2F_Text_CooltrainerfEmmaSeen, UnionCave_B2F_Text_CooltrainerfEmmaBeaten
	msgbox UnionCave_B2F_Text_CooltrainerfEmmaAfter, MSGBOX_AUTOCLOSE
	end

UnionCave_B2F_EventScript_Lapras::
	lock
	faceplayer
	waitse
	playmoncry SPECIES_LAPRAS, CRY_MODE_ENCOUNTER
	waitmoncry
	setwildbattle SPECIES_LAPRAS, 20
	dowildbattle
	specialvar VAR_RESULT, GetBattleOutcome
	call_if_eq VAR_RESULT, B_OUTCOME_CAUGHT, UnionCave_B2F_EventScript_LaprasCaught
	goto_if_eq VAR_RESULT, B_OUTCOME_CAUGHT, UnionCave_B2F_EventScript_LaprasLeaves
	goto_if_eq VAR_RESULT, B_OUTCOME_WON, UnionCave_B2F_EventScript_LaprasLeaves
	release
	end

UnionCave_B2F_EventScript_LaprasCaught::
	setflag FLAG_CAUGHT_UNION_CAVE_LAPRAS
	return

UnionCave_B2F_EventScript_LaprasLeaves::
	fadescreenswapbuffers FADE_TO_BLACK
	removeobject LOCALID_UNION_CAVE_LAPRAS
	fadescreenswapbuffers FADE_FROM_BLACK
	release
	end

UnionCave_B2F_EventScript_Item_Ether::
	finditem ITEM_ETHER
	end

UnionCave_B2F_EventScript_Item_HyperPotion::
	finditem ITEM_HYPER_POTION
	end

UnionCave_B2F_EventScript_Item_MaxRevive::
	finditem ITEM_MAX_REVIVE
	end

UnionCave_B2F_Text_CooltrainermNickSeen:
	.string "There are two kinds of people.\p"
	.string "Those who have style, and those\n"
	.string "who don't.\p"
	.string "What kind of person are you?$"

UnionCave_B2F_Text_CooltrainermNickBeaten:
	.string "You've got dazzling style!$"

UnionCave_B2F_Text_CooltrainermNickAfter:
	.string "Your POKéMON style is stunning and\n"
	.string "colorful, I admit.\p"
	.string "You'll just keep getting better!$"

UnionCave_B2F_Text_CooltrainerfGwenSeen:
	.string "I'm in training. Care for a round?$"

UnionCave_B2F_Text_CooltrainerfGwenBeaten:
	.string "Aww, no! You're too good for me.$"

UnionCave_B2F_Text_CooltrainerfGwenAfter:
	.string "I'm going to train by myself until I\n"
	.string "improve.$"

UnionCave_B2F_Text_CooltrainerfEmmaSeen:
	.string "If the POKéMON I liked were there,\n"
	.string "I'd go anywhere.\p"
	.string "That's what a real trainer does.$"

UnionCave_B2F_Text_CooltrainerfEmmaBeaten:
	.string "I'd rather pet my babies than this!$"

UnionCave_B2F_Text_CooltrainerfEmmaAfter:
	.string "On Fridays, a POKéMON comes to\n"
	.string "the water's edge.\p"
	.string "I wanted to see that POKéMON…$"
