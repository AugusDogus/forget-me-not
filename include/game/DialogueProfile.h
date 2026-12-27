#ifndef GAME_DIALOGUE_PROFILE_H
#define GAME_DIALOGUE_PROFILE_H

#include "dolphin/types.h"

struct ItemInfo;
#ifdef AWL_HOST
struct ResidentRecord;
typedef ResidentRecord ResidentSave;
#else
struct ResidentSave;
#endif

namespace ResidentLocationData {
struct Traits;
}

namespace ResidentProfiles {
struct Preferences;
}

const s32 kChildActor = 1;

struct DialogueProfile {
    explicit DialogueProfile(s32 actor);
    virtual ~DialogueProfile();
    // The child reads these scores from the save instead of the resident traits table.
    u32 Chance() const;      // Second trait
    u32 OtherChance() const; // First trait

    s32 actor;
    const ResidentLocationData::Traits* traits;
};

struct GiftPreferences {
    explicit GiftPreferences(s32 actor);
    virtual ~GiftPreferences();
    bool HasTrait(s32 trait) const;
    bool FirstList(s32 item) const;
    bool SecondList(s32 item) const;
    bool ThirdList(s32 item) const;
    bool FourthList(s32 item) const;

    const ResidentProfiles::Preferences* record;
};

struct DialogueItem {
    explicit DialogueItem(s32 item);
    DialogueItem& operator=(s32 item);
    u32 Price() const;
    bool HasFlag(s32 flag) const;
    s32 Category() const;
    u8 Trait0() const;
    u8 Trait1() const;
    u8 Trait2() const;

    const ItemInfo* data;
};

extern "C" {
u32 ResidentProfileValue(const ResidentSave* resident, s32 index);
u32 GreetingChance(const DialogueProfile& profile); // Third trait

bool UseHighChildGreetingResponse();
bool UseLowChildGreetingResponse();
bool UseModerateChildGreetingResponse();
s32 SelectChildMessage(s32 group, s32* message, s32* reply);
extern u8 childDialogueBlocked;
}

#endif
