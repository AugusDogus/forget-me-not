#include "game/Field.h"

extern "C" {
void ReleaseActorModel(void*);
void CloseAnimationBank(void*);

void ReleaseDiaryPage(u8* self) {
    if (Field<u32>(self, 0x218) != 0U) {
        CloseAnimationBank(self + 0x218);
        Field<u32>(self, 0x218) = 0U;
    }
    if (Field<u32>(self, 0x210) != 0U) {
        ReleaseActorModel(self + 0x210);
        Field<u32>(self, 0x210) = 0U;
    }
}
}
