#include "game/Texture.h"
#include "game/Debug.h"

template <class T> static inline T* Relocate(TexturePalette* base, T* offset) {
    return reinterpret_cast<T*>(reinterpret_cast<u8*>(base) + reinterpret_cast<unsigned long>(offset));
}

TexturePalette* TexturePalette::Unpack() {
    if (version == 0xFFFFFFFF) {
        return this;
    }
    if (version != 0x20AF30) {
        GameDebugReport("Texture.cpp", 53, "invalid version number for texture palette");
    }

    version = 0xFFFFFFFF;
    entries = reinterpret_cast<TextureEntry*>(reinterpret_cast<u8*>(entries) +
                                              reinterpret_cast<unsigned long>(this));
    for (u16 i = 0; i < count; ++i) {
        // Multiple entries can share an image or a color lookup table.
        if (entries[i].image) {
            entries[i].image = Relocate(this, entries[i].image);
            if (!entries[i].image->unpacked) {
                entries[i].image->data = Relocate(this, entries[i].image->data);
                entries[i].image->unpacked = true;
            }
        }
        if (entries[i].clut) {
            entries[i].clut = Relocate(this, entries[i].clut);
            if (!entries[i].clut->unpacked) {
                entries[i].clut->data = Relocate(this, entries[i].clut->data);
                entries[i].clut->unpacked = true;
            }
        }
    }
    return this;
}

TextureEntry* TexturePalette::Entry(u32 index) {
    return &entries[index];
}

u32 TexturePalette::Count() const {
    return count;
}

static inline void InitFromHeader(GXTexObj* texture, TextureEntry* entry) {
    GXInitTexObj(texture, entry->image->data, entry->image->width, entry->image->height,
                 entry->image->format, entry->image->wrapS, entry->image->wrapT,
                 entry->image->minLod == entry->image->maxLod ? GX_FALSE : GX_TRUE);
    GXInitTexObjLOD(texture, entry->image->minFilter, entry->image->magFilter, entry->image->minLod,
                    entry->image->maxLod, entry->image->lodBias, GX_FALSE, entry->image->edgeLod,
                    GX_ANISO_1);
}

void InitTexture(GXTexObj* texture, TextureEntry* entry) {
    InitFromHeader(texture, entry);
}

void InitTexture(GXTexObj* texture, const TextureEntry* entry, GXTexWrapMode wrap, GXTexFilter filter) {
    InitTexture(texture, entry, wrap, wrap, filter, filter);
}

void InitTexture(GXTexObj* texture, const TextureEntry* entry, GXTexWrapMode wrapS,
                 GXTexWrapMode wrapT, GXTexFilter minFilter, GXTexFilter magFilter) {
    GXInitTexObj(texture, entry->image->data, entry->image->width, entry->image->height,
                 entry->image->format, wrapS, wrapT, GX_FALSE);
    GXInitTexObjLOD(texture, minFilter, magFilter, entry->image->minLod, entry->image->maxLod,
                    entry->image->lodBias, GX_FALSE, entry->image->edgeLod, GX_ANISO_1);
}

void TexturePalette::InitTexture(GXTexObj* texture, u32 index) const {
    InitFromHeader(texture, &entries[index]);
}

u32 TextureOffset(u32 x, u32 y, u32 stride, const TextureBlock* block) {
    u32 shiftY = block->shiftY;
    u32 shiftX = block->shiftX;
    return block->texelSize * (((y & block->maskY) << shiftX) |
                               ((x & block->maskX) | ((x >> shiftX) << (shiftX + shiftY))) |
                               (stride * ((y >> shiftY) << shiftY)));
}
