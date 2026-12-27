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
