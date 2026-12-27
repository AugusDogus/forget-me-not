#include "gx_internal.h"
#include "dolphin/gd/GDBase.h"
#include "dolphin/gx/GXDispList.h"
#include "dolphin/gx/GXVert.h"

#include <array>
#include <bit>
#include <cmath>
#include <numbers>

namespace {
using namespace awl::gx;

struct Format {
    GXCompCnt components;
    GXCompType type;
    u8 shift;
};
std::array<GXAttrType, GX_VA_MAX_ATTR> descriptors{};
std::array<std::array<Format, GX_VA_MAX_ATTR>, GX_MAX_VTXFMT> formats{};
u32 remaining{};

#ifndef AWL_AURORA
// Rain and snow record direct primitives and the line/point size BP register.
GDLObj recording{};
GDLObj* previousList{};
u32 linePointSize = 0x22000606;
u32 savedLinePointSize{};
#endif

unsigned attributeBytes(GXAttr attr, GXAttrType storage, Format format) {
    if (storage == GX_NONE) return 0;
    if (storage == GX_INDEX8 || storage == GX_INDEX16) {
        const bool triple = (attr == GX_VA_NBT || attr == GX_VA_NRM) && format.components == GX_NRM_NBT3;
        return (storage == GX_INDEX8 ? 1 : 2) * (triple ? 3 : 1);
    }
    if (attr < GX_VA_POS) return 1;
    if (attr == GX_VA_CLR0 || attr == GX_VA_CLR1) {
        constexpr unsigned bytes[] = {2, 3, 4, 2, 3, 4};
        if (format.type > GX_RGBA8) unsupported("GXBegin", "Invalid packed color format");
        return bytes[format.type];
    }
    constexpr unsigned bytes[] = {1, 1, 2, 2, 4};
    if (format.type > GX_F32) unsupported("GXBegin", "Invalid vertex component format");
    unsigned count = 0;
    if (attr == GX_VA_POS) count = format.components == GX_POS_XY ? 2 : 3;
    else if (attr == GX_VA_NRM || attr == GX_VA_NBT) count = format.components == GX_NRM_XYZ ? 3 : 9;
    else if (attr >= GX_VA_TEX0 && attr <= GX_VA_TEX7) count = format.components == GX_TEX_S ? 1 : 2;
    else unsupported("GXBegin", "Invalid direct vertex attribute");
    return bytes[format.type] * count;
}

Format& vertexFormat(GXVtxFmt slot, GXAttr attr) {
    if (slot >= GX_MAX_VTXFMT || attr >= GX_VA_MAX_ATTR)
        unsupported("GXSetVtxAttrFmt", "Invalid vertex format or attribute");
    return formats[slot][attr];
}
} // namespace

