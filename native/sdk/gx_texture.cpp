#include "gx_internal.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cstring>
#include <utility>

namespace {
using namespace awl::gx;

static_assert(sizeof(Texture) == sizeof(GXTexObj));

Texture read(const GXTexObj* obj) {
    count();
    return std::bit_cast<Texture>(*obj);
}

void store(GXTexObj* obj, Texture texture) { *obj = std::bit_cast<GXTexObj>(texture); }

GXTexRegionCallback textureRegion{};
GXTlutRegionCallback paletteRegion{};

// The source archive is released after preloading. Keep a contiguous copy
// per even-bank address, with a second slot for the odd tiles of RGBA/mips.
constexpr u32 tmemSize = 1024 * 1024;
alignas(32) std::array<u8, 2 * tmemSize> preloaded;

struct Tile { unsigned width, height, bytes; };
Tile tile(u32 format) {
    switch (format) {
    case GX_TF_I4: case GX_TF_C4: case GX_TF_CMPR: case GX_CTF_R4: case GX_CTF_Z4:
        return {8, 8, 32};
    case GX_TF_I8: case GX_TF_IA4: case GX_TF_C8: case GX_TF_Z8: case GX_CTF_RA4:
    case GX_TF_A8: case GX_CTF_R8: case GX_CTF_G8: case GX_CTF_B8: case GX_CTF_Z8M: case GX_CTF_Z8L:
        return {8, 4, 32};
    case GX_TF_IA8: case GX_TF_RGB565: case GX_TF_RGB5A3: case GX_TF_C14X2: case GX_TF_Z16:
    case GX_CTF_RA8: case GX_CTF_RG8: case GX_CTF_GB8: case GX_CTF_Z16L:
        return {4, 4, 32};
    case GX_TF_RGBA8: case GX_TF_Z24X8:
        return {4, 4, 64};
    default:
        unsupported("GXGetTexBufferSize", "Unknown tiled texture format");
    }
}
} // namespace

