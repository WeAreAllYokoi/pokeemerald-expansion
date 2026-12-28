#ifndef GUARD_CONFIG_OVERWORLD_H
#define GUARD_CONFIG_OVERWORLD_H

// Movement config
#define ADMG_DEFAULT_OW_RUNNING_INDOORS          GEN_LATEST  // In Gen4+, players are allowed to run indoors.
#define OW_RUNNING_INDOORS ADMG_CONFIG_EXTRA(OW_RUNNING_INDOORS)
#define ADMG_DEFAULT_SLOW_MOVEMENT_ON_STAIRS     FALSE       // If enabled, the player will move slower up/down stairs like in FR
#define SLOW_MOVEMENT_ON_STAIRS ADMG_CONFIG_EXTRA(SLOW_MOVEMENT_ON_STAIRS)

// Other settings
#define ADMG_DEFAULT_OW_POISON_DAMAGE                GEN_LATEST // In Gen4, Pokémon no longer faint from Poison in the overworld. In Gen5+, they no longer take damage at all.
#define OW_POISON_DAMAGE ADMG_CONFIG_EXTRA(OW_POISON_DAMAGE)
#define ADMG_DEFAULT_OW_DOUBLE_APPROACH_WITH_ONE_MON FALSE      // If enabled, you can be spotted by two trainers at the same time even if you only have one eligible Pokémon in your party.
#define OW_DOUBLE_APPROACH_WITH_ONE_MON ADMG_CONFIG_EXTRA(OW_DOUBLE_APPROACH_WITH_ONE_MON)
#define ADMG_DEFAULT_OW_HIDE_REPEAT_MAP_POPUP        FALSE      // If enabled, map popups will not appear if entering a map with the same Map Section Id as the last.
#define OW_HIDE_REPEAT_MAP_POPUP ADMG_CONFIG_EXTRA(OW_HIDE_REPEAT_MAP_POPUP)
#define ADMG_DEFAULT_OW_WHITEOUT_CUTSCENE            GEN_LATEST // In Gen4+, whiting out shows an additional message and post whiteout event script cutscene with a healing NPC. (While this change was also in FRLG, for the sake of simplicity, setting this to GEN_3 will result in RSE behavior.)
#define OW_WHITEOUT_CUTSCENE ADMG_CONFIG_EXTRA(OW_WHITEOUT_CUTSCENE)
#define ADMG_DEFAULT_OW_DEFOG_FIELD_MOVE             FALSE      // If enabled, Defog can be used as a Field Move as seen in DPPt.
#define OW_DEFOG_FIELD_MOVE ADMG_CONFIG_EXTRA(OW_DEFOG_FIELD_MOVE)
#define ADMG_DEFAULT_OW_ROCK_CLIMB_FIELD_MOVE        FALSE      // If enabled, Rock Climb can be used as a Field Move as seen in DPPt.
#define OW_ROCK_CLIMB_FIELD_MOVE ADMG_CONFIG_EXTRA(OW_ROCK_CLIMB_FIELD_MOVE)
#define ADMG_DEFAULT_OW_CHOOSE_FROM_PC_AND_PARTY     TRUE       // If enabled, NPCs like move tutors or trainers asking for trade will let you pick a Pokémon from your PC or party instead of just your party
#define OW_CHOOSE_FROM_PC_AND_PARTY ADMG_CONFIG_EXTRA(OW_CHOOSE_FROM_PC_AND_PARTY)
#define ADMG_DEFAULT_OW_ROCK_SMASH_ITEMS             GEN_3      // From Gen4, using Rock Smash on rocks can yield items. From Gen6, using Rock Smash on rocks yields items with updated mechanics. Configure loot tables in src/data/rock_smash_items.h
#define OW_ROCK_SMASH_ITEMS ADMG_CONFIG_EXTRA(OW_ROCK_SMASH_ITEMS)
#define ADMG_DEFAULT_OW_ROCK_SMASH_ITEMS_USE_DEFAULT_CHANCE    10   // Only used when OW_ROCK_SMASH_ITEMS is set to GEN_4, assume the default value for rock smash item chance (0) means this number instead. Setting this config to 0 means no rock will give items unless given an explicit item chance
#define OW_ROCK_SMASH_ITEMS_USE_DEFAULT_CHANCE ADMG_CONFIG_EXTRA(OW_ROCK_SMASH_ITEMS_USE_DEFAULT_CHANCE)

// Kanto version whose data is used where FireRed and LeafGreen share a map; a mod sets it at run time.
#define KANTO_VERSION_FIRERED  0
#define KANTO_VERSION_LEAFGREEN 1
#ifdef LEAFGREEN
#define OW_KANTO_VERSION KANTO_VERSION_LEAFGREEN
#else
#define OW_KANTO_VERSION KANTO_VERSION_FIRERED
#endif

