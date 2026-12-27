#include "game/VectorMath.h"
#include "game/TevSetup.h"
#include "dolphin/gx/GXGeometry.h"
#include "dolphin/gx/GXImmediate.h"
#include "dolphin/gx/GXTev.h"
#include "dolphin/gx/GXTransform.h"

#ifndef __MWERKS__
void GXPosition3f32(f32 x, f32 y, f32 z);
#endif

struct Billboard {
    enum Mode { Fixed, Screen, LockY, LockX, Rolled, Facing, PivotY, PivotX };

    Mode mode;
    Vec position, rotation, scale;
    f32 left, right, top, bottom;
    GXColor color;
    u8 textureState[0x20];
    f32 u0, u1, v0, v1;

    bool FacesViewer() const {
        switch (mode) {
        case Facing:
        case PivotY:
        case PivotX:
            return true;
        default:
            return false;
        }
    }
};

static inline f32 ColumnLength(const Mtx m, int index) {
    f32 y = m[1][index];
    f32 x = m[0][index];
    f32 z = m[2][index];
    return SquareRoot(z * z + (y * y + x * x));
}

static inline void ReadColumn(const Mtx m, int index, Vec* v) {
    v->x = m[0][index];
    v->y = m[1][index];
    v->z = m[2][index];
}

static inline void WriteColumn(Mtx m, int index, const Vec* v, f32 scale) {
    m[0][index] = scale * v->x;
    m[1][index] = scale * v->y;
    m[2][index] = scale * v->z;
}

static inline void WriteColumn(Mtx m, int index, const Vec* v) {
    m[0][index] = v->x;
    m[1][index] = v->y;
    m[2][index] = v->z;
}

extern "C" {
static Vec lockYForward = {0.0f, 0.0f, 1.0f};
static Vec lockXUp = {0.0f, 1.0f, 0.0f};
static Vec screenForward = {0.0f, 0.0f, 1.0f};

void AlignBillboardAroundY(Billboard* self, const Mtx m, Mtx out) {
    Vec translation, x, y, z;
    ReadColumn(m, 3, &translation);
    ReadColumn(m, 1, &y);
    f32 sx = ColumnLength(m, 0);
    f32 sz = ColumnLength(m, 2);
    if (self->FacesViewer()) {
        PSVECCrossProduct(&translation, &y, &x);
    } else {
        PSVECCrossProduct(&y, &lockYForward, &x);
    }
    PSVECCrossProduct(&x, &y, &z);
    sx /= PSVECMag(&x);
    sz /= PSVECMag(&z);
    WriteColumn(out, 0, &x, sx);
    WriteColumn(out, 1, &y);
    WriteColumn(out, 2, &z, sz);
    WriteColumn(out, 3, &translation);
}

void AlignBillboardAroundX(Billboard* self, const Mtx m, Mtx out) {
    Vec translation, x, y, z;
    ReadColumn(m, 3, &translation);
    ReadColumn(m, 0, &x);
    f32 sy = ColumnLength(m, 1);
    f32 sz = ColumnLength(m, 2);
    if (self->FacesViewer()) {
        Vec up;
        up.y = SquareRoot(translation.x * translation.x + translation.z * translation.z);
        f32 slope = -translation.y / up.y;
        up.x = translation.x * slope;
        up.z = translation.z * slope;
        PSVECCrossProduct(&x, &up, &z);
    } else {
        PSVECCrossProduct(&x, &lockXUp, &z);
    }
    PSVECCrossProduct(&z, &x, &y);
    sy /= PSVECMag(&y);
    sz /= PSVECMag(&z);
    WriteColumn(out, 0, &x);
    WriteColumn(out, 1, &y, sy);
    WriteColumn(out, 2, &z, sz);
    WriteColumn(out, 3, &translation);
}

void AlignBillboardToView(Billboard* self, const Mtx m, Mtx out) {
    Vec x, y, translation;
    f32 sx = ColumnLength(m, 0);
    f32 sz = ColumnLength(m, 2);
    ReadColumn(m, 1, &y);
    f32 sy = PSVECMag(&y);
    ReadColumn(m, 3, &translation);
    const Vec* z;
    if (self->FacesViewer()) {
        PSVECCrossProduct(&translation, &y, &x);
        PSVECCrossProduct(&x, &translation, &y);
        z = &translation;
        sz /= -PSVECMag(z);
    } else {
        PSVECCrossProduct(&y, &screenForward, &x);
        PSVECCrossProduct(&screenForward, &x, &y);
        z = &screenForward;
        sz /= PSVECMag(z);
    }
    sx /= PSVECMag(&x);
    sy /= PSVECMag(&y);
    WriteColumn(out, 0, &x, sx);
    WriteColumn(out, 1, &y, sy);
    WriteColumn(out, 2, z, sz);
    WriteColumn(out, 3, &translation);
}

void BuildRolledBillboardMatrix(Billboard* self, const Mtx m, Mtx out) {
    Mtx rotation, scale;
    f32 sx = ColumnLength(m, 0);
    f32 sy = ColumnLength(m, 1);
    f32 sz = ColumnLength(m, 2);
    PSMTXScale(scale, sx, sy, sz);
    PSMTXRotRad(rotation, 'z', self->rotation.z);
    rotation[0][3] = m[0][3];
    rotation[1][3] = m[1][3];
    rotation[2][3] = m[2][3];
    PSMTXConcat(rotation, scale, out);
}
}

