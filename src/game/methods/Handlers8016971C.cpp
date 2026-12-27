#include "game/Field.h"

extern "C" {
u8 IsGameTimeAtOrBefore(void*, s32);
void SelectNextDogMotion(void*);
u8 IsCurrentMotionFinished(s32);
extern s32 gClockAlias;

s32 CheckDogWanderMotion1End(u8* self) {
    if ((Field<u8>(self, 0x138) != 0) || (IsGameTimeAtOrBefore(self + 0x174, gClockAlias) != 0)) {
        SelectNextDogMotion(self);
    }
    return 0;
}

s32 CheckDogWanderMotion7End(u8* self) {
    if ((Field<u8>(self, 0x138) != 0) || (IsGameTimeAtOrBefore(self + 0x174, gClockAlias) != 0)) {
        SelectNextDogMotion(self);
    }
    return 0;
}

s32 CheckDogWanderMotion8End(u8* self) {
    if ((Field<u8>(self, 0x138) != 0) || (IsGameTimeAtOrBefore(self + 0x174, gClockAlias) != 0)) {
        SelectNextDogMotion(self);
    }
    return 0;
}

s32 CheckDogRetreatEnd(u8* self) {
    if ((Field<u8>(self, 0x138) != 0) || (IsGameTimeAtOrBefore(self + 0x174, gClockAlias) != 0)) {
        SelectNextDogMotion(self);
    }
    return 0;
}

s32 CheckDogReactionRunEnd(u8* self) {
    if ((Field<u8>(self, 0x138) != 0) || (IsGameTimeAtOrBefore(self + 0x174, gClockAlias) != 0)) {
        SelectNextDogMotion(self);
    }
    return 0;
}

s32 TickDogMotion19Alt(void* self) {
    if (IsCurrentMotionFinished(Field<s32>(self, 0xC0) + 0x54) == 0) {
        return 0;
    }
    SelectNextDogMotion(self);
    return 0;
}
}
