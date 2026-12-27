#include "game/Field.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#include "game/ChoiceMenu.h"
#include "game/RoomFacility.h"
#endif

extern "C" {
#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#else
s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
#endif
extern void* gDialogTask;
#ifdef AWL_HOST
extern GameTime* gClockAlias;
#else
s32 GetChildScheduleMessageId(void*, s32, void*);
extern u8* gSaveGame;
extern void* gClockAlias;
#endif

#ifdef AWL_HOST
s32 OpenMiniChildScheduleMessage(FacilityObject* self) {
    s32 message = GetChildScheduleMessageId(&gSaveGame->schedule, self->menu->result, gClockAlias);
#else
s32 OpenMiniChildScheduleMessage(void* self) {
    s32 choice = Field<s32>(Field<void*>(self, 0xD8), 4);
    s32 message = GetChildScheduleMessageId(gSaveGame + 0x29A08, choice, gClockAlias);
#endif
    return TryOpenDialogueWindow(gDialogTask, 1, 0x33, message, -1, 0x70, 0, 0);
}
}
