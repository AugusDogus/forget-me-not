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
void SetRoomObjectAnimationRate(void*, u8, f32);

void SetFacilityAnimationRate(MiniObjectFacility* self, f32 rate) {
    u8* actor = Field<u8*>(self, 0xFC);
    if (actor != NULL) {
        SetRoomObjectAnimationRate(actor, 1, rate);
        GetRoomPieceFlag(&Field<PackedArray>(Field<u8*>(self, 0xFC), 0xD8), 5).Set();
    }
}

s32 BeginMiniFacilityUpdate(MiniObjectFacility* self, StateEvent* event) {
    switch (Field<s32>(self, 0xD0)) {
    case 17:
    case 25:
    case 30: {
        DrawTask* link = reinterpret_cast<DrawTask*>(self);
        if (self != NULL) {
            link = &Field<DrawTask>(self, 0x9C);
        }
        gTasks->DrawQueue::Register(link, 0x2001);
        break;
    }
    }
    return (self->*miniObjectFacilityTable[self->state].handlers[0])(event);
}
}
