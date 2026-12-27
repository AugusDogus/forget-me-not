#include "game/Field.h"

extern "C" {
void ReleaseActorModel(void*);
void UnlinkActorModelPlayback(s32);

void ReleaseMotionModels(u8* self) {
    u32 value;

    value = Field<u32>(self, 0x30);
    if (value != 0U) {
        UnlinkActorModelPlayback(value);
        Field<u32>(self, 0x30) = 0U;
    }
    if (Field<u32>(self, 0xC0) != 0U) {
        ReleaseActorModel(self + 0xC0);
        Field<u32>(self, 0xC0) = 0U;
    }
}
}
