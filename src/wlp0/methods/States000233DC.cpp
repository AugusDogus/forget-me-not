#include "game/Field.h"
#include "game/ScreenEffect.h"
#include "game/State.h"
#include "wlp0/states/MiniObjectFacility.h"
#include "game/Virtual.h"

extern "C" {
void SendFacilityEvent(void*, s32, s32);
s32 RequestSceneChange(s32, s32, s32);
extern s32 facilityInteractionConfigs;
extern void* gDialogTask;
extern s32 gSceneController;

s32 EndMiniFacilityUpdate(MiniObjectFacility* self, StateEvent* event) {
    return (self->*miniObjectFacilityTable[self->state].handlers[2])(event);
}

s32 HandleMiniFacilityEvent(MiniObjectFacility* self, StateEvent* event) {
    return (self->*miniObjectFacilityTable[self->state].handlers[4])(event);
}

s32 AdvanceMiniFacilityDialogue(MiniObjectFacility* self) {
    if (Field<s32>(gDialogTask, 0x48) != 0) {
        return 0;
    }
    ++self->state;
    (self->*miniObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 DispatchMiniFacilityAfterAnimation(MiniObjectFacility* self) {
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
        value4 = reinterpret_cast<u8*>(&facilityInteractionConfigs) + (Field<s32>(self, 0xD0) * 0xC);
        value = Field<s32>(value4, 0);
        switch (value) {
        case 1:
            self->state = 6;
            (self->*miniObjectFacilityTable[self->state].enter)();
            break;
        case 2:
            RequestSceneChange(gSceneController, Field<s32>(value4, 8), 0);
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
    if (Field<s32>(gDialogTask, 0x48) != 0) {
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
    void* value;
    void* value2;

    if (!gScreenEffects->fade.IsFading()) {
        value = Field<void*>(self, 0xD8);
        delete reinterpret_cast<Polymorphic<0x10>*>(value);
        Field<void*>(self, 0xD8) = NULL;
        value2 = Field<void*>(self, 0xDC);
        delete reinterpret_cast<Polymorphic<0x10>*>(value2);
        Field<void*>(self, 0xDC) = NULL;
        GXColor to = {0, 0, 0, 0};
        gScreenEffects->fade.Start(to, 0.25f, false, false);
        ++self->state;
        (self->*miniObjectFacilityTable[self->state].enter)();
    }
    return 0;
}

s32 FinishMiniChildScheduleMessage(MiniObjectFacility* self) {
    if (Field<s32>(gDialogTask, 0x48) != 0) {
        return 0;
    }
    self->state = 0x12;
    (self->*miniObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 HandleMiniScheduleEventReply(MiniObjectFacility* self) {
    s32 value;

    if (Field<s32>(gDialogTask, 0x48) != 0) {
        return 0;
    }
    value = Field<s32>(gDialogTask, 0x1C0);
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
    if (Field<s32>(gDialogTask, 0x48) != 0) {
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
    if (Field<s32>(gDialogTask, 0x48) != 0) {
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
    if (Field<s32>(gDialogTask, 0x48) != 0) {
        return 0;
    }
    ++self->state;
    (self->*miniObjectFacilityTable[self->state].enter)();
    return 0;
}
}
