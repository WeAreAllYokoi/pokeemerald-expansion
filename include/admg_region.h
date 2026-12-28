#ifndef GUARD_ADMG_REGION_H
#define GUARD_ADMG_REGION_H

#include "admg_native.h"
#include "credits.h"
#include "constants/admg_regions.h"
#include "constants/items.h"
#include "constants/pokedex.h"
#include "constants/regions.h"
#include "roamer.h"

// Queries for a map's region and FRLG layout, plus setting a region up and starting it over
// Kanto story flags and vars use the separate banks declared in admg_state.h

struct Trainer;
struct RegionMapInfo;

// A place on a region's map that the player can fly to
struct ADMG_RegionFlyPlace
{
    mapsec_u16_t mapSection;
    u16 visitedFlag;
    u32 healLocation; // Where the player lands
};

// The songs a region can have of its own in battle
enum ADMG_RegionSong
{
    ADMG_REGION_SONG_VS_WILD,
    ADMG_REGION_SONG_VS_TRAINER,
    ADMG_REGION_SONG_VS_LEADER, // For TRAINER_CLASS_LEADER
    ADMG_REGION_SONG_VS_RIVAL,  // For TRAINER_CLASS_RIVAL
    ADMG_REGION_SONG_VS_TEAM,   // For Team Aqua's, Team Magma's and Team Rocket's classes
    ADMG_REGION_SONG_VICTORY_WILD,
    ADMG_REGION_SONG_VICTORY_TRAINER,
    ADMG_REGION_SONG_VICTORY_LEADER,
    ADMG_REGION_SONG_HALL_OF_FAME,
    ADMG_REGION_SONG_CREDITS,
    ADMG_REGION_SONG_THE_END,
    ADMG_REGION_SONGS_COUNT
};

// A region a hack adds beside Hoenn and Kanto
struct ADMG_RegionContent
{
    enum Region region; // REGION_NONE: the slot is free
    const u8 *resetScript; // Sets the flags the region's story starts with, or NULL
    const enum Item *plotItems; // Items its story gives again, which starting it over takes away
    u32 plotItemsCount;
    const struct Trainer *trainers; // trainersCount rows for each difficulty. The first of each is no trainer
    u32 trainersCount;
    const u8 *rivalName; // The name the script special NameRegionRival offers, up to 7 letters
    const u16 *rivalIcon; // The rival on that naming screen, like graphics/naming_screen/rival.png. NULL shows Kanto's
    const u16 *rivalIconPalette;
    const u8 *name; // In capitals, for the PokéNav, the Town Map, the Pokédex and {REGION} in text. NULL shows HOENN
    u8 pcOwner; // ADMG_PC_OWNER_*: whose storage system the PCs name. SOMEONE'S if left out

    // Without badgeFlag, Hoenn's badges count in the region too
    u16 badgeFlag; // The first of its eight badges' flags, which follow each other
    const u8 *fieldMoveBadges; // By enum FieldMove, the badge from 1 to 8 that a move needs. 0, or NULL, is Hoenn's
    const u32 *badgeGfx; // For the Trainer Card, like graphics/trainer_card/badges.png
    const u16 *badgePalette;

    // Without pokedexOrder, the region shows Hoenn's list
    u16 pokedexFlag; // Set when the player gets the region's Pokédex
    const enum NationalDexOrder *pokedexOrder;
    u32 pokedexCount;
    // The region's name beside the National Pokédex's, 32x16 pixels, or NULL to show HOENN. Colour 1 is the letters and
    // 15 their shadow, and the bottom 4 rows are empty: the HGSS Pokédex recolours those two and draws a line there
    const u32 *pokedexLabel;

    // Without regionMap, the region shows Hoenn's map. With it, it needs regionMapSections and flyPlaces too, or its map
    // has no places and Fly nowhere to go
    const struct RegionMapInfo *regionMap;
    const mapsec_u8_t *regionMapSections; // REGION_MAP_WIDTH x REGION_MAP_HEIGHT, by row
    const u32 *regionMapHeader; // The map's title in the PokéNav, like graphics/pokenav/left_headers/hoenn_map.png
    const u32 *regionMapOption; // The map's button in the PokéNav's menu, like graphics/pokenav/options/hoenn_map.png
    const struct ADMG_RegionFlyPlace *flyPlaces;
    u32 flyPlacesCount;

