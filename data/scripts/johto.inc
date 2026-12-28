@ What Johto's story starts with. The player wakes up in the bedroom
Johto_EventScript_ResetFlags::
	setvar VAR_NEWBARK_TOWN_STATE, 1
	setflag FLAG_HIDE_SILVER_NEWBARKTOWN
	setflag FLAG_HIDE_MOMS_FRIEND2
	setflag FLAG_HIDE_LAB_POLICEMAN
	setflag FLAG_HIDE_ROUTE_30_NPCS
	setflag FLAG_HIDE_MRPOKEMON
	setflag FLAG_HIDE_SILVER_CHERRYGROVE
	setflag FLAG_HIDE_TRAINER_SCHOOL_EARL
	setflag FLAG_HIDE_VIOLET_CITY_AIDE
	setflag FLAG_HIDE_VIOLET_CITY_KIMONO_GIRL
	setflag FLAG_HIDE_AZALEA_TOWN_SLOWPOKE
	setflag FLAG_HIDE_AZALEA_TOWN_TAILED_SLOWPOKES
	setflag FLAG_HIDE_AZALEA_TOWN_SILVER
	setflag FLAG_HIDE_KURT_2
	setflag FLAG_ITEM_DOME_FOSSIL
	setflag FLAG_ITEM_HELIX_FOSSIL
	setflag FLAG_ITEM_OLD_AMBER
	setflag FLAG_HIDE_DEPTSTORE_WHITNEY
	setflag FLAG_HIDE_DOJO_WHITNEY
	setflag FLAG_HIDE_ILEX_FOREST_SECOND_CELEBI
	setflag FLAG_HIDE_OLIVINE_PORT_OAK
	setvar VAR_VIOLET_CITY_STATE, 0
	setvar VAR_CHERRYGROVE_CITY_STATE, 0
	setvar VAR_AZALEA_TOWN_STATE, 0
	setvar VAR_GOLDENROD_CITY_STATE, 0
	setvar VAR_ECRUTEAK_CITY_STATE, 0
	setvar VAR_MAHOGANY_TOWN_STATE, 0
	setflag FLAG_HIDE_TOHJO_GIOVANNI
	setflag FLAG_HIDE_LEAGUE_BLACKBELT
	setflag FLAG_HIDE_BELLCHIME_MORTY
	setflag FLAG_HIDE_DOJO_MORTY
	setflag FLAG_HIDE_DOJO_CHUCK
	setflag FLAG_HIDE_CAFE_JASMINE
	setflag FLAG_HIDE_DOJO_JASMINE
	setflag FLAG_HIDE_LAKE_PRYCE
	setflag FLAG_HIDE_DOJO_PRYCE
	setflag FLAG_HIDE_DEN_CLAIR
	setflag FLAG_HIDE_DOJO_CLAIR
	setflag FLAG_HIDE_ROUTE22_JANINE
	setflag FLAG_HIDE_DOJO_JANINE
	setflag FLAG_HIDE_OLIVINE_SABRINA
	setflag FLAG_HIDE_DOJO_SABRINA
	setflag FLAG_HIDE_VIRIDIAN_FOREST_SPIKY_EARED_PICHU
	setflag FLAG_HIDE_ICEPATH_B2F_BOULDER1
	setflag FLAG_HIDE_ICEPATH_B2F_BOULDER2
	setflag FLAG_HIDE_ICEPATH_B2F_BOULDER3
	setflag FLAG_HIDE_ICEPATH_B2F_BOULDER4
	setvar VAR_OLIVINE_CITY_STATE, 0
	setvar VAR_CIANWOOD_CITY_STATE, 0
	setvar VAR_SAFARI_ZONE_GATE_STATE, 0
	setvar VAR_BLACKTHORN_CITY_STATE, 0
	setvar VAR_ROUTE27_STATE, 0
	setvar VAR_LEAGUE_STATE, 0
	setvar VAR_SSAQUA_STATE, 0
	setvar VAR_SUICUNE_ENCOUNTERS, 0
	setvar VAR_NUM_BADGES, 0
	setvar VAR_BAOBA_QUEST_STATE, 0
	setvar VAR_TOHJO_FALLS_GIOVANNI_STATE, 0
	setvar VAR_ROUTE27_BAOBA_CALL, 0
	setflag FLAG_HIDE_ILEX_FOREST_APPRENTICE
	setflag FLAG_HIDE_ILEX_FOREST_MASTER
	setflag FLAG_HIDE_ILEX_FOREST_FARFETCHD_4
	setflag FLAG_HIDE_ILEX_FOREST_FARFETCHD_3
	setflag FLAG_HIDE_ILEX_FOREST_FARFETCHD_2
	setflag FLAG_HIDE_ILEX_FOREST_FARFETCHD_1
	setflag FLAG_HIDE_CELEBI
	setflag FLAG_HIDE_ILEX_FOREST_KURT
	setflag FLAG_HIDE_AZALEA_ARIADOS_LEFT
	setflag FLAG_HIDE_AZALEA_ARIADOS_MID
	setflag FLAG_HIDE_AZALEA_ARIADOS_RIGHT
	setflag FLAG_HIDE_AZALEA_TOWN_KURT
	end

