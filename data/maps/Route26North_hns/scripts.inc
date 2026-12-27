Route26North_hns_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Route26North_OnTransition
	.byte 0

Route26North_OnTransition::
	callnative UpdateJohtoOutdoors
	end

Route26North_Trigger::
	setflag FLAG_VISITED_RECEPTION_GATE
	setvar VAR_TEMP_0, 1
	end
