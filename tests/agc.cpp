#include <cassert>
#include <cstddef>
#include <cstring>

#include "game/Agc.h"
#include "dolphin/gx/GXGeometry.h"
#include "dolphin/gx/GXImmediate.h"
#include "dolphin/gx/GXTransform.h"
#include "game/Debug.h"
#include "game/Frame.h"

struct PaletteFixture {
    TexturePalette palette;
    TextureEntry entries[3];
    TextureHeader image;
    TextureClut clut;
    u8 pixels[32];
    u8 colors[8];
};

struct AnimationFixture {
    AgcHeader header;
    AgcRootData root;
    AgcGroupData groups[3];
    AgcFrameData frame;
    AgcQuadData quad;
};

static PaletteFixture tpl;
static u32 now, draws, loads, rotations;
static bool expectedMipmaps;
static GXTexWrapMode expectedWrap;
static GXTexFilter expectedFilter;

u32 GetFrameTime() {
    return now;
}

void GameDebugReport(const char*, int, const char*, ...) {
    assert(false && "unexpected palette error");
}

void GXInitTexObj(GXTexObj*, const void* pixels, u16 w, u16 h, u32 format, GXTexWrapMode wrapS,
                  GXTexWrapMode wrapT, GXBool mipmaps) {
    assert(pixels == tpl.pixels && w == 8 && h == 4 && format == GX_TF_I8);
    assert(wrapS == expectedWrap && wrapT == expectedWrap && mipmaps == expectedMipmaps);
}

void GXInitTexObjLOD(GXTexObj*, GXTexFilter min, GXTexFilter mag, f32 lo, f32 hi, f32 bias,
                     GXBool clamp, GXBool edge, GXAnisotropy aniso) {
    assert(min == expectedFilter && mag == expectedFilter);
    assert(lo == 0 && hi == 2 && bias == 0.25f && !clamp && edge && aniso == GX_ANISO_1);
}

void GXLoadTexObj(GXTexObj*, GXTexMapID map) {
    assert(map == GX_TEXMAP0);
    ++loads;
}

void PSMTXIdentity(Mtx out) {
    std::memset(out, 0, sizeof(Mtx));
    out[0][0] = out[1][1] = out[2][2] = 1;
}

void PSMTXRotRad(Mtx, char axis, f32 angle) {
    assert(axis == "zyx"[rotations % 3]);
    assert(angle == 3 - rotations % 3);
    ++rotations;
}

void PSMTXConcat(const Mtx a, const Mtx, Mtx out) {
    assert(a == out);
}

void PSMTXScaleApply(const Mtx, Mtx, f32 x, f32 y, f32 z) {
    assert(x == 2 && y == 3 && z == 1);
}

void PSMTXTransApply(const Mtx, Mtx, f32 x, f32 y, f32 z) {
    assert(x == 9 && y == -5 && z == 2);
}

void GXLoadPosMtxImm(Mtx, u32 id) {
    assert(id == 0);
}

static unsigned component;
static const u32 vertexColors[] = {0xff000000, 0x00ff00ff, 0x0000ff50, 0xffffff99};

void GXBegin(GXPrimitive type, GXVtxFmt format, u16 n) {
    assert(type == GX_QUADS && format == GX_VTXFMT0 && n == 4);
    assert(component == draws * 12);
    ++draws;
}

void GXPosition2s16(s16 x, s16 y) {
    const s16 xs[] = {-4, 5, 5, -4};
    const s16 ys[] = {-3, -3, 6, 6};
    unsigned i = component / 3 % 4;
    assert(component % 3 == 0 && xs[i] == x && ys[i] == y);
    ++component;
}

void GXColor1u32(u32 color) {
    assert(component % 3 == 1 && color == vertexColors[component / 3 % 4]);
    ++component;
}

void GXTexCoord2f32(f32 s, f32 t) {
    const f32 us[] = {0, 1, 1, 0};
    const f32 vs[] = {0, 0, 0.5f, 0.5f};
    unsigned i = component / 3 % 4;
    assert(component % 3 == 2 && s == us[i] && t == vs[i]);
    ++component;
}

