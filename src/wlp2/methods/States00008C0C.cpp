#include "game/Field.h"
#include "game/State.h"
#include "wlp2/states/RoomStates803F907C.h"
#ifdef AWL_HOST
#include "game/FieldEvent.h"
#endif

extern "C" {

s32 EnterHybridDialogueClosing(RoomStates803F907C* self) {
    self->state = 9;
    return (self->*roomStates803F907CTable[self->state].enter)();
}

#ifdef AWL_HOST
s32 BeginHybridCrossing(RoomStates803F907C* self, Hybrid::Choice* choice) {
    self->state = 0xA;
    (self->*roomStates803F907CTable[self->state].enter)();
    choice->entry = 0x31;
    choice->message = 0x5E;
    return 0;
}

s32 BeginHybridCropInspection(RoomStates803F907C* self, Hybrid::Choice* choice) {
    self->state = 0x15;
    (self->*roomStates803F907CTable[self->state].enter)();
    choice->entry = 0x31;
    choice->message = 0x5E;
    return 0;
}

s32 DispatchHybridPlantInteraction(RoomStates803F907C* self, ItemMessage* message) {
    FieldStateEvent event(*reinterpret_cast<const FieldEvent*>(message));
    return (self->*roomStates803F907CTable[self->state].handlers[3])(&event);
}
#else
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
#endif
}
