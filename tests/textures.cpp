#include <cassert>
#include <cstdint>
#include <cstring>
#include <set>

#include "game/DisplayList.h"
#include "game/GplModifier.h"
#include "game/TextureCache.h"
#include "game/TevSetup.h"
#include "dolphin/gx/GXGet.h"

// Keep the hardware-facing state separate from the texture palette under test.
static TextureHeader current;
static GXBool mipmap;
static GXTlutRegionCallback paletteRegion;
static GXTexRegionCallback imageRegion;
static std::set<GXTexRegion*> regions;
static GXTlutRegion* tlut;
static unsigned loaded, indexed;
static GXTexMapID loadedMap;

extern "C" {
void GXInitTexObj(GXTexObj*, const void* data, u16 width, u16 height, u32 format,
                  GXTexWrapMode s, GXTexWrapMode t, GXBool mip) {
    current.width = width;
    current.height = height;
    current.data = const_cast<void*>(data);
    current.format = format;
    current.wrapS = s;
    current.wrapT = t;
    mipmap = mip;
}
void GXInitTexObjCI(GXTexObj* obj, const void* data, u16 width, u16 height, GXCITexFmt format,
                    GXTexWrapMode s, GXTexWrapMode t, GXBool mip, u32 table) {
    assert(table == 0);
    GXInitTexObj(obj, data, width, height, format, s, t, mip);
}
void GXInitTexObjLOD(GXTexObj*, GXTexFilter min, GXTexFilter mag, f32 lo, f32 hi, f32 bias,
                     GXBool clamp, GXBool edge, GXAnisotropy aniso) {
    assert(!clamp && aniso == GX_ANISO_1);
    current.minFilter = min;
    current.magFilter = mag;
    current.minLod = lo;
    current.maxLod = hi;
    current.lodBias = bias;
    current.edgeLod = edge;
}
void GXInitTlutObj(GXTlutObj*, const void* data, GXTlutFmt format, u16 entries) {
    assert(data && format == GX_TL_RGB565 && entries == 256);
}
void GXLoadTlut(const GXTlutObj*, u32 id) {
    assert(id == 0 && paletteRegion(id) == tlut);
    ++indexed;
}
void GXLoadTexObj(GXTexObj* obj, GXTexMapID id) {
    assert(regions.count(imageRegion(obj, id)));
    ++loaded;
    loadedMap = id;
}
GXTexWrapMode GXGetTexObjWrapS(const GXTexObj*) { return current.wrapS; }
GXTexWrapMode GXGetTexObjWrapT(const GXTexObj*) { return current.wrapT; }
GXTexFilter GXGetTexObjMinFilt(const GXTexObj*) { return current.minFilter; }
GXTexFilter GXGetTexObjMagFilt(const GXTexObj*) { return current.magFilter; }
GXBool GXGetTexObjMipMap(const GXTexObj*) { return mipmap; }
GXTexFmt GXGetTexObjFmt(const GXTexObj*) { return static_cast<GXTexFmt>(current.format); }
u16 GXGetTexObjWidth(const GXTexObj*) { return current.width; }
u16 GXGetTexObjHeight(const GXTexObj*) { return current.height; }
f32 GXGetTexObjMinLOD(const GXTexObj*) { return current.minLod; }
f32 GXGetTexObjMaxLOD(const GXTexObj*) { return current.maxLod; }
f32 GXGetTexObjLODBias(const GXTexObj*) { return current.lodBias; }
GXBool GXGetTexObjBiasClamp(const GXTexObj*) { return GX_FALSE; }
GXBool GXGetTexObjEdgeLOD(const GXTexObj*) { return current.edgeLod; }
GXAnisotropy GXGetTexObjMaxAniso(const GXTexObj*) { return GX_ANISO_1; }

void GXInitTexCacheRegion(GXTexRegion* region, GXBool split, u32 even, GXTexCacheSize evenSize,
                          u32 odd, GXTexCacheSize oddSize) {
    assert(evenSize == GX_TEXCACHE_32K && (oddSize == GX_TEXCACHE_32K || oddSize == GX_TEXCACHE_NONE));
    assert(!(even & 0x7FFF) && !(odd & 0x7FFF));
    assert(regions.insert(region).second);
    region->dummy[0] = even;
    region->dummy[1] = odd;
    region->dummy[2] = split;
    region->dummy[3] = oddSize;
}
void GXInitTlutRegion(GXTlutRegion* region, u32 address, GXTlutSize size) {
    assert(address == 0x98000 && size == GX_TLUT_256);
    tlut = region;
}
GXTexRegionCallback GXSetTexRegionCallback(GXTexRegionCallback next) {
    GXTexRegionCallback previous = imageRegion;
    imageRegion = next;
    return previous;
}
GXTlutRegionCallback GXSetTlutRegionCallback(GXTlutRegionCallback next) {
    GXTlutRegionCallback previous = paletteRegion;
    paletteRegion = next;
    return previous;
}
}

