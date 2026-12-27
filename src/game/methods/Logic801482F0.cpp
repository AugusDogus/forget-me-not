#include "game/FrameEvents.h"
#include "game/Field.h"
#include "game/ResidentGifts.h"
#include "game/Item.h"
#include "game/Random.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#include "game/ResidentTargetActions.h"
#endif

namespace ResidentProfiles {
struct Traits {
    u8 values[8];
};

struct ActorEntry {
    s32 actor;

    // Most actors use the slot directly as their profile index.
    union {
        s32 slot;
        u32 profile;
    };
};

struct Profile {
    virtual ~Profile();
    s32 actor;
    const Traits* traits;
    explicit Profile(s32 actor);
};

struct Item {
    const ItemInfo* info;

    Item(s32 item) : info(itemTable) {
        info = &itemTable[item];
    }
};

#ifdef AWL_HOST
typedef ResidentTargetActions::Group Distribution;
#else
struct Distribution {
    u16 value;
    u16 count;
    const u8* weights;
};
#endif

struct RandomEntry {
    virtual ~RandomEntry();
    const Distribution* distribution;
};

struct IdList {
    virtual ~IdList();
    const u8* const* data;

    bool Valid(s32 index) const {
        return data != NULL && index >= 0;
    }
};
} // namespace ResidentProfiles

using namespace ResidentProfiles;

extern "C" {
extern const Traits lbl_802951C8[];
extern const ActorEntry lbl_802551D8[33];
#ifndef AWL_HOST
extern void* gSaveGame;
#endif
extern u32 lbl_803484D0;
extern u32 lbl_803484D4;
bool HasDialogueItemFlag(const ItemInfo**, s32);
s32 GetResidentTraitIndex(s32);
}

#ifdef AWL_HOST
ResidentProfiles::Profile::~Profile() {}
#endif

ResidentProfiles::Profile::Profile(s32 id) : actor(id), traits(&lbl_802951C8[GetResidentTraitIndex(id)]) {}

extern "C" {
s32 GetResidentTraitIndex(s32 actor) {
    for (int i = 0; i < 33; ++i) {
        if (actor == lbl_802551D8[i].actor) {
            s32 chapter = gClock->Chapter();
#ifdef AWL_HOST
            s32 spouse = gSaveGame->spouse;
#else
            s32 spouse = Field<s32>(gSaveGame, 0x27E54);
#endif
            switch (lbl_802551D8[i].slot) {
            case 1:
                switch (chapter) {
                case 1:
                    if (spouse != 2) {
                        s32 index = 42;
                        if (spouse != 3)
                            index = 43;
                        return index;
                    }
                    return 1;
                case 2:
                    return 44;
                case 3:
                    return 45;
                default:
                    return 46;
                }
            case 2:
                return spouse == actor ? 39 : 2;
            case 3:
                return spouse == actor ? 40 : 3;
            case 4:
                return spouse == actor ? 41 : 4;
            case 9:
                return chapter >= 2 ? 34 : 9;
            case 13:
                switch (chapter) {
                case 0:
                    return 13;
                case 1:
                    return 35;
                case 2:
                    return 36;
                default:
                    return 37;
                }
            case 16:
                return chapter >= 3 ? 16 : 38;
            default:
                return lbl_802551D8[i].profile;
            }
        }
    }
    return 0;
}

bool MatchesGiftPreferenceList(const PreferenceView*, const u16* entries, s32 item) {
    if (item) {
        for (u32 i = 0; i < EntriesPerList; ++i) {
            s32 token = entries[i];
            if (token & ExactItem) {
                if (item == (token ^ ExactItem))
                    return true;
            } else {
                Item entry(item);
                if (HasDialogueItemFlag(&entry.info, token))
                    return true;
            }
        }
    }
    return false;
}

static inline u32 Roll() {
    u32 low = lbl_803484D0;
    return low + NextRandom() % (lbl_803484D4 - low + 1);
}

#ifdef AWL_HOST
s32 SelectResidentTargetWeight(const ResidentTargetActions::Group* group) {
    const u32 roll = Roll();
    u32 sum = 0;
    for (u32 i = 0; i < group->count; ++i) {
        sum += group->weights[i];
        if (sum >= roll) return i;
    }
    return -1;
}
#endif

s32 SelectWeightedTargetActionIndex(const RandomEntry* entry) {
#ifdef AWL_HOST
    return entry->distribution ? SelectResidentTargetWeight(entry->distribution) : -1;
#else
    if (entry->distribution != NULL) {
        u32 count = entry->distribution->count;
        u32 roll = Roll();
        u32 sum = 0;
        for (u32 i = 0; i < count; ++i) {
            sum += entry->distribution->weights[i];
            if (sum >= roll)
                return i;
        }
        return -1;
    }
    return -1;
#endif
}

s32 GetTargetActionId(const IdList* list, s32 index) {
    if (list->Valid(index))
        return (*list->data)[index];
    return -1;
}
}
