#include "game/State.h"
#include "game/Task.h"
#include "wlp2/states/RoomStates8040FB78.h"

struct DialogTask : TaskLinks {
    s32 status;
};

extern "C" {
s32 HandleRoomPropPlacement(RoomStates8040FB78*, const StateEvent*);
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

s32 DispatchRoomPropInteraction(RoomStates8040FB78* self, StateEvent* event) {
    s32 result = HandleRoomPropPlacement(self, event);
    if (result != 3) {
        return result;
    }
    return (self->*roomStates8040FB78Table[self->state].handlers[3])(event);
}

s32 PollRoomPropDialogue(RoomStates8040FB78* self, StateEvent*) {
    if (gDialogTask->status != 0) {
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
