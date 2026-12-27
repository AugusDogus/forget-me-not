#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/RoomActors.h"
#include "dolphin/mtx.h"

#ifdef AWL_HOST
#include "game/ResidentRoomChange.h"
extern "C" bool TryFinishResidentRoomEntry(ResidentRoomEntry* self, u32 flags) {
    return self->TryFinish(flags);
}
#else
struct RoomAction {
    u8 flags;
    s32 id;
    s32 target;
    s32 location;
};

union RoomActionData {
    RoomAction action;
    u32 words[4];
};

struct ActionArgs {
    s32 type;
    RoomAction room;
    s32 unused;

    explicit ActionArgs(const RoomActionData& data) : type(2) {
        RoomActionData local = data;
        room = local.action;
    }
};

extern "C" {
void* ReplaceResidentAction(s32, void*, void*, void*);
void SetResidentPosition(Resident*, const Vec*, s32);

s32 TryFinishResidentRoomEntry(void* self, u32 flags) {
    s32& state = Field<s32>(self, 0x1C);
    if ((flags & 0x2100) && state != 0) {
        state = 4;
    }
    if (state == 4) {
        if (Field<Resident*>(self, 8)->id == 9) {
            gClock->Chapter();
        }
        SetResidentPosition(Field<Resident*>(self, 8), &Field<Vec>(self, 0xB0), 1);
        ActionArgs args(Field<RoomActionData>(self, 0xC));
        u8* resident = Field<u8*>(self, 8);
        ReplaceResidentAction(2, resident + 0x1B8, resident, &args);
        return 1;
    }
    return 0;
}
}
#endif