// Which badge set unlocks HMs in an FRLG context.
#define KANTO_HM_BADGES_KANTO  0   // Use Kanto's badge order.
#define KANTO_HM_BADGES_EITHER 1   // A move unlocks with the Kanto badge or the Hoenn badge.
#define KANTO_HM_BADGES_HOENN  2   // Use Hoenn's badge order.
#define OW_KANTO_HM_BADGES KANTO_HM_BADGES_KANTO

// Which badges count for obedience, catching, level and EV caps, stat boosts, ShopCriteriaByBadgeCount and the money lost
// after a defeat. Field moves have rules of their own.
#define BADGE_REGIONS_ALL   0   // Every region's together, up to eight. Two of Hoenn's and one of Kanto's count as three.
#define BADGE_REGIONS_LOCAL 1   // Those of the region the player is in, or Hoenn's if it has none.
#define BADGE_REGIONS_HOENN 2   // Hoenn's only.
#define OW_BADGE_REGIONS BADGE_REGIONS_ALL

// Whether Saffron's fan club keeps its own fan state or shares Lilycove's.
#define KANTO_FAN_CLUB_SEPARATE 0   // Saffron tracks its fans in Kanto's own variables.
#define KANTO_FAN_CLUB_SHARED   1   // Saffron and Lilycove share one fan counter.
#define OW_KANTO_FAN_CLUB KANTO_FAN_CLUB_SEPARATE

// Whether map previews show in a Kanto context independently of the map previews policy.
#define KANTO_MAP_PREVIEWS_FOLLOW_POLICY 0   // Use the map previews policy.
#define KANTO_MAP_PREVIEWS_ON            1   // Show map previews in Kanto.
#define OW_KANTO_MAP_PREVIEWS KANTO_MAP_PREVIEWS_ON

// Which credits roll after Kanto's Hall of Fame.
#define KANTO_CREDITS_KANTO   0   // FireRed's own credits.
#define KANTO_CREDITS_EMERALD 1   // Emerald's credits.
#define OW_KANTO_CREDITS KANTO_CREDITS_KANTO

// Which roamer Celio's Network Machine event starts in a Kanto context.
#define KANTO_ROAMER_KANTO   0   // FireRed's beast roams Kanto.
#define KANTO_ROAMER_EMERALD 1   // Latias or Latios roams Hoenn.
#define OW_KANTO_ROAMER KANTO_ROAMER_KANTO

// Whose Pokédex and badges the START menu, the save window, the title menu and the Trainer Card go by, and whether the
// Pokédex can list Kanto's or an added region's Pokémon before the National Pokédex.
#define MENU_REGIONS_BOTH  0   // Hoenn's, Kanto's and those of the regions a hack adds.
#define MENU_REGIONS_HOENN 1   // Hoenn's only.
#define OW_MENU_REGIONS MENU_REGIONS_BOTH

// Which badges let the player use HM moves outside battle in Johto or another region a hack adds. Hoenn and Kanto don't
// change, and neither does a region without badges of its own, where Hoenn's always count.
#define REGION_HM_BADGES_REGION 0   // That region's badges.
#define REGION_HM_BADGES_EITHER 1   // Either that region's or Hoenn's.
#define REGION_HM_BADGES_HOENN  2   // Only Hoenn's.
#define OW_REGION_HM_BADGES REGION_HM_BADGES_REGION

// Whether a region a hack adds, if it has hasTimeEncounters, has different wild Pokémon in the morning, day, evening and
// night.
#define REGION_TIME_ENCOUNTERS_ALWAYS 0   // Also when OW_TIME_OF_DAY_ENCOUNTERS is off.
#define REGION_TIME_ENCOUNTERS_FOLLOW 1   // Only when OW_TIME_OF_DAY_ENCOUNTERS is on.
#define OW_REGION_TIME_ENCOUNTERS REGION_TIME_ENCOUNTERS_ALWAYS

// Which credits roll after the League in a region a hack adds.
#define REGION_CREDITS_REGION  0   // The region's own, if it has any.
#define REGION_CREDITS_EMERALD 1   // Emerald's, with Emerald's music.
#define OW_REGION_CREDITS REGION_CREDITS_REGION

// Where the PokéNav's radio works, once FLAG_ENABLE_RADIO is set. A station that belongs to one place, such as the
// Unown's, can only be heard there.
#define RADIO_REGIONS_JOHTO 0
#define RADIO_REGIONS_ALL   1
#define OW_RADIO_REGIONS RADIO_REGIONS_JOHTO

