#ifdef AWL_HOST
#include "dolphin/gx.h"
#include "game/TextureRenderer.h"

extern "C" void BeginTextureRender(TextureRenderer* self) {
    GXInvalidateTexAll();
    GXSetViewport(0.0f, 0.0f, self->screenWidth, self->screenHeight, 0.0f, 1.0f);
    GXSetScissor(0, 0, self->width, self->height);
    GXSetProjection(self->projection, GX_ORTHOGRAPHIC);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
}
#else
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
#endif