extern "C" {
#ifdef AWL_AURORA
decltype(GXBegin) Aurora_GXBegin;
decltype(GXEnd) Aurora_GXEnd;
decltype(GXClearVtxDesc) Aurora_GXClearVtxDesc;
decltype(GXSetVtxDesc) Aurora_GXSetVtxDesc;
decltype(GXSetVtxAttrFmt) Aurora_GXSetVtxAttrFmt;
void Aurora_GXCallDisplayList(const void*, u32);
#endif

void GXClearVtxDesc() {
    count();
    descriptors.fill(GX_NONE);
    descriptors[GX_VA_POS] = GX_DIRECT;
#ifdef AWL_AURORA
    Aurora_GXClearVtxDesc();
#endif
}
void GXSetVtxDesc(GXAttr attr, GXAttrType type) {
    count();
    if (attr >= GX_VA_MAX_ATTR || type > GX_INDEX16)
        unsupported("GXSetVtxDesc", "Invalid vertex descriptor");
    descriptors[attr] = type;
    if (attr == GX_VA_NBT) descriptors[GX_VA_NRM] = GX_NONE;
    if (attr == GX_VA_NRM) descriptors[GX_VA_NBT] = GX_NONE;
#ifdef AWL_AURORA
    Aurora_GXSetVtxDesc(attr, type);
#endif
}
void GXSetVtxDescv(GXVtxDescList* list) {
    GXClearVtxDesc();
    for (; list->attr != GX_VA_NULL; ++list) GXSetVtxDesc(list->attr, list->type);
}
void GXSetVtxAttrFmt(GXVtxFmt slot, GXAttr attr, GXCompCnt n, GXCompType type, u8 shift) {
    count();
    vertexFormat(slot, attr) = {n, type, shift};
#ifdef AWL_AURORA
    Aurora_GXSetVtxAttrFmt(slot, attr, n, type, shift);
#endif
}
void GXGetVtxAttrFmt(GXVtxFmt slot, GXAttr attr, GXCompCnt* n, GXCompType* type, u8* shift) {
    count();
    const auto format = vertexFormat(slot, attr);
    *n = format.components;
    *type = format.type;
    *shift = format.shift;
}
void GXBegin(GXPrimitive primitive, GXVtxFmt slot, u16 vertices) {
    count();
    if (remaining) unsupported("GXBegin", "The preceding primitive is incomplete");
    if (slot >= GX_MAX_VTXFMT) unsupported("GXBegin", "Invalid vertex format");
    unsigned stride = 0;
    for (unsigned i = 0; i < descriptors.size(); ++i) {
        stride += attributeBytes(GXAttr(i), descriptors[i], formats[slot][i]);
    }
    if (!stride && vertices) unsupported("GXBegin", "No active vertex attributes");
    remaining = stride * vertices;
    ++counters.draws;
    counters.vertices += vertices;
#ifdef AWL_AURORA
    if (vertices) Aurora_GXBegin(primitive, slot, vertices);
#else
    if (recording.start && vertices) {
        GDWrite_u8(u8(primitive) | u8(slot));
        GDWrite_u16(vertices);
    }
#endif
}
void AWLGXWrite(const void* value, u32 size) {
    if (size > remaining) unsupported("AWLGXWrite", "FIFO write exceeds the declared primitive");
    remaining -= size;
    counters.vertexBytes += size;
#ifdef AWL_AURORA
    renderer::write(value, size);
    // On console GXEnd is empty. Several original paths omit it entirely.
    if (!remaining) Aurora_GXEnd();
#else
    if (recording.start) {
        const auto* bytes = static_cast<const u8*>(value);
        for (u32 i = 0; i < size; ++i)
            GDWrite_u8(bytes[std::endian::native == std::endian::little ? size - 1 - i : i]);
    }
#endif
}
void GXEnd() {
    count();
    if (remaining) unsupported("GXEnd", "Incomplete primitive");
}
void GXCallDisplayList(void* data, u32 length) {
    count();
    if (remaining) unsupported("GXCallDisplayList", "The preceding primitive is incomplete");
    if (!data && length) unsupported("GXCallDisplayList", "Missing display list");
    ++counters.displayLists;
#ifdef AWL_AURORA
    if (length) Aurora_GXCallDisplayList(data, length);
#endif
}

void GXSetArray(GXAttr, const void*, u8) {
    unsupported("GXSetArray", "Use AWLGXSetArray with the vertex array size in bytes");
}
void AWLGXSetArray(GXAttr attr, const void* data, [[maybe_unused]] u32 bytes, u8 stride) {
    count();
    if ((attr != GX_VA_NBT && (attr < GX_VA_POS || attr > GX_LIGHT_ARRAY)) || !data || !stride)
        unsupported("GXSetArray", "Invalid indexed vertex array");
#ifdef AWL_AURORA
    renderer::setArray(attr, data, bytes, stride);
#endif
}
}

