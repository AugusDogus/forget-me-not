#include "dolphin/types.h"
#include "game/Field.h"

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

extern "C" {
extern const ActionEntryData emptyResidentActionEvent;

ActionEntryData* MakeResidentActionEntry(ActionEntryData* out, u8 flag, const ActionData& data) {
    ActionEntryData value = emptyResidentActionEvent;
    value.entry.flag = flag;
    value.entry.data = data;
    *out = value;
    return out;
}
}

#ifndef AWL_HOST
struct ActionArgs {
    s32 type;
    u8 payload[0x14];
};

extern "C" {
void ApplyResidentMotionMode(void*, const ActionData*, s32);
ActionData CopyResidentMotionMode(const ActionData*);
void ConstructResidentMotionModeCopy(ActionData*, const ActionData&);
void* ReplaceResidentAction(s32, void*, void*, void*);

s32 FinishResidentActionOverride(void* self, u32 flags) {
    if (!(flags & 0x800)) {
        ActionData data;
        ConstructResidentMotionModeCopy(&data, CopyResidentMotionMode(&Field<ActionData>(self, 0x10)));
        if (data.kind) {
            ApplyResidentMotionMode(Field<void*>(self, 8), &data, 0);
        }
        ActionArgs args;
        args.type = 0;
        u8* resident = Field<u8*>(self, 8);
        ReplaceResidentAction(0, resident + 0x2B8, resident, &args);
    }
    return 1;
}
}
#endif
