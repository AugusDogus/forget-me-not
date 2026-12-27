#ifdef AWL_HOST
#include "game/FacilityMenu.h"

extern "C" s32 ShowRoomRecordInsertPrompt(FacilityObject* self) {
    SetDialogueArgument(gDialogTask, 0, self->item);
    return ShowFacilityPrompt(0xA3);
}
#else
#include "game/Field.h"

extern "C" {
s32 TryOpenDialogueWindow(s32, s32, s32, s32, s32, s32, s32, s32);
void SetDialogueArgument(s32, s32, s32);
extern s32 gDialogTask;

s32 ShowRoomRecordInsertPrompt(void* self) {
    s32 value;

    value = gDialogTask;
    SetDialogueArgument(value, 0, Field<s32>(self, 0x108));
    return TryOpenDialogueWindow(value, 1, 0x33, 0xA3, -1, 0x70, 0, 0);
}
}
#endif
