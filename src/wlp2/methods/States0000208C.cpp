#include "game/FieldActor.h"
#include "game/State.h"
#include "game/Task.h"
#include "wlp2/DigTile.h"
#include "wlp2/states/DigGroundStates.h"
#include "wlp2/states/RoomStates803F907C.h"

struct HybridPlant : LinkedActor, Task {};

extern "C" {
bool ResolveDigAttempt(DigTile*);
void RegisterUpdateTask(UpdateQueue&, UpdateTask*, u32 priority);
extern TaskManager* gTasksAlias;

s32 UpdateDigTile(DigGroundStates* self, StateEvent* event) {
    s32 result = (self->*digGroundStatesTable[self->state].handlers[0])(event);
    reinterpret_cast<DigTile*>(self)->active = 0;
    return result;
}

s32 DispatchDigTileInteraction(DigGroundStates* self, StateEvent* event) {
    return (self->*digGroundStatesTable[self->state].handlers[1])(event);
}

s32 EnterDigTileState(DigGroundStates* self, s32 state) {
    self->state = state;
    return (self->*digGroundStatesTable[self->state].enter)();
}

s32 HandleDigTileEvent(DigGroundStates* self, StateEvent* event) {
    DigTile* tile = reinterpret_cast<DigTile*>(self);
    s32 result = 3;
    switch (event->kind) {
    case 45:
        result = 0;
        tile->active = 1;
        break;
    case 24:
        ResolveDigAttempt(tile);
        result = 0;
        break;
    case 49:
        EnterDigTileState(self, 1);
        result = 0;
        break;
    }
    return result;
}

s32 TickHybridPlant(RoomStates803F907C* self, StateEvent* event) {
    return (self->*roomStates803F907CTable[self->state].handlers[0])(event);
}

s32 BeginHybridPlantUpdate(RoomStates803F907C* self, StateEvent* event) {
    s32 result = (self->*roomStates803F907CTable[self->state].handlers[1])(event);
    RegisterUpdateTask(*gTasksAlias, reinterpret_cast<HybridPlant*>(self), 0x1010);
    return result;
}

s32 EndHybridPlantUpdate(RoomStates803F907C* self, StateEvent* event) {
    return (self->*roomStates803F907CTable[self->state].handlers[2])(event);
}

s32 EnterHybridPlantState(RoomStates803F907C* self, s32 state) {
    self->state = state;
    return (self->*roomStates803F907CTable[self->state].enter)();
}
}
