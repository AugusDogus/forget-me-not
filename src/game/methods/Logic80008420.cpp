#include "game/states/MapItemStates.h"

#ifdef __MWERKS__
// Preserve the state reload between the increment and the entry callback.
#pragma push
#pragma optimization_level 1
#endif

extern "C" {
s32 AwaitMapItemDialogueTrigger(MapItemStates* self, const StateEvent* event) {
    if (event->kind != 28) {
        return 3;
    }
    s32 state = self->state;
    self->state = state + 1;
    state = self->state;
    (self->*mapItemStatesTable0[state].enter)();
    return 0;
}

void AdvanceStoredItemState(MapItemStates* self) {
    s32 state = self->state;
    self->state = state + 1;
    state = self->state;
    (self->*mapItemStatesTable1[state].enter)();
}
}

#ifdef __MWERKS__
#pragma pop
#endif
