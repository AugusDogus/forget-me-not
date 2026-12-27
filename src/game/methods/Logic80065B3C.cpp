#include "game/Field.h"

#ifndef AWL_HOST
struct ActionArgs {
    s32 type;
    u8 payload[0x14];
};

extern "C" {
void ApplyResidentMotionMode(void*, const void*, s32);
bool IsResidentMotionFinishedOrHeld(void*);
void* ReplaceResidentAction(s32, void*, void*, void*);

s32 RestoreResidentMotionAfterOverride(u8* self) {
    if (IsResidentMotionFinishedOrHeld(Field<void*>(self, 8))) {
        ApplyResidentMotionMode(Field<void*>(self, 8), self + 0xC, 0);
        ActionArgs args;
        args.type = 0;
        u8* resident = Field<u8*>(self, 8);
        ReplaceResidentAction(0, resident + 0x2B8, resident, &args);
    }
    return 1;
}
}
#endif
