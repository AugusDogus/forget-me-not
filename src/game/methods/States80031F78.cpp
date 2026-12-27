#include "game/Field.h"
#include "game/State.h"
#include "game/states/ObjectSyosakuState.h"
#ifdef AWL_HOST
#include "game/PlayerActor.h"
#endif

extern "C" {

#ifdef AWL_HOST
s32 AdvancePlayerState(PlayerActor* self) {
#else
s32 AdvancePlayerState(ObjectSyosakuState* self) {
#endif
    ++self->state;
    return (self->*objectSyosakuStateTable[self->state].enter)();
}
}
