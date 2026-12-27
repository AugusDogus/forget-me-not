#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Motion.h"
#include "game/Random.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

struct ActionState;
struct ActionContext;

struct ActionPair {
    s32 first;
    s32 second;
};

extern "C" {
extern const u8 childMotionVariant4[3];
extern const u8 childMotionVariant5[3];

s32 GetResidentMotionVariant(const ActionContext*);
ActionPair GetMotionOptionPair(const ActionContext*);
s32 ResolveResidentMotionBank(ActionState*, s32, s32);
s32 GetResidentMotionIndex(ActionState*, s32, u8);
s32 FindResidentMotionBankSlot(s32, s32);
s32 GetResidentMotionOverrideGroup(ActionState*, s32);
s32 GetResidentMotionOverrideRow(ActionState*, s32);
s32 GetResidentMotionOverrideColumn(ActionState*, s32);

const MotionStep* SelectResidentActionMotion(ActionState* self, s32 actor, s32 action, u8 alternate,
                              const ActionContext* context) {
    s32 state = ResolveResidentMotionBank(self, actor, GetResidentMotionVariant(context));
    s32 motion = GetResidentMotionIndex(self, action, alternate);
    s32 slot = FindResidentMotionBankSlot(actor, state);
    s32 variant = GetMotionOptionPair(context).second;

    s32 group = GetResidentMotionOverrideGroup(self, state);
    s32 row = GetResidentMotionOverrideRow(self, motion);
    s32 column = GetResidentMotionOverrideColumn(self, GetMotionOptionPair(context).first);
    s32 entry = residentActionIndices[state - 1][motion];
    if (group != 5 && row != 5 && column != 4) {
        entry = residentMotionOverrides[group][row][column];
    }
    switch (actor) {
    case 1:
        switch (variant) {
        case 4:
            if (motion == 1) {
                entry = childMotionVariant4[slot];
            }
            break;
        case 5:
            if (motion == 1) {
                entry = childMotionVariant5[slot];
            }
            break;
        }
        break;
    case 14:
        switch (variant) {
        case 1:
            if (motion == 1) {
                entry = 7;
            }
            break;
        case 6:
            entry = motion == 2 ? 11 : 10;
            break;
        }
        break;
    case 11:
        if (variant == 2 && (motion == 2 || motion == 0)) {
            entry = 8;
        }
        break;
    case 17:
        if (variant == 6) {
            entry = motion == 2 ? 23 : 21;
        }
        break;
    case 22:
        if (variant == 7) {
            entry = motion == 2 ? 24 : 23;
        }
        break;
    case 23:
        if (variant == 7) {
            entry = motion == 2 ? 23 : 22;
        }
        break;
    }
    return motionBankFiles[state].entries[entry];
}
}

struct ActionState;

