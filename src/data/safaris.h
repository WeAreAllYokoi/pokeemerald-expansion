static const struct SafariData sSafariZones[SAFARI_EVENT_COUNT] = {
    [SAFARI_EVENT_NONE] = {0},
    [SAFARI_EVENT_HOENN] = {
        .actions = SAFARI_ACTIONS_RSE,
        .startingBalls = 30,
        .startingSteps = 500,
        .catchMultiplier = 150,
        .exitWarp = {
            .mapId = MAP_ROUTE121_SAFARI_ZONE_ENTRANCE,
            .warpId = 0
        }
    },
    [SAFARI_EVENT_KANTO] = {
        .actions = SAFARI_ACTIONS_FRLG,
        .startingBalls = 30,
        .startingSteps = 600,
        .catchMultiplier = 150,
        .exitWarp = {
            .mapId = MAP_FUCHSIA_CITY_SAFARI_ZONE_ENTRANCE,
            .warpId = 0
        }
    },
    [SAFARI_EVENT_JOHTO] = {
        .actions = SAFARI_ACTIONS_RSE,
        .startingBalls = 30,
        .startingSteps = 1000,
        .catchMultiplier = 150,
        .exitWarp = {
            .mapId = MAP_SAFARI_ZONE_GATE_SAFARI_ZONE_ENTRANCE_HNS,
            .warpId = WARP_ID_NONE,
            .x = 9,
            .y = 3
        }
    },
};