@ For a character or a mod that takes the player to Johto. It sets Johto up the first time only
Johto_EventScript_Arrive::
	callnative InitJohto
	@ Losing here brings the player home and not to the last region they healed in
	setrespawn HEAL_LOCATION_NEW_BARK_TOWN_HNS
	warp MAP_NEW_BARK_TOWN_PLAYERS_HOUSE_2F_HNS, 4, 4
	waitstate
	end

Johto_EventScript_WallClock::
	lockall
	setvar VAR_0x8004, MALE
	goto PlayersHouse_2F_EventScript_CheckWallClock
	end

@ Nobody plants in Johto. A picked bush bears again the next day (UpdateJohtoOutdoors)
Johto_EventScript_BerryTree::
	special ObjectEventInteractionGetBerryTreeData
	lock
	goto_if_ne VAR_0x8004, BERRY_STAGE_BERRIES, Johto_EventScript_BerryTree_NotRipe
	buffernumberstring STR_VAR_2, VAR_0x8006
	special ObjectEventInteractionPickBerryTree
	goto_if_ne VAR_0x8004, BERRY_NORMAL_SPACE_IN_BAG, Johto_EventScript_BerryTree_BagFull
	message BerryTree_Text_PickedTheBerry
	playfanfare MUS_OBTAIN_BERRY
	waitmessage
	waitfanfare
	waitbuttonpress
	closemessage
	release
	end

Johto_EventScript_BerryTree_NotRipe::
	msgbox Johto_Text_BerriesNotRipe, MSGBOX_DEFAULT
	closemessage
	release
	end

Johto_EventScript_BerryTree_BagFull::
	msgbox BerryTree_Text_BerryPocketFull, MSGBOX_DEFAULT
	closemessage
	release
	end

Johto_Text_BerriesNotRipe:
	.string "It's a BERRY tree!\n"
	.string "These BERRIES aren't ripe yet.$"

@ What every Johto Poké Mart sells. It grows with the badges
Johto_EventScript_Mart::
	goto_if_set FLAG_JOHTO_BADGE01_GET, Johto_EventScript_Mart_OneBadge
	pokemart Johto_Pokemart_NoBadges
	msgbox gText_PleaseComeAgain, MSGBOX_DEFAULT
	release
	end

	.align 2
Johto_Pokemart_NoBadges:
	.4byte ITEM_POKE_BALL
	.4byte ITEM_POTION
	.4byte ITEM_ANTIDOTE
	.4byte ITEM_BURN_HEAL
	.4byte ITEM_ICE_HEAL
	.4byte ITEM_AWAKENING
	.4byte ITEM_PARALYZE_HEAL
	.4byte ITEM_REPEL
	.4byte ITEM_ESCAPE_ROPE
	pokemartlistend

