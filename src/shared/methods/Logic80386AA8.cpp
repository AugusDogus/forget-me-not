#include "game/Field.h"

extern "C" {
s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
s32 GetChildScheduleMessageId(void*, s32, void*);
extern void* gDialogTask;
extern u8* gSaveGame;
extern void* gClockAlias;

s32 OpenMiniChildScheduleMessage(void* self) {
    s32 choice = Field<s32>(Field<void*>(self, 0xD8), 4);
    s32 message = GetChildScheduleMessageId(gSaveGame + 0x29A08, choice, gClockAlias);
    return TryOpenDialogueWindow(gDialogTask, 1, 0x33, message, -1, 0x70, 0, 0);
}
}
