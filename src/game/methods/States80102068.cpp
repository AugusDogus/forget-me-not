#include "game/Field.h"
#include "game/State.h"
#include "game/states/States801048C4.h"

extern "C" {

s32 UpdateDialogueWindow(States801048C4* self) {
    (self->*states801048C4Table0[self->state].enter)();
    return 0;
}

s32 DrawDialogueWindow(States801048C4* self) {
    (self->*states801048C4Table0[self->state].handlers[0])();
    return 0;
}
}
