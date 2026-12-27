#include "game/Field.h"

extern "C" {
void ReleaseGplInstance(void*);
void CloseGplResource(void*);

void ReleasePreviewGround(u8* self) {
    if (Field<u32>(self, 0xAC) != 0U) {
        ReleaseGplInstance(self + 0xAC);
        Field<u32>(self, 0xAC) = 0U;
    }
    if (Field<u32>(self, 0xA8) != 0U) {
        CloseGplResource(self + 0xA8);
        Field<u32>(self, 0xA8) = 0U;
    }
}
}
