#include "game/Field.h"

#ifdef AWL_HOST
#include "game/RuntimeState.h"
#include "game/SaveGame.h"

extern "C" {
extern void* gDialogTask;
#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#else
s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
#endif

s32 OpenPetFoodDialogue() {
    return TryOpenDialogueWindow(gDialogTask, 1, 0x33, gSaveGame->petFoodAvailable ? 0xDD : 0xDE,
                                 -1, 0x70, 0, 0);
}

void SyncPetFoodAvailability() {
    gRuntimeState->field3F4 = gSaveGame->petFoodAvailable;
}
}
#else
extern "C" {
extern void* gRuntimeState;
extern void* gSaveGame;

void SyncPetFoodAvailability() {
    Field<u8>((void*)gRuntimeState, 0x3F4) = Field<u8>(gSaveGame, 0x299AA);
}
}
#endif
