#include "game/CaptureTexture.h"
#include "game/ScreenEffect.h"
#include "game/Memory.h"
#include "dolphin/gx/GXFrameBuffer.h"
#include "dolphin/gx/GXManage.h"

#include "game/Screen.h"
#include "dolphin/gx/GXImmediate.h"
#include "dolphin/mtx.h"
#ifdef AWL_HOST
#include "sdk/gx_display.h"
#endif

struct BlurFilter {};
extern "C" void ConfigureScreenBlurFilter(BlurFilter* pass, GXTexObj* texture, int width, int height);
BlurFilter blurFilter;

static char captureSource[] = "ScreenEffectBase.cpp";

CaptureTexture::CaptureTexture(u32 w, u32 h, GXTexFmt fmt, GXTexWrapMode wrap, GXTexFilter filter) {
    Init(w, h, fmt, wrap, filter);
    x = 0;
    y = 0;
    copyFormat = fmt;
}

// Release the shared buffer here, before the base destructor switches to ordinary delete[].
CaptureTexture::~CaptureTexture() {
    if (data) {
        Release(data);
        data = 0;
    }
}

u8* CaptureTexture::Allocate(u32 size) {
    return gScreenEffects->Acquire(size);
}

void CaptureTexture::Release(u8*) {
    gScreenEffects->Release();
}

void FrameCapture::Begin() {
    GXRenderModeObj* mode = &GXNtsc480IntDf;
    GXSetCopyFilter(mode->aa, mode->sample_pattern, GX_FALSE, mode->vfilter);
}

void FrameCapture::End() {
    GXRenderModeObj* mode = &GXNtsc480IntDf;
    GXSetCopyFilter(mode->aa, mode->sample_pattern, GX_TRUE, mode->vfilter);
}

void FrameCapture::Copy(void* dest, u32 x, u32 y, u32 width, u32 height, GXTexFmt fmt, bool halfSize) {
    u32 w, h;
    if (!halfSize) {
        w = width;
        h = height;
    } else {
        w = 2 * width;
        h = 2 * height;
    }
#ifdef AWL_HOST
    // A blur pass draws the whole frame or its half-size intermediate.
    // The shadow map shares this routine but has its own fixed-size viewport.
    if (awl::gx::display().margin) {
        f32 viewport[6];
        GXGetViewportv(viewport);
        if (viewport[2] == awl::gx::display().width)
            w = w * awl::gx::display().width / awl::gx::display().contentWidth();
    }
#endif
    GXSetTexCopySrc(x, y, w, h);
    GXSetTexCopyDst(width, height, fmt, halfSize);
    GXCopyTex(dest, GX_FALSE);
    GXPixModeSync();
    GXInvalidateTexAll();
}

void ScreenBlur::Start() {
    if (!active) {
        active = true;
        capture = new (captureSource, 275) CaptureTexture(320, 224, GX_TF_RGB5A3, GX_CLAMP, GX_NEAR);
    }
}

void ScreenBlur::Stop() {
    if (active) {
        active = false;
        delete capture;
    }
}

static inline void DrawRect(f32 width, f32 height) {
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition2f32(0, 0);
    GXTexCoord2f32(0, 0);
    GXPosition2f32(width, 0);
    GXTexCoord2f32(1, 0);
    GXPosition2f32(width, height);
    GXTexCoord2f32(1, 1);
    GXPosition2f32(0, height);
    GXTexCoord2f32(0, 1);
}

void ScreenBlur::Draw(int level) {
    if (level > 0) {
#ifdef AWL_HOST
        awl::gx::FullFrame viewport;
#endif
        capture->capture.Begin();
        gScreen->GetProjection();
        f32 projection[4][4];
        C_MTXOrtho(projection, 0.0f, 448.0f, 0.0f, 640.0f, 0.0f, 100.0f);
        GXSetProjection(projection, GX_ORTHOGRAPHIC);

        capture->capture.Copy(capture->data, capture->x, capture->y, capture->width, capture->height,
                              capture->copyFormat, true);
        ConfigureScreenBlurFilter(&blurFilter, &capture->texture, 320, 224);
        for (int i = 0; i < level - 1; ++i) {
            DrawRect(320, 224);
            capture->capture.Copy(capture->data, capture->x, capture->y, capture->width, capture->height,
                                  capture->copyFormat, false);
        }
        DrawRect(640, 448);
        gScreen->SetProjection();
        capture->capture.End();
    }
}
