#include "game/Field.h"
#include "game/PackedArray.h"
#include "wlp0/states/MiniObjectFacility.h"
#include "game/Task.h"

struct FacilityBit : PackedValue {
    virtual ~FacilityBit() {}

    void Set() {
        value = 1;
    }
};

extern "C" {
FacilityBit GetRoomPieceFlag(PackedArray*, u32);
#ifdef AWL_HOST
void SetRoomObjectAnimationRate(RoomPiece*, f32, u8);
#else
void SetRoomObjectAnimationRate(void*, u8, f32);
#endif

void SetFacilityAnimationRate(MiniObjectFacility* self, f32 rate) {
#ifdef AWL_HOST
    if (self->actor) {
        SetRoomObjectAnimationRate(self->actor, rate, 1);
        self->actor->flags[RoomPiece::AdvanceAnimation].Set();
    }
#else
    u8* actor = Field<u8*>(self, 0xFC);
    if (actor != NULL) {
        SetRoomObjectAnimationRate(actor, 1, rate);
        GetRoomPieceFlag(&Field<PackedArray>(Field<u8*>(self, 0xFC), 0xD8), 5).Set();
    }
#endif
}

s32 BeginMiniFacilityUpdate(MiniObjectFacility* self, StateEvent* event) {
#ifdef AWL_HOST
    switch (self->kind) {
#else
    switch (Field<s32>(self, 0xD0)) {
#endif
    case 17:
    case 25:
    case 30: {
#ifdef AWL_HOST
        gTasks->DrawQueue::Register(self, 0x2001);
#else
        DrawTask* link = reinterpret_cast<DrawTask*>(self);
        if (self != NULL) {
            link = &Field<DrawTask>(self, 0x9C);
        }
        gTasks->DrawQueue::Register(link, 0x2001);
#endif
        break;
    }
    }
    return (self->*miniObjectFacilityTable[self->state].handlers[0])(event);
}
}
