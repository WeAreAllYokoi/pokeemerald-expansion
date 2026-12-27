RuinsOfAlph_PuzzleAndRewardChambers_hns_MapScripts::
	map_script MAP_SCRIPT_ON_LOAD, RuinsOfAlph_PuzzleAndRewardChambers_OnLoad
	.byte 0

RuinsOfAlph_PuzzleAndRewardChambers_OnLoad:
	call_if_set FLAG_COMPLETED_KABUTO_PUZZLE, RuinsOfAlph_PuzzleAndRewardChambers_EventScript_OpenKabutoFloor
	call_if_set FLAG_COMPLETED_OMANYTE_PUZZLE, RuinsOfAlph_PuzzleAndRewardChambers_EventScript_OpenOmanyteFloor
	call_if_set FLAG_COMPLETED_AERODACTYL_PUZZLE, RuinsOfAlph_PuzzleAndRewardChambers_EventScript_OpenAerodactylFloor
	call_if_set FLAG_COMPLETED_HOOH_PUZZLE, RuinsOfAlph_PuzzleAndRewardChambers_EventScript_OpenHoohFloor
	call_if_set FLAG_KABUTO_BROUGHT, RuinsOfAlph_PuzzleAndRewardChambers_EventScript_OpenKabutoWall
	call_if_set FLAG_OMANYTE_BROUGHT, RuinsOfAlph_PuzzleAndRewardChambers_EventScript_OpenOmanyteWall
	call_if_set FLAG_AERODACTYL_BROUGHT, RuinsOfAlph_PuzzleAndRewardChambers_EventScript_OpenAerodactylWall
	call_if_set FLAG_HOOH_BROUGHT, RuinsOfAlph_PuzzleAndRewardChambers_EventScript_OpenHoohWall
	end

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_OpenKabutoFloor::
	setmetatile 20, 5, METATILE_RuinsOfAlphWriting_HoleLeft_Hns, FALSE
	setmetatile 21, 5, METATILE_RuinsOfAlphWriting_HoleRight_Hns, FALSE
	return

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_OpenKabutoWall::
	setmetatile 21, 1, METATILE_RuinsOfAlphWriting_OpenWall_Hns, FALSE
	return

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_OpenOmanyteFloor::
	setmetatile 4, 22, METATILE_RuinsOfAlphWriting_HoleLeft_Hns, FALSE
	setmetatile 5, 22, METATILE_RuinsOfAlphWriting_HoleRight_Hns, FALSE
	return

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_OpenOmanyteWall::
	setmetatile 5, 18, METATILE_RuinsOfAlphWriting_OpenWall_Hns, FALSE
	return

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_OpenAerodactylFloor::
	setmetatile 20, 22, METATILE_RuinsOfAlphWriting_HoleLeft_Hns, FALSE
	setmetatile 21, 22, METATILE_RuinsOfAlphWriting_HoleRight_Hns, FALSE
	return

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_OpenAerodactylWall::
	setmetatile 21, 18, METATILE_RuinsOfAlphWriting_OpenWall_Hns, FALSE
	return

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_OpenHoohFloor::
	setmetatile 4, 5, METATILE_RuinsOfAlphWriting_HoleLeft_Hns, FALSE
	setmetatile 5, 5, METATILE_RuinsOfAlphWriting_HoleRight_Hns, FALSE
	return

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_OpenHoohWall::
	setmetatile 5, 1, METATILE_RuinsOfAlphWriting_OpenWall_Hns, FALSE
	return

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_KabutoPuzzle::
	lockall
	goto_if_set FLAG_COMPLETED_KABUTO_PUZZLE, RuinsOfAlph_PuzzleAndRewardChambers_EventScript_FinishedKabutoPuzzle
	slidingpuzzle SLIDING_PUZZLE_KABUTO
	goto_if_eq VAR_RESULT, FALSE, RuinsOfAlph_PuzzleAndRewardChambers_EventScript_LeavePuzzle
	setflag FLAG_COMPLETED_KABUTO_PUZZLE
	clearflag FLAG_ITEM_DOME_FOSSIL
	setvar VAR_RUINS_OF_ALPH_STATE, 1
	call RuinsOfAlph_PuzzleAndRewardChambers_EventScript_Shake
	call RuinsOfAlph_PuzzleAndRewardChambers_EventScript_OpenKabutoFloor
	goto RuinsOfAlph_PuzzleAndRewardChambers_EventScript_FallIn
	end

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_FinishedKabutoPuzzle::
	slidingpuzzle SLIDING_PUZZLE_KABUTO, TRUE
	releaseall
	end

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_OmanytePuzzle::
	lockall
	goto_if_set FLAG_COMPLETED_OMANYTE_PUZZLE, RuinsOfAlph_PuzzleAndRewardChambers_EventScript_FinishedOmanytePuzzle
	slidingpuzzle SLIDING_PUZZLE_OMANYTE
	goto_if_eq VAR_RESULT, FALSE, RuinsOfAlph_PuzzleAndRewardChambers_EventScript_LeavePuzzle
	setflag FLAG_COMPLETED_OMANYTE_PUZZLE
	clearflag FLAG_ITEM_HELIX_FOSSIL
	call RuinsOfAlph_PuzzleAndRewardChambers_EventScript_Shake
	call RuinsOfAlph_PuzzleAndRewardChambers_EventScript_OpenOmanyteFloor
	goto RuinsOfAlph_PuzzleAndRewardChambers_EventScript_FallIn
	end

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_FinishedOmanytePuzzle::
	slidingpuzzle SLIDING_PUZZLE_OMANYTE, TRUE
	releaseall
	end

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_AerodactylPuzzle::
	lockall
	goto_if_set FLAG_COMPLETED_AERODACTYL_PUZZLE, RuinsOfAlph_PuzzleAndRewardChambers_EventScript_FinishedAerodactylPuzzle
	slidingpuzzle SLIDING_PUZZLE_AERODACTYL
	goto_if_eq VAR_RESULT, FALSE, RuinsOfAlph_PuzzleAndRewardChambers_EventScript_LeavePuzzle
	setflag FLAG_COMPLETED_AERODACTYL_PUZZLE
	clearflag FLAG_ITEM_OLD_AMBER
	call RuinsOfAlph_PuzzleAndRewardChambers_EventScript_Shake
	call RuinsOfAlph_PuzzleAndRewardChambers_EventScript_OpenAerodactylFloor
	goto RuinsOfAlph_PuzzleAndRewardChambers_EventScript_FallIn
	end

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_FinishedAerodactylPuzzle::
	slidingpuzzle SLIDING_PUZZLE_AERODACTYL, TRUE
	releaseall
	end

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_HoohPuzzle::
	lockall
	goto_if_set FLAG_COMPLETED_HOOH_PUZZLE, RuinsOfAlph_PuzzleAndRewardChambers_EventScript_FinishedHoohPuzzle
	slidingpuzzle SLIDING_PUZZLE_HO_OH
	goto_if_eq VAR_RESULT, FALSE, RuinsOfAlph_PuzzleAndRewardChambers_EventScript_LeavePuzzle
	setflag FLAG_COMPLETED_HOOH_PUZZLE
	call RuinsOfAlph_PuzzleAndRewardChambers_EventScript_Shake
	call RuinsOfAlph_PuzzleAndRewardChambers_EventScript_OpenHoohFloor
	goto RuinsOfAlph_PuzzleAndRewardChambers_EventScript_FallIn
	end

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_FinishedHoohPuzzle::
	slidingpuzzle SLIDING_PUZZLE_HO_OH, TRUE
	releaseall
	end

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_LeavePuzzle::
	releaseall
	end

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_Shake::
	setvar VAR_0x8004, 1  @ vertical pan
	setvar VAR_0x8005, 1  @ horizontal pan
	setvar VAR_0x8006, 20 @ num shakes
	setvar VAR_0x8007, 6  @ shake delay
	special ShakeCamera
	waitstate
	return

