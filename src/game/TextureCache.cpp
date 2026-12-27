#include "game/TextureCache.h"
#include "dolphin/os.h"
#include "dolphin/gx/GXGet.h"
#include "game/TextureBlocks.h"

static GXTexRegion regions[6][8];
static GXTlutRegion tlut;
static GXTexRegionCallback previousCallback;

// TMEM addresses for the eight texture maps. Each occupied bank uses 32 KiB.
const u32 regular[8] = {0, 0x08000, 0x10000, 0, 0, 0x08000, 0x10000, 0x18000};
const u32 mipEven[8] = {0, 0x88000, 0x10000, 0x80000, 0, 0x88000, 0x10000, 0x98000};
const u32 mipOdd[8] = {0x80000, 0x08000, 0x90000, 0, 0x80000, 0x08000, 0x90000, 0x18000};
const u32 indexed[8] = {0, 0x08000, 0x10000, 0x18000, 0, 0x08000, 0x10000, 0x18000};
const u32 indexedMipEven[8] = {0, 0x10000, 0, 0x10000, 0, 0x10000, 0, 0x10000};
const u32 indexedMipOdd[8] = {0x08000, 0x18000, 0x08000, 0x18000, 0x08000, 0x18000, 0x08000, 0x18000};
const u32 rgbaEven[8] = {0, 0x08000, 0x10000, 0, 0, 0x08000, 0x10000, 0x18000};
const u32 rgbaOdd[8] = {0x80000, 0x88000, 0x90000, 0x80000, 0x80000, 0x88000, 0x90000, 0x98000};
const u32 rgbaMipEven[8] = {0, 0x90000, 0, 0x90000, 0, 0x90000, 0, 0x90000};
const u32 rgbaMipOdd[8] = {0x80000, 0x10000, 0x80000, 0x10000, 0x80000, 0x10000, 0x80000, 0x10000};

void TextureCacheLayout(GXTexMapID map, int type, GXBool* split, u32* even,
                        GXTexCacheSize* evenSize, u32* odd, GXTexCacheSize* oddSize);

enum CacheLayout { Standard, Indexed, Rgba8, MipStandard, MipIndexed, MipRgba8 };

static inline int CacheType(u32 format, GXBool mipmap) {
    int type;
    switch (format) {
    default:
        type = Standard;
        break;
    case GX_TF_C4:
    case GX_TF_C8:
    case GX_TF_C14X2:
        type = Indexed;
        break;
    case GX_TF_RGBA8:
        type = Rgba8;
        break;
    }
    return type + (mipmap ? 3 : 0);
}

GXTexRegion* TextureRegion(const GXTexObj* obj, GXTexMapID map) {
    u32 format = GXGetTexObjFmt(obj);
    GXBool mipmap = GXGetTexObjMipMap(obj);
    return &regions[CacheType(format, mipmap)][map];
}

GXTlutRegion* TlutRegion(u32) {
    return &tlut;
}

static inline void SetupRegions() {
    int map;
    int type;
    GXTexRegion* row;
    for (type = 0; type < 6; ++type) {
        row = regions[type];
        for (map = 0; map < 8; ++map) {
            GXBool split;
            u32 even;
            GXTexCacheSize evenSize;
            u32 odd;
            GXTexCacheSize oddSize;
            TextureCacheLayout(static_cast<GXTexMapID>(map), type, &split, &even, &evenSize, &odd,
                               &oddSize);
            GXInitTexCacheRegion(&row[map], split, even, evenSize, odd, oddSize);
        }
    }
}

void InitTextureCache() {
    previousCallback = GXSetTexRegionCallback(0);
    GXSetTexRegionCallback(previousCallback);
    SetupRegions();
    GXInitTlutRegion(&tlut, 0x98000, GX_TLUT_256);
    GXSetTexRegionCallback(TextureRegion);
    GXSetTlutRegionCallback(TlutRegion);
}

GXTexRegion* PreloadRegion() {
    return 0;
}

void GetTextureCache(GXTexMapID map, u32 format, GXBool mipmap, GXBool* split,
                     u32* even, GXTexCacheSize* evenSize, u32* odd, GXTexCacheSize* oddSize) {
    TextureCacheLayout(map, CacheType(format, mipmap), split, even, evenSize, odd, oddSize);
}

void GetTlutCache(u32, u32* address, GXTlutSize* size) {
    OSReport("used palette\n");
    *address = 0x98000;
    *size = GX_TLUT_256;
}

void TextureCacheLayout(GXTexMapID map, int type, GXBool* split, u32* even,
                        GXTexCacheSize* evenSize, u32* odd, GXTexCacheSize* oddSize) {
    switch (type) {
    default:
    case Standard:
        *even = regular[map];
        *evenSize = GX_TEXCACHE_32K;
        *odd = 0;
        *oddSize = GX_TEXCACHE_NONE;
        *split = GX_FALSE;
        break;
    case MipStandard:
        *even = mipEven[map];
        *evenSize = GX_TEXCACHE_32K;
        *odd = mipOdd[map];
        *oddSize = GX_TEXCACHE_32K;
        *split = GX_FALSE;
        break;
    case Indexed:
        *even = indexed[map];
        *evenSize = GX_TEXCACHE_32K;
        *odd = 0;
        *oddSize = GX_TEXCACHE_NONE;
        *split = GX_FALSE;
        break;
    case MipIndexed:
        *even = indexedMipEven[map];
        *evenSize = GX_TEXCACHE_32K;
        *odd = indexedMipOdd[map];
        *oddSize = GX_TEXCACHE_32K;
        *split = GX_FALSE;
        break;
    case Rgba8:
        *even = rgbaEven[map];
        *evenSize = GX_TEXCACHE_32K;
        *odd = rgbaOdd[map];
        *oddSize = GX_TEXCACHE_32K;
        *split = GX_FALSE;
        break;
    case MipRgba8:
        *even = rgbaMipEven[map];
        *evenSize = GX_TEXCACHE_32K;
        *odd = rgbaMipOdd[map];
        *oddSize = GX_TEXCACHE_32K;
        *split = GX_TRUE;
        break;
    }
}
