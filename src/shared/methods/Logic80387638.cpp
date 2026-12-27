#include "game/Field.h"
#include "game/Virtual.h"
#include "wlp0/states/MiniObjectFacility.h"

extern "C" {
extern void* gDialogTask;
extern void* gSaveGame;

s32 PrepareFacilityDialogue(MiniObjectFacility*, s32);
s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);

s32 ShowMiniItemBoxContents(MiniObjectFacility* self) {
    void* dialog = gDialogTask;
    u8 enabled = Field<Method0<4, 0x10, u8> >(gSaveGame, 0x118C8).Invoke();
    s32 id = 0x9E;
    if (!enabled) {
        id = 0xA0;
    }

    return TryOpenDialogueWindow(dialog, 1, 0x33, PrepareFacilityDialogue(self, id), -1, 0x70, 0, 0);
}
}
