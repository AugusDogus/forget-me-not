#include "game/Field.h"

struct ActionData {
    s32 kind;
    s32 values[3];
};

struct ActionArgs {
    s32 type;
    u8 data[20];

    ActionArgs() : type(0) {}
};

extern "C" {
bool IsResidentMotionFinishedOrHeld(void*);
void ApplyResidentMotionMode(void*, const ActionData&, s32);
ActionData CopyResidentMotionMode(const ActionData*);
void* ReplaceResidentAction(s32, void*, void*, void*);

s32 TryRestoreChildMotionAfterWait(void* self) {
    if (IsResidentMotionFinishedOrHeld(Field<void*>(self, 8))) {
        ApplyResidentMotionMode(Field<void*>(self, 8), CopyResidentMotionMode(&Field<ActionData>(self, 0x10)), 0);
        ActionArgs args;
        u8* resident = Field<u8*>(self, 8);
        ReplaceResidentAction(0, resident + 0x2D8, resident, &args);
        return 1;
    }
    return 0;
}
}
