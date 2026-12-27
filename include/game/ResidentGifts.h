#ifndef GAME_RESIDENT_GIFTS_H
#define GAME_RESIDENT_GIFTS_H

#include "dolphin/types.h"

namespace ResidentProfiles {

enum { ExactItem = 0x8000, EntriesPerList = 10 };

struct Preferences {
    // A set bit accepts a gift whose corresponding trait is highest, including ties.
    u32 traitMask;
    // The four lists select dialogue groups 15, 17, 16 and 18 respectively.
    u16 lists[4][EntriesPerList];
};

struct PreferenceList {
    u32 count;
    const Preferences* records;
};

struct PreferenceView {
#ifdef AWL_HOST
    virtual ~PreferenceView() {}
#else
    virtual ~PreferenceView();
#endif
    const Preferences* record;
};

} // namespace ResidentProfiles

extern const s32 childGiftRows[6][3];
extern ResidentProfiles::PreferenceList residentGiftPreferences[34];

#endif