// Where MB_HEADBUTT_TREE trees can be headbutted. In Johto the player has to have learned how first; elsewhere it's
// enough to have a Pokémon that knows Headbutt.
#define HEADBUTT_TREES_JOHTO 0
#define HEADBUTT_TREES_ALL   1
#define OW_HEADBUTT_TREES HEADBUTT_TREES_JOHTO

// In which Safari Zones a wild Pokémon drawn by a Pokéblock in a feeder has its Hidden Ability and some perfect IVs.
#define SAFARI_FEEDER_BONUS_JOHTO 0
#define SAFARI_FEEDER_BONUS_ALL   1
#define SAFARI_FEEDER_BONUS_NONE  2
#define OW_SAFARI_FEEDER_BONUS SAFARI_FEEDER_BONUS_JOHTO

// Item Obtain Description Box
#define OW_ITEM_DESCRIPTIONS_OFF        0   // never show descriptions
#define OW_ITEM_DESCRIPTIONS_FIRST_TIME 1   // show first time (** SAVE-BREAKING - see struct SaveBlock3 **)
#define OW_ITEM_DESCRIPTIONS_ALWAYS     2   // always show description
#define OW_SHOW_ITEM_DESCRIPTIONS       OW_ITEM_DESCRIPTIONS_OFF    // If enabled, item descriptions/images will be shown when finding items.

// These generational defines only make a distinction for Berries and the OW_PC_MOVE_ORDER
#define GEN_6_XY GEN_6
#define GEN_6_ORAS GEN_COUNT + 1

// PC settings
#define ADMG_DEFAULT_OW_PC_PRESS_B               GEN_LATEST // In Gen4, pressing B when holding a Pokémon is equivalent to placing it. In Gen3, it gives the "You're holding a Pokémon!" error.
#define OW_PC_PRESS_B ADMG_CONFIG_EXTRA(OW_PC_PRESS_B)
#define ADMG_DEFAULT_OW_PC_JAPAN_WALDA_ICONS     TRUE       // In the US release of Emerald, the Cross, Bolt, and Plusle icons for Walda's wallpapers were left blank from the Japan release. Setting this to TRUE will restore them.
#define OW_PC_JAPAN_WALDA_ICONS ADMG_CONFIG_EXTRA(OW_PC_JAPAN_WALDA_ICONS)
#define ADMG_DEFAULT_OW_PC_HEAL                  GEN_LATEST // In Gen8+, Pokémon are not healed when deposited in the PC.
#define OW_PC_HEAL ADMG_CONFIG_EXTRA(OW_PC_HEAL)
#define ADMG_DEFAULT_OW_PC_MOVE_ORDER            GEN_LATEST // Starting in Gen4, the order of options in the PC menu change.
#define OW_PC_MOVE_ORDER ADMG_CONFIG_EXTRA(OW_PC_MOVE_ORDER)
#define ADMG_DEFAULT_OW_PC_RELEASE_ITEM          GEN_LATEST // In Gen8+, Pokémon that get released with a held item return it to the bag.
#define OW_PC_RELEASE_ITEM ADMG_CONFIG_EXTRA(OW_PC_RELEASE_ITEM)

#define OW_BERRY_MUTATIONS             FALSE      // If enabled, Berry plants can mutate based on berries planted next to them.
#define OW_BERRY_MUTATION_CHANCE       25         // Determines the % chance of a mutation.
#define OW_BERRY_MOISTURE              FALSE      // If enabled, Berry watering is not a matter of watering it once per stage, but rather of keeping the soil moist.
#define OW_BERRY_ALWAYS_WATERABLE      FALSE      // If OW_BERRY_MOISTURE is enabled, this setting allows the player to continuously water soil; dry soil will cause a decrease in Berry Yield (like Gen4). When off, soil can only be watered when dry and watering increases yield (like Gen6).
#define OW_BERRY_MULCH_USAGE           FALSE      // If enabled, Mulch can be used on soil to fertilize it. Otherwise, it is considered unusable. Note that moisture effects only work with OW_BERRY_MOISTURE enabled!
#define OW_BERRY_WEEDS                 FALSE      // If enabled, weeds may grow on Berry plants that the player needs to take care of. Without OW_BERRY_MOISTURE, weeding bonuses are rounded down.
#define OW_BERRY_PESTS                 FALSE      // If enabled, pests may approach Berry plants that the player needs to take care of. Without OW_BERRY_MOISTURE, pest bonuses are rounded down.
#define OW_BERRY_SIX_STAGES            FALSE      // In XY, Berries go through six stages instead of four. This toggle does not affect the time it takes for a tree to be ready for harvest. Without OW_BERRY_MOISTURE, the two extra stages count as BERRY_STAGE_TALLER for watering purposes.

