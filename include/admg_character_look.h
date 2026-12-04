#ifndef GUARD_ADMG_CHARACTER_LOOK_H
#define GUARD_ADMG_CHARACTER_LOOK_H

// What the player chose for a character they put together from parts

enum CharacterChoice
{
    CHARACTER_GENDER,
    CHARACTER_SKIN,
    CHARACTER_EYES,
    CHARACTER_EYE_COLOR,
    CHARACTER_HAIR,             // the last value is bald
    CHARACTER_HAIR_COLOR,
    CHARACTER_HAT,              // 0 is none
    CHARACTER_HAT_COLOR,
    CHARACTER_CLOTHES,
    CHARACTER_TOP_COLOR,
    CHARACTER_PANTS_COLOR,
    CHARACTER_SHOES_COLOR,
    // Until the player picks these, they follow the other colors
    CHARACTER_HAIR_TIE_COLOR,
    CHARACTER_HAT_TRIM_COLOR,
    CHARACTER_TRIM_COLOR,
    CHARACTER_GLOVES_COLOR,
    CHARACTER_BAG_COLOR,
    CHARACTER_IS_ORIGINAL,      // Brendan or May, whatever the other choices are
    CHARACTER_CHOICE_COUNT,
};

struct CharacterLook
{
    u8 choices[CHARACTER_CHOICE_COUNT];
};

#endif // GUARD_ADMG_CHARACTER_LOOK_H
