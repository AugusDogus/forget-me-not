#include "game/Field.h"
#include "game/Random.h"

extern "C" {
extern const u32 lbl_8034B868;
extern const u32 lbl_8034B86C;

void ResetDogFeedingTimer(void* self) {
    Field<u32>(self, 0x168) = 0;
    u32 minimum = lbl_8034B868;
    Field<u32>(self, 0x16C) = minimum + NextRandom() % (lbl_8034B86C - minimum + 1);
    Field<bool>(self, 0x170) = false;
}
}
