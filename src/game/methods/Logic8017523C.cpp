#include "game/Memory.h"
#include "game/Preload.h"
#include "dolphin/gx/GXGet.h"

extern "C" {
s32 GetPreloadBankFreeSpace(const PreloadBank* bank);
u32 AllocatePreloadBankSpace(PreloadBank* bank, u32 size);
void GXInitTexPreLoadRegion(GXTexRegion* region, u32 even, u32 evenSize, u32 odd, u32 oddSize);
void GXPreLoadEntireTexture(GXTexObj* obj, GXTexRegion* region);
void GXInitTexObjUserData(GXTexObj* obj, void* data);
}

static inline u32 EvenSize(u16 width, u16 height, u32 format, GXBool mipmap) {
    u32 level;
    u32 size;
    if (format == GX_TF_RGBA8) {
        size = GXGetTexBufferSize(width, height, format, mipmap, 8) / 2;
    } else if (!mipmap) {
        size = GXGetTexBufferSize(width, height, format, GX_FALSE, 0);
    } else {
        size = 0;
        for (level = 0; level <= 7; level += 2) {
            size += GXGetTexBufferSize(width, height, format, GX_FALSE, 1);
            width >>= 2;
            height >>= 2;
        }
    }
    return size;
}

static inline u32 OddSize(u16 width, u16 height, u32 format, GXBool mipmap) {
    u32 evenSize = EvenSize(width, height, format, mipmap);
    return GXGetTexBufferSize(width, height, format, mipmap, 8) - evenSize;
}

static inline PreloadManager* GetPreloadManager() {
    return gPreloadManager;
}

static inline void LoadTexture(PreloadTexture* self, PreloadManager* manager) {
    u16 width;
    u16 height;
    GXTexFmt format;
    GXBool mipmap;
    width = GXGetTexObjWidth(&self->texture);
    height = GXGetTexObjHeight(&self->texture);
    format = GXGetTexObjFmt(&self->texture);
    mipmap = GXGetTexObjMipMap(&self->texture);
    GXGetTexObjMaxLOD(&self->texture);
    u32 evenSize = EvenSize(width, height, format, mipmap);
    u32 oddSize = OddSize(width, height, format, mipmap);
    PreloadBank* even;
    PreloadBank* odd;
    if (GetPreloadBankFreeSpace(&manager->banks[0]) >= GetPreloadBankFreeSpace(&manager->banks[1])) {
        even = &manager->banks[0];
        odd = &manager->banks[1];
    } else {
        even = &manager->banks[1];
        odd = &manager->banks[0];
    }
    if (evenSize > GetPreloadBankFreeSpace(even) || oddSize > GetPreloadBankFreeSpace(odd)) {
        if (oddSize <= GetPreloadBankFreeSpace(even) && evenSize <= GetPreloadBankFreeSpace(odd)) {
            PreloadBank* other = even;
            even = odd;
            odd = other;
        }
    }
    u32 evenAddr = evenSize ? AllocatePreloadBankSpace(even, evenSize) : 0;
    u32 oddAddr = oddSize ? AllocatePreloadBankSpace(odd, oddSize) : 0;
    GXInitTexPreLoadRegion(&self->region, evenAddr, evenSize, oddAddr, oddSize);
    GXPreLoadEntireTexture(&self->texture, &self->region);
    GXInitTexObjUserData(&self->texture, &self->region);
    self->even = evenAddr;
    self->odd = oddAddr;
}

extern "C" void PreloadTextureObject(PreloadTexture* self, const GXTexObj* image) {
    PreloadManager* manager = GetPreloadManager();
    self->texture = *image;
    LoadTexture(self, manager);
}
