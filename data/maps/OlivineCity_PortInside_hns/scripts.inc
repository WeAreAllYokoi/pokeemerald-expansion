OlivineCity_PortInside_hns_MapScripts::
	.byte 0

OlivineCity_PortInside_EventScript_Oak::
	lock
	playbgm MUS_HG_OAK, FALSE
	playse SE_PIN
	applymovement LOCALID_OLIVINEPORT_OAK, Common_Movement_ExclamationMark
	delay 55
	waitmovement LOCALID_OLIVINEPORT_OAK
	turnobject LOCALID_OLIVINEPORT_OAK, DIR_NORTH
	specialvar VAR_RESULT, IsNationalPokedexFromStart
	call_if_eq VAR_RESULT, FALSE, OlivineCity_PortInside_EventScript_OakAddsNationalMode
	call_if_eq VAR_RESULT, TRUE, OlivineCity_PortInside_EventScript_OakUpgradesNationalMode
	closemessage
	applymovement LOCALID_OLIVINEPORT_OAK, OlivineCity_PortInside_Movement_OakFixDex
	waitmovement 0
	delay 30
	setflag FLAG_SYS_NATIONAL_DEX
	special EnableNationalPokedex
	playfanfare MUS_OBTAIN_ITEM
	specialvar VAR_RESULT, IsNationalPokedexFromStart
	call_if_eq VAR_RESULT, FALSE, OlivineCity_PortInside_EventScript_NationalModeAdded
	call_if_eq VAR_RESULT, TRUE, OlivineCity_PortInside_EventScript_NationalModeUpgraded
	waitfanfare
	delay 50
	msgbox OlivineCity_PortInside_Text_Nationaldex3, MSGBOX_DEFAULT
	closemessage
	playse SE_PIN
	applymovement LOCALID_OLIVINEPORT_OAK, Common_Movement_ExclamationMark
	delay 55
	waitmovement LOCALID_OLIVINEPORT_OAK
	msgbox OlivineCity_PortInside_Text_Nationaldex4, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, OlivineCity_PortInside_Movement_PlayerMoveOver
	waitmovement 0
	applymovement LOCALID_OLIVINEPORT_OAK, OlivineCity_PortInside_Movement_OakLeave
	waitmovement 0
	setflag FLAG_HIDE_OLIVINE_PORT_OAK
	playse SE_EXIT
	removeobject LOCALID_OLIVINEPORT_OAK
	fadedefaultbgm
	waitse
	release
	end

OlivineCity_PortInside_EventScript_OakAddsNationalMode::
	msgbox OlivineCity_PortInside_Text_Nationaldex1, MSGBOX_DEFAULT
	return

@ With the National Pokédex from the start, Oak upgrades a list the player already has
OlivineCity_PortInside_EventScript_OakUpgradesNationalMode::
	msgbox OlivineCity_PortInside_Text_UpgradeNationalMode, MSGBOX_DEFAULT
	return

OlivineCity_PortInside_EventScript_NationalModeAdded::
	message OlivineCity_PortInside_Text_Nationaldex2
	return

OlivineCity_PortInside_EventScript_NationalModeUpgraded::
	message OlivineCity_PortInside_Text_NationalModeUpgraded
	return

OlivineCity_PortInside_Movement_OakFixDex:
	walk_in_place_up
	walk_in_place_up
	step_end

OlivineCity_PortInside_Movement_PlayerMoveOver:
	walk_up
	walk_left
	face_right
	step_end

OlivineCity_PortInside_Movement_OakLeave:
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	step_end

OlivineCity_PortInside_Text_Nationaldex1:
	.string "PROF.OAK: Hello!\n"
	.string "You are starting to have the\l"
	.string "attitude of a CHAMPION, {PLAYER}!\p"
	.string "It's time for your POKéDEX to\n"
	.string "match who you are.\p"
	.string "Let me see your POKéDEX for a\n"
	.string "second.\p"
	.string "I'll upgrade your POKéDEX with the\n"
	.string "NATIONAL MODE.$"
OlivineCity_PortInside_Text_UpgradeNationalMode:
	.string "PROF.OAK: Hello!\n"
	.string "You are starting to have the\l"
	.string "attitude of a CHAMPION, {PLAYER}!\p"
	.string "It's time for your POKéDEX to\n"
	.string "match who you are.\p"
	.string "Let me see your POKéDEX for a\n"
	.string "second.\p"
	.string "I'll upgrade the NATIONAL MODE of\n"
	.string "your POKéDEX.$"
OlivineCity_PortInside_Text_Nationaldex2:
	.string "{PLAYER}'s POKéDEX was upgraded\n"
	.string "with the NATIONAL MODE!$"
OlivineCity_PortInside_Text_NationalModeUpgraded:
	.string "{PLAYER}'s NATIONAL MODE now has\n"
	.string "a page for every POKéMON!$"
OlivineCity_PortInside_Text_Nationaldex3:
	.string "PROF.OAK: It won't be easy to\n"
	.string "complete the NATIONAL POKéDEX...\p"
	.string "However, I'm sure you will make\n"
	.string "honest attempt on our behalf!$"
OlivineCity_PortInside_Text_Nationaldex4:
	.string "Oh, time flies!\p"
	.string "I have a radio show to record at\n"
	.string "GOLDENROD RADIO TOWER.\p"
	.string "You must be heading for KANTO.\p"
	.string "If you come near PALLET TOWN, do\n"
	.string "drop by my POKéMON RESEARCH LAB!$"

OlivinePort_EventScript_CooltrainerF::
	msgbox OlivinePort_Text_CooltrainerF, MSGBOX_NPC
	end

OlivinePort_EventScript_Fisher1::
	msgbox OlivinePort_Text_FishingGuru1, MSGBOX_NPC
	end

OlivinePort_EventScript_Fisher2::
	msgbox OlivinePort_Text_FishingGuru2, MSGBOX_NPC
	end

OlivinePort_EventScript_Youngster::
	msgbox OlivinePort_Text_Youngster, MSGBOX_NPC
	end

OlivinePort_EventScript_Sailor::
	msgbox OlivinePort_Text_CantBoard, MSGBOX_NPC
	end

OlivinePort_Text_CantBoard:
    .string "Sorry. You can't board now.$"

OlivinePort_Text_FishingGuru1:
    .string "SHELLDER are easy to catch here.\p"
    .string "They're kind of rare elsewhere.$"

OlivinePort_Text_FishingGuru2:
    .string "How many RODS do you have?\p"
    .string "Different RODS catch different\n"
    .string "POKéMON.$"

OlivinePort_Text_Youngster:
    .string "S.S.AQUA uses jets to skim\n"
    .string "over the waves!$"

OlivinePort_Text_CooltrainerF:
    .string "There are lots of POKéMON in KANTO.\p"
    .string "I wish I could go…$"

OlivinePort_Text_SailorBeforeHOF:
    .string "We don't want you to fall into the\n"
    .string "sea, so you're not allowed in.$"
