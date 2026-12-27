#include "bytes.h"
#include "dolphin/gx.h"
#include "dolphin/gd/GDBase.h"
#include "dolphin/gd/GDTexture.h"
#include "dolphin/gx/GXDispList.h"
#include "dolphin/gx/GXFrameBuffer.h"
#include "dolphin/gx/GXVert.h"
#include "sdk/gx.h"
#include "sdk/gx_display.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <utility>

extern "C" {
void GXPeekZ(u16, u16, u32*);
void GXInitTexPreLoadRegion(GXTexRegion*, u32, u32, u32, u32);
void GXPreLoadEntireTexture(GXTexObj*, GXTexRegion*);
void GXInitTexObjUserData(GXTexObj*, void*);
void* GXGetTexObjUserData(const GXTexObj*);
}

namespace {
void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void displayGeometry() {
    using namespace awl::gx;
    configureDisplay(640, 448);
    check(display().width == 640 && display().height == 448 && display().scale() == 1,
          "The original mode changed the game's overscan-adjusted frame");
    for (const auto [aspect, width] : {std::pair{Aspect::Wide, 796u},
                                       std::pair{Aspect::Wide16x10, 716u},
                                       std::pair{Aspect::UltraWide, 1046u}}) {
        setAspect(aspect);
        const auto& view = display();
        check(view.width == width && view.height == 448 && view.margin == (width - 640) / 2 &&
                  view.contentWidth() == 640 && view.scale() == float(width) / 640,
              "Widescreen must add equal margins and preserve the center, height and pixel scale");
        GXSetViewport(view.margin, 0, 640, 448, .25f, .75f);
        std::array<float, 6> viewport{};
        {
            FullFrame transition;
            GXGetViewportv(viewport.data());
            check(viewport == std::array<float, 6>{0, 0, float(width), 448, .25f, .75f},
                  "A fade left uncovered edges or changed the depth range");
        }
        GXGetViewportv(viewport.data());
        check(viewport == std::array<float, 6>{float(view.margin), 0, 640, 448, .25f, .75f},
              "The UI still used the full viewport after a fade");
    }
    setAspect(Aspect::Original);
    check(display().width == 640 && !display().margin, "Switching back left a widescreen margin");
}

void textureSizes() {
    check(GXGetTexBufferSize(9, 7, GX_TF_I4, GX_FALSE, 0) == 64 &&
              GXGetTexBufferSize(7, 5, GX_TF_C8, GX_FALSE, 0) == 64 &&
              GXGetTexBufferSize(5, 5, GX_TF_RGBA8, GX_FALSE, 0) == 256,
          "Texture sizes did not round up to whole GX tiles");
    check(GXGetTexBufferSize(16, 16, GX_TF_CMPR, GX_TRUE, 2) == 160 &&
              GXGetTexBufferSize(16, 16, GX_TF_CMPR, GX_TRUE, 8) == 256,
          "Mip chains must include sub-tile levels through 1 by 1");
}

void preloadedTexture() {
    GXTexObj original{};
    alignas(32) std::array<u8, 64> archive{};
    for (unsigned i = 0; i < archive.size(); ++i) archive[i] = i;
    GXInitTexObj(&original, archive.data(), 4, 4, GX_TF_RGBA8, GX_REPEAT, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(&original, GX_LINEAR, GX_NEAR, 0, 2.125f, -.25f, GX_TRUE, GX_FALSE, GX_ANISO_2);
    GXTexObj loaded = original;
    GXTexRegion region{};
    GXInitTexPreLoadRegion(&region, 0x18000, 32, 0x98000, 32);
    GXPreLoadEntireTexture(&loaded, &region);
    GXInitTexObjUserData(&loaded, &region);
    const GXTexObj copy = loaded;
    check(GXGetTexObjUserData(&copy) == &region && !GXGetTexObjUserData(&original) &&
              GXGetTexObjData(&original) == archive.data() && GXGetTexObjData(&copy) != archive.data(),
          "Copying a preloaded texture lost or aliased its host pointers");
    archive.fill(0);
    const auto* texels = static_cast<const u8*>(GXGetTexObjData(&copy));
    for (unsigned i = 0; i < archive.size(); ++i) {
        check(texels[i] == i, "Preloaded texture depended on the released archive");
    }
    check(GXGetTexObjFmt(&copy) == GX_TF_RGBA8 && GXGetTexObjWrapS(&copy) == GX_REPEAT &&
              GXGetTexObjWrapT(&copy) == GX_CLAMP && GXGetTexObjMaxLOD(&copy) == 2.125f &&
              GXGetTexObjLODBias(&copy) == -.25f && GXGetTexObjMagFilt(&copy) == GX_NEAR &&
              GXGetTexObjBiasClamp(&copy) && !GXGetTexObjEdgeLOD(&copy) &&
              GXGetTexObjMaxAniso(&copy) == GX_ANISO_2,
          "Texture sampler state did not survive the by-value copy");
}

void textureLookupMode() {
    alignas(32) std::array<u8, 32> bytes{};
    GDLObj list{};
    GDInitGDLObj(&list, bytes.data(), bytes.size());
    __GDCurrentDL = &list;
    GDSetTexLookupMode(GX_TEXMAP2, GX_CLAMP, GX_CLAMP, GX_NEAR, GX_NEAR,
                       0, 4, -1.f, GX_FALSE, GX_TRUE, GX_ANISO_1);
    __GDCurrentDL = nullptr;
    check(bytes[0] == 0x61 && awl::be32(bytes, 1) == 0x8201c000 &&
              bytes[5] == 0x61 && awl::be32(bytes, 6) == 0x86004000,
          "Terrain LOD bias -1 must encode as signed -32 in bits 9 through 16");
}

void arrayCommand() {
    alignas(32) std::array<u8, 64> bytes;
    bytes.fill(0xcd);
    GDLObj list{};
    GDInitGDLObj(&list, bytes.data(), bytes.size());
    __GDCurrentDL = &list;
    const std::array<float, 9> vertices{};
    AWLGDSetArray(GX_VA_POS, vertices.data(), sizeof(vertices), 12);
    GDPadCurr32();
    __GDCurrentDL = nullptr;
    const auto address = (std::uint64_t(awl::be32(bytes, 3)) << 32) | awl::be32(bytes, 7);
    check(awl::be16(bytes, 1) == 0x10 && bytes[0] == 0x50 &&
              address == reinterpret_cast<std::uintptr_t>(vertices.data()) &&
              awl::be32(bytes, 11) == sizeof(vertices) && bytes[15] == 1 &&
              bytes[16] == 8 && bytes[17] == 0xb0 && awl::be32(bytes, 18) == 12,
          "Display list lost the host array address, size, endianness or stride");
    check(list.ptr == list.start + 32 && bytes[32] == 0xcd &&
              std::all_of(bytes.begin() + 22, bytes.begin() + 32, [](u8 b) { return b == 0; }),
          "Display list padding crossed a cache line");

    // Some terrain sections have valid array headers and no draw commands.
    __GDCurrentDL = &list;
    AWLGDSetArray(GX_VA_POS, vertices.data(), 0, 6);
    __GDCurrentDL = nullptr;
    check(list.ptr == list.start + 54 && awl::be32(bytes, 43) == 0 && awl::be32(bytes, 50) == 6,
          "Empty terrain array lost its zero byte count or stride");
}

void weatherLists() {
    alignas(32) std::array<u8, 0x8140> bytes{};
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGB, GX_RGB8, 0);
    GXBeginDisplayList(bytes.data(), bytes.size());
    for (unsigned i = 0; i < 1000; ++i) {
        GXBegin(GX_LINES, GX_VTXFMT0, 2);
        GXPosition3f32(1.f, 2.f, 3.f);
        GXWGFifo.u8 = 32;
        GXWGFifo.u8 = 32;
        GXWGFifo.u8 = 32;
        GXPosition3f32(1.f, 6.5f, 3.f);
        GXWGFifo.u8 = 0;
        GXWGFifo.u8 = 0;
        GXWGFifo.u8 = 0;
    }
    const u32 length = GXEndDisplayList();
    check(length == 33024 && bytes[0] == GX_LINES && awl::be16(bytes, 1) == 2 &&
              awl::be32(bytes, 3) == 0x3f800000 && bytes[15] == 32 && bytes[32967] == GX_LINES,
          "Rain display list lost a primitive or its big-endian vertex data");
    GXCallDisplayList(bytes.data(), length);

    GXSetVtxDesc(GX_VA_CLR0, GX_NONE);
    GXBeginDisplayList(bytes.data(), bytes.size());
    GXSetPointSize(27, GX_TO_ONE);
    GXBegin(GX_POINTS, GX_VTXFMT0, 1);
    GXPosition3f32(1.f, -2.f, 3.f);
    check(GXEndDisplayList() == 32 && bytes[0] == 0x61 && bytes[1] == 0x22 &&
              bytes[3] == 27 && bytes[5] == GX_POINTS && awl::be32(bytes, 12) == 0xc0000000 &&
              std::all_of(bytes.begin() + 20, bytes.begin() + 32, [](u8 b) { return b == 0; }),
          "Snow display list lost its point size, coordinates or padding");
}

void clearDepth() {
    alignas(32) std::array<u8, 32> copy{};
    u32 depth{};
    GXSetCopyClear({}, 0x183042);
    GXCopyDisp(copy.data(), GX_FALSE);
    GXPeekZ(320, 224, &depth);
    check(depth == GX_MAX_Z24, "A copy without clearing changed the depth buffer");
    GXCopyDisp(copy.data(), GX_TRUE);
    GXSetCopyClear({}, 0x3210);
    GXPeekZ(320, 224, &depth);
    check(depth == 0x183042, "Sky depth sample ignored the last display copy clear");
    GXCopyTex(copy.data(), GX_TRUE);
    GXPeekZ(320, 224, &depth);
    check(depth == 0x3210, "Sky depth sample ignored the last texture copy clear");
}
} // namespace

int main() try {
    displayGeometry();
    textureSizes();
    preloadedTexture();
    textureLookupMode();
    arrayCommand();
    weatherLists();
    clearDepth();
    GXSetDrawSync(0x10);
    check(GXReadDrawSync() == 0x10 && !awl::gx::stats().unsupported,
          "The original preload wait would not observe its draw token");
} catch (const std::exception& error) {
    std::cerr << "GX test failed. " << error.what() << '\n';
    return 1;
}
