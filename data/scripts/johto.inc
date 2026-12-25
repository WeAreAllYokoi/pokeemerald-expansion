@ What Johto's story starts with. The player wakes up in the bedroom
Johto_EventScript_ResetFlags::
	setvar VAR_NEWBARK_TOWN_STATE, 1
	setflag FLAG_HIDE_SILVER_NEWBARKTOWN
	setflag FLAG_HIDE_MOMS_FRIEND2
	setflag FLAG_HIDE_LAB_POLICEMAN
	end

@ For a character or a mod that takes the player to Johto. It sets Johto up the first time only
Johto_EventScript_Arrive::
	callnative InitJohto
	@ Losing here brings the player home and not to the last region they healed in
	setrespawn HEAL_LOCATION_NEW_BARK_TOWN_HNS
	warp MAP_NEW_BARK_TOWN_PLAYERS_HOUSE_2F_HNS, 4, 4
	waitstate
	end
