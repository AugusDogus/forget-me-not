#ifdef AWL_HOST
#include "game/TextureRenderer.h"

s32 TextureRenderer::Draw(u32) {
    BeginTextureRender(this);
    Render();
    FinishTextureRender(this);
    return 0;
}
#else
#include "game/Field.h"
#include "game/Virtual.h"

extern "C" {
void BeginTextureRender(void*);
void FinishTextureRender(void*);

s32 RenderToTexture(void* self) {
    BeginTextureRender(self);
    reinterpret_cast<Method0<0x10, 0x14, void>*>(self)->Invoke();
    FinishTextureRender(self);
    return 0;
}
}
#endif
