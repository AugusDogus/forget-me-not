#include "gx_internal.h"

#include <bit>
#include <cstring>

// Use the game's SDK command encoders. StateConvert.cpp provides its own
// GDSetVtxAttrFmtv. Physical-address commands need the extended host forms below.
using Mtx44 = f32[4][4];
static u32 physicalAddress(const void*) {
    awl::gx::unsupported("GD", "A physical address cannot represent host memory");
}
#define __cntlzw(v) std::countl_zero(u32(v))
#define ASSERTMSGLINE(n, test, reason) do { if (!(test)) awl::gx::unsupported("GD", reason); } while (0)
#define AWL_STATE_CONVERT 1
#define OSCachedToPhysical(ptr) physicalAddress(ptr)
#include <gd/GDGeometry.c>
#include <gd/GDLight.c>
#include <gd/GDTev.c>
#include <gd/GDTexture.c>
#include <gd/GDTransform.c>
#undef OSCachedToPhysical
#undef AWL_STATE_CONVERT
#undef ASSERTMSGLINE
#undef __cntlzw

namespace {
using namespace awl::gx;
GDOverflowCb overflowCallback{};

// Aurora extends the big-endian GX stream with 64-bit addresses and array
// lengths. Keep both backends on the same wire format.
constexpr u8 extension = 0x50;
constexpr u16 arrayBase = 0x10, loadTexture = 0x30, loadPalette = 0x31;
void hostCommand(u16 command, u32 payload) {
    GDOverflowCheck(3 + payload);
    GDWrite_u8(extension);
    GDWrite_u16(command);
}
void writeAddress(const void* address) {
    const auto value = reinterpret_cast<std::uintptr_t>(address);
    GDWrite_u32(value >> 32);
    GDWrite_u32(value);
}
} // namespace

extern "C" {
GDLObj* __GDCurrentDL{};

void GDInitGDLObj(GDLObj* list, void* data, u32 size) {
    count();
    if (!list || !data) unsupported("GDInitGDLObj", "Missing display list storage");
    auto* start = static_cast<u8*>(data);
    *list = {start, size, start, start + size};
}
void GDSetOverflowCallback(GDOverflowCb callback) { overflowCallback = callback; }
GDOverflowCb GDGetOverflowCallback() { return overflowCallback; }
void GDOverflowed() {
    if (overflowCallback) overflowCallback();
    unsupported("GDOverflowed", "Display list exceeds its allocated command buffer");
}
void GDPadCurr32() {
    count();
    if (!__GDCurrentDL) unsupported("GDPadCurr32", "No display list in progress");
    const u32 used = __GDCurrentDL->ptr - __GDCurrentDL->start;
    const u32 padding = (32 - (used & 31)) & 31;
    if (padding > __GDCurrentDL->length - used) GDOverflowed();
    std::memset(__GDCurrentDL->ptr, 0, padding);
    __GDCurrentDL->ptr += padding;
}
void GDFlushCurrToMem() { count(); }
void AWLGDSetArray(GXAttr attr, const void* data, u32 bytes, u8 stride) {
    count();
    if (attr == GX_VA_NBT) attr = GX_VA_NRM;
    // Empty terrain sections still bind arrays, with no draw commands.
    if (attr < GX_VA_POS || attr > GX_LIGHT_ARRAY || !data || !stride)
        unsupported("GDSetArray", "Invalid indexed vertex array");
    const u8 index = attr - GX_VA_POS;
    hostCommand(arrayBase + index, 13);
    writeAddress(data);
    GDWrite_u32(bytes);
    GDWrite_u8(std::endian::native == std::endian::little);
    GDWriteCPCmd(CP_REG_ARRAYSTRIDE_ID + index, stride);
}
void AWLGDSetTexture(GXTexMapID map, const void* data, u16 width, u16 height, u32 format, GXBool mipmap) {
    count();
    if (map >= GX_MAX_TEXMAP || !data || !width || !height)
        unsupported("GDSetTexImgPtr", "Invalid texture binding");
    hostCommand(loadTexture, 34);
    GDWrite_u8(map);
    writeAddress(data);
    GDWrite_u32(width);
    GDWrite_u32(height);
    GDWrite_u32(format);
    GDWrite_u32(0); // The game uses one shared palette slot.
    GDWrite_u8(mipmap);
    GDWrite_u32(0); // No persistent texture object ID or version.
    GDWrite_u32(0);
}
void AWLGDLoadTlut(const void* data, GXTlutFmt format, u16 entries) {
    count();
    if (!data || !entries) unsupported("GDLoadTlut", "Empty texture palette");
    hostCommand(loadPalette, 23);
    GDWrite_u8(0);
    writeAddress(data);
    GDWrite_u32(format);
    GDWrite_u16(entries);
    GDWrite_u32(0);
    GDWrite_u32(0);
}
}
