#include "gx_internal.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <utility>

namespace awl::gx {
Stats counters;

Stats stats() { return counters; }

namespace {
Aspect aspect = Aspect::Original;
Display picture{640, 448, 0};

unsigned sideMargin(unsigned width, unsigned height) {
    // Use whole pixels on both sides so the original image remains aligned.
    auto margin = [&](unsigned across, unsigned down) {
        const auto target = (height * across + down) / (2 * down);
        return std::max(target, width / 2) - width / 2;
    };
    switch (aspect) {
    case Aspect::Original: return 0;
    case Aspect::Wide: return margin(16, 9);
    case Aspect::Wide16x10: return margin(16, 10);
    case Aspect::UltraWide: return margin(21, 9);
    }
    unsupported("setAspect", "Unknown display aspect ratio");
}
} // namespace

const Display& display() { return picture; }

FullFrame::FullFrame() {
    if (!picture.margin) return;
    GXGetViewportv(previous);
    GXSetViewport(0, 0, picture.width, picture.height, previous[4], previous[5]);
}

FullFrame::~FullFrame() {
    if (!picture.margin) return;
    GXSetViewport(previous[0], previous[1], previous[2], previous[3], previous[4], previous[5]);
}

void configureDisplay(std::uint16_t width, std::uint16_t height) {
    const auto margin = sideMargin(width, height);
    picture = {width + 2 * margin, height, margin};
#ifdef AWL_AURORA
    renderer::resize(picture);
#endif
}

void setAspect(Aspect value) {
    if (aspect == value) return;
    aspect = value;
    configureDisplay(picture.contentWidth(), picture.height);
}

#ifndef AWL_AURORA
void configure(Settings settings) { setAspect(settings.aspect); }
void setResolution(unsigned) {}
void setFiltering(bool) {}
void setPixelLighting(bool) {}
void setFullscreen(bool) {}
bool fullscreen() { return false; }
void capture(const char*) {
    unsupported("capture", "Rebuild with AWL_AURORA=ON to capture a rendered frame");
}
bool shouldQuit() { return false; }
void requestQuit() {}
void shutdown() {}
#endif

void present(void* xfb) {
    if (xfb) ++counters.flips;
}

[[noreturn]] void unsupported(const char* call, const char* reason) {
    if (!counters.unsupported++) counters.firstUnsupported = call;
    std::fprintf(stderr, "Unsupported GX operation %s after %llu screen copies. %s\n", call,
                 static_cast<unsigned long long>(counters.copies), reason);
    std::abort();
}
} // namespace awl::gx

namespace {
using namespace awl::gx;

#ifndef AWL_AURORA
constexpr GXRenderModeObj interlaced(VITVMode tv, u16 height, u16 y) {
    GXRenderModeObj mode{tv, 640, height, height, 40, y, 640, height, VI_XFBMODE_DF,
                         0, 0, {}, {8, 8, 10, 12, 10, 8, 8}};
    for (auto& sample : mode.sample_pattern) sample[0] = sample[1] = 6;
    return mode;
}

#endif

// Headless submissions complete synchronously. Keep queryable state even
// when rasterization is disabled so boot and buffer ownership work normally.
struct Device {
    GXFifoObj fifo{};
    void* base{};
    u32 size{};
    GXDrawDoneCallback done{};
    u16 token{};
    std::array<float, 6> viewport{0, 0, 640, 480, 0, 1};
    std::array<float, 7> projection{};
    std::array<u32, 4> scissor{0, 0, 640, 480};
    u16 efbHeight{480};
    GXColor clearColor{};
    u32 clearDepth{GX_MAX_Z24};
    u32 depth{GX_MAX_Z24};
    void* lastCopy{};
};
Device device;

u32 lines(u16 height, float scale) {
    if (!height || !(scale >= 1 && scale <= 256)) {
        unsupported("GXSetDispCopyYScale", "Invalid source height or scale");
    }
    // The copy engine steps through the EFB in 8-bit fixed point.
    const auto step = u32(256.f / scale);
    u32 rows = 1 + (height - 1u) * 256 / step;
    if (step > 128 && step < 256) {
        u32 odd = step;
        while ((odd & 1) == 0) odd /= 2;
        if (height % odd == 0) ++rows;
    }
    return std::min(rows, 1024u);
}
} // namespace

