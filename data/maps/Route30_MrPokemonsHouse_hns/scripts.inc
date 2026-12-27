Route30_MrPokemonsHouse_hns_MapScripts::
	map_script MAP_SCRIPT_ON_FRAME_TABLE, Route30_MrPokemonsHouse_OnFrame
	.byte 0

Route30_MrPokemonsHouse_OnFrame::
	map_script_2 VAR_CHERRYGROVE_CITY_STATE, 1, Route30_MrPokemonsHouse_EventScript_GiveEgg
	.2byte 0

Route30_MrPokemonsHouse_EventScript_GiveEgg::
	lock
	playse SE_PIN
	applymovement LOCALID_MR_POKEMON, Common_Movement_ExclamationMark
	delay 55
	waitmovement LOCALID_MR_POKEMON
	turnobject LOCALID_MR_POKEMON, DIR_SOUTH
	msgbox Route30_MrPokemonsHouse_Text_Intro1, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, Route30_MrPokemonsHouse_Movement_MeetMrPokemon
	waitmovement 0
	msgbox Route30_MrPokemonsHouse_Text_Intro2, MSGBOX_DEFAULT

	giveitem ITEM_MYSTERY_EGG

	msgbox Route30_MrPokemonsHouse_Text_Intro3, MSGBOX_DEFAULT
	msgbox Route30_MrPokemonsHouse_Text_Intro4, MSGBOX_DEFAULT
	turnobject LOCALID_MR_POKEMONS_HOUSE_OAK, DIR_WEST
	msgbox Route30_MrPokemonsHouse_Text_Intro5, MSGBOX_DEFAULT
	closemessage
	playbgm MUS_HG_OAK, FALSE
	applymovement LOCALID_MR_POKEMONS_HOUSE_OAK, Route30_MrPokemonsHouse_Movement_OakToPlayer
	waitmovement 0
	turnobject LOCALID_PLAYER, DIR_EAST
	msgbox Route30_MrPokemonsHouse_Text_OakIntro, MSGBOX_DEFAULT

	playfanfare MUS_OBTAIN_ITEM
	message Route30_MrPokemonsHouse_Text_GetDex
	waitmessage
	waitfanfare

	msgbox Route30_MrPokemonsHouse_Text_OakParting, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_MR_POKEMONS_HOUSE_OAK, Route30_MrPokemonsHouse_Movement_OakLeave
	waitmovement 0
	playse SE_EXIT
	removeobject LOCALID_MR_POKEMONS_HOUSE_OAK
	setflag FLAG_DELIVERED_EGG
	turnobject LOCALID_PLAYER, DIR_NORTH
	fadedefaultbgm
	msgbox Route30_MrPokemonsHouse_Text_Heal, MSGBOX_DEFAULT
	call Common_EventScript_OutOfCenterPartyHeal
	msgbox Route30_MrPokemonsHouse_Text_DependingOnYou, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_MR_POKEMON, Route30_MrPokemonsHouse_Movement_MrPokemon_Leave
	waitmovement 0
	removeobject LOCALID_MR_POKEMON
	clearflag FLAG_HIDE_MRPOKEMON
	addobject LOCALID_MR_POKEMON_2

	setvar VAR_NEWBARKTOWN_LABSTATE, 4
	setflag FLAG_HIDE_SILVER_NEWBARKTOWN
	setflag FLAG_JOHTO_POKEDEX_GET
	clearflag FLAG_HIDE_LAB_POLICEMAN
	setvar VAR_CHERRYGROVE_CITY_STATE, 2
	setrespawn HEAL_LOCATION_CHERRYGROVE_CITY_HNS
	clearflag FLAG_HIDE_SILVER_CHERRYGROVE
	setflag FLAG_HIDE_GUIDE_GENT_CHERRYGROVE
	clearflag FLAG_HIDE_CHERRYGROVE_GUIDE_GENT_HOUSE
	release
	end

Route30_MrPokemonsHouse_EventScript_MrPokemon::
	lock
	faceplayer
	checkitem ITEM_RED_SCALE
	goto_if_eq VAR_RESULT, TRUE, Route30_MrPokemonsHouse_EventScript_RedScale
	msgbox Route30_MrPokemonsHouse_Text_AlwaysNewDiscoveries, MSGBOX_DEFAULT
	closemessage
	release
	end

Route30_MrPokemonsHouse_EventScript_RedScale::
	msgbox Route30_MrPokemonsHouse_Text_GimmeTheScale, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, FALSE, Route30_MrPokemonsHouse_EventScript_KeptRedScale
	giveitem ITEM_EXP_SHARE
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	removeitem ITEM_RED_SCALE
	release
	end

Route30_MrPokemonsHouse_EventScript_KeptRedScale::
	msgbox Route30_MrPokemonsHouse_Text_Disappointed, MSGBOX_DEFAULT
	closemessage
	release
	end

