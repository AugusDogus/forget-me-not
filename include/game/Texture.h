#ifndef GAME_TEXTURE_H
#define GAME_TEXTURE_H

#include "dolphin/gx/GXTexture.h"

// The pointer fields in a TPL start out as offsets from the palette header.
struct TextureHeader {
    u16 height;
    u16 width;
    u32 format;
    void* data;
    GXTexWrapMode wrapS;
    GXTexWrapMode wrapT;
    GXTexFilter minFilter;
    GXTexFilter magFilter;
    f32 lodBias;
    GXBool edgeLod;
    u8 minLod;
    u8 maxLod;
    bool unpacked;
};

struct TextureClut {
    u16 entries;
    bool unpacked;
    u8 padding;
    GXTlutFmt format;
    void* data;
};

struct TextureEntry {
    TextureHeader* image;
    TextureClut* clut;
};

struct TexturePalette {
    u32 version;
    u32 count;
    TextureEntry* entries;

    TexturePalette* Unpack();
    TextureEntry* Entry(u32 index);
    u32 Count() const;
    void InitTexture(GXTexObj* texture, u32 index) const;
};

void InitTexture(GXTexObj* texture, TextureEntry* entry);
void InitTexture(GXTexObj* texture, const TextureEntry* entry, GXTexWrapMode wrap, GXTexFilter filter);
void InitTexture(GXTexObj* texture, const TextureEntry* entry, GXTexWrapMode wrapS,
                 GXTexWrapMode wrapT, GXTexFilter minFilter, GXTexFilter magFilter);

struct TextureBlock {
    u32 shiftX;
    u32 shiftY;
    u32 maskX;
    u32 maskY;
    u32 texelSize;
};

u32 TextureOffset(u32 x, u32 y, u32 stride, const TextureBlock* block);

#endif