@ The floor has just opened under the player
RuinsOfAlph_PuzzleAndRewardChambers_EventScript_FallIn::
	playse SE_CLICK
	special DrawWholeMapView
	delay 30
	applymovement LOCALID_PLAYER, RuinsOfAlph_PuzzleAndRewardChambers_Movement_Fall
	waitmovement 0
	playse SE_FALL
	delay 60
	warphole MAP_RUINS_OF_ALPH_B1F_HNS
	waitstate
	end

RuinsOfAlph_PuzzleAndRewardChambers_Movement_Fall:
	walk_in_place_fast_up
	walk_in_place_fast_up
	walk_in_place_fast_up
	set_invisible
	step_end

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_CheckKabuto::
	lockall
	goto_if_set FLAG_KABUTO_BROUGHT, RuinsOfAlph_PuzzleAndRewardChambers_EventScript_WayIsOpen
	checkspecies SPECIES_KABUTO
	goto_if_eq VAR_RESULT, FALSE, RuinsOfAlph_PuzzleAndRewardChambers_EventScript_Sensor
	call RuinsOfAlph_PuzzleAndRewardChambers_EventScript_Shake
	msgbox RuinsOfAlph_PuzzleAndRewardChambers_Text_Reward, MSGBOX_DEFAULT
	closemessage
	playse SE_CLICK
	call RuinsOfAlph_PuzzleAndRewardChambers_EventScript_OpenKabutoWall
	special DrawWholeMapView
	setflag FLAG_KABUTO_BROUGHT
	releaseall
	end

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_CheckOmanyte::
	lockall
	goto_if_set FLAG_OMANYTE_BROUGHT, RuinsOfAlph_PuzzleAndRewardChambers_EventScript_WayIsOpen
	checkspecies SPECIES_OMANYTE
	goto_if_eq VAR_RESULT, FALSE, RuinsOfAlph_PuzzleAndRewardChambers_EventScript_Sensor
	call RuinsOfAlph_PuzzleAndRewardChambers_EventScript_Shake
	msgbox RuinsOfAlph_PuzzleAndRewardChambers_Text_Reward, MSGBOX_DEFAULT
	closemessage
	playse SE_CLICK
	call RuinsOfAlph_PuzzleAndRewardChambers_EventScript_OpenOmanyteWall
	special DrawWholeMapView
	setflag FLAG_OMANYTE_BROUGHT
	releaseall
	end

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_CheckAerodactyl::
	lockall
	goto_if_set FLAG_AERODACTYL_BROUGHT, RuinsOfAlph_PuzzleAndRewardChambers_EventScript_WayIsOpen
	checkspecies SPECIES_AERODACTYL
	goto_if_eq VAR_RESULT, FALSE, RuinsOfAlph_PuzzleAndRewardChambers_EventScript_Sensor
	call RuinsOfAlph_PuzzleAndRewardChambers_EventScript_Shake
	msgbox RuinsOfAlph_PuzzleAndRewardChambers_Text_Reward, MSGBOX_DEFAULT
	closemessage
	playse SE_CLICK
	call RuinsOfAlph_PuzzleAndRewardChambers_EventScript_OpenAerodactylWall
	special DrawWholeMapView
	setflag FLAG_AERODACTYL_BROUGHT
	releaseall
	end

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_CheckHooh::
	lockall
	goto_if_set FLAG_HOOH_BROUGHT, RuinsOfAlph_PuzzleAndRewardChambers_EventScript_WayIsOpen
	checkspecies SPECIES_HO_OH
	goto_if_eq VAR_RESULT, FALSE, RuinsOfAlph_PuzzleAndRewardChambers_EventScript_Sensor
	call RuinsOfAlph_PuzzleAndRewardChambers_EventScript_Shake
	msgbox RuinsOfAlph_PuzzleAndRewardChambers_Text_Reward, MSGBOX_DEFAULT
	closemessage
	playse SE_CLICK
	call RuinsOfAlph_PuzzleAndRewardChambers_EventScript_OpenHoohWall
	special DrawWholeMapView
	setflag FLAG_HOOH_BROUGHT
	releaseall
	end

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_Sensor::
	msgbox RuinsOfAlph_PuzzleAndRewardChambers_Text_Mon, MSGBOX_DEFAULT
	releaseall
	end

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_WayIsOpen::
	msgbox RuinsOfAlph_PuzzleAndRewardChambers_Text_Solved, MSGBOX_DEFAULT
	releaseall
	end

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_KabutoDescription::
	msgbox RuinsOfAlph_PuzzleAndRewardChambers_Text_Kabuto, MSGBOX_SIGN
	end

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_OmanyteDescription::
	msgbox RuinsOfAlph_PuzzleAndRewardChambers_Text_Omanyte, MSGBOX_SIGN
	end

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_AerodactylDescription::
	msgbox RuinsOfAlph_PuzzleAndRewardChambers_Text_Aerodactyl, MSGBOX_SIGN
	end

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_HoohDescription::
	msgbox RuinsOfAlph_PuzzleAndRewardChambers_Text_Hooh, MSGBOX_SIGN
	end

