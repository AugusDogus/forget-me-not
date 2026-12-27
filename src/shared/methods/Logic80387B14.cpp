#include "game/Field.h"
#include "wlp0/states/MiniObjectFacility.h"

extern "C" {
extern void* gDialogTask;
extern void* gRecordPlayer;
void applyChoice(void*);

s32 HandleMiniRecordPlayChoice(MiniObjectFacility* self, StateEvent*) {
    if (Field<s32>(gDialogTask, 0x48) != 0) {
        return 0;
    }

    switch (Field<s32>(gDialogTask, 0x1C0)) {
    case -1:
    case 1:
        self->state = 0x2B;
        (self->*miniObjectFacilityTable[self->state].enter)();
        break;
    case 0:
        applyChoice(gRecordPlayer);
        self->state = 0x2C;
        (self->*miniObjectFacilityTable[self->state].enter)();
        break;
    }
    return 0;
}
}
