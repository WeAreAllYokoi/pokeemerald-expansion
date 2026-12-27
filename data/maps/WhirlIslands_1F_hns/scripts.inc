WhirlIslands_1F_hns_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, WhirlIslands_1F_OnTransition
	.byte 0

WhirlIslands_1F_OnTransition::
	callnative UpdateJohtoOutdoors
	end

WhirlIslands_1F_EventScript_Item_Ultra_Ball::
	finditem ITEM_ULTRA_BALL
	end

WhirlIslands_1F_EventScript_Item_Rare_Candy::
	finditem ITEM_RARE_CANDY
	end

WhirlIslands_1F_EventScript_Item_Full_Restore::
	finditem ITEM_FULL_RESTORE
	end

WhirlIslands_1F_EventScript_Item_Guard_Spec::
	finditem ITEM_GUARD_SPEC
	end