RuinsOfAlph_EventScript_Statue::
	msgbox RuinsOfAlph_PuzzleAndRewardChambers_Text_Statue, MSGBOX_SIGN
	end

RuinsOfAlph_EventScript_UnownText::
	msgbox RuinsOfAlph_PuzzleAndRewardChambers_Text_UnownText, MSGBOX_SIGN
	end

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_Receptionist::
	lock
	faceplayer
	goto_if_set FLAG_KABUTO_BROUGHT, RuinsOfAlph_PuzzleAndRewardChambers_EventScript_ReceptionistWall
	goto_if_set FLAG_COMPLETED_KABUTO_PUZZLE, RuinsOfAlph_PuzzleAndRewardChambers_EventScript_ReceptionistFloor
	msgbox RuinsOfAlph_PuzzleAndRewardChambers_Text_Receptionist1, MSGBOX_DEFAULT
	release
	end

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_ReceptionistFloor::
	msgbox RuinsOfAlph_PuzzleAndRewardChambers_Text_Receptionist2, MSGBOX_DEFAULT
	release
	end

RuinsOfAlph_PuzzleAndRewardChambers_EventScript_ReceptionistWall::
	msgbox RuinsOfAlph_PuzzleAndRewardChambers_Text_Receptionist3, MSGBOX_DEFAULT
	release
	end

