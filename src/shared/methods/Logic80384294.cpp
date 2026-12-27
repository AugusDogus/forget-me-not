#include "dolphin/mtx.h"
#include "game/FacilityFlags.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "wlp0/states/MiniObjectFacility.h"
#include "game/Camera.h"
#include "game/DisplayObject.h"

extern "C" {
extern void* gSceneController;
FacilityBit GetRoomPieceFlag(PackedArray*, u32);
s32 SetActorLocation(void*, s32, Vec*);

s32 TickMiniFacility(MiniObjectFacility* self, StateEvent* event) {
    FacilityActor* actor = Field<FacilityActor*>(self, 0xFC);
    if (actor != NULL) {
        u8 enabled = actor->flags.Get(FacilityActor::Visible) != 0;
        SetActorLocation(&Field<u8>(self, 0x30), !enabled ? 0 : Field<s32>(gSceneController, 0x68),
                    reinterpret_cast<Vec*>(self->data + 0x4C));
    }
    switch (Field<s32>(self, 0x104)) {
    case 0x12D:
    case 0x12E:
    case 0x12F:
        if (gClock->Chapter() != 0) {
            SetActorLocation(&Field<u8>(self, 0x30), 0, reinterpret_cast<Vec*>(self->data + 0x4C));
        }
        break;
    }
    return (self->*miniObjectFacilityTable[self->state].handlers[1])(event);
}

extern void* gSaveGame;

static inline s32 IsVisible(MiniObjectFacility* self) {
    switch (Field<s32>(self, 0xD0)) {
    case 25:
        return Field<u8>(gSaveGame, 0x124C0);
    case 17:
    case 30:
        return IsEmpty(Field<GplInstance*>(self, 0xD8)) ? 0 : 1;
    default:
        return 0;
    }
}

s32 DrawMiniFacility(MiniObjectFacility* self, StateEvent* event) {
    if ((u8)IsVisible(self)) {
        Field<GplInstance*>(self, 0xD8)->Draw(gCamera->View(), 0);
    }
    return (self->*miniObjectFacilityTable[self->state].handlers[3])(event);
}

s32 ResetFacilityState(MiniObjectFacility* self) {
    FacilityActor*& actor = Field<FacilityActor*>(self, 0xFC);
    if (actor != NULL) {
        SetRoomObjectAnimationRate(actor, lbl_1_rodata_1E80, 1);
        GetRoomPieceFlag(&actor->flags, FacilityActor::AdvanceAnimation).Set();
    }
    self->state = facilityInteractionConfigs[Field<s32>(self, 0xD0)].initialState;
    return (self->*miniObjectFacilityTable[self->state].enter)();
}
}