extern "C" {
u32 GXGetTexBufferSize(u16 width, u16 height, u32 format, GXBool mipmap, u8 levels) {
    count();
    const auto block = tile(format);
    u32 size = 0;
    if (!mipmap) levels = 1;
    for (unsigned i = 0; i < levels; ++i) {
        const auto columns = (width + block.width - 1) / block.width;
        const auto rows = (height + block.height - 1) / block.height;
        size += columns * rows * block.bytes;
        if (width == 1 && height == 1) break;
        width = std::max(1, width / 2);
        height = std::max(1, height / 2);
    }
    return size;
}

void GXInitTexObj(GXTexObj* obj, const void* data, u16 width, u16 height, u32 format,
                  GXTexWrapMode s, GXTexWrapMode t, GXBool mipmap) {
    count();
    if (format > 255) unsupported("GXInitTexObj", "Invalid texture format");
    const auto edge = std::max(width, height);
    const bool indexed = format >= GX_TF_C4 && format <= GX_TF_C14X2;
    const auto filter = !mipmap ? GX_LINEAR : indexed ? GX_LIN_MIP_NEAR : GX_LIN_MIP_LIN;
    const u8 maxLOD = mipmap && edge ? 16 * (std::bit_width(edge) - 1) : 0;
    store(obj, {data, nullptr, width, height, u8(format), u8(s), u8(t), mipmap,
                u8(filter), GX_LINEAR, 0, maxLOD, 0, 2, 0});
}
void GXInitTexObjCI(GXTexObj* obj, const void* data, u16 width, u16 height, GXCITexFmt format,
                    GXTexWrapMode s, GXTexWrapMode t, GXBool mipmap, u32 tlut) {
    if (tlut > 0xffff) unsupported("GXInitTexObjCI", "Palette ID exceeds the texture object range");
    GXInitTexObj(obj, data, width, height, format, s, t, mipmap);
    auto texture = read(obj);
    texture.tlut = tlut;
    store(obj, texture);
}
void GXInitTexObjData(GXTexObj* obj, const void* data) {
    auto texture = read(obj);
    texture.data = data;
    store(obj, texture);
}
void GXInitTexObjUserData(GXTexObj* obj, void* data) {
    auto texture = read(obj);
    texture.user = data;
    store(obj, texture);
}
void GXInitTexObjWrapMode(GXTexObj* obj, GXTexWrapMode s, GXTexWrapMode t) {
    auto texture = read(obj);
    texture.wrapS = s;
    texture.wrapT = t;
    store(obj, texture);
}
void GXInitTexObjFilter(GXTexObj* obj, GXTexFilter min, GXTexFilter mag) {
    auto texture = read(obj);
    texture.minFilter = min;
    texture.magFilter = mag;
    store(obj, texture);
}
void GXInitTexObjLOD(GXTexObj* obj, GXTexFilter min, GXTexFilter mag, float minLOD, float maxLOD,
                     float bias, GXBool clamp, GXBool edge, GXAnisotropy aniso) {
    auto texture = read(obj);
    texture.minFilter = min;
    texture.magFilter = mag;
    texture.minLOD = u8(std::clamp(minLOD, 0.f, 10.f) * 16);
    texture.maxLOD = u8(std::clamp(maxLOD, 0.f, 10.f) * 16);
    texture.bias = s8(std::clamp(bias, -4.f, 3.99f) * 32);
    texture.flags = clamp | (edge << 1) | (aniso << 2);
    store(obj, texture);
}

void* GXGetTexObjData(const GXTexObj* obj) { return const_cast<void*>(read(obj).data); }
void* GXGetTexObjUserData(const GXTexObj* obj) { return read(obj).user; }
GXTexFmt GXGetTexObjFmt(const GXTexObj* obj) { return GXTexFmt(read(obj).format); }
u16 GXGetTexObjHeight(const GXTexObj* obj) { return read(obj).height; }
u16 GXGetTexObjWidth(const GXTexObj* obj) { return read(obj).width; }
GXBool GXGetTexObjMipMap(const GXTexObj* obj) { return read(obj).mipmap; }
GXTexWrapMode GXGetTexObjWrapS(const GXTexObj* obj) { return GXTexWrapMode(read(obj).wrapS); }
GXTexWrapMode GXGetTexObjWrapT(const GXTexObj* obj) { return GXTexWrapMode(read(obj).wrapT); }
GXTexFilter GXGetTexObjMinFilt(const GXTexObj* obj) { return GXTexFilter(read(obj).minFilter); }
GXTexFilter GXGetTexObjMagFilt(const GXTexObj* obj) { return GXTexFilter(read(obj).magFilter); }
float GXGetTexObjMinLOD(const GXTexObj* obj) { return read(obj).minLOD / 16.f; }
float GXGetTexObjMaxLOD(const GXTexObj* obj) { return read(obj).maxLOD / 16.f; }
float GXGetTexObjLODBias(const GXTexObj* obj) { return read(obj).bias / 32.f; }
GXBool GXGetTexObjBiasClamp(const GXTexObj* obj) { return read(obj).flags & 1; }
GXBool GXGetTexObjEdgeLOD(const GXTexObj* obj) { return (read(obj).flags >> 1) & 1; }
GXAnisotropy GXGetTexObjMaxAniso(const GXTexObj* obj) { return GXAnisotropy(read(obj).flags >> 2); }

void GXInitTexCacheRegion(GXTexRegion* region, GXBool split, u32 even, GXTexCacheSize evenSize,
                          u32 odd, GXTexCacheSize oddSize) {
    count();
    *region = {{even, evenSize, odd, u32(oddSize) | (u32(split) << 31)}};
}
void GXInitTexPreLoadRegion(GXTexRegion* region, u32 even, u32 evenSize, u32 odd, u32 oddSize) {
    count();
    *region = {{even, evenSize, odd, oddSize}};
}
void GXInitTlutRegion(GXTlutRegion* region, u32 address, GXTlutSize size) {
    count();
    *region = {{address, size}};
}
GXTexRegionCallback GXSetTexRegionCallback(GXTexRegionCallback callback) {
    count();
    return std::exchange(textureRegion, callback);
}
GXTlutRegionCallback GXSetTlutRegionCallback(GXTlutRegionCallback callback) {
    count();
    return std::exchange(paletteRegion, callback);
}
void GXInitTlutObj(GXTlutObj* obj, const void* data, GXTlutFmt format, u16 entries) {
    count();
    const auto pointer = std::bit_cast<std::uintptr_t>(data);
    *obj = {{u32(pointer), u32(pointer >> 32), u32(format) << 16 | entries}};
}
void GXLoadTlut(const GXTlutObj* obj, u32 index) {
    count();
    if (paletteRegion) paletteRegion(index);
#ifdef AWL_AURORA
    const auto address = std::uintptr_t(obj->dummy[1]) << 32 | obj->dummy[0];
    renderer::loadPalette(reinterpret_cast<const void*>(address), obj->dummy[2] >> 16, u16(obj->dummy[2]), index);
#else
    (void)obj;
#endif
}
void GXPreLoadEntireTexture(GXTexObj* obj, GXTexRegion* region) {
    auto texture = read(obj);
    const auto [even, evenSize, odd, oddSize] = region->dummy;
    const auto bytes = GXGetTexBufferSize(texture.width, texture.height, texture.format, texture.mipmap,
                                         1 + texture.maxLOD / 16);
    if (!texture.data || even >= tmemSize || evenSize > tmemSize - even ||
        odd >= tmemSize || oddSize > tmemSize - odd || oddSize > evenSize || bytes > evenSize + oddSize)
        unsupported("GXPreLoadEntireTexture", "Texture does not fit the reserved TMEM banks");
    auto* destination = preloaded.data() + 2 * even;
    std::memmove(destination, texture.data, bytes);
    texture.data = destination;
    store(obj, texture);
}
void GXInvalidateTexRegion(const GXTexRegion*) { count(); }
void GXLoadTexObjPreLoaded(GXTexObj* obj, GXTexRegion*, GXTexMapID map) {
    if (map >= GX_MAX_TEXMAP) unsupported("GXLoadTexObjPreLoaded", "Invalid texture map");
    count();
    ++counters.textures;
#ifdef AWL_AURORA
    renderer::loadTexture(read(obj), map);
#else
    (void)obj;
#endif
}
void GXLoadTexObj(GXTexObj* obj, GXTexMapID map) {
    if (map >= GX_MAX_TEXMAP) unsupported("GXLoadTexObj", "Invalid texture map");
    GXLoadTexObjPreLoaded(obj, textureRegion ? textureRegion(obj, map) : nullptr, map);
}
}