#define OW_BERRY_GROWTH_RATE           GEN_3      // Presets for how long each Berry plant takes to grow.
#define OW_BERRY_YIELD_RATE            GEN_3      // Presets for how many Berries each plant can yield.
#define OW_BERRY_DRAIN_RATE            GEN_6_ORAS // If OW_BERRY_MOISTURE is enabled, this setting changes how fast the soil dries out. GEN_4 uses a Berry-dependent drain rate, GEN_6_XY dries out in 24 hours (4 hours with the relevant Mulch) and GEN_6_ORAS dries out in 4 hours. Other values are illegal.
#define OW_BERRY_IMMORTAL              FALSE      // If enabled, once a Berry tree has grown a Berry, the tree will not disappear until picked by the player.
#define OW_BERRY_COLORS                GEN_6_ORAS // If set to GEN_6_XY or GEN_6_ORAS, the Chesto, Wiki, Bluk, Cornn, Pamtre, Belue, Ganlon, Watmel, Qualot, Spelon, Kasib, Colbur, Lansat, Kee, Payapa, Roseli, Liechi, Enigma, and Maranga will use their colors from the stated game. Other values are illegal.

// Overworld Pokémon
#define OGC_NONE  0
#define OGC_FAST  1
#define OGC_SMALL 2

#define ADMG_DEFAULT_OW_POKEMON_OBJECT_EVENTS       TRUE       // Adds Object Event fields for every species. Can be used for NPCs using the OBJ_EVENT_GFX_SPECIES macro (eg. OBJ_EVENT_GFX_SPECIES(BULBASAUR))
#define OW_POKEMON_OBJECT_EVENTS ADMG_CONFIG_EXTRA(OW_POKEMON_OBJECT_EVENTS)
#define ADMG_DEFAULT_OW_SUBSTITUTE_PLACEHOLDER      TRUE       // Use a substitute OW for Pokémon that are missing overworld sprites
#define OW_SUBSTITUTE_PLACEHOLDER ADMG_CONFIG_EXTRA(OW_SUBSTITUTE_PLACEHOLDER)
#define ADMG_DEFAULT_OW_LARGE_OW_SUPPORT            TRUE       // If TRUE, adds a small amount of overhead to OW code so that large (48x48, 64x64) OWs will display correctly under bridges, etc.
#define OW_LARGE_OW_SUPPORT ADMG_CONFIG_EXTRA(OW_LARGE_OW_SUPPORT)
#define ADMG_DEFAULT_OW_PKMN_OBJECTS_SHARE_PALETTES FALSE      // [WIP!! NOT ALL PALETTES HAVE BEEN ADJUSTED FOR THIS!!] If TRUE, follower palettes are taken from battle sprites.
#define OW_PKMN_OBJECTS_SHARE_PALETTES ADMG_CONFIG_EXTRA(OW_PKMN_OBJECTS_SHARE_PALETTES)
#define OW_GFX_COMPRESS                OGC_NONE   // Adds support for compressed OW graphics, (Also compresses Pokémon follower graphics).
                                                  // IMPORTANT: Gfx compressed with  OGC_SMALL are loaded into VRAM to avoid continous decompression.
                                                  // If you require more VRAM or want to use a lot of overworld Pokémon at once, you should set this config to OGC_NONE or OGC_FAST.
                                                  // Compressed gfx are incompatible with non-power-of-two sprite sizes:
                                                  // (You should not use 48x48 sprites/tables for compressed gfx)
                                                  // 16x32, 32x32, 64x64 etc are fine
                                                  // Run "make clean" after changing it: the build's tools read it too.
                                                  // A .gba needs OGC_SMALL to fit in 32 MiB (tools/admg101/BUILDING.md).