#ifndef AWL_AURORA
extern "C" {
void GXBeginDisplayList(void* data, u32 size) {
    if (remaining || recording.start || !size || size % 32)
        unsupported("GXBeginDisplayList", "Expected an idle FIFO and a whole number of cache lines");
    previousList = __GDCurrentDL;
    savedLinePointSize = linePointSize;
    GDInitGDLObj(&recording, data, size);
    __GDCurrentDL = &recording;
}
u32 GXEndDisplayList() {
    if (remaining || !recording.start || __GDCurrentDL != &recording)
        unsupported("GXEndDisplayList", "No complete display list is being recorded");
    GDPadCurr32();
    const u32 size = recording.ptr - recording.start;
    recording = {};
    __GDCurrentDL = previousList;
    linePointSize = savedLinePointSize;
    return size;
}
void GXSetLineWidth(u8 width, GXTexOffset offset) {
    count();
    linePointSize = (linePointSize & ~0x000700ffu) | u32(offset) << 16 | width;
    if (recording.start) GDWriteBPCmd(linePointSize);
}
void GXSetPointSize(u8 size, GXTexOffset offset) {
    count();
    linePointSize = (linePointSize & ~0x0038ff00u) | u32(offset) << 19 | u32(size) << 8;
    if (recording.start) GDWriteBPCmd(linePointSize);
}
void GXEnableTexOffsets(GXTexCoordID, GXBool, GXBool) { count(); }
void GXSetNumTexGens(u8) { count(); }
void GXSetTexCoordGen2(GXTexCoordID, GXTexGenType, GXTexGenSrc, u32, GXBool, u32) { count(); }
void GXSetTexCoordScaleManually(GXTexCoordID, GXBool, u16, u16) { count(); }
void GXSetTexCoordBias(GXTexCoordID, GXBool, GXBool) { count(); }
void GXSetTexCoordCylWrap(GXTexCoordID, GXBool, GXBool) { count(); }
void GXSetNumTevStages(u8) { count(); }
void GXSetTevOp(GXTevStageID, GXTevMode) { count(); }
void GXSetTevColorIn(GXTevStageID, GXTevColorArg, GXTevColorArg, GXTevColorArg, GXTevColorArg) { count(); }
void GXSetTevAlphaIn(GXTevStageID, GXTevAlphaArg, GXTevAlphaArg, GXTevAlphaArg, GXTevAlphaArg) { count(); }
void GXSetTevColorOp(GXTevStageID, GXTevOp, GXTevBias, GXTevScale, GXBool, GXTevRegID) { count(); }
void GXSetTevAlphaOp(GXTevStageID, GXTevOp, GXTevBias, GXTevScale, GXBool, GXTevRegID) { count(); }
void GXSetTevColor(GXTevRegID, GXColor) { count(); }
void GXSetTevColorS10(GXTevRegID, GXColorS10) { count(); }
void GXSetTevKColor(GXTevKColorID, GXColor) { count(); }
void GXSetTevKColorSel(GXTevStageID, GXTevKColorSel) { count(); }
void GXSetTevKAlphaSel(GXTevStageID, GXTevKAlphaSel) { count(); }
void GXSetTevSwapMode(GXTevStageID, GXTevSwapSel, GXTevSwapSel) { count(); }
void GXSetTevSwapModeTable(GXTevSwapSel, GXTevColorChan, GXTevColorChan, GXTevColorChan, GXTevColorChan) { count(); }
void GXSetTevOrder(GXTevStageID, GXTexCoordID, GXTexMapID, GXChannelID) { count(); }
void GXSetTevDirect(GXTevStageID) { count(); }
void GXSetTevIndirect(GXTevStageID, GXIndTexStageID, GXIndTexFormat, GXIndTexBiasSel, GXIndTexMtxID,
                      GXIndTexWrap, GXIndTexWrap, GXBool, GXBool, GXIndTexAlphaSel) { count(); }
void GXSetIndTexOrder(GXIndTexStageID, GXTexCoordID, GXTexMapID) { count(); }
void GXSetIndTexCoordScale(GXIndTexStageID, GXIndTexScale, GXIndTexScale) { count(); }
void GXSetIndTexMtx(GXIndTexMtxID, const float[2][3], s8) { count(); }
void GXSetNumIndStages(u8) { count(); }
void GXLoadPosMtxImm(float[3][4], u32) { count(); }
void GXLoadNrmMtxImm(float[3][4], u32) { count(); }
void GXLoadTexMtxImm(float[][4], u32, GXTexMtxType) { count(); }
void GXSetCurrentMtx(u32) { count(); }
void GXSetNumChans(u8) { count(); }
void GXSetChanAmbColor(GXChannelID, GXColor) { count(); }
void GXSetChanMatColor(GXChannelID, GXColor) { count(); }
void GXSetChanCtrl(GXChannelID, GXBool, GXColorSrc, GXColorSrc, u32, GXDiffuseFn, GXAttnFn) { count(); }
void GXLoadLightObjImm(GXLightObj*, GXLightID) { count(); }
}

