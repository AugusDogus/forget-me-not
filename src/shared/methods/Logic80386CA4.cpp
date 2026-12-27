#include "dolphin/types.h"

extern "C" {
s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
bool IsScheduleEventAvailable(void*);
s32 GetScheduleEventMessageId(void*);
extern void* gDialogTask;
extern u8* gSaveGame;

s32 OpenMiniScheduleEventMessage(void*) {
    if (IsScheduleEventAvailable(gSaveGame + 0x29A08)) {
        s32 message = GetScheduleEventMessageId(gSaveGame + 0x29A08);
        return TryOpenDialogueWindow(gDialogTask, 0, 0x2E, message, 0, 0x70, 0, 0);
    }
    return TryOpenDialogueWindow(gDialogTask, 1, 0x33, 0x9D, -1, 0x70, 0, 0);
}
}