#define ADMG_DEFAULT_OW_MON_WANDER_WALK             TRUE       // If true, OW Pokémon with MOVEMENT_TYPE_WANDER will walk-in-place in between steps.
#define OW_MON_WANDER_WALK ADMG_CONFIG_EXTRA(OW_MON_WANDER_WALK)
// Follower Pokémon
#define ADMG_DEFAULT_OW_FOLLOWERS_ENABLED           FALSE      // Enables follower Pokémon, HGSS style. Requires OW_POKEMON_OBJECT_EVENTS. Note that additional scripting may be required for them to be fully supported!
#define OW_FOLLOWERS_ENABLED ADMG_CONFIG_EXTRA(OW_FOLLOWERS_ENABLED)
#define ADMG_DEFAULT_OW_FOLLOWERS_BOBBING           TRUE       // If TRUE, follower Pokémon will bob up and down during their idle & walking animations
#define OW_FOLLOWERS_BOBBING ADMG_CONFIG_EXTRA(OW_FOLLOWERS_BOBBING)
#define ADMG_DEFAULT_OW_FOLLOWERS_POKEBALLS         TRUE       // If TRUE, follower Pokémon will emerge from the Poké Ball they are stored in, instead of a normal Poké Ball
#define OW_FOLLOWERS_POKEBALLS ADMG_CONFIG_EXTRA(OW_FOLLOWERS_POKEBALLS)
#define OW_FOLLOWERS_WEATHER_FORMS     FALSE      // If TRUE, Castform and Cherrim gain FORM_CHANGE_OVERWORLD_WEATHER, which will make them transform in the overworld based on the weather.
#define ADMG_DEFAULT_OW_FOLLOWERS_COPY_WILD_PKMN    FALSE      // If TRUE, follower Pokémon that know Transform or have Illusion/Imposter will copy wild Pokémon at random.
#define OW_FOLLOWERS_COPY_WILD_PKMN ADMG_CONFIG_EXTRA(OW_FOLLOWERS_COPY_WILD_PKMN)
#define ADMG_DEFAULT_OW_BATTLE_ONLY_FORMS           TRUE       // If TRUE, loads overworld sprites for battle-only forms like Mega Evos. Requires OW_POKEMON_OBJECT_EVENTS.
#define OW_BATTLE_ONLY_FORMS ADMG_CONFIG_EXTRA(OW_BATTLE_ONLY_FORMS)
#define B_FLAG_FOLLOWERS_DISABLED      0          // Enables / Disables followers by using a flag. Helpful to disable followers for a period of time.
#define ADMG_DEFAULT_OW_FOLLOWERS_SCRIPT_MOVEMENT   TRUE       // If TRUE, follower Pokémon only go back to their Poké Ball if a non-player collides with them by setting the FLAG_SAFE_FOLLOWER_MOVEMENT flag by default.
#define OW_FOLLOWERS_SCRIPT_MOVEMENT ADMG_CONFIG_EXTRA(OW_FOLLOWERS_SCRIPT_MOVEMENT)
// Follower Pokémon Restrictions
// If set, the only Pokémon allowed to follow you will be those matching species, met location, and/or met level; These accept vars, too: VAR_TEMP_1, etc
// For examples, see "docs/tutorials/how_to_new_pokemon.md"
#define OW_FOLLOWERS_ALLOWED_SPECIES (0)
#define OW_FOLLOWERS_ALLOWED_MET_LVL (0)
#define OW_FOLLOWERS_ALLOWED_MET_LOC (0)

// Out-of-battle Ability effects
#define ADMG_DEFAULT_OW_SYNCHRONIZE_NATURE       GEN_LATEST // With a Synchronize lead, GEN_8 always matches wild and roaming Pokémon's natures
// Earlier settings give wild Pokémon a 50% chance; other encounter types follow sSynchronizeModes
// Settings above GEN_8 don't apply Synchronize
#define OW_SYNCHRONIZE_NATURE ADMG_CONFIG_EXTRA(OW_SYNCHRONIZE_NATURE)
                                               // In USUM (here GEN_7), if a Pokémon with Synchronize leads the party, gift Pokémon will always have their same Nature regardless of their Egg Group.
                                               // In ORAS (here GEN_6), if a Pokémon with Synchronize leads the party, gift Pokémon from the No Eggs Discovered Egg Group will always have their same Nature.
#define ADMG_DEFAULT_OW_SUPER_LUCK               GEN_LATEST // In Gen8+, if a Pokémon with Super Luck is leading the party, the wild held item rate is increased to 60%/20%.
#define OW_SUPER_LUCK ADMG_CONFIG_EXTRA(OW_SUPER_LUCK)
#define ADMG_DEFAULT_OW_INFILTRATOR              GEN_LATEST // In Gen8+, if a Pokémon with Infiltrator is leading the party, the wild encounter rate is halved.
#define OW_INFILTRATOR ADMG_CONFIG_EXTRA(OW_INFILTRATOR)
#define ADMG_DEFAULT_OW_HARVEST                  GEN_LATEST // In Gen8+, if a Pokémon with Harvest is leading the party, there is a 50% chance to encounter a Grass-type Pokémon.
#define OW_HARVEST ADMG_CONFIG_EXTRA(OW_HARVEST)
#define ADMG_DEFAULT_OW_LIGHTNING_ROD            GEN_LATEST // In Gen8+, if a Pokémon with Lightning Rod is leading the party, there is a 50% chance to encounter an Electric-type Pokémon.
#define OW_LIGHTNING_ROD ADMG_CONFIG_EXTRA(OW_LIGHTNING_ROD)
#define ADMG_DEFAULT_OW_STORM_DRAIN              GEN_LATEST // In Gen8+, if a Pokémon with Storm Drain is leading the party, there is a 50% chance to encounter a Water-type Pokémon.
#define OW_STORM_DRAIN ADMG_CONFIG_EXTRA(OW_STORM_DRAIN)
#define ADMG_DEFAULT_OW_FLASH_FIRE               GEN_LATEST // In Gen8+, if a Pokémon with Flash Fire is leading the party, there is a 50% chance to encounter a Fire-type Pokémon.
#define OW_FLASH_FIRE ADMG_CONFIG_EXTRA(OW_FLASH_FIRE)

