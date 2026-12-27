#include <cassert>
#include <new>

#include "dolphin/gx/GXImmediate.h"
#include "dolphin/mtx.h"
#include "game/CaptureTexture.h"
#include "game/Curve.h"
#include "game/Memory.h"
#include "game/Screen.h"
#include "game/ScreenEffect.h"
#include "game/TevSetup.h"

static int copies, scaledCopies, swaps, pairs, vertices, texCoords, fadeVertices;
static bool filter = true;
static f32 shade, distortion;
static u16 sourceWidth, sourceHeight;
static const u32 captureSize = 320 * 224 * 2;

void* operator new(size_t size, const char*, long) { return ::operator new(size); }
void* operator new[](size_t size, const char*, long) { return ::operator new[](size); }

Screen::Screen() {}
void Screen::GetProjection() {}
void Screen::SetProjection() {}
static Screen screen;
Screen* gScreen = &screen;

struct BlurFilter;
extern BlurFilter blurFilter;

extern "C" {
GXRenderModeObj GXNtsc480IntDf;

void ConfigureScreenBlurFilter(BlurFilter* pass, GXTexObj* texture, int width, int height) {
    assert(pass == &blurFilter && texture && width == 320 && height == 224);
}
void DrawBlackoutOverlay(f32 amount) { shade = amount; }
void DrawMushRippleGrid(int x, int y, int width, int height, int frame, f32 amount) {
    assert(x == 0 && y == 0 && width == 640 && height == 448 && frame >= 0);
    distortion = amount;
}

void C_MTXOrtho(f32[4][4], f32 top, f32 bottom, f32 left, f32 right, f32, f32) {
    assert(top == 0 && bottom == 448 && left == 0 && right == 640);
}
void GXSetProjection(f32[4][4], GXProjectionType type) { assert(type == GX_ORTHOGRAPHIC); }
void GXSetNumChans(u8) {}
void GXSetChanCtrl(GXChannelID, GXBool, GXColorSrc, GXColorSrc, u32, GXDiffuseFn, GXAttnFn) {}
void GXSetNumTexGens(u8) {}
void GXSetNumTevStages(u8) {}
void GXSetTevOrder(GXTevStageID, GXTexCoordID, GXTexMapID, GXChannelID) {}
void GXSetTevOp(GXTevStageID, GXTevMode) {}
void GXSetBlendMode(GXBlendMode, GXBlendFactor, GXBlendFactor, GXLogicOp) {}
void GXSetZMode(GXBool, GXCompare, GXBool) {}
void GXClearVtxDesc() {}
void GXSetVtxDesc(GXAttr, GXAttrType) {}
void GXSetVtxAttrFmt(GXVtxFmt, GXAttr, GXCompCnt, GXCompType, u8) {}
void GXSetCurrentMtx(u32) {}
void GXLoadPosMtxImm(Mtx, u32) {}
void GXSetTexCoordGen2(GXTexCoordID, GXTexGenType, GXTexGenSrc, u32, GXBool, u32) {}
void GXLoadTexObj(GXTexObj*, GXTexMapID) {}
void GXSetTevColorIn(GXTevStageID, GXTevColorArg, GXTevColorArg, GXTevColorArg, GXTevColorArg) {}
void GXSetTevAlphaIn(GXTevStageID, GXTevAlphaArg, GXTevAlphaArg, GXTevAlphaArg, GXTevAlphaArg) {}
void GXSetTevColorOp(GXTevStageID, GXTevOp, GXTevBias, GXTevScale, GXBool, GXTevRegID) {}
void GXSetTevAlphaOp(GXTevStageID, GXTevOp, GXTevBias, GXTevScale, GXBool, GXTevRegID) {}
void GXSetTevSwapMode(GXTevStageID, GXTevSwapSel, GXTevSwapSel) { ++swaps; }

void GDSetTevColorCalc(GXTevStageID, GXTevColorArg, GXTevColorArg, GXTevColorArg, GXTevColorArg,
                       GXTevOp, GXTevBias, GXTevScale, u8, GXTevRegID) { assert(false); }
void GDSetTevAlphaCalcAndSwap(GXTevStageID, GXTevAlphaArg, GXTevAlphaArg, GXTevAlphaArg, GXTevAlphaArg,
                              GXTevOp, GXTevBias, GXTevScale, u8, GXTevRegID,
                              GXTevSwapSel, GXTevSwapSel) { assert(false); }
void GDSetTexCoordGen(GXTexCoordID, GXTexGenType, GXTexGenSrc, u8, u32) { assert(false); }
void GXSetTexCoordScaleManually(GXTexCoordID, u8, u16, u16) { assert(false); }

void GDSetTevOrder(GXTevStageID stage, GXTexCoordID coord, GXTexMapID map, GXChannelID,
                   GXTexCoordID nextCoord, GXTexMapID nextMap, GXChannelID nextChannel) {
    assert(stage == 2 * pairs && coord == 2 * pairs && map == 2 * pairs);
    if (pairs == 0) {
        assert(nextCoord == GX_TEXCOORD1 && nextMap == GX_TEXMAP1);
    } else {
        assert(nextCoord == GX_TEXCOORD_NULL && nextMap == GX_TEXMAP_NULL && nextChannel == GX_COLOR_NULL);
    }
    ++pairs;
}
void GDSetGenMode(u8 coords, u8 channels, u8 stages) {
    assert(coords == 3 && channels == 1 && stages == 3 && pairs == 2);
}

void GXBegin(GXPrimitive type, GXVtxFmt format, u16 count) {
    assert(type == GX_QUADS && format == GX_VTXFMT0 && count == 4);
}
u32 GXGetTexBufferSize(u16 w, u16 h, u32 fmt, GXBool mipmap, u8 level) {
    assert(fmt == GX_TF_RGB5A3 && !mipmap && !level);
    return w * h * 2;
}
void GXInitTexObj(GXTexObj*, const void* data, u16, u16, u32, GXTexWrapMode, GXTexWrapMode, GXBool) {
    assert(data);
}
void GXInitTexObjLOD(GXTexObj*, GXTexFilter, GXTexFilter, f32, f32, f32, GXBool, GXBool, GXAnisotropy) {}
void GXSetCopyFilter(GXBool, u8[12][2], GXBool enable, u8[7]) {
    assert(filter != bool(enable));
    filter = enable;
}
void GXSetTexCopySrc(u16 x, u16 y, u16 width, u16 height) {
    assert(!filter && x == 0 && y == 0);
    sourceWidth = width;
    sourceHeight = height;
}
void GXSetTexCopyDst(u16 width, u16 height, GXTexFmt fmt, GXBool half) {
    assert(width == 320 && height == 224 && fmt == GX_TF_RGB5A3);
    assert(sourceWidth == width * (half ? 2 : 1));
    assert(sourceHeight == height * (half ? 2 : 1));
    if (half) ++scaledCopies;
}
void GXCopyTex(void* dest, GXBool clear) {
    assert(dest && dest == gScreenEffects->buffer && !clear);
    ++copies;
}
void GXPixModeSync() {}
void GXInvalidateTexAll() {}
}

