#include "game/Field.h"
#include "game/ResidentAction.h"

extern "C" void* gRuntimeState;

struct Class_802A9560 : ResidentAction {
    virtual ~Class_802A9560();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    s32 Event(void* event);
    void Query(void* result);
};

Class_802A9560::~Class_802A9560() {
    Field<u8>(gRuntimeState, 0x577) = 0;
}

struct ActionArgs {
    s32 type;
    u8 payload[0x14];
};

extern "C" {
bool IsResidentMotionFinishedOrHeld(void*);
void* ReplaceResidentAction(s32, void*, void*, void*);

s32 TryFinishInteractiveChildPickup(void* self) {
    if (Field<u8>(self, 0xC) && IsResidentMotionFinishedOrHeld(Field<void*>(self, 8))) {
        ActionArgs args;
        args.type = 0;
        u8* resident = Field<u8*>(self, 8);
        ReplaceResidentAction(0x16, resident + 0x1B8, resident, &args);
        return 1;
    }
    return 0;
}

s32 TryFinishHeldChildReaction(void* self) {
    if (Field<s32>(self, 0x10) == 4) {
        ActionArgs args;
        args.type = 0;
        u8* resident = Field<u8*>(self, 8);
        ReplaceResidentAction(0, resident + 0x2D8, resident, &args);
        return 1;
    }
    return 0;
}

s32 TryFinishChildPickup(void* self) {
    if (Field<u8>(self, 0xC) && IsResidentMotionFinishedOrHeld(Field<void*>(self, 8))) {
        ActionArgs args;
        args.type = 0;
        u8* resident = Field<u8*>(self, 8);
        ReplaceResidentAction(0x1B, resident + 0x1B8, resident, &args);
        return 1;
    }
    return 0;
}
}
