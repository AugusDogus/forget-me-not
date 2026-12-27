#include "game/Field.h"

extern "C" {
void GXInvalidateTexAll();
void GXSetBlendMode(s32, s32, s32, s32);
void GXSetProjection(void*, s32);
void GXSetScissor(s32, s32, s32, s32);
void GXSetViewport(f32, f32, f32, f32, f32, f32);
void GXSetZMode(s32, s32, s32);

void BeginTextureRender(u8* self) {
    GXInvalidateTexAll();
    GXSetViewport(0.0f, 0.0f, (f32)Field<u16>(self, 0x5C), (f32)Field<u16>(self, 0x5E), 0.0f, 1.0f);
    GXSetScissor(0, 0, Field<s32>(self, 0x60), Field<s32>(self, 0x64));
    GXSetProjection(self + 0x1C, 1);
    GXSetZMode(0, 7, 0);
    GXSetBlendMode(1, 4, 5, 0);
}
}