void GXPosition2f32(f32, f32) { ++vertices; }
void GXTexCoord2f32(f32 s, f32 t) {
    assert((s == 0 || s == 1) && (t == 0 || t == 1));
    ++texCoords;
}
void GXPosition3s16(s16 x, s16 y, s16 z) {
    int corner = fadeVertices++ % 4;
    assert(x == (corner == 1 || corner == 2 ? 320 : -320));
    assert(y == (corner >= 2 ? 480 : -240) && z == 1);
}

static void checkStages() {
    TevSetup setup(true);
    for (int i = 0; i < 3; ++i) {
        assert(setup.Stage() == i && setup.Matrix() == u32(30 + 3 * i));
        setup.Append(setup.Coord(), setup.Texture(), setup.Color());
    }
    setup.Apply();
    assert(pairs == 2);
    SetStageSwap(GX_TEVSTAGE2, GX_TEV_SWAP0, GX_TEV_SWAP0);
    assert(swaps == 0);
    SetStageSwap(GX_TEVSTAGE2, GX_TEV_SWAP1, GX_TEV_SWAP0);
    SetStageSwap(GX_TEVSTAGE2, GX_TEV_SWAP0, GX_TEV_SWAP0);
    SetStageSwap(GX_TEVSTAGE2, GX_TEV_SWAP0, GX_TEV_SWAP0);
    assert(swaps == 2);
}

static void checkCurves() {
    const CurvePoint points[] = {{2, 1}, {6, 3}, {4, 5}};
    assert(SampleCurve(points, 1, 100) == 2);
    assert(SampleCurve(points, 3, 0) == 0);
    assert(SampleCurve(points, 3, 2) == 4);
    assert(SampleCurve(points, 3, 3) == 6);
    assert(SampleCurve(points, 3, 4) == 5);
    assert(SampleCurve(points, 3, 8) == 4);
    const CurvePoint sameTime[] = {{3, 0}, {5, 0}};
    assert(SampleCurve(sameTime, 2, 0) == 3);
}

static void runEffects(TaskManager& tasks) {
    tasks.BeginUpdate(0);
    tasks.DrawQueue::Draw(0);
    tasks.DrawQueue::Clear();
    assert(filter);
}

void checkEffects(TaskManager& tasks) {
    assert(fadeVertices == 24);
    checkCurves();
    checkStages();
    ScreenEffectTask effects;
    assert(gScreenEffects == &effects && !effects.Effect(3));
    assert(!effects.buffer && !effects.refs);
    effects.Start(0);
    u8* shared = effects.buffer;
    assert(shared && effects.capacity == captureSize && effects.refs == 1);
    effects.Start(0);
    assert(effects.refs == 1 && !effects.blur.Finished());
    effects.blur.frame = 15;
    runEffects(tasks);
    assert(copies == 8 && scaledCopies == 1 && vertices == 32 && texCoords == 32);
    effects.blur.frame = 44;
    runEffects(tasks);
    assert(effects.blur.Finished());
    effects.Start(1);
    assert(effects.refs == 2 && effects.blackout.blur.capture->data == shared);
    effects.Stop(0);
    assert(effects.refs == 1 && effects.buffer == shared);
    effects.blackout.frame = 105;
    runEffects(tasks);
    assert(shade == 0.5f && !effects.blackout.Finished());
    effects.blackout.frame = 119;
    runEffects(tasks);
    assert(effects.blackout.Finished());
    effects.Start(2);
    assert(effects.refs == 3 && effects.mush.texture->data == shared);
    effects.Stop(1);
    effects.mush.frame = 15;
    runEffects(tasks);
    assert(distortion == 0.5f && effects.refs == 2 && effects.mush.frame == 16);
    effects.Stop(2);
    assert(!effects.buffer && !effects.refs);

    // A live effect must release both capture references on destruction.
    effects.Start(2);
    assert(effects.refs == 2);
}
