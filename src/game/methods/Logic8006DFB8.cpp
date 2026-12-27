#include "game/Field.h"

#ifdef AWL_HOST
#include "game/ResidentChild.h"
extern "C" {
bool IsResidentMotionFinishedOrHeld(Resident*);
void ApplyResidentMotionMode(Resident*, const ResidentPlaybackMode&, s32);
void* ReplaceResidentAction(s32, void*, void*, void*);

s32 TryRestoreChildMotionAfterWait(ChildWaitExit* self) {
    Resident* child = self->resident;
    if (!IsResidentMotionFinishedOrHeld(child)) return 0;
    ApplyResidentMotionMode(child, self->entry.previous, 0);
    ChildWaitArgs empty = {};
    ReplaceResidentAction(0, child->secondaryStorage, child, &empty);
    return 1;
}
}
#else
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
#endif
