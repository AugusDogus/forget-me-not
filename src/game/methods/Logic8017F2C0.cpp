#include "game/TevSetup.h"
#include "dolphin/gx/GXGeometry.h"
#include "dolphin/gx/GXGet.h"
#include "dolphin/gx/GXTev.h"
#include "dolphin/gx/GXTexture.h"
#include "dolphin/gx/GXTransform.h"
#include "dolphin/gx/GXVert.h"
#include "dolphin/mtx.h"

namespace {
struct Billboard {
    enum Mode { Fixed, Screen, LockY, LockX, Rolled, Facing, PivotY, PivotX };

    Mode mode;
    Vec position, rotation, scale;
    f32 left, right, top, bottom;
    GXColor color;
    GXTexObj texture;
    f32 u0, u1, v0, v1;
};

inline void Vertex(const Vec& v) {
    GXWGFifo.f32 = v.x;
    GXWGFifo.f32 = v.y;
    GXWGFifo.f32 = v.z;
}
} // namespace

extern "C" {
void GXSetNumChans(u8 count);
void GXSetChanMatColor(GXChannelID channel, GXColor color);
void GXSetChanCtrl(GXChannelID channel, GXBool enable, GXColorSrc ambient, GXColorSrc material,
                   u32 mask, GXDiffuseFn diffuse, GXAttnFn attenuation);
void HSD_MtxSRT(Mtx out, const Vec* scale, const Vec* rotation, const Vec* translation,
                const Vec* parentScale);
void BuildBillboardCorners(Billboard*, Vec*);
void BuildBillboardXYCorners(Billboard*, Vec*);
void BuildBillboardYZCorners(Billboard*, Vec*);
void BuildBillboardXZCorners(Billboard*, Vec*);
void BuildBillboardModelView(Billboard*, const Mtx view, Mtx out);
void OrientBillboardMatrix(Billboard*, const Mtx view, const Mtx local, Mtx out);

void DrawIconBillboard(Billboard* self, const Mtx view) {
    Mtx model;
    Vec corners[4];
    BuildBillboardCorners(self, corners);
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

    if (GXGetTexObjData(&self->texture)) {
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSetNumTexGens(1);
        GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0);
        SetStageSwap(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP0);
        Mtx uv;
        PSMTXIdentity(uv);
        GXLoadTexMtxImm(uv, GX_TEXMTX0, GX_MTX2x4);
        GXLoadTexObj(&self->texture, GX_TEXMAP0);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        Vertex(corners[0]);
        GXTexCoord2f32(self->u0, self->v0);
        Vertex(corners[1]);
        GXTexCoord2f32(self->u1, self->v0);
        Vertex(corners[2]);
        GXTexCoord2f32(self->u1, self->v1);
        Vertex(corners[3]);
        GXTexCoord2f32(self->u0, self->v1);
    } else {
        GXSetNumTexGens(0);
        GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
        SetStageSwap(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP0);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        Vertex(corners[0]);
        Vertex(corners[1]);
        Vertex(corners[2]);
        Vertex(corners[3]);
    }
}

void BuildBillboardCorners(Billboard* self, Vec* corners) {
    switch (self->mode) {
    case Billboard::LockY:
    case Billboard::PivotY:
        BuildBillboardXZCorners(self, corners);
        break;
    case Billboard::LockX:
    case Billboard::PivotX:
        BuildBillboardYZCorners(self, corners);
        break;
    case Billboard::Screen:
    default:
        BuildBillboardXYCorners(self, corners);
        break;
    }
}

void BuildBillboardModelView(Billboard* self, const Mtx view, Mtx out) {
    Mtx local;

    struct {
        Vec angles;
        f32 w;
    } rotation = {{0.0f, 0.0f, 0.0f}, 1.0f};

    rotation.angles.x = self->rotation.x;
    rotation.angles.y = self->rotation.y;
    rotation.angles.z = self->rotation.z;
    HSD_MtxSRT(local, &self->scale, &rotation.angles, &self->position, 0);
    OrientBillboardMatrix(self, view, local, out);
}
}
