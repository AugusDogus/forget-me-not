#include "game/Field.h"
#include "game/ScreenEffect.h"
#include "game/State.h"
#include "wlp0/states/MiniObjectFacility.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/FacilityFlags.h"
#include "game/Scene.h"
#endif

extern "C" {
#ifdef AWL_HOST
void AwlReleaseTelevisionTasks(void*);
#endif
#ifdef AWL_HOST
extern void* gDialogTask;
#else
void SendFacilityEvent(void*, s32, s32);
s32 RequestSceneChange(s32, s32, s32);
extern s32 facilityInteractionConfigs;
extern void* gDialogTask;
extern s32 gSceneController;
#endif

s32 EndMiniFacilityUpdate(MiniObjectFacility* self, StateEvent* event) {
    return (self->*miniObjectFacilityTable[self->state].handlers[2])(event);
}

s32 HandleMiniFacilityEvent(MiniObjectFacility* self, StateEvent* event) {
    return (self->*miniObjectFacilityTable[self->state].handlers[4])(event);
}

s32 AdvanceMiniFacilityDialogue(MiniObjectFacility* self) {
    if (FacilityDialogueBusy(gDialogTask)) {
        return 0;
    }
    ++self->state;
    (self->*miniObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 DispatchMiniFacilityAfterAnimation(MiniObjectFacility* self) {
#ifdef AWL_HOST
    if (self->actor && self->actor->finished) {
        const FacilityConfig& config = facilityInteractionConfigs[self->kind];
        switch (config.kind) {
#else
    s32 value;
    u8 value2;
    void* value3;
    void* value4;

    value3 = Field<void*>(self, 0xFC);
    if (value3 == NULL) {
        value2 = 0;
    } else {
        value2 = Field<u8>(value3, 0xA4);
    }
    if (value2 != 0) {
        value4 = reinterpret_cast<u8*>(&facilityInteractionConfigs) + (FACILITY_KIND(self) * 0xC);
        value = Field<s32>(value4, 0);
        switch (value) {
#endif
        case 1:
            self->state = 6;
            (self->*miniObjectFacilityTable[self->state].enter)();
            break;
        case 2:
#ifdef AWL_HOST
            gSceneController->Request(config.parameter, false);
#else
            RequestSceneChange(gSceneController, Field<s32>(value4, 8), 0);
#endif
            break;
        case 3:
            self->state = 0x12;
            (self->*miniObjectFacilityTable[self->state].enter)();
            break;
        case 0:
            self->state = 1;
            (self->*miniObjectFacilityTable[self->state].enter)();
            break;
        }
    }
    return 0;
}

s32 AdvanceMiniSleepDialogue(MiniObjectFacility* self) {
    if (FacilityDialogueBusy(gDialogTask)) {
        return 0;
    }
    ++self->state;
    (self->*miniObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 AwaitMiniTelevisionEntryFade(MiniObjectFacility* self) {
    if (!gScreenEffects->fade.IsFading()) {
        ++self->state;
        (self->*miniObjectFacilityTable[self->state].enter)();
    }
    return 0;
}

s32 ReleaseMiniTelevisionTasks(MiniObjectFacility* self) {
#ifndef AWL_HOST
    void* value;
    void* value2;
#endif

    if (!gScreenEffects->fade.IsFading()) {
#ifdef AWL_HOST
        AwlReleaseTelevisionTasks(self);
#else
        value = Field<void*>(self, 0xD8);
        delete reinterpret_cast<Polymorphic<0x10>*>(value);
        Field<void*>(self, 0xD8) = NULL;
        value2 = Field<void*>(self, 0xDC);
        delete reinterpret_cast<Polymorphic<0x10>*>(value2);
        Field<void*>(self, 0xDC) = NULL;
#endif
        GXColor to = {0, 0, 0, 0};
        gScreenEffects->fade.Start(to, 0.25f, false, false);
        ++self->state;
        (self->*miniObjectFacilityTable[self->state].enter)();
    }
    return 0;
}

s32 FinishMiniChildScheduleMessage(MiniObjectFacility* self) {
    if (FacilityDialogueBusy(gDialogTask)) {
        return 0;
    }
    self->state = 0x12;
    (self->*miniObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 HandleMiniScheduleEventReply(MiniObjectFacility* self) {
    s32 value;

    if (FacilityDialogueBusy(gDialogTask)) {
        return 0;
    }
    value = FacilityAnswer(gDialogTask);
    switch (value) {
    case 0:
        ++self->state;
        (self->*miniObjectFacilityTable[self->state].enter)();
        break;
    default:
    case 1:
        self->state = 0x12;
        (self->*miniObjectFacilityTable[self->state].enter)();
        break;
    }
    return 0;
}

s32 FinishMiniScheduleEventMessage(MiniObjectFacility* self) {
    if (FacilityDialogueBusy(gDialogTask)) {
        return 0;
    }
    self->state = 0x12;
    (self->*miniObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 ResetMiniItemBoxState(MiniObjectFacility* self) {
    self->state = 0x18;
    (self->*miniObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 WaitForMiniItemBoxDialogue(MiniObjectFacility* self) {
    if (FacilityDialogueBusy(gDialogTask)) {
        return 0;
    }
    ++self->state;
    (self->*miniObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 RequestMiniRecordReturn(MiniObjectFacility* self) {
    SendFacilityEvent(self, 1, 3);
    ++self->state;
    (self->*miniObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 WaitForMiniIncubationMessage(MiniObjectFacility* self) {
    if (FacilityDialogueBusy(gDialogTask)) {
        return 0;
    }
    ++self->state;
    (self->*miniObjectFacilityTable[self->state].enter)();
    return 0;
}
}