    const u16 *songs; // By enum ADMG_RegionSong. 0, or NULL, is Hoenn's
    // The song the story puts on a map in place of the map's own, or 0. NULL if it never does
    u32 (*getStorySong)(u32 mapId);
    // The song for a battle that BattleSetup_StartLegendaryBattle starts with a Pokémon it has no song for, or 0 for the
    // game's own. NULL if the region has none
    u32 (*getLegendarySong)(enum Species species);

    // The wild Pokémon follow the time of day, by default even with OW_TIME_OF_DAY_ENCOUNTERS off (see
    // OW_REGION_TIME_ENCOUNTERS). In wild_encounters.json, a list whose
    // base_label ends in _Morning is for any time that has no list of its own
    bool32 hasTimeEncounters;

    // The region's berry trees, from 1 to BERRY_TREES_COUNT - 1. Starting Hoenn over leaves them as they are. The
    // region's own scripts or code plant them
    u32 firstBerryTree;
    u32 berryTreesCount;

    // Where roaming Pokémon go, for ADMG_AddRegionRoamer: ADMG_ROAMER_ROUTE_MAPS maps to a row, with at least three real
    // ones and no map twice, and a row for every map in it
    const MapId (*roamerRoutes)[ADMG_ROAMER_ROUTE_MAPS];
    u32 roamerRoutesCount;

    // The end of the region's story, for the script special GameClear. Without homeHealLocation it's Hoenn's
    u16 gameClearFlag;
    u32 homeHealLocation; // Where the player continues from after the Hall of Fame
    const struct CreditsEntry *const (*creditsPages)[ENTRIES_PER_PAGE]; // At least 9 pages. NULL is Emerald's credits
    u32 creditsPagesCount;
};

// Fills trainers and trainersCount from a table like Trainer sJohtoTrainers[DIFFICULTY_COUNT][JOHTO_TRAINERS_COUNT]
#define ADMG_REGION_TRAINER_TABLE(table) \
    .trainers = &(table)[0][0], \
    .trainersCount = ARRAY_COUNT((table)[0]) + 0 * sizeof(char[ARRAY_COUNT((table)[0]) <= ADMG_REGION_TRAINERS ? 1 : -1])

extern const struct ADMG_RegionContent gADMG_Regions[ADMG_REGION_SLOTS];

// The slot of a region a hack adds, or ADMG_REGION_SLOTS for any other
ADMG_NATIVE_ENTRY ADMG_Word ADMG_GetRegionSlot(ADMG_Word region);

// TRUE while the player is in a region a hack adds, where Hoenn's and Kanto's progress mustn't change
bool32 ADMG_IsInAddedRegion(void);

// The row of the region the player is in, or NULL if it isn't one a hack adds
const struct ADMG_RegionContent *ADMG_GetCurrentAddedRegion(void);

// The badge that stands for one of Hoenn's where the player is: the added region's own in the same place, or the same flag
// in Hoenn, in Kanto and in a region without badges
u32 ADMG_GetLocalBadgeFlag(u32 flag);

// Whether the player has the badge that one of Hoenn's flags stands for, by the badges that OW_BADGE_REGIONS counts. With
// badges from several regions, the third one counts as soon as they add up to three. Other flags are read as they are.
ADMG_NATIVE_ENTRY bool32 ADMG_IsBadgeCounted(u32 flag);

// How many badges OW_BADGE_REGIONS counts, up to NUM_BADGES
ADMG_NATIVE_ENTRY u32 ADMG_GetCountedBadges(void);

// Whose storage system the PCs name where the player is (ADMG_PC_OWNER_*)
u32 ADMG_GetPcOwner(void);
u16 ADMG_ScriptGetPcOwner(void);

// TRUE once the player has entered the Hall of Fame in the region they're in
bool32 ADMG_IsGameClear(void);
u16 ADMG_ScriptIsGameClear(void);

// The song the region the player is in has of its own, or hoennSong
u32 ADMG_GetRegionSong(enum ADMG_RegionSong song, u32 hoennSong);

// The same for a battle that BattleSetup_StartLegendaryBattle starts with a Pokémon it has no song for
u32 ADMG_GetRegionLegendarySong(enum Species species, u32 defaultSong);