// These defines only make a distinction for OW_ALTERED_TIME_RATIO
#define GEN_8_PLA                       GEN_COUNT + 2
#define TIME_DEBUG                      GEN_COUNT + 3

// Time
#define ADMG_DEFAULT_OW_TIMES_OF_DAY                 GEN_LATEST   // Different generations have the times of day change at different times.
#define OW_TIMES_OF_DAY ADMG_CONFIG_EXTRA(OW_TIMES_OF_DAY)
#define OW_USE_FAKE_RTC                 FALSE        // When TRUE, seconds on the in-game clock will only advance once every 60 playTimeVBlanks (every 60 frames).
#define ADMG_DEFAULT_OW_ALTERED_TIME_RATIO           GEN_LATEST   // In GEN_8_PLA, the time in game moves forward 60 seconds for every second in the RTC. In GEN_9, it is 20 seconds. TIME_DEBUG is 1:1, and meant for debugging purposes. This has no effect if OW_USE_FAKE_RTC is FALSE.
#define OW_ALTERED_TIME_RATIO ADMG_CONFIG_EXTRA(OW_ALTERED_TIME_RATIO)
#define OW_TIME_OF_DAY_ENCOUNTERS       TRUE         // If TRUE, a map can have different encounter tables for each time of day. If FALSE, only its morning tables are used, except in a region with hasTimeEncounters.
#define OW_TIME_OF_DAY_DISABLE_FALLBACK FALSE        // If TRUE, if the encounter table for a specific map and time is empty, the area will have no encounters instead of falling back to the vanilla map and time.
#define OW_TIME_OF_DAY_FALLBACK         TIME_MORNING // The time of day that encounter tables fall back to. If you set OW_TIMES_OF_DAY to GEN_3, change this to TIME_DAY or you won't have any encounters! Tables without a suffix belong to this time, and are replaced where the map also has a table for it.

// Lighting
#define ADMG_DEFAULT_OW_SHADOW_INTENSITY             4       // Ranges from 0 to 16, where 0 is fully transparent and 16 is black.
#define OW_SHADOW_INTENSITY ADMG_CONFIG_EXTRA(OW_SHADOW_INTENSITY)
#define ADMG_DEFAULT_OW_OBJECT_SUBPRIORITY           148     // The higher the value, the farther back compared to other sprites. Shadows should be behind object events.
#define OW_OBJECT_SUBPRIORITY ADMG_CONFIG_EXTRA(OW_OBJECT_SUBPRIORITY)
#define ADMG_DEFAULT_OW_ENABLE_DNS                   TRUE    // If set to TRUE, the overworld will be tinted depending on time of day.
#define OW_ENABLE_DNS ADMG_CONFIG_EXTRA(OW_ENABLE_DNS)
#define ADMG_DEFAULT_OW_NIGHT_BRIGHTNESS             85      // How bright night is, in percent of TINT_NIGHT in src/overworld.c. 100 is TINT_NIGHT itself, 0 is black except for what is lit.
#define OW_NIGHT_BRIGHTNESS ADMG_CONFIG_EXTRA(OW_NIGHT_BRIGHTNESS)
#define ADMG_DEFAULT_OW_DROUGHT_DARK_AT_NIGHT        TRUE    // If TRUE, drought keeps the tint of the time of day. If FALSE, a map with drought looks like day at any hour.
#define OW_DROUGHT_DARK_AT_NIGHT ADMG_CONFIG_EXTRA(OW_DROUGHT_DARK_AT_NIGHT)
#define ADMG_DEFAULT_OW_LIGHTNING_SOFT               TRUE    // If TRUE, lightning lightens the map and keeps its colors. If FALSE, it flashes in the original game's strong contrast.
#define OW_LIGHTNING_SOFT ADMG_CONFIG_EXTRA(OW_LIGHTNING_SOFT)

// Object Event Shadows
#define ADMG_DEFAULT_OW_OBJECT_VANILLA_SHADOWS      FALSE    // When FALSE, every object in the overworld has a shadow. WARNING: This means every object will take up two sprites instead of one. When TRUE, an object's shadow is only shown when jumping.
#define OW_OBJECT_VANILLA_SHADOWS ADMG_CONFIG_EXTRA(OW_OBJECT_VANILLA_SHADOWS)

