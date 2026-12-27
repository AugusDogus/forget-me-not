#include "game/Field.h"

#ifdef AWL_HOST
#include "game/ResidentSequence.h"

extern "C" {
extern s32 lbl_80346DB8;
extern s32 lbl_80346DBC;
void UpdateResidentActionEffects(void*, s32, s32);
bool HandleResidentSequenceExitOverride(ResidentAction*, u32);
}

static inline void AdvanceCounter(u32& value, u32 maximum, s32 amount) {
    if (amount < 0) {
        const u32 delta = 0U - static_cast<u32>(amount);
        value = delta > value ? 0 : value - delta;
    } else {
        const u32 delta = static_cast<u32>(amount);
        value = delta > maximum - value ? maximum : value + delta;
    }
}

extern "C" bool UpdateResidentSequenceMotionTimers(ResidentSequenceMotion* self, u32 flags) {
    if (HandleResidentSequenceExitOverride(self, flags)) return true;
    UpdateResidentActionEffects(self->resident, flags, -1);
    AdvanceCounter(self->elapsed, self->duration, lbl_80346DB8);
    AdvanceCounter(self->timer, self->interval, lbl_80346DBC);
    return false;
}
#else
struct ActionData {
    s32 kind;
    s32 values[3];
};

struct ActionEntry {
    u8 flag;
    ActionData data;
};

union ActionEntryData {
    ActionEntry entry;
    u32 words[5];
};

struct ActionArgs {
    s32 type;
    ActionEntry entry;

    explicit ActionArgs(const ActionEntryData& data) : type(9) {
        ActionEntryData local = data;
        entry = local.entry;
    }
};

extern "C" {
void* ReplaceResidentAction(s32, void*, void*, void*);
extern const ActionEntryData emptyResidentActionEvent;
extern const ActionData defaultResidentActionData;
extern s32 lbl_80346DB8;
extern s32 lbl_80346DBC;
void UpdateResidentActionEffects(void*, s32, s32);
}

struct ActionCounter {
    u32 value;
    u32 maximum;
    u32 minimum;

    void Add(s32 amount) {
        if (amount < 0) {
            if (minimum - amount <= value) {
                value += amount;
            } else {
                value = minimum;
            }
        } else {
            if (amount <= maximum - value) {
                value += amount;
            } else {
                value = maximum;
            }
        }
    }
};

static inline bool ChangeAction(void* self, u32 flags) {
    ActionEntryData value = emptyResidentActionEvent;
    value.entry.flag = 0;
    value.entry.data = defaultResidentActionData;
    ActionArgs args(value);
    if (flags & 0x800) {
        u8* resident = Field<u8*>(self, 8);
        ReplaceResidentAction(16, resident + 0x2B8, resident, &args);
        return true;
    }
    return false;
}

extern "C" s32 UpdateResidentSequenceMotionTimers(void* self, u32 flags) {
    if (!ChangeAction(self, flags)) {
        UpdateResidentActionEffects(Field<void*>(self, 8), flags, -1);
        Field<ActionCounter>(self, 0xC).Add(lbl_80346DB8);
        Field<ActionCounter>(self, 0x18).Add(lbl_80346DBC);
        return 0;
    }
    return 1;
}
#endif