extern "C" {
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif

s32 GetResidentMotionIndex(ActionState*, s32 action, u8 alternate) {
    s32 index = 0;
    switch (action) {
    case 0:
        index = 0;
        if (alternate) {
            index = 6;
        }
        break;
    case 1:
        index = 1;
        break;
    case 2:
        break;
    case 3:
        index = 3;
        break;
    case 4:
        index = 4;
        break;
    case 5:
        index = 2;
        break;
    case 6:
        index = 5;
        break;
    }
    return index;
}

bool UsesResidentMotionTable(s32 actor) {
    return actor == 1 || actor == 2 || actor == 3 || actor == 4 || actor == 5 || actor == 6 ||
           actor == 7 || actor == 8 || actor == 9 || actor == 10 || actor == 11 || actor == 12 ||
           actor == 13 || actor == 14 || actor == 15 || actor == 16 || actor == 17 || actor == 18 ||
           actor == 19 || actor == 20 || actor == 21 || actor == 22 || actor == 23 || actor == 24 ||
           actor == 25 || actor == 26 || actor == 27 || actor == 28 || actor == 29 || actor == 30 ||
           actor == 31 || actor == 32 || actor == 33 || actor == 34 || actor == 35 || actor == 36;
}

s32 FindResidentMotionBankSlot(s32 actor, s32 state) {
    if (actor < 1 || actor > 36) {
        actor = 0;
    }
    for (s32 i = 0; i < 6; ++i) {
        if (state == residentMotionSlots.banks[actor][i]) {
            return i;
        }
    }
    return -1;
}

s32 GetResidentVariantForMotionBank(ActionState*, s32 actor) {
#ifdef AWL_HOST
    s32 partner = gSaveGame->spouse;
#else
    s32 partner = Field<s32>(gSaveGame, 0x27E54);
#endif
    u32 chapter = gClock->Chapter();
    switch (actor) {
    case 4:
        if (partner != 2) {
            s32 index = 14;
            if (partner != 3) {
                index = 15;
            }
            return index;
        }
        return 13;
    case 5:
        if (partner != 2) {
            s32 index = 17;
            if (partner != 3) {
                index = 18;
            }
            return index;
        }
        return 16;
    case 6:
        if (partner != 2) {
            s32 index = 20;
            if (partner != 3) {
                index = 21;
            }
            return index;
        }
        return 19;
    case 9:
        return 6;
    case 12:
        return 7;
    case 28:
        return 8;
    case 29:
        return 9;
    case 34:
        return 10;
    case 38: {
        s32 index = 2;
        if (chapter > 2) {
            index = 3;
        }
        return index;
    }
    case 41:
        return 11;
    case 43:
        return chapter <= 2 ? 0 : 1;
    case 49: {
        s32 index = 4;
        if (chapter > 2) {
            index = 5;
        }
        return index;
    }
    case 50:
        return 12;
    default:
        return -1;
    }
}

s32 GetResidentMotionOverrideColumn(ActionState*, s32 state) {
    switch (state) {
    case 1:
    case 3:
        return 0;
    case 2:
    case 7:
    case 8:
        return 2;
    case 4:
    case 5:
    case 6:
        return 1;
    default:
        return 4;
    }
}
}

inline bool HeldItemSet::Matches(s32 variant) const {
    for (s32 i = 0; i < 5; ++i) {
        if (variant == variants[i]) {
            return true;
        }
    }
    return false;
}

inline bool HeldItemSet::Contains(s32 previous) const {
    if (previous) {
        for (s32 i = 0; i < count; ++i) {
            if (previous == items[i]) {
                return true;
            }
        }
    }
    return false;
}

extern "C" {
extern s32 lbl_80346A28;
bool CheckResidentActivityCondition(s32, s32, s32, s32);

static inline s32 StateSlot(s32 actor, s32 state) {
    if (actor < 1 || actor > 36) {
        actor = 0;
    }
    for (s32 i = 0; i < 6; ++i) {
        if (state == residentMotionSlots.banks[actor][i]) {
            return i;
        }
    }
    return -1;
}

static inline s32 Roll(s32 minimum, s32 maximum) {
    return minimum + NextRandom() % (maximum - minimum + 1);
}

s32 SelectResidentHeldItem(s32 actor, s32 variant, s32 previous) {
    switch (actor) {
    case 1: {
        s32 state = motionActionTables.chapters[actor][gClock->Chapter()];
        s32 slot = StateSlot(actor, state);
        if (slot < 3) {
            const HeldItemGroup& group = childHeldItemGroups[slot];
            for (u32 i = 0; i < group.count; ++i) {
                const HeldItemSet& set = group.sets[i];
                if (set.Matches(variant)) {
                    if (set.Contains(previous)) {
                        return previous;
                    }
                    s32 last;
                    s32 first = lbl_80346A28;
                    last = set.count - 1;
                    return set.items[Roll(first, last)];
                }
            }
        }
        break;
    }
    case 22:
    case 23:
        if (CheckResidentActivityCondition(11, actor, variant, -1)) {
            return 1134;
        }
        break;
    }
    return 0;
}
}
