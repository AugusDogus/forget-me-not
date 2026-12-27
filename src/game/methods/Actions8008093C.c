#include "dolphin/types.h"

s32 TryOpenDialogueWindow(s32, s32, s32, s32, s32, s32, s32, s32);
s32 IsMotionSequenceComplete(s32);
extern s32 gDialogTask;
extern void* gSaveGame;

#ifndef AWL_HOST
s32 IsEventActorActionFinished(void* self) {
    if ((*(u8*)((u8*)(self) + 0xF0)) == 0) {
        return (*(s32*)((u8*)(self) + 0x214)) != 4;
    }
    return IsMotionSequenceComplete((*(s32*)((u8*)(self) + 0xD4)) + 0x54);
}

s32 OpenPetFoodDialogue(void) {
    return TryOpenDialogueWindow(gDialogTask, 1, 0x33, ((*(u8*)((u8*)(gSaveGame) + 0x299AA)) == 0) + 0xDD,
                       -1, 0x70, 0, 0);
}
#endif
