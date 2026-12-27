#ifndef GUARD_CREDITS_H
#define GUARD_CREDITS_H

// A line of the credits
struct CreditsEntry
{
    u8 unk; // Never read
    bool8 isTitle;
    const u8 *text;
};

#define ENTRIES_PER_PAGE 5

#define JOHTO_CREDITS_PAGES 56

extern bool8 gHasHallOfFameRecords;
extern const struct CreditsEntry *const gJohtoCreditsPages[JOHTO_CREDITS_PAGES][ENTRIES_PER_PAGE];

void CB2_StartCreditsSequence(void);

#endif // GUARD_CREDITS_H