extern "C" {
#ifdef AWL_AURORA
decltype(GXSetDispCopySrc) Aurora_GXSetDispCopySrc;
decltype(GXCopyTex) Aurora_GXCopyTex;
#else
GXRenderModeObj GXNtsc480IntDf = interlaced(VI_TVMODE_NTSC_INT, 480, 0);
GXRenderModeObj GXPal528IntDf = interlaced(VI_TVMODE_PAL_INT, 528, 23);
GXRenderModeObj GXMpal480IntDf = interlaced(VI_TVMODE_MPAL_INT, 480, 0);

#endif

GXFifoObj* GXInit(void* base, u32 size) {
#ifdef AWL_AURORA
    renderer::initialize();
#endif
    device = {};
    device.base = base;
    device.size = size;
    count();
    return &device.fifo;
}

#ifndef AWL_AURORA
void GXAdjustForOverscan(GXRenderModeObj* input, GXRenderModeObj* output, u16 x, u16 y) {
    count();
    const auto mode = *input;
    const auto scan = mode.viTVmode & 3;
    if (x * 2 >= mode.fbWidth || y * 2 >= mode.xfbHeight) {
        unsupported("GXAdjustForOverscan", "Overscan removes the entire picture");
    }
    *output = mode;
    output->fbWidth -= x * 2;
    output->efbHeight -= u32(y) * 2 * mode.efbHeight / mode.xfbHeight;
    output->xfbHeight -= mode.xFBmode == VI_XFBMODE_SF && scan == VI_INTERLACE ? y : y * 2;
    output->viWidth -= x * 2;
    output->viHeight -= scan == VI_NON_INTERLACE ? y * 4 : y * 2;
    output->viXOrigin += x;
    output->viYOrigin += y;
}

#endif

void GXSetDispCopySrc(u16 left, u16 top, u16 width, u16 height) {
#ifdef AWL_AURORA
    Aurora_GXSetDispCopySrc(left, top, width, height);
#else
    (void)left;
    (void)top;
    (void)width;
#endif
    count();
    device.efbHeight = height;
}
u32 GXSetDispCopyYScale(float scale) { count(); return lines(device.efbHeight, scale); }
u16 GXGetNumXfbLines(u16 height, float scale) { count(); return lines(height, scale); }
#ifndef AWL_AURORA
void GXSetDispCopyDst(u16, u16) { count(); }
void GXSetCopyFilter(GXBool, u8[12][2], GXBool, u8[7]) { count(); }
void GXSetDispCopyGamma(GXGamma) { count(); }
void GXSetPixelFmt(GXPixelFmt, GXZFmt16) { count(); }
void GXSetCopyClear(GXColor color, u32 depth) {
    count();
    device.clearColor = color;
    device.clearDepth = depth;
}
void GXSetTexCopySrc(u16, u16, u16, u16) { count(); }
void GXSetTexCopyDst(u16, u16, GXTexFmt, GXBool) { count(); }
#endif

void GXCopyDisp(void* destination, GXBool clear) {
    count();
    if (!destination) unsupported("GXCopyDisp", "Missing external frame buffer");
    device.lastCopy = destination;
    ++counters.copies;
#ifdef AWL_AURORA
    renderer::copyDisplay(destination, clear);
#else
    if (clear) device.depth = device.clearDepth;
#endif
}
void GXCopyTex(void* destination, GXBool clear) {
    count();
    if (!destination) unsupported("GXCopyTex", "Missing destination texture");
    ++counters.textureCopies;
#ifdef AWL_AURORA
    Aurora_GXCopyTex(destination, clear);
#else
    if (clear) device.depth = device.clearDepth;
#endif
}
void GXSetDrawSync(u16 token) { count(); device.token = token; }
u16 GXReadDrawSync() { count(); return device.token; }
void GXAbortFrame() { count(); }
void __GXSetIndirectMask(u32) { count(); }
#ifdef AWL_AURORA
void GXPeekZ(u16 x, u16 y, u32* value) {
    count();
    *value = renderer::depth(x, y);
}
#else
GXDrawDoneCallback GXSetDrawDoneCallback(GXDrawDoneCallback callback) {
    count();
    return std::exchange(device.done, callback);
}
void GXSetDrawDone() {
    count();
    if (device.done) device.done();
}
void GXDrawDone() { GXSetDrawDone(); }
void GXFlush() { count(); }
void GXPixModeSync() { count(); }
void GXInvalidateVtxCache() { count(); }
void GXInvalidateTexAll() { count(); }
void GXSetBlendMode(GXBlendMode, GXBlendFactor, GXBlendFactor, GXLogicOp) { count(); }
void GXSetAlphaCompare(GXCompare, u8, GXAlphaOp, GXCompare, u8) { count(); }
void GXSetZCompLoc(GXBool) { count(); }
void GXSetZMode(GXBool, GXCompare, GXBool) { count(); }
void GXSetColorUpdate(GXBool) { count(); }
void GXSetAlphaUpdate(GXBool) { count(); }
void GXSetFog(GXFogType, float, float, float, float, GXColor) { count(); }
void GXSetCullMode(GXCullMode) { count(); }
void GXPeekZ(u16, u16, u32* value) {
    // This backend submits no fragments. Only a copy with clear enabled
    // changes the depth that a sun or moon visibility sample can observe.
    count();
    *value = device.depth;
}

void GXSetViewport(float x, float y, float w, float h, float nearZ, float farZ) {
    count();
    device.viewport = {x, y, w, h, nearZ, farZ};
}
void GXSetViewportJitter(float x, float y, float w, float h, float nearZ, float farZ, u32 field) {
    GXSetViewport(x, field ? y : y - .5f, w, h, nearZ, farZ);
}
void GXGetViewportv(float* out) {
    count();
    std::copy(device.viewport.begin(), device.viewport.end(), out);
}
void GXSetScissor(u32 x, u32 y, u32 w, u32 h) {
    count();
    device.scissor = {x, y, w, h};
}
void GXGetScissor(u32* x, u32* y, u32* w, u32* h) {
    count();
    *x = device.scissor[0];
    *y = device.scissor[1];
    *w = device.scissor[2];
    *h = device.scissor[3];
}
void GXSetProjection(float m[4][4], GXProjectionType kind) {
    count();
    const int column = kind == GX_ORTHOGRAPHIC ? 3 : 2;
    device.projection = {float(kind), m[0][0], m[0][column], m[1][1], m[1][column], m[2][2], m[2][3]};
}
void GXSetProjectionv(const float* p) {
    count();
    std::copy_n(p, device.projection.size(), device.projection.begin());
}
void GXGetProjectionv(float* p) {
    count();
    std::copy(device.projection.begin(), device.projection.end(), p);
}
void GXProject(float x, float y, float z, const float m[][4], const float* p, const float* v,
               float* sx, float* sy, float* sz) {
    count();
    auto row = [&](unsigned i) { return m[i][0] * x + m[i][1] * y + m[i][2] * z + m[i][3]; };
    const float depth = row(2);
    const float offset = p[0] == float(GX_PERSPECTIVE) ? depth : 1;
    const float reciprocal = p[0] == float(GX_PERSPECTIVE) ? -1.f / depth : 1;
    *sx = v[0] + v[2] * .5f * (1 + reciprocal * (row(0) * p[1] + offset * p[2]));
    *sy = v[1] + v[3] * .5f * (1 - reciprocal * (row(1) * p[3] + offset * p[4]));
    *sz = v[5] + (v[5] - v[4]) * reciprocal * (p[5] * depth + p[6]);
}
#endif
}