// Overworld flags
// To use the following features in scripting, replace the 0s with the flag ID you're assigning it to.
// Eg: Replace with FLAG_UNUSED_0x264 so you can use that flag to toggle the feature.
#define OW_FLAG_PAUSE_TIME          0  // If this flag is set and OW_USE_FAKE_RTC is enabled, seconds on the in-game clock will not advance.
#define OW_FLAG_NO_TRAINER_SEE      0  // If this flag is set, trainers will not battle the player unless they're talked to.
#define OW_FLAG_NO_COLLISION        0  // If this flag is set, the player will be able to walk over tiles with collision. Mainly intended for debugging purposes.
#define OW_FLAG_POKE_RIDER          0  // If this flag is set, the player will be able to use fly from the Pokenav Region Map and the Town Map key item by pressing 'R' on a city/location they are able to fly to.

#define ADMG_DEFAULT_BATTLE_PYRAMID_RANDOM_ENCOUNTERS    FALSE    // If set to TRUE, battle pyramid Pokémon will be generated randomly based on the round's challenge instead of hardcoded in src/data/battle_frontier/battle_pyramid_level_50_wild_mons.h (or open_level_wild_mons.h)
#define BATTLE_PYRAMID_RANDOM_ENCOUNTERS ADMG_CONFIG_EXTRA(BATTLE_PYRAMID_RANDOM_ENCOUNTERS)

// Map pop-up config
#define ADMG_DEFAULT_OW_POPUP_GENERATION        GEN_3    // Different generations display location names in overworld pop-ups differently.
#define OW_POPUP_GENERATION ADMG_CONFIG_EXTRA(OW_POPUP_GENERATION)
                                            // Only choices are GEN_3 and GEN_5, all others will default to Gen3 pop-ups.
                                            // Due to changes in project scope, as detailed in docs/team_procedures/scope.md,
                                            // no other overworld popups will be implemented in expansion.

// Gen5 map pop-up config
// Constants
#define OW_POPUP_BW_TIME_NONE      0   // Don't show the time
#define OW_POPUP_BW_TIME_12_HR     1   // Use 12 hour (AM/PM) time
#define OW_POPUP_BW_TIME_24_HR     2   // Use 24 hour time

#define OW_POPUP_BW_COLOR_BLACK    0   // Black pop-up from B2
#define OW_POPUP_BW_COLOR_WHITE    1   // White pop-up from W2

// Configuration
#define ADMG_DEFAULT_OW_POPUP_BW_COLOR          OW_POPUP_BW_COLOR_BLACK  // B2W2 use different colors for their map pop-ups.
#define OW_POPUP_BW_COLOR ADMG_CONFIG_EXTRA(OW_POPUP_BW_COLOR)
#define ADMG_DEFAULT_OW_POPUP_BW_TIME_MODE      OW_POPUP_BW_TIME_NONE    // Determines what type of time is shown.
#define OW_POPUP_BW_TIME_MODE ADMG_CONFIG_EXTRA(OW_POPUP_BW_TIME_MODE)
#define ADMG_DEFAULT_OW_POPUP_BW_ALPHA_BLEND    FALSE                    // Enables alpha blending/transparency for the pop-ups. Mainly intended to be used with the black color option.
#define OW_POPUP_BW_ALPHA_BLEND ADMG_CONFIG_EXTRA(OW_POPUP_BW_ALPHA_BLEND)
                                                            // Setting this to TRUE will cause graphical errors with the Day Night System enabled.
                                                            // It will also cause minor visual glitches of shadow and reflection sprites adjusting their transparency when the pop-up disappear

// Pokémon Center
#define ADMG_DEFAULT_OW_IGNORE_EGGS_ON_HEAL           GEN_LATEST         // In Gen 4+, the nurse in the Pokémon Center does not heal Eggs on healing machine.
#define OW_IGNORE_EGGS_ON_HEAL ADMG_CONFIG_EXTRA(OW_IGNORE_EGGS_ON_HEAL)
#define ADMG_DEFAULT_OW_UNION_DISABLE_CHECK           FALSE              // When TRUE, the nurse does not inform the player if there is a trainer waiting in the Union Room. This speeds up the loading of the Pokémon Center.
#define OW_UNION_DISABLE_CHECK ADMG_CONFIG_EXTRA(OW_UNION_DISABLE_CHECK)
#define OW_FLAG_MOVE_UNION_ROOM_CHECK    0                  // If this flag is set, the game will only check if players are in the Union Room while healing Pokémon, and not when players enter the Pokémon Center. This speeds up the loading of the Pokémon Center. This is ignored if OW_UNION_DISABLE_CHECK is TRUE.