Johto_EventScript_Mart_OneBadge::
	pokemart Johto_Pokemart_OneBadge
	msgbox gText_PleaseComeAgain, MSGBOX_DEFAULT
	release
	end

	.align 2
Johto_Pokemart_OneBadge:
	.4byte ITEM_POKE_BALL
	.4byte ITEM_GREAT_BALL
	.4byte ITEM_POTION
	.4byte ITEM_SUPER_POTION
	.4byte ITEM_ANTIDOTE
	.4byte ITEM_BURN_HEAL
	.4byte ITEM_ICE_HEAL
	.4byte ITEM_AWAKENING
	.4byte ITEM_PARALYZE_HEAL
	.4byte ITEM_REPEL
	.4byte ITEM_ESCAPE_ROPE
	pokemartlistend

@ The Balls Kurt makes, and the Berry each takes
	.align 2
Johto_KurtsBalls:
	.4byte ITEM_LOVE_BALL, ITEM_PECHA_BERRY, 1
	.4byte ITEM_LURE_BALL, ITEM_RAWST_BERRY, 1
	.4byte ITEM_FRIEND_BALL, ITEM_CHERI_BERRY, 1
	.4byte ITEM_HEAVY_BALL, ITEM_ORAN_BERRY, 1
	.4byte ITEM_MOON_BALL, ITEM_CHESTO_BERRY, 1
	.4byte ITEM_FAST_BALL, ITEM_ASPEAR_BERRY, 1
	.4byte ITEM_LEVEL_BALL, ITEM_PERSIM_BERRY, 1
	bartershoplistend

Johto_Movement_JumpUp:
	jump_up
	step_end

Johto_Movement_JumpDown:
	jump_down
	step_end

@ After GiveJohtoGiftMon. If the party is full it ends the script, so nothing after the call marks the gift as given
Johto_EventScript_GiftMonNamed::
	goto_if_eq VAR_RESULT, MON_CANT_GIVE, Johto_EventScript_NoRoomForGiftMon
	@ Falls through

Johto_EventScript_ReceiveGiftMon::
	playfanfare MUS_OBTAIN_ITEM
	message Johto_Text_ReceivedMon
	waitmessage
	waitfanfare
	return

Johto_EventScript_NoRoomForGiftMon::
	msgbox Johto_Text_PartyIsFull, MSGBOX_DEFAULT
	closemessage
	release
	end

Johto_Text_ReceivedMon:
	.string "{PLAYER} received {STR_VAR_1}!$"

Johto_Text_PartyIsFull:
	.string "Whoa, wait. You can't carry any\n"
	.string "more POKéMON.$"

Johto_EventScript_End::
	end

@ The HM in VAR_0x8004, unless the player has it from another region
Johto_EventScript_GiveHM::
	checkitem VAR_0x8004
	goto_if_eq VAR_RESULT, TRUE, Johto_EventScript_HasHM
	giveitem VAR_0x8004
	return

Johto_EventScript_HasHM::
	return

@ A tree that Pokémon can be shaken out of
Johto_EventScript_Headbutt::
	lockall
	specialvar VAR_RESULT, GetHeadbuttUser
	goto_if_eq VAR_RESULT, PARTY_SIZE, Johto_EventScript_CantHeadbutt
	bufferpartymonnick STR_VAR_1, VAR_RESULT
	buffermovename STR_VAR_2, MOVE_HEADBUTT
	msgbox Text_MonUsedFieldMove, MSGBOX_DEFAULT
	closemessage
	playse SE_M_HEADBUTT
	waitse
	special RockSmashWildEncounter
	goto_if_eq VAR_RESULT, FALSE, Johto_EventScript_HeadbuttEnd
	waitstate
Johto_EventScript_HeadbuttEnd::
	releaseall
	end

