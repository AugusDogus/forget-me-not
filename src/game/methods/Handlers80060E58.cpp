#include "game/Field.h"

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
