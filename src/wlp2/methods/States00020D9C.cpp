#include "game/State.h"
#include "game/Task.h"
#include "wlp2/states/RoomStates8040FB78.h"
#ifdef AWL_HOST
#include "game/FieldEvent.h"
struct ConversationWindow;
extern "C" bool IsEventMessageFinished(const ConversationWindow*);
typedef ConversationWindow DialogTask;
#else
struct DialogTask : TaskLinks {
    s32 status;
};
#endif

extern "C" {
#ifdef AWL_HOST
s32 HandleRoomPropPlacement(RoomStates8040FB78*, const FieldEvent&);
#else
s32 HandleRoomPropPlacement(RoomStates8040FB78*, const StateEvent*);
#endif
extern DialogTask* gDialogTask;

s32 TickRoomProp(RoomStates8040FB78* self, StateEvent* event) {
    return (self->*roomStates8040FB78Table[self->state].handlers[1])(event);
}

s32 EndRoomPropUpdate(RoomStates8040FB78* self, StateEvent* event) {
    return (self->*roomStates8040FB78Table[self->state].handlers[2])(event);
}

s32 EnterRoomPropState(RoomStates8040FB78* self, s32 nextState) {
    self->state = nextState;
    return (self->*roomStates8040FB78Table[self->state].enter)();
}

#ifdef AWL_HOST
s32 DispatchRoomPropInteraction(RoomStates8040FB78* self, const FieldEvent& message) {
    FieldStateEvent input(message);
    StateEvent* event = &input;
    s32 result = HandleRoomPropPlacement(self, message);
#else
s32 DispatchRoomPropInteraction(RoomStates8040FB78* self, StateEvent* event) {
    s32 result = HandleRoomPropPlacement(self, event);
#endif
    if (result != 3) {
        return result;
    }
    return (self->*roomStates8040FB78Table[self->state].handlers[3])(event);
}

s32 PollRoomPropDialogue(RoomStates8040FB78* self, StateEvent*) {
#ifdef AWL_HOST
    if (!IsEventMessageFinished(gDialogTask)) {
#else
    if (gDialogTask->status != 0) {
#endif
        return 0;
    }
    ++self->state;
    (self->*roomStates8040FB78Table[self->state].enter)();
    return 0;
}

s32 HandleRoomPropInteractionRequest(RoomStates8040FB78* self, StateEvent* event) {
    if (event->kind != 0xA) {
        return 3;
    }
    self->state = 1;
    (self->*roomStates8040FB78Table[self->state].enter)();
    return 0;
}

s32 HandleRoomPropDialogueTrigger(RoomStates8040FB78* self, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    ++self->state;
    (self->*roomStates8040FB78Table[self->state].enter)();
    return 0;
}
}
