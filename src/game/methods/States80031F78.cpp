#include "game/Field.h"
#include "game/State.h"
#include "game/states/ObjectSyosakuState.h"

extern "C" {

s32 AdvancePlayerState(ObjectSyosakuState* self) {
    ++self->state;
    return (self->*objectSyosakuStateTable[self->state].enter)();
}
}
