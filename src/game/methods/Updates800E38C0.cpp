#include "game/Field.h"

extern "C" {
void ReleaseMenuIconGraphics(void*);
void ReleaseMenuIconModel(void*);
void ReleaseMenuIconCountText(void*);
s32 GetTextBufferData(void*);
s32 CountMessageGlyphs(s32);

void CenterConsoleLabel(u8* self) {
    u32 value;

    value = Field<s32>(self, 0x1C) * CountMessageGlyphs(GetTextBufferData(self + 0x24));
    Field<f32>(self, 0x10) = (f32) - (s32)(value >> 1U);
    Field<f32>(self, 0x14) = (f32) - (s32)(Field<u32>(self, 0x20) >> 1U);
}

void ClearMenuIcon(void* self) {
    ReleaseMenuIconGraphics(self);
    ReleaseMenuIconModel(self);
    ReleaseMenuIconCountText(self);
    Field<s32>(self, 0x1E8) = 0;
    Field<s32>(self, 0x1EC) = -1;
    Field<s32>(self, 0x1F0) = 0;
}
}
