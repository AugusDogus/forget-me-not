#ifdef AWL_HOST
#include "game/FacilityStorage.h"
#endif
#include "game/Field.h"
#include "game/Virtual.h"
#include "wlp0/states/MiniObjectFacility.h"

extern "C" {
extern void* gDialogTask;
#ifndef AWL_HOST
extern void* gSaveGame;
#endif

s32 PrepareFacilityDialogue(MiniObjectFacility*, s32);
#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#else
s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
#endif

s32 ShowMiniItemBoxContents(MiniObjectFacility* self) {
    void* dialog = gDialogTask;
#ifdef AWL_HOST
    bool enabled = gSaveGame->collectionBox.Empty();
#else
    u8 enabled = Field<Method0<4, 0x10, u8> >(gSaveGame, 0x118C8).Invoke();
#endif
    s32 id = 0x9E;
    if (!enabled) {
        id = 0xA0;
    }

    return TryOpenDialogueWindow(dialog, 1, 0x33, PrepareFacilityDialogue(self, id), -1, 0x70, 0, 0);
}
}