namespace {
void setVector(GXLightObj* obj, unsigned index, float x, float y, float z) {
    obj->dummy[index] = std::bit_cast<u32>(x);
    obj->dummy[index + 1] = std::bit_cast<u32>(y);
    obj->dummy[index + 2] = std::bit_cast<u32>(z);
}
} // namespace

extern "C" {
void GXInitLightColor(GXLightObj* obj, GXColor color) {
    count();
    obj->dummy[3] = std::bit_cast<u32>(color);
}
void GXGetLightColor(const GXLightObj* obj, GXColor* color) {
    count();
    *color = std::bit_cast<GXColor>(obj->dummy[3]);
}
void GXInitLightPos(GXLightObj* obj, float x, float y, float z) {
    count();
    setVector(obj, 10, x, y, z);
}
void GXGetLightPos(const GXLightObj* obj, float* x, float* y, float* z) {
    count();
    *x = std::bit_cast<float>(obj->dummy[10]);
    *y = std::bit_cast<float>(obj->dummy[11]);
    *z = std::bit_cast<float>(obj->dummy[12]);
}
void GXInitLightDir(GXLightObj* obj, float x, float y, float z) {
    count();
    setVector(obj, 13, -x, -y, -z);
}
void GXInitSpecularDir(GXLightObj* obj, float x, float y, float z) {
    count();
    const float length = std::hypot(x, y, 1 - z);
    const float scale = length ? 1 / length : 0;
    setVector(obj, 10, -1e18f * x, -1e18f * y, -1e18f * z);
    setVector(obj, 13, -x * scale, -y * scale, (1 - z) * scale);
}
void GXInitLightAttn(GXLightObj* obj, float a, float b, float c, float d, float e, float f) {
    count();
    setVector(obj, 4, a, b, c);
    setVector(obj, 7, d, e, f);
}
void GXInitLightSpot(GXLightObj* obj, float angle, GXSpotFn mode) {
    count();
    if (angle <= 0 || angle > 90 || mode == GX_SP_OFF) return setVector(obj, 4, 1, 0, 0);
    const auto c = std::cos(angle * std::numbers::pi_v<float> / 180);
    const float k = 1 / (1 - c);
    const float d = k * k;
    switch (mode) {
    case GX_SP_FLAT: return setVector(obj, 4, -1000 * c, 1000, 0);
    case GX_SP_COS: return setVector(obj, 4, -c * k, k, 0);
    case GX_SP_COS2: return setVector(obj, 4, 0, -c * k, k);
    case GX_SP_SHARP: return setVector(obj, 4, c * (c - 2) * d, 2 * d, -d);
    case GX_SP_RING1: return setVector(obj, 4, -4 * d * c, 4 * (1 + c) * d, -4 * d);
    case GX_SP_RING2: return setVector(obj, 4, 1 - 2 * c * c * d, 4 * c * d, -2 * d);
    default: unsupported("GXInitLightSpot", "Invalid spot function");
    }
}
void GXInitLightDistAttn(GXLightObj* obj, float distance, float brightness, GXDistAttnFn mode) {
    count();
    if (distance <= 0 || brightness <= 0 || brightness >= 1 || mode == GX_DA_OFF)
        return setVector(obj, 7, 1, 0, 0);
    const float k = (1 - brightness) / (brightness * distance);
    switch (mode) {
    case GX_DA_GENTLE: return setVector(obj, 7, 1, k, 0);
    case GX_DA_MEDIUM: return setVector(obj, 7, 1, k / 2, k / (2 * distance));
    case GX_DA_STEEP: return setVector(obj, 7, 1, 0, k / distance);
    default: unsupported("GXInitLightDistAttn", "Invalid distance attenuation function");
    }
}
}
#endif
