#include "game/Field.h"
#include "game/State.h"
#include "game/states/States8008B098.h"
#include "game/states/States8008BFF0.h"
#include "game/states/States8008D5F8.h"
#ifdef AWL_HOST
#include "game/FieldEvent.h"
#endif

struct MessageWindow;
struct ScreenFade;

extern "C" {
bool StartDoorSwing(States8008D5F8* door, bool sound, f32 angle, f32 duration);
u32 GetFrameClockMilliseconds();
bool IsScreenFading(const ScreenFade*);
extern ScreenFade* gScreenEffectsAlias;
#ifdef AWL_HOST
struct ConversationWindow;
extern ConversationWindow* gDialogTask;
bool IsDialogueWindowActive();
s32 GetEventMessageAnswer(const ConversationWindow*);
#else
extern MessageWindow* gDialogTask;
#endif

s32 AwaitCalfFeedDialogue(States8008B098* self) {
#ifdef AWL_HOST
    if (IsDialogueWindowActive()) {
#else
    if (Field<s32>(gDialogTask, 0x48) != 0) {
#endif
        return 0;
    }
    self->state = 3;
    (self->*states8008B098Table[self->state].enter)();
    return 0;
}

s32 HandleCalfAreaInteraction(States8008B098* self, StateEvent* event) {
    switch (event->kind) {
    case 10:
        self->state = 1;
        (self->*states8008B098Table[self->state].enter)();
        return 0;
    case 2:
        self->state = 4;
        (self->*states8008B098Table[self->state].enter)();
        return 0;
    case 4:
        return 2;
    default:
        return 3;
    }
}

s32 AwaitCalfFeedDialogueTrigger(States8008B098* self, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    self->state = 2;
    (self->*states8008B098Table[self->state].enter)();
    return 0;
}

s32 FinishCalfFeedPlacement(States8008B098* self, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    self->state = 0;
    (self->*states8008B098Table[self->state].enter)();
    return 1;
}

s32 BeginLivestockTransferUpdate(States8008BFF0* self, StateEvent* event) {
    return (self->*states8008BFF0Table[self->state].handlers[0])(event);
}

s32 TickLivestockTransfer(States8008BFF0* self, StateEvent* event) {
    return (self->*states8008BFF0Table[self->state].handlers[1])(event);
}

s32 EndLivestockTransferUpdate(States8008BFF0* self, StateEvent* event) {
    return (self->*states8008BFF0Table[self->state].handlers[2])(event);
}

s32 EnterFieldActor80State(States8008BFF0* self, s32 state) {
    self->state = state;
    return (self->*states8008BFF0Table[self->state].enter)();
}

#ifdef AWL_HOST
s32 ReceiveLivestockTransferMessage(States8008BFF0* self, const FieldEvent* message) {
    FieldStateEvent input(*message);
    StateEvent* event = &input;
#else
s32 ReceiveLivestockTransferMessage(States8008BFF0* self, StateEvent* event) {
#endif
    return (self->*states8008BFF0Table[self->state].handlers[3])(event);
}

s32 ResolveLivestockTransferPrompt(States8008BFF0* self) {
#ifdef AWL_HOST
    if (IsDialogueWindowActive()) {
#else
    if (Field<s32>(gDialogTask, 0x48) != 0) {
#endif
        return 0;
    }
#ifdef AWL_HOST
    if (GetEventMessageAnswer(gDialogTask) == 0) {
#else
    if (Field<s32>(gDialogTask, 0x1C0) == 0) {
#endif
        ++self->state;
        (self->*states8008BFF0Table[self->state].enter)();
    } else {
        self->state = 7;
        (self->*states8008BFF0Table[self->state].enter)();
    }
    return 0;
}

s32 PollLivestockTransferFadeOut(States8008BFF0* self) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        ++self->state;
        (self->*states8008BFF0Table[self->state].enter)();
    }
    return 0;
}

s32 PollLivestockSoundDelay(States8008BFF0* self) {
#ifdef AWL_HOST
    if (self->deadline < GetFrameClockMilliseconds()) {
#else
    if (Field<u32>(self, 0xD4) < GetFrameClockMilliseconds()) {
#endif
        ++self->state;
        (self->*states8008BFF0Table[self->state].enter)();
    }
    return 0;
}

s32 PollLivestockTransferFadeIn(States8008BFF0* self) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        ++self->state;
        (self->*states8008BFF0Table[self->state].enter)();
    }
    return 0;
}

s32 BeginLivestockTransferCheck(States8008BFF0* self, StateEvent* event) {
    if (event->kind != 0xA) {
        return 3;
    }
    ++self->state;
    (self->*states8008BFF0Table[self->state].enter)();
    return 0;
}

s32 HandleLivestockCheckSignal(States8008BFF0* self, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    ++self->state;
    (self->*states8008BFF0Table[self->state].enter)();
    return 0;
}

s32 TickDoorActor(States8008D5F8* self, StateEvent* event) {
    return (self->*states8008D5F8Table[self->state].handlers[1])(event);
}

s32 EndDoorActorUpdate(States8008D5F8* self, StateEvent* event) {
    return (self->*states8008D5F8Table[self->state].handlers[2])(event);
}

#ifdef AWL_HOST
#define DOOR_VISITOR(self) ((self)->visitor)
#else
#define DOOR_VISITOR(self) Field<s32>(self, 0xD8)
#endif

#ifdef AWL_HOST
// The actor message has a native virtual pointer before its payload. The
// state handlers consume only the sender, event kind and optional parameter.
s32 ReceiveDoorActorMessage(States8008D5F8* self, const FieldEvent* message) {
    FieldStateEvent input(*message);
    StateEvent* event = &input;
#else
s32 ReceiveDoorActorMessage(States8008D5F8* self, StateEvent* event) {
#endif
    if (event->kind == 0x1B) {
        if (Field<s32>(event, 0) == DOOR_VISITOR(self)) {
            DOOR_VISITOR(self) = -1;
            return 0;
        }
        return 3;
    }
    return (self->*states8008D5F8Table[self->state].handlers[3])(event);
}

s32 HandleIdleDoorEvent(States8008D5F8* self, StateEvent* event) {
    s32 visitor = DOOR_VISITOR(self);
    if ((visitor >= 1 || visitor < -1) && visitor != Field<s32>(event, 0)) {
        return 3;
    }
    switch (event->kind) {
    case 10:
        self->state = 1;
        (self->*states8008D5F8Table[self->state].enter)();
        return 0;
    case 11:
        self->state = 3;
        (self->*states8008D5F8Table[self->state].enter)();
        return 0;
    case 46: {
        const void* swing = Field<const void*>(event, 8);
        bool started;
        if (swing == NULL) {
            started = StartDoorSwing(self, true, 1.5707964f, 1.0f);
        } else {
            bool sound = Field<bool>(swing, 8);
            f32 angle = Field<f32>(swing, 0);
            f32 duration = Field<f32>(swing, 4);
            started = StartDoorSwing(self, sound, angle, duration);
        }
        DOOR_VISITOR(self) = Field<s32>(event, 0);
        if (!started) {
            return 1;
        }
        self->state = 5;
        (self->*states8008D5F8Table[self->state].enter)();
        return 0;
    }
    case 47:
        DOOR_VISITOR(self) = Field<s32>(event, 0);
        if (!StartDoorSwing(self, true, 0.0f, 1.0f)) {
            return 1;
        }
        self->state = 5;
        (self->*states8008D5F8Table[self->state].enter)();
        return 0;
    default:
        return 3;
    }
}

s32 AdvanceDoorInteraction(States8008D5F8* self, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    ++self->state;
    (self->*states8008D5F8Table[self->state].enter)();
    return 0;
}
}