// Whether a map is in a region a hack adds whose wild Pokémon follow the time of day now, by its row and the options
bool32 ADMG_MapHasTimeEncounters(u32 mapId);

const struct ADMG_RegionContent *ADMG_GetRegionWithCredits(void); // NULL for Emerald's credits
u32 ADMG_GetCreditsSong(enum ADMG_RegionSong song, u32 emeraldSong); // For the credits that roll in the region

// For the nurse after the player loses: whether they've beaten the first Gym Leader where they are
u16 ADMG_ScriptHasBeatenFirstLeader(void);

// The rival's name in the region the player is in, or NULL if it isn't one a hack adds
u8 *ADMG_GetRegionRivalName(void);

// TRUE in an FRLG build, or when the loaded map has an FRLG layout
ADMG_NATIVE_ENTRY bool32 ADMG_IsFrlgContext(void);

// Script-facing wrapper for ADMG_IsFrlgContext, which specials call through a u16 ABI
u16 ADMG_ScriptIsFrlgContext(void);

// Get a map's region from its map section, including added sections
// Return REGION_NONE if the map cannot be loaded
ADMG_NATIVE_ENTRY ADMG_Word ADMG_GetMapRegion(ADMG_Word mapId);

// A named entry for GetCurrentRegion, which is otherwise inline
ADMG_NATIVE_ENTRY ADMG_Word ADMG_GetCurrentRegion(void);

enum ADMG_RegionInitResult
{
    ADMG_REGION_INITIALIZED,         // The region's reset ran now
    ADMG_REGION_ALREADY_INITIALIZED, // Already initialized in this save; nothing changed
    ADMG_REGION_INIT_REFUSED,        // Another region, an FRLG build, no SaveBlock1, CB2_NewGame, or a moment below
};

// Set up Kanto, or a region a hack adds, once per save in an Emerald build
// Its reset script uses the region's own flags and vars, leaving the other regions' alone
// Not from a map script, which it would end early
// Refuse while CB2_NewGame is active or SaveBlock1 is unavailable
// Record completion in the saved gADMG_RegionalContext bits
ADMG_NATIVE_ENTRY ADMG_Word ADMG_InitRegionalContent(ADMG_Word region);

// Start a region over in the running save. The other regions, the party, storage, bag, money and the player's position
// stay
// Warp the player afterwards if they're in the region: the loaded map keeps the people and items it had
// Not for a map script, which it would end early
// Return ADMG_REGION_INITIALIZED, or refuse as described here
//
// Kanto: clear its flags, vars, rematches and services, then initialize it again. A Pokémon in the Route 5 Day Care is
// lost. It refuses as ADMG_InitRegionalContent does; don't call it in a battle or a Kanto Safari Game, which it doesn't end
//
// Hoenn: clear its flags, vars, rematches, roamers, TV shows, the player's secret base and room decorations, and replant
// its berries, as a new game does. The plot items its story gives again leave the bag and the PC, except METEORITE and
// SS_TICKET, which Kanto's has too. The story begins only from MAP_INSIDE_OF_TRUCK: send the player there. These stay:
// - what Kanto shares: the Day Care, clock, Running Shoes, National Pokédex, Mystery Gift, ribbons and daily counters
// - the player's career: Hall of Fame, Battle Frontier, museum paintings, game statistics, the Cycling Road record, and the
//   ferries tickets have opened
// - owned decorations, and secret bases from record mixing
// - the PokéNav, once a region a hack adds is set up, because its story may have given it
// - flags and vars named UNUSED, where mods keep their own. One a hack has given a name is cleared with the story
// It refuses when ADMG_CanChangeBelongings is FALSE and during a contest
//
// A region a hack adds: clear its slot, take its plot items from the bag and the PC, then initialize it again. It
// refuses as ADMG_InitRegionalContent does, and when ADMG_CanChangeBelongings is FALSE
ADMG_NATIVE_ENTRY ADMG_Word ADMG_RestartRegionalContent(ADMG_Word region);

// Check the saved initialization bit; return FALSE for an out-of-range region
ADMG_NATIVE_ENTRY bool32 ADMG_IsRegionInitialized(ADMG_Word region);

#endif // GUARD_ADMG_REGION_H
