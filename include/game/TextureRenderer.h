#ifndef GAME_TEXTURE_RENDERER_H
#define GAME_TEXTURE_RENDERER_H

#include "game/Task.h"
#include "game/Texture.h"

// Sky blending and room televisions both render into an EFB copy.
struct TextureRenderer : DrawTask {
    TextureRenderer();
    ~TextureRenderer();
    virtual s32 Draw(u32 events);
    virtual void Render() = 0;

    bool active;
    f32 projection[4][4];
    u16 screenWidth;
    u16 screenHeight;
    u32 width;
    u32 height;
    GXTexFmt format;
    u8* pixels;
    u32 field70;
    u32 bufferSize;
    TextureEntry texture;
    TextureHeader header;
};

extern "C" {
void InitializeTextureRenderer(TextureRenderer*, u32 width, u32 height, GXTexFmt format);
void ReleaseTextureRenderer(TextureRenderer*);
void QueueTextureRenderer(TextureRenderer*);
void BeginTextureRender(TextureRenderer*);
void FinishTextureRender(TextureRenderer*);
}

#endif
