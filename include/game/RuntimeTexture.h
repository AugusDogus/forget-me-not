#ifndef GAME_RUNTIME_TEXTURE_H
#define GAME_RUNTIME_TEXTURE_H

#include "dolphin/gx/GXTexture.h"

struct RuntimeTexture {
    RuntimeTexture();
    RuntimeTexture(u32 width, u32 height, GXTexFmt format, GXTexWrapMode wrap, GXTexFilter filter);
    virtual ~RuntimeTexture();
    virtual void Init(u32 width, u32 height, GXTexFmt format, GXTexWrapMode wrap, GXTexFilter filter);
    virtual u8* Allocate(u32 size);
    virtual void Release(u8* data);

    u32 width, height;
    GXTexFmt format;
    u8* data;
    u32 field14;
    u32 size;
    GXTexObj texture;
};

#endif
