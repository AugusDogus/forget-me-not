#include "game/Field.h"
#include "wlp0/states/MiniObjectFacility.h"

extern "C" {
extern void* gDialogTask;
extern void* gRecordPlayer;

void DisableRecordPlayback(void*);
s32 SelectRecordById(void*, s32);
void SendFacilityItemReply(MiniObjectFacility*, s32, s32);

static inline void* GetOwner() {
    return gRecordPlayer;
}

s32 HandleMiniRecordRemovalChoice(MiniObjectFacility* self, StateEvent*) {
    if (Field<s32>(gDialogTask, 0x48) != 0) {
        return 0;
    }

    switch (Field<s32>(gDialogTask, 0x1C0)) {
    case -1:
    case 1:
        break;
    case 0:
        void* owner = GetOwner();
        DisableRecordPlayback(owner);
        SendFacilityItemReply(self, 1, SelectRecordById(owner, 0));
        break;
    }

    self->state = 0x2C;
    (self->*miniObjectFacilityTable[self->state].enter)();
    return 0;
}
}
