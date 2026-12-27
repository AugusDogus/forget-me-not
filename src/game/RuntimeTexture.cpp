#include "game/RuntimeTexture.h"
#include "game/Memory.h"

static char textureSource[] = "RuntimeTexture.cpp";

RuntimeTexture::RuntimeTexture() : data(0) {}

RuntimeTexture::RuntimeTexture(u32 w, u32 h, GXTexFmt fmt, GXTexWrapMode wrap, GXTexFilter filter) {
    Init(w, h, fmt, wrap, filter);
}

RuntimeTexture::~RuntimeTexture() {
    if (data) {
        Release(data);
        data = 0;
    }
}

void RuntimeTexture::Init(u32 w, u32 h, GXTexFmt fmt, GXTexWrapMode wrap, GXTexFilter filter) {
    width = w;
    height = h;
    format = fmt;
    size = GXGetTexBufferSize(width, height, format, GX_FALSE, 0);
    data = Allocate(size);
    GXInitTexObj(&texture, data, width, height, format, wrap, wrap, GX_FALSE);
    GXInitTexObjLOD(&texture, filter, filter, 0, 0, 0, GX_FALSE, GX_FALSE, GX_ANISO_1);
}

u8* RuntimeTexture::Allocate(u32 size) {
    return new (textureSource, 69) u8[size];
}

void RuntimeTexture::Release(u8* data) {
    delete[] data;
}