static u32 bp(const u8* list, u32 i, u8 reg) {
    const u8* p = list + 5 * i;
    assert(p[0] == 0x61 && p[1] == reg);
    return (p[2] << 16) | (p[3] << 8) | p[4];
}

void checkTextureList(const GplModifier& item) {
    const TextureHeader& image = *item.texture->image;
    const u8* p = reinterpret_cast<const u8*>(item.list.words);
    assert(p && item.list.length == 64 && !item.texture->clut);
    u32 map = (item.command->value >> 13) & 7;
    u32 reg = (map & 3) + (map >= 4 ? 32 : 0);
    assert((bp(p, 0, 0x80 + reg) & 15) == u32(image.wrapS | (image.wrapT << 2)));
    assert(bp(p, 1, 0x84 + reg) == u32((image.maxLod << 12) | (image.minLod << 4)));
    assert(bp(p, 2, 0xFE) == 0x03FFFF);
    const u32 width = image.width - 1;
    const u32 height = image.height - 1;
    assert(bp(p, 3, 0x30 + 2 * map) == width && bp(p, 4, 0x31 + 2 * map) == height);
    assert(bp(p, 5, 0x88 + reg) == (width | (height << 10) | (image.format << 20)));
    // The host address only stands in for the GameCube physical pointer.
    assert(bp(p, 6, 0x94 + reg) == ((reinterpret_cast<uintptr_t>(image.data) >> 5) & 0xFFFFF));
    assert((bp(p, 7, 0x8C + reg) >> 15) == 27);
    u32 end = 40;
    if (image.minLod != image.maxLod || image.format == GX_TF_RGBA8) {
        assert((bp(p, 8, 0x90 + reg) >> 15) == 27);
        end = 45;
    }
    for (u32 i = end; i < item.list.length; ++i) {
        assert(!p[i]);
    }
}

void checkTextures() {
    InitTextureCache();
    assert(!PreloadRegion() && regions.size() == 48 && tlut && imageRegion && paletteRegion);
    GXTexObj obj = {};
    std::set<GXTexRegion*> visited;
    for (u32 format : {u32(GX_TF_CMPR), u32(GX_TF_C8), u32(GX_TF_RGBA8)}) {
        current.format = format;
        for (mipmap = 0; mipmap < 2; ++mipmap) {
            for (int i = 0; i < 8; ++i) {
                GXTexMapID map = static_cast<GXTexMapID>(i);
                GXTexRegion* region = imageRegion(&obj, map);
                assert(regions.count(region) && visited.insert(region).second);
                assert(region->dummy[2] == (mipmap && format == GX_TF_RGBA8));
                assert((region->dummy[3] == GX_TEXCACHE_32K) == (mipmap || format == GX_TF_RGBA8));
            }
        }
    }
    assert(visited == regions);

    alignas(32) u8 data[32] = {};
    TextureHeader header = {32, 64, GX_TF_CMPR, data, GX_REPEAT, GX_CLAMP, GX_LIN_MIP_LIN,
                            GX_LINEAR, 0.5f, GX_TRUE, 0, 2, true};
    TextureEntry entry = {&header, nullptr};
    TexturePalette palette = {0xFFFFFFFF, 1, &entry};
    GplCommand command = {1, 4, 0, {5u << 13}, nullptr, 0};
    alignas(32) u32 buffer[16] = {};
    GplModifier modifier = {&command, nullptr, {buffer, 0}, nullptr};
    SectionModifiers section = {{}, 1, &modifier};
    ModifierSequence sequence = {1, &section};
    GplResource resource = {};
    resource.modifiers = &sequence;
    resource.Bind(4, &palette);
    assert(modifier.texture == &entry);
    checkTextureList(modifier);
    resource.Bind(4, &entry);
    checkTextureList(modifier);
    InitTexture(&obj, &entry);
    resource.BindPreloaded(2, &obj, 0, 0);
    checkTextureList(modifier);
    resource.BindPreloaded(4, &obj, 0x8000, 0x88000);
    const u8* p = reinterpret_cast<const u8*>(buffer);
    assert(modifier.list.length == 64 && bp(p, 6, 0xAD) == (0x200000 | 0x400));
    assert(bp(p, 7, 0xB1) == 0x4400);
    ResetTexCoordScales();
    LoadOverrideTexture(&entry, GX_TEXMAP5, command.value);
    assert(loaded == 1 && !indexed && loadedMap == GX_TEXMAP5);
    assert(mipmap && current.data == data && current.lodBias == 0.5f && current.maxLod == 2);
    TextureClut clut = {256, true, 0, GX_TL_RGB565, data};
    entry.clut = &clut;
    header.format = GX_TF_C8;
    header.maxLod = 0;
    LoadOverrideTexture(&entry, GX_TEXMAP1, command.value);
    assert(loaded == 2 && indexed == 1 && loadedMap == GX_TEXMAP1 && !mipmap);
    RestoreTexCoordScales();
}
