#include "game/Screen.h"
#include "game/Debug.h"
#include "game/Memory.h"
#ifdef AWL_HOST
#include "game/List.inl"
#include "sdk/gx_display.h"

template struct ListNode<SkySample>;
template struct IntrusiveList<SkySample>;
#endif

extern "C" {
void InitScreenQueue(Screen::Queue* queue);
void ClearScreenQueue(Screen::Queue* queue);
void ProcessScreenQueue(Screen::Queue* queue);
}

static int presented;
static signed char initialized;
static char emptyMessage[8] = {};

Screen::Screen() {
    gScreen = this;
#ifdef AWL_HOST
    // The native request list was constructed with the other members.
    clearColor = GXColor();
#else
    InitScreenQueue(&queue);
#endif
    Init();
}

static inline void SetFrameState() {
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_GREATER, 0);
    GXSetZCompLoc(GX_FALSE);
}

void Screen::Init() {
    const u32 fifoSize = 0x60000;
    fifoBuffer = new ("Screen.cpp", 114) u8[fifoSize];
    fifo = GXInit(fifoBuffer, fifoSize);
    __GXSetIndirectMask(0);
    VIInit();

    switch (VIGetTvFormat()) {
    case VI_NTSC:
        mode = &GXNtsc480IntDf;
        break;
    case VI_PAL:
        mode = &GXPal528IntDf;
        break;
    case VI_MPAL:
        mode = &GXMpal480IntDf;
        break;
    default:
        GameDebugReport("Screen.cpp", 125, emptyMessage);
        break;
    }

    GXAdjustForOverscan(mode, &adjusted, 0, 16);
    mode = &adjusted;
    VIConfigure(mode);
#ifdef AWL_HOST
    const u32 width = awl::gx::display().width;
    GXSetViewport(0, 0, width, mode->xfbHeight, 0, 1);
    GXSetScissor(0, 0, width, mode->efbHeight);
    GXSetDispCopySrc(0, 0, width, mode->efbHeight);
#else
    GXSetViewport(0, 0, mode->fbWidth, mode->xfbHeight, 0, 1);
    GXSetScissor(0, 0, mode->fbWidth, mode->efbHeight);
    GXSetDispCopySrc(0, 0, mode->fbWidth, mode->efbHeight);
#endif
    GXSetDispCopyDst(mode->fbWidth, mode->xfbHeight);
    u32 lines = GXSetDispCopyYScale(float(mode->xfbHeight) / mode->efbHeight);
    GXSetCopyFilter(mode->aa, mode->sample_pattern, GX_TRUE, mode->vfilter);
    if (mode->aa) {
        GXSetPixelFmt(GX_PF_RGB565_Z16, GX_ZC_LINEAR);
    } else {
        GXSetPixelFmt(GX_PF_RGB8_Z24, GX_ZC_LINEAR);
    }
    GXSetDispCopyGamma(GX_GM_1_0);
    SetFrameState();

    u32 bytes = VIPadFrameBufferWidth(mode->fbWidth) * lines * VI_DISPLAY_PIX_SZ;
    frameBuffers[0] = new ("Screen.cpp", 154) u8[bytes];
    frameBuffers[1] = new ("Screen.cpp", 155) u8[bytes];
    VISetNextFrameBuffer(frameBuffers[0]);
    drawBuffer = frameBuffers[1];
    GXCopyDisp(drawBuffer, GX_TRUE);
    VIFlush();
    VIWaitForRetrace();
    if (mode->viTVmode & VI_NON_INTERLACE) {
        VIWaitForRetrace();
    }

    SetClearZ(GX_MAX_Z24);
    SetClearColor(0, 0, 0, 255);
    drawToken = 1;
    VISetBlack(FALSE);
    BeginFrame();
    SetDrawSync();
    ClearScreenQueue(&queue);
}

void Screen::BeginFrame() {
    UpdateViewport();
    GXInvalidateVtxCache();
    GXInvalidateTexAll();
    SetFrameState();
}

void Screen::SetDrawSync() {
    GXSetDrawSync(drawToken);
}

void Screen::ReadDrawSync(u32) {
    while (drawToken != GXReadDrawSync()) {}
    ProcessScreenQueue(&queue);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetColorUpdate(GX_TRUE);
    GXCopyDisp(drawBuffer, GX_TRUE);
    if (drawToken == 1) {
        drawToken = 2;
    } else {
        drawToken = 1;
    }
}

void Screen::UpdateFrameBuffer() {
    if (!initialized) {
        presented = 0;
        initialized = 1;
    }
    VISetNextFrameBuffer(drawBuffer);
    if (presented == 0) {
        presented = 1;
    } else {
        VIFlush();
        VIWaitForRetrace();
    }
    if (drawBuffer == frameBuffers[0]) {
        drawBuffer = frameBuffers[1];
    } else {
        drawBuffer = frameBuffers[0];
    }
}

void Screen::SetClearColor(u8 red, u8 green, u8 blue, u8 alpha) {
    clearColor.r = red;
    clearColor.g = green;
    clearColor.b = blue;
    clearColor.a = alpha;
    GXSetCopyClear(clearColor, clearDepth);
}

void Screen::SetClearZ(u32 depth) {
    clearDepth = depth;
    GXSetCopyClear(clearColor, clearDepth);
}

void Screen::GetProjection() {
    GXGetProjectionv(projection);
}

void Screen::SetProjection() {
    GXSetProjectionv(projection);
}

void Screen::UpdateViewport(float nearZ, float farZ) {
    GXRenderModeObj* current = mode;
#ifdef AWL_HOST
    // The 0xC001 pass follows ScreenProjection and begins the HUD, menus and movies.
    GXSetViewport(awl::gx::display().margin, 0, current->fbWidth, current->xfbHeight, nearZ, farZ);
#else
    if (current->field_rendering) {
        u32 field = VIGetNextField();
        GXSetViewportJitter(0, 0, current->fbWidth, current->xfbHeight, nearZ, farZ, field);
    } else {
        GXSetViewport(0, 0, current->fbWidth, current->xfbHeight, nearZ, farZ);
    }
#endif
}

void Screen::UpdateViewport() {
    const float nearZ = 1.0f / 1024;
    GXRenderModeObj* current = mode;
#ifdef AWL_HOST
    GXSetViewport(0, 0, awl::gx::display().width, current->xfbHeight, nearZ, 1);
#else
    if (current->field_rendering) {
        u32 field = VIGetNextField();
        GXSetViewportJitter(0, 0, current->fbWidth, current->xfbHeight, nearZ, 1, field);
    } else {
        GXSetViewport(0, 0, current->fbWidth, current->xfbHeight, nearZ, 1);
    }
#endif
}

void Screen::Scissor() {
#ifdef AWL_HOST
    GXSetScissor(0, 0, awl::gx::display().width, mode->efbHeight);
#else
    GXSetScissor(0, 0, mode->fbWidth, mode->efbHeight);
#endif
}
