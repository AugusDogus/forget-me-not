#ifdef AWL_HOST
#include "game/FrameEvents.h"
#include "game/LivestockRecord.h"

extern "C" {
void ClearCowPregnancy(Livestock*);

void ResetCowAfterCalving(Livestock* self) {
    ClearCowPregnancy(self);
    CopyCurrentGameTime(&self->calving);
    self->calving.days = 0;
    self->nextMilking = *gClock;
    self->field1A8 = 29;
    self->field1A4 = 4;
}
}
#else
#include "game/Field.h"

extern "C" {
void UnsetGameTime(void*);
void CopyCurrentGameTime(void*);
extern s32* gClockAlias;

void ResetCowAfterCalving(u8* self) {
    UnsetGameTime(self + 0x11C);
    CopyCurrentGameTime(self + 0x124);
    Field<s32>(self, 0x12C) = 0;
    Field<s32>(self, 0xB8) = (s32)*gClockAlias;
    Field<s32>(self, 0x1A8) = 0x1D;
    Field<s32>(self, 0x1A4) = 4;
    Field<s8>(self, 0x19F) = 0;
    Field<s8>(self, 0x177) = 0;
    Field<s8>(self, 0x178) = 0;
}
}
#endif
