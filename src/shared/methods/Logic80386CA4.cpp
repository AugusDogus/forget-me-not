#include "dolphin/types.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

extern "C" {
#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#else
s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
#endif
bool IsScheduleEventAvailable(void*);
extern void* gDialogTask;
#ifndef AWL_HOST
s32 GetScheduleEventMessageId(void*);
extern u8* gSaveGame;
#endif

s32 OpenMiniScheduleEventMessage(void*) {
#ifdef AWL_HOST
    if (IsScheduleEventAvailable(&gSaveGame->schedule)) {
        s32 message = GetScheduleEventMessageId(&gSaveGame->schedule);
#else
    if (IsScheduleEventAvailable(gSaveGame + 0x29A08)) {
        s32 message = GetScheduleEventMessageId(gSaveGame + 0x29A08);
#endif
        return TryOpenDialogueWindow(gDialogTask, 0, 0x2E, message, 0, 0x70, 0, 0);
    }
    return TryOpenDialogueWindow(gDialogTask, 1, 0x33, 0x9D, -1, 0x70, 0, 0);
}
}