Route30_MrPokemonsHouse_EventScript_Magazine::
	lock
	msgbox Route30_MrPokemonsHouse_Text_ForeignMagazines, MSGBOX_SIGN
	release
	end

Route30_MrPokemonsHouse_EventScript_Coins::
	lock
	msgbox Route30_MrPokemonsHouse_Text_StrangeCoins, MSGBOX_SIGN
	release
	end

Route30_MrPokemonsHouse_Movement_MeetMrPokemon:
	walk_up
	walk_up
	walk_right
	walk_right
	face_up
	step_end

Route30_MrPokemonsHouse_Movement_OakToPlayer:
	walk_down
	face_left
	step_end

Route30_MrPokemonsHouse_Movement_OakLeave:
	walk_down
	walk_left
	walk_left
	walk_left
	walk_down
	walk_in_place_down
	step_end

Route30_MrPokemonsHouse_Movement_MrPokemon_Leave:
	walk_up
	walk_left
	walk_left
	step_end

Route30_MrPokemonsHouse_Text_Intro1:
	.string "Hello, hello! You must be\n"
	.string "{PLAYER}.\p"
	.string "PROF.ELM said that you would\n"
	.string "visit.$"

Route30_MrPokemonsHouse_Text_Intro2:
	.string "This is what I want PROF.ELM\n"
	.string "to examine.$"

Route30_MrPokemonsHouse_Text_Intro3:
	.string "I know a couple who run a\n"
	.string "POKéMON DAY-CARE service.\p"
	.string "They gave me that EGG.\p"
	.string "I was intrigued, so I sent\n"
	.string "mail to PROF.ELM.\p"
	.string "For POKéMON evolution,\n"
	.string "PROF.ELM is the authority.$"

Route30_MrPokemonsHouse_Text_Intro4:
	.string "Even PROF.OAK here recognizes\n"
	.string "that.$"

Route30_MrPokemonsHouse_Text_Intro5:
	.string "If my assumption is correct,\n"
	.string "PROF.ELM will know it.$"

Route30_MrPokemonsHouse_Text_Heal:
	.string "You are returning to PROF.ELM?\p"
	.string "Here. Your POKéMON should have\n"
	.string "some rest.$"

Route30_MrPokemonsHouse_Text_DependingOnYou:
	.string "I'm depending on you!$"

Route30_MrPokemonsHouse_Text_AlwaysNewDiscoveries:
	.string "Life is delightful!\n"
	.string "Always, new discoveries to be made.$"

Route30_MrPokemonsHouse_Text_GimmeTheScale:
	.string "Hm? That SCALE! What's that?\n"
	.string "A red GYARADOS?\p"
	.string "That's rare! I, I want it…\p"
	.string "{PLAYER}, would you care to\n"
	.string "trade it?\p"
	.string "I can offer this EXP.SHARE\n"
	.string "that I got from PROF.OAK.$"

Route30_MrPokemonsHouse_Text_Disappointed:
	.string "That's disappointing.\n"
	.string "That happens to be very rare.$"

Route30_MrPokemonsHouse_Text_OakIntro:
	.string "OAK: Aha! So you're {PLAYER}!\p"
	.string "I'm OAK! A POKéMON researcher.\p"
	.string "I was just visiting my old friend\n"
	.string "MR. POKéMON.\p"
	.string "I heard you were running an errand\n"
	.string "for PROF.ELM, so I waited here.\p"
	.string "Oh! What's this? A rare POKéMON!\p"
	.string "Let's see…\n"
	.string "Hm, I see!\p"
	.string "I understand why PROF.ELM gave\n"
	.string "you a POKéMON for this errand.\p"
	.string "To researchers like PROF.ELM and\n"
	.string "I, POKéMON are our friends.\p"
	.string "He saw that you would treat your\n"
	.string "POKéMON with love and care.\p"
	.string "…Ah!\p"
	.string "You seem to be dependable. How\n"
	.string "would you like to help me out?\p"
	.string "See? This is the latest version of\n"
	.string "the POKéDEX.\p"
	.string "It automatically records data on\n"
	.string "POKéMON you've seen or caught.\p"
	.string "It's a hi-tech encyclopedia!$"

Route30_MrPokemonsHouse_Text_GetDex:
	.string "{PLAYER} received POKéDEX!$"

Route30_MrPokemonsHouse_Text_OakParting:
	.string "Go meet many kinds of POKéMON and\n"
	.string "complete that POKéDEX!\p"
	.string "But I've stayed too long.\p"
	.string "I have to get to GOLDENROD\n"
	.string "for my usual radio show.\p"
	.string "{PLAYER}, I'm counting on you!$"

Route30_MrPokemonsHouse_Text_ForeignMagazines:
	.string "It's packed with foreign\n"
	.string "magazines.\p"
	.string "Can't even read their titles…$"

Route30_MrPokemonsHouse_Text_StrangeCoins:
	.string "A whole pile of strange coins!\p"
	.string "Maybe they're from another\n"
	.string "country…$"
