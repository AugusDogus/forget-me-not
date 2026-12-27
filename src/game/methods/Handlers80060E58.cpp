#include "game/Field.h"

#ifdef AWL_HOST
#include "game/FrameEvents.h"
#include "game/ResidentTask.h"
#include "game/SaveGame.h"

extern "C" {
u8 IsResidentInView(Resident*);
bool IsHouseholdActor(s32);

bool CanResidentWakeUp(ResidentTask* self) {
    Resident* actor = self->resident;
    if (!IsHouseholdActor(actor->id) && IsResidentInView(actor)) return false;
    return actor->id != 1 || gClock->Chapter() != 1 || !roomActors->Blocked(gSaveGame->spouse);
}
}
#else
extern "C" {
s32 GetGameTimeChapter(s32);
u8 IsResidentInView(void*);
u8 IsRoomActorBlocked(s32, s32);
u8 IsHouseholdActor(s32);
extern s32 roomActorsAlias;
extern void* gSaveGame;
extern s32 gClockAlias;

s32 CanResidentWakeUp(void* self) {
    s32 value;

    value = Field<s32>(Field<void*>(self, 8), 0xBC);
    if ((IsHouseholdActor(value) == 0) && (IsResidentInView(Field<void*>(self, 8)) != 0)) {
        return 0;
    }
    if ((value == 1) && (GetGameTimeChapter(gClockAlias) == 1U) &&
        (IsRoomActorBlocked(roomActorsAlias, Field<s32>(gSaveGame, 0x27E54)) != 0)) {
        return 0;
    }
    return 1;
}
}
#endif
