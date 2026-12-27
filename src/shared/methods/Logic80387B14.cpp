#include "game/Field.h"
#include "wlp0/states/MiniObjectFacility.h"

extern "C" {
extern void* gDialogTask;
extern void* gRecordPlayer;
#ifdef AWL_HOST
void EnableRecordPlayback(void*);
void DisableRecordPlayback(void*);

static s32 HandleRecordChoice(MiniObjectFacility* self, void (*applyChoice)(void*)) {
#else
void applyChoice(void*);

s32 HandleMiniRecordPlayChoice(MiniObjectFacility* self, StateEvent*) {
#endif
    if (FacilityDialogueBusy(gDialogTask)) {
        return 0;
    }

    switch (FacilityAnswer(gDialogTask)) {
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

#ifdef AWL_HOST
// The two original split units compile this body with different imports.
s32 HandleMiniRecordPlayChoice(MiniObjectFacility* self, StateEvent*) {
    return HandleRecordChoice(self, EnableRecordPlayback);
}

s32 HandleMiniRecordStopChoice(MiniObjectFacility* self, StateEvent*) {
    return HandleRecordChoice(self, DisableRecordPlayback);
}
#endif
}