RuinsOfAlph_EventScript_Item_LifeOrb::
	finditem ITEM_LIFE_ORB
	end

RuinsOfAlph_EventScript_Item_Charcoal::
	finditem ITEM_CHARCOAL
	end

RuinsOfAlph_EventScript_Item_MaxRevive1::
	finditem ITEM_MAX_REVIVE
	end

RuinsOfAlph_EventScript_Item_SacredAsh::
	finditem ITEM_SACRED_ASH
	end

RuinsOfAlph_EventScript_Item_HealPowder1::
	finditem ITEM_HEAL_POWDER
	end

RuinsOfAlph_EventScript_Item_EnergyRoot::
	finditem ITEM_ENERGY_ROOT
	end

RuinsOfAlph_EventScript_Item_SitrusBerry2::
	finditem ITEM_SITRUS_BERRY
	end

RuinsOfAlph_EventScript_Item_MoonStone::
	finditem ITEM_MOON_STONE
	end

RuinsOfAlph_EventScript_Item_HealPowder2::
	finditem ITEM_HEAL_POWDER
	end

RuinsOfAlph_EventScript_Item_EnergyPowder::
	finditem ITEM_ENERGY_POWDER
	end

RuinsOfAlph_EventScript_Item_OranBerry::
	finditem ITEM_ORAN_BERRY
	end

RuinsOfAlph_EventScript_Item_PechaBerry::
	finditem ITEM_PECHA_BERRY
	end

RuinsOfAlph_EventScript_Item_Stardust::
	finditem ITEM_STARDUST
	end

RuinsOfAlph_EventScript_Item_StarPiece::
	finditem ITEM_STAR_PIECE
	end

RuinsOfAlph_EventScript_Item_LumBerry2::
	finditem ITEM_LUM_BERRY
	end

RuinsOfAlph_EventScript_Item_WaterStone::
	finditem ITEM_WATER_STONE
	end

RuinsOfAlph_PuzzleAndRewardChambers_Text_Kabuto:
	.string "A POKéMON that hid on the sea floor.\n"
	.string "Eyes on its back scanned the area.$"

RuinsOfAlph_PuzzleAndRewardChambers_Text_Omanyte:
	.string "This POKéMON drifted in the sea\n"
	.string "by twisting its ten tentacles.$"

RuinsOfAlph_PuzzleAndRewardChambers_Text_Aerodactyl:
	.string "This flying POKéMON attacked its\n"
	.string "prey with saw-like fangs.$"

RuinsOfAlph_PuzzleAndRewardChambers_Text_Hooh:
	.string "A POKéMON that flew gracefully on\n"
	.string "rainbow-colored wings.$"

RuinsOfAlph_PuzzleAndRewardChambers_Text_Mon:
	.string "Some kind of ancient sensor.\n"
	.string "What is it looking for?$"

RuinsOfAlph_PuzzleAndRewardChambers_Text_Reward:
	.string "The chamber reacts!\n"
	.string "The way is open.$"

RuinsOfAlph_PuzzleAndRewardChambers_Text_Solved:
	.string "The way is open.$"

RuinsOfAlph_PuzzleAndRewardChambers_Text_Statue:
	.string "It's a replica of an ancient\n"
	.string "POKéMON.$"

RuinsOfAlph_PuzzleAndRewardChambers_Text_UnownText:
	.string "It's UNOWN text!$"

RuinsOfAlph_PuzzleAndRewardChambers_Text_Receptionist1:
	.string "Welcome to this chamber.\p"
	.string "There are sliding panels that depict\n"
	.string "a POKéMON drawn by the ancients.\p"
	.string "Slide the panels around to form\n"
	.string "the picture.\p"
	.string "To the left is a description of\n"
	.string "the POKéMON.\p"
	.string "Scientists in the lab are examining\n"
	.string "some newly found patterns.$"

RuinsOfAlph_PuzzleAndRewardChambers_Text_Receptionist2:
	.string "A hole just opened up in the floor!\n"
	.string "I'd better tell the others.$"

RuinsOfAlph_PuzzleAndRewardChambers_Text_Receptionist3:
	.string "Now a hole in the wall too?!\n"
	.string "This is getting spooky.$"

RuinsOfAlph_PuzzleAndRewardChambers_MapScript_StatueDescription::
	msgbox RuinsOfAlph_PuzzleAndRewardChambers_Text_Statue, MSGBOX_SIGN
	end
