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
