#include "dolphin/mtx.h"
#include "game/FacilityFlags.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "wlp0/states/MiniObjectFacility.h"
#include "game/Camera.h"
#include "game/DisplayObject.h"

#ifdef AWL_HOST
#include "game/Scene.h"
#include "game/SaveGame.h"
#endif
extern "C" {
#ifndef AWL_HOST
extern void* gSceneController;
#endif
FacilityBit GetRoomPieceFlag(PackedArray*, u32);
#ifdef AWL_HOST
s32 SetActorLocation(ItemGroup59*, s32, Vec*);
#else
s32 SetActorLocation(void*, s32, Vec*);
#endif

s32 TickMiniFacility(MiniObjectFacility* self, StateEvent* event) {
#ifdef AWL_HOST
    if (self->actor) {
        const bool enabled = self->actor->flags.Get(FacilityActor::Visible) != 0;
        SetActorLocation(self, enabled ? gSceneController->currentMode : 0, &self->position);
    }
    switch (self->message) {
#else
    FacilityActor* actor = Field<FacilityActor*>(self, 0xFC);
    if (actor != NULL) {
        u8 enabled = actor->flags.Get(FacilityActor::Visible) != 0;
        SetActorLocation(&Field<u8>(self, 0x30), !enabled ? 0 : Field<s32>(gSceneController, 0x68),
                    reinterpret_cast<Vec*>(self->data + 0x4C));
    }
    switch (Field<s32>(self, 0x104)) {
#endif
    case 0x12D:
    case 0x12E:
    case 0x12F:
        if (gClock->Chapter() != 0) {
#ifdef AWL_HOST
            SetActorLocation(self, 0, &self->position);
#else
            SetActorLocation(&Field<u8>(self, 0x30), 0, reinterpret_cast<Vec*>(self->data + 0x4C));
#endif
        }
        break;
    }
    return (self->*miniObjectFacilityTable[self->state].handlers[1])(event);
}

#ifndef AWL_HOST
extern void* gSaveGame;
#endif

static inline s32 IsVisible(MiniObjectFacility* self) {
#ifdef AWL_HOST
    switch (self->kind) {
    case 25:
        return gSaveGame->incubator.active;
    case 17:
    case 30:
        return !IsEmpty(self->display);
#else
    switch (Field<s32>(self, 0xD0)) {
    case 25:
        return Field<u8>(gSaveGame, 0x124C0);
    case 17:
    case 30:
        return IsEmpty(Field<GplInstance*>(self, 0xD8)) ? 0 : 1;
#endif
    default:
        return 0;
    }
}

s32 DrawMiniFacility(MiniObjectFacility* self, StateEvent* event) {
    if ((u8)IsVisible(self)) {
#ifdef AWL_HOST
        self->display->Draw(gCamera->View(), 0);
#else
        Field<GplInstance*>(self, 0xD8)->Draw(gCamera->View(), 0);
#endif
    }
    return (self->*miniObjectFacilityTable[self->state].handlers[3])(event);
}

s32 ResetFacilityState(MiniObjectFacility* self) {
#ifdef AWL_HOST
    if (self->actor) {
        SetRoomObjectAnimationRate(self->actor, lbl_1_rodata_1E80, 1);
        self->actor->flags[FacilityActor::AdvanceAnimation].Set();
    }
    self->state = facilityInteractionConfigs[self->kind].initialState;
#else
    FacilityActor*& actor = Field<FacilityActor*>(self, 0xFC);
    if (actor != NULL) {
        SetRoomObjectAnimationRate(actor, lbl_1_rodata_1E80, 1);
        GetRoomPieceFlag(&actor->flags, FacilityActor::AdvanceAnimation).Set();
    }
    self->state = facilityInteractionConfigs[Field<s32>(self, 0xD0)].initialState;
#endif
    return (self->*miniObjectFacilityTable[self->state].enter)();
}
}