// Berry Blender
#define ADMG_DEFAULT_BERRY_BLENDER_THROW_ALL_BERRIES_AT_ONCE TRUE        // Throw all players' berries into the blender together to shorten the animation
#define BERRY_BLENDER_THROW_ALL_BERRIES_AT_ONCE ADMG_CONFIG_EXTRA(BERRY_BLENDER_THROW_ALL_BERRIES_AT_ONCE)

// Trainer Rematches
#define ADMG_DEFAULT_OW_REMATCH_BADGE_COUNT      5 // Number of badges necessary before the match call or vs seeker features allow rematches
#define OW_REMATCH_BADGE_COUNT ADMG_CONFIG_EXTRA(OW_REMATCH_BADGE_COUNT)

// Ambient Cries
// Constants
#define OW_AMBIENT_CRIES_NONE           0   // Do not play ambient cries.
#define OW_AMBIENT_CRIES_VANILLA        1   // Play ambient cries taken from encounter tables, as in vanilla.
#define OW_AMBIENT_CRIES_OWE_PRIORITY   2   // Play ambient cries based on active Overworld Wild Encounters, reverting to vanilla cries if none are present.
#define OW_AMBIENT_CRIES_OWE_ONLY       3   // Play ambient cries based on active Overworld Wild Encounters only.
                                            // Overworld Wild Encounters will play ambient cries based on their location relative to the player.

// Configuration
#define ADMG_DEFAULT_OW_AMBIENT_CRIES                OW_AMBIENT_CRIES_VANILLA // Selects how ambient cries are played, if at all. As in vanilla, no matter what is chosen, cries will not play if the player is not on a map with Land or Water encounter tables.
#define OW_AMBIENT_CRIES ADMG_CONFIG_EXTRA(OW_AMBIENT_CRIES)


// Daily Seed
#define ADMG_DEFAULT_OW_USE_DAILY_SEED_FOR_VANILLA_VARIABLES     FALSE // If TRUE, use daily seed to compute mirage island chance and lottery corner tickets.
#define OW_USE_DAILY_SEED_FOR_VANILLA_VARIABLES ADMG_CONFIG_EXTRA(OW_USE_DAILY_SEED_FOR_VANILLA_VARIABLES)
                                                          // This has a side effect of removing the deterministic/anti save scumming aspect of the mirage island randomisation

// Script Config
#define ADMG_DEFAULT_OW_CHECK_FOR_TOTAL_EVS TRUE        // If FALSE, givemon and createmon will not check for total EVs when generating a new Pokemon
#define OW_CHECK_FOR_TOTAL_EVS ADMG_CONFIG_EXTRA(OW_CHECK_FOR_TOTAL_EVS)

// Safari Config
#define ADMG_DEFAULT_OW_ALLOW_SAFARI_SAVING FALSE    // If TRUE, you can save during safaris, and the save keeps your steps, balls and feeders
#define OW_ALLOW_SAFARI_SAVING ADMG_CONFIG_EXTRA(OW_ALLOW_SAFARI_SAVING)
#define ADMG_DEFAULT_OW_DISABLE_POKEFEEDERS IS_FRLG  // Make pokefeeders unusable, TRUE by default for FRLG because there is no pokefeeders in that game
#define OW_DISABLE_POKEFEEDERS ADMG_CONFIG_EXTRA(OW_DISABLE_POKEFEEDERS)
#define ADMG_DEFAULT_OW_ALLOW_CRITICAL_CAPTURE_SAFARI TRUE // If TRUE, critical capture can occur during safaris (you still need the general critical capture config B_CRITICAL_CAPTURE to be enabled)
#define OW_ALLOW_CRITICAL_CAPTURE_SAFARI ADMG_CONFIG_EXTRA(OW_ALLOW_CRITICAL_CAPTURE_SAFARI)
#define ADMG_DEFAULT_OW_POKEFEEDER_FORCE_NATURE_CHANCE 80 // Percentage chance for an active pokefeeder in range to affect the nature of the encountered Pokemon
#define OW_POKEFEEDER_FORCE_NATURE_CHANCE ADMG_CONFIG_EXTRA(OW_POKEFEEDER_FORCE_NATURE_CHANCE)

// Character creation
#define ADMG_DEFAULT_OW_CHARACTER_CREATION FALSE // If TRUE, players can put together their own character instead of playing as Brendan or May.
#define OW_CHARACTER_CREATION ADMG_CONFIG_EXTRA(OW_CHARACTER_CREATION)

// Cluster Trainer Card
#define OW_FLAG_CLUSTER_TRAINER_CARD 0 // If bound to a set flag, the player's Emerald Trainer Card shows Hoenn's badges, Kanto's or both, and takes looks from mods. Link cards don't change.

#endif // GUARD_CONFIG_OVERWORLD_H