static inline void SetCorner(Vec& v, f32 x, f32 y, f32 z) {
    v.x = x;
    v.y = y;
    v.z = z;
}

extern "C" {
void GXSetNumChans(u8 count);
void GXSetChanMatColor(GXChannelID channel, GXColor color);
void GXSetChanCtrl(GXChannelID channel, GXBool enable, GXColorSrc ambient, GXColorSrc material,
                   u32 mask, GXDiffuseFn diffuse, GXAttnFn attenuation);
void BuildBillboardModelView(Billboard* self, const Mtx view, Mtx out);
void BindPreloadedTexture(void* texture, GXTexMapID map);

void DrawPreloadedBillboard(Billboard* self, const Mtx view, void* texture) {
    Vec a, b, c, d;
    switch (self->mode) {
    case Billboard::LockY:
    case Billboard::PivotY:
        SetCorner(a, self->top, 0.0f, self->left);
        SetCorner(b, self->top, 0.0f, self->right);
        SetCorner(c, self->bottom, 0.0f, self->right);
        SetCorner(d, self->bottom, 0.0f, self->left);
        break;
    case Billboard::LockX:
    case Billboard::PivotX:
        SetCorner(a, 0.0f, self->left, self->top);
        SetCorner(b, 0.0f, self->right, self->top);
        SetCorner(c, 0.0f, self->right, self->bottom);
        SetCorner(d, 0.0f, self->left, self->bottom);
        break;
    case Billboard::Screen:
    default:
        SetCorner(a, self->left, self->top, 0.0f);
        SetCorner(b, self->right, self->top, 0.0f);
        SetCorner(c, self->right, self->bottom, 0.0f);
        SetCorner(d, self->left, self->bottom, 0.0f);
        break;
    }

    Mtx model, uv;
    BuildBillboardModelView(self, view, model);
    GXLoadPosMtxImm(model, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetNumChans(1);
    GXSetNumTevStages(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                  GX_AF_NONE);
    GXSetChanMatColor(GX_COLOR0, self->color);
    GXSetChanMatColor(GX_ALPHA0, self->color);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetNumTexGens(1);
    GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0);
    SetStageSwap(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP0);
    PSMTXIdentity(uv);
    GXLoadTexMtxImm(uv, GX_TEXMTX0, GX_MTX2x4);
    BindPreloadedTexture(texture, GX_TEXMAP0);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(a.x, a.y, a.z);
    GXTexCoord2f32(self->u0, self->v0);
    GXPosition3f32(b.x, b.y, b.z);
    GXTexCoord2f32(self->u1, self->v0);
    GXPosition3f32(c.x, c.y, c.z);
    GXTexCoord2f32(self->u1, self->v1);
    GXPosition3f32(d.x, d.y, d.z);
    GXTexCoord2f32(self->u0, self->v1);
}
}
