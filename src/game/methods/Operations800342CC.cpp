#include "game/Field.h"

extern "C" {
void ChangePlayerState(void*, s32);
void AdvancePlayerState(void*);
extern s32 padCopyStatus[];

void CheckPlayerShortcutHold(void* self) {
    if (!(padCopyStatus[0] & 0x400)) {
        ChangePlayerState(self, 0);
        return;
    }
    if (Field<u32>(self, 0x1368) >= 0x3CU) {
        AdvancePlayerState(self);
    }
}
}