static void TestPalette() {
    typedef PaletteFixture T;
    tpl.palette = {0x20af30, 3, reinterpret_cast<TextureEntry*>(offsetof(T, entries))};
    tpl.entries[0] = {reinterpret_cast<TextureHeader*>(offsetof(T, image)),
                      reinterpret_cast<TextureClut*>(offsetof(T, clut))};
    tpl.entries[1] = tpl.entries[0];
    tpl.image = {4, 8, GX_TF_I8, reinterpret_cast<void*>(offsetof(T, pixels)),
                 GX_REPEAT, GX_REPEAT, GX_LINEAR, GX_LINEAR, 0.25f, GX_TRUE, 0, 2, false};
    tpl.clut.data = reinterpret_cast<void*>(offsetof(T, colors));

    assert(tpl.palette.Unpack() == &tpl.palette);
    assert(tpl.palette.Unpack() == &tpl.palette);
    assert(tpl.palette.Count() == 3 && tpl.palette.entries == tpl.entries);
    for (int i = 0; i < 2; ++i) {
        assert(tpl.palette.Entry(i)->image == &tpl.image && tpl.image.data == tpl.pixels);
        assert(tpl.palette.Entry(i)->clut == &tpl.clut && tpl.clut.data == tpl.colors);
    }
    assert(!tpl.entries[2].image && !tpl.entries[2].clut);

    GXTexObj texture;
    expectedWrap = GX_CLAMP;
    expectedFilter = GX_NEAR;
    InitTexture(&texture, tpl.entries, GX_CLAMP, GX_NEAR);
    expectedWrap = GX_REPEAT;
    expectedFilter = GX_LINEAR;
    expectedMipmaps = true;
    InitTexture(&texture, tpl.entries);

    TextureBlock block = {2, 2, 3, 3, 2};
    assert(TextureOffset(3, 3, 16, &block) == 30);
    assert(TextureOffset(4, 0, 16, &block) == 32);
    assert(TextureOffset(0, 4, 16, &block) == 128);
}

int main() {
    TestPalette();
    typedef AnimationFixture F;
    F file = {};
    file.header = {0, 1, offsetof(F, root)};
    file.root = {3, offsetof(F, groups)};
    file.groups[0] = {1, offsetof(F, frame), 0, 0, 2, 0};
    file.groups[1] = {1, offsetof(F, frame), 0x8000, 1, 3, 0};
    file.groups[2] = {1, offsetof(F, frame), 0x4000, 0, 7, 0};
    file.frame = {1, offsetof(F, quad), 5, -3};
    file.quad = {1, -4, -3, 5, 6, {0xff000008, 0x00ff00f1, 0x0000ff40, 0xffffff99},
                 0, 0, 1, 0.5f};
    Agc resource;
    resource.Set(&file.header, &tpl.palette);
    assert(resource.Group(0, 1) == file.groups + 1);
    assert(resource.Frame(0, 1, 0) == &file.frame && resource.Quad(0, 1, 0, 0) == &file.quad);
    assert(AgcTexture(&tpl.palette, &resource, 0, 0, 0, 0) == &tpl.entries[1]);

    AgcAnimation animation;
    animation.resource = &resource;
    animation.scale = {2, 3, 1};
    animation.position = {4, -2, 2};
    animation.rotation = {1, 2, 3};
    animation.SetAlphaOffset(16);
    animation.alphaOffset[0] = -9;
    animation.alphaOffset[3] = 0;

    now = 10;
    animation.Select(0);
    now = 12;
    animation.Update();
    assert(animation.groupIndex == 0 && animation.nextTime == 12);
    now = 13;
    animation.Update();
    assert(animation.groupIndex == 1 && animation.nextTime == 15);
    now = 16;
    animation.Update();
    assert(animation.groupIndex == 0 && animation.repeats == 1);
    now = 28;
    animation.Update();
    assert(animation.groupIndex == 2 && animation.repeats == 0 && animation.nextTime == 34);

    animation.Draw();
    animation.Draw();
    assert(loads == 1 && resource.lastTexture == 1);
    resource.ResetTexture();
    animation.Draw();
    assert(loads == 2);
    file.quad.texture = 0;
    animation.Draw();
    assert(loads == 3 && component == 48 && rotations == 12);
    animation.ResetAlpha();
    for (int i = 0; i < 4; ++i) {
        assert(animation.alphaOffset[i] == 0);
    }

    file.groups[2].flags = 0x8001;
    AgcGroup loop = animation.CurrentGroup();
    assert(loop.NextGroup(2, &animation.repeats) == 1 && animation.repeats == 0);
    file.groups[2].flags = 0;
    now = 35;
    animation.Update();
    assert(animation.groupIndex == 2 && animation.nextTime == 41);
}