Johto_EventScript_CantHeadbutt::
	msgbox Johto_Text_CantHeadbutt, MSGBOX_DEFAULT
	releaseall
	end

Johto_Text_CantHeadbutt:
	.string "It's a small tree, but a wild\n"
	.string "POKéMON may be living within.$"

@ A Pokémon someone gives the player, after givemon and bufferspeciesname STR_VAR_1
Johto_EventScript_GiftMon::
	call_if_eq VAR_RESULT, MON_GIVEN_TO_PARTY, Johto_EventScript_ReceivePartyMon
	call_if_eq VAR_RESULT, MON_GIVEN_TO_PC, Johto_EventScript_ReceiveBoxMon
	return

Johto_EventScript_ReceivePartyMon::
	call Johto_EventScript_ReceiveGiftMon
	msgbox gText_NicknameThisPokemon, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, FALSE, Johto_EventScript_ReceiveEnd
	call Common_EventScript_GetGiftMonPartySlot
	call Common_EventScript_NameReceivedPartyMon
	goto Johto_EventScript_ReceiveEnd

Johto_EventScript_ReceiveBoxMon::
	call Johto_EventScript_ReceiveGiftMon
	msgbox gText_NicknameThisPokemon, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, FALSE, Johto_EventScript_ReceiveToPC
	call Common_EventScript_NameReceivedBoxMon
Johto_EventScript_ReceiveToPC::
	call Common_EventScript_TransferredToPC
Johto_EventScript_ReceiveEnd::
	setvar VAR_RESULT, 0
	return

Johto_EventScript_LockedDoor::
	msgbox Johto_Text_LockedDoor, MSGBOX_SIGN
	end

Johto_Text_LockedDoor:
	.string "It's locked…$"

@ Whirlpools: the seventh badge lets the player cross them. OW_REGION_HM_BADGES picks whose
Johto_EventScript_Whirlpool::
	lockall
	specialvar VAR_RESULT, HasWhirlpoolBadge
	goto_if_eq VAR_RESULT, FALSE, Johto_EventScript_CantWhirlpool
	playse SE_M_WATERFALL
	call_if_eq VAR_FACING, DIR_NORTH, Johto_EventScript_WhirlpoolNorth
	call_if_eq VAR_FACING, DIR_SOUTH, Johto_EventScript_WhirlpoolSouth
	call_if_eq VAR_FACING, DIR_EAST, Johto_EventScript_WhirlpoolEast
	call_if_eq VAR_FACING, DIR_WEST, Johto_EventScript_WhirlpoolWest
	waitmovement 0
	releaseall
	end

Johto_EventScript_WhirlpoolNorth::
	applymovement LOCALID_PLAYER, Johto_Movement_WhirlpoolNorth
	return

Johto_EventScript_WhirlpoolSouth::
	applymovement LOCALID_PLAYER, Johto_Movement_WhirlpoolSouth
	return

Johto_EventScript_WhirlpoolEast::
	applymovement LOCALID_PLAYER, Johto_Movement_WhirlpoolEast
	return

Johto_EventScript_WhirlpoolWest::
	applymovement LOCALID_PLAYER, Johto_Movement_WhirlpoolWest
	return

Johto_EventScript_CantWhirlpool::
	msgbox Johto_Text_CantWhirlpool, MSGBOX_DEFAULT
	releaseall
	end

Johto_Movement_WhirlpoolNorth:
	slide_up
	slide_up
	slide_up
	step_end

Johto_Movement_WhirlpoolSouth:
	slide_down
	slide_down
	slide_down
	step_end

Johto_Movement_WhirlpoolEast:
	slide_right
	slide_right
	slide_right
	step_end

Johto_Movement_WhirlpoolWest:
	slide_left
	slide_left
	slide_left
	step_end

Johto_Text_CantWhirlpool:
	.string "The water is swirling and spinning\n"
	.string "around with a mighty roar.$"
