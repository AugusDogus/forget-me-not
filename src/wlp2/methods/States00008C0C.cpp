#include "game/Field.h"
#include "game/State.h"
#include "wlp2/states/RoomStates803F907C.h"

extern "C" {

s32 EnterHybridDialogueClosing(RoomStates803F907C* self) {
    self->state = 9;
    return (self->*roomStates803F907CTable[self->state].enter)();
}

s32 BeginHybridCrossing(RoomStates803F907C* self, StateEvent* event) {
    self->state = 0xA;
    (self->*roomStates803F907CTable[self->state].enter)();
    event->kind = 0x31;
    Field<s32>(event, 8) = 0x5E;
    return 0;
}

s32 BeginHybridCropInspection(RoomStates803F907C* self, StateEvent* event) {
    self->state = 0x15;
    (self->*roomStates803F907CTable[self->state].enter)();
    event->kind = 0x31;
    Field<s32>(event, 8) = 0x5E;
    return 0;
}

s32 DispatchHybridPlantInteraction(RoomStates803F907C* self, StateEvent* event) {
    return (self->*roomStates803F907CTable[self->state].handlers[3])(event);
}
}
