#ifndef GUARD_CONFIG_QUICKSTART_H
#define GUARD_CONFIG_QUICKSTART_H

#define GENDER_MALE              0
#define GENDER_FEMALE            1
#define GENDER_RANDOM            2

// Quickstart Settings
// If TRUE press SELECT to start a new game from the titlescreen (off by default on Release Builds)
#if RELEASE
#define ADMG_DEFAULT_ENABLE_QUICKSTART FALSE
#else
#define ADMG_DEFAULT_ENABLE_QUICKSTART TRUE
#endif
#define ENABLE_QUICKSTART ADMG_CONFIG_EXTRA(ENABLE_QUICKSTART)
#define ADMG_DEFAULT_QUICKSTART_HUD               TRUE  // Displays a small hud element on the titlescreen when Quickstart is enabled
#define QUICKSTART_HUD ADMG_CONFIG_EXTRA(QUICKSTART_HUD)
#define ADMG_DEFAULT_QUICKSTART_GENDER            GENDER_RANDOM
#define QUICKSTART_GENDER ADMG_CONFIG_EXTRA(QUICKSTART_GENDER)

#define ADMG_DEFAULT_QUICKSTART_HUD_X             (DISPLAY_WIDTH - 32) // Quickstart HUD X Position
#define QUICKSTART_HUD_X ADMG_CONFIG_EXTRA(QUICKSTART_HUD_X)
#define ADMG_DEFAULT_QUICKSTART_HUD_Y             (16)                 // Quickstart HUD Y Position
#define QUICKSTART_HUD_Y ADMG_CONFIG_EXTRA(QUICKSTART_HUD_Y)

#endif // GUARD_CONFIG_QUICKSTART_H
