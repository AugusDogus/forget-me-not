#ifndef GAME_CAPTURE_TEXTURE_H
#define GAME_CAPTURE_TEXTURE_H

#include "game/RuntimeTexture.h"

struct FrameCapture {
    void Begin();
    void End();
    void Copy(void* dest, u32 x, u32 y, u32 width, u32 height, GXTexFmt fmt, bool halfSize);
};

struct CaptureTexture : RuntimeTexture {
    CaptureTexture(u32 width, u32 height, GXTexFmt format, GXTexWrapMode wrap, GXTexFilter filter);
    ~CaptureTexture();
    u8* Allocate(u32 size);
    void Release(u8* data);

    u32 x, y;
    GXTexFmt copyFormat;
    FrameCapture capture;
};

#endif
