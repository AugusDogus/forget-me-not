#include "game/Field.h"
#include "game/Virtual.h"
#include "game/Agc.h"
#include "dolphin/gx/GXGeometry.h"
#include "dolphin/gx/GXGet.h"
#include "dolphin/gx/GXImmediate.h"
#include "dolphin/gx/GXPixel.h"
#include "dolphin/gx/GXTev.h"
#include "dolphin/gx/GXTransform.h"

#ifdef AWL_HOST
#include "game/AgcWindow.h"

extern "C" {
extern Agc* gWindowAtlas;

void DrawAgcWindowIfVisible(AgcWindow* self) {
    if (self->visible) {
        self->Draw(gWindowAtlas);
    }
}
}
#else
extern "C" {
extern u8* gWindowAtlas;

void DrawAgcWindowIfVisible(Method1<0, 0xC, void, u8*>* self) {
    if (Field<u8>(self, 0x25)) {
        self->Invoke(gWindowAtlas);
    }
}
}

struct AgcWindow {
    virtual ~AgcWindow();
    virtual void Draw(Agc* atlas);

    f32 left, top, width, height, depth;
    GXColor color;
    u32 root;
};
#endif

extern "C" {
void GXSetNumChans(u8 count);
void GXSetChanMatColor(GXChannelID channel, GXColor color);
void GXSetChanCtrl(GXChannelID channel, GXBool enable, GXColorSrc ambient, GXColorSrc material,
                   u32 mask, GXDiffuseFn diffuse, GXAttnFn attenuation);
void ComputeAgcWindowBounds(AgcWindow* window, f32* x, f32* y, f32* width, f32* height);
}

struct WindowTile {
    AgcQuadData* quad;
    f32 width, height;

    WindowTile(Agc* atlas, AgcQuadData* data, GXTexMapID map) : quad(data) {
        GXTexObj texture;
        atlas->InitTexture(&texture, quad->texture);
        width = GXGetTexObjWidth(&texture);
        height = GXGetTexObjHeight(&texture);
        GXLoadTexObj(&texture, map);
    }

    static inline void LoadTextureMatrix(u32 id, f32 u, f32 v, f32 sx, f32 sy, f32 angle) {
        Mtx matrix;
        PSMTXRotRad(matrix, 'z', angle);
        PSMTXScaleApply(matrix, matrix, sx, sy, 1.0f);
        PSMTXTransApply(matrix, matrix, u, v, 0.0f);
        GXLoadTexMtxImm(matrix, id, GX_MTX2x4);
    }

    void Map(u32 id, f32 w, f32 h, f32 angle = 0.0f) {
        LoadTextureMatrix(id, quad->u0, quad->v0, w / (width * (quad->u1 - quad->u0)),
                          h / (height * (quad->v1 - quad->v0)), angle);
    }

    void Place(f32 x, f32 y, f32 z, f32 w, f32 h) {
        Map(GX_TEXMTX0, w, h);
        LoadPositionMatrix(x, y, z, w, h);
    }

    static inline void LoadPositionMatrix(f32 x, f32 y, f32 z, f32 w, f32 h) {
        Mtx matrix;
        PSMTXIdentity(matrix);
        PSMTXScaleApply(matrix, matrix, w, h, 1.0f);
        PSMTXTransApply(matrix, matrix, x, y, z);
        GXLoadPosMtxImm(matrix, GX_PNMTX0);
    }
};

static inline void DrawTile() {
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition2f32(1.0f, 0.0f);
    GXTexCoord2f32(1.0f, 0.0f);
    GXPosition2f32(1.0f, 1.0f);
    GXTexCoord2f32(1.0f, 1.0f);
    GXPosition2f32(0.0f, 1.0f);
    GXTexCoord2f32(0.0f, 1.0f);
}

void AgcWindow::Draw(Agc* atlas) {
    f32 x, y, w, h;
    f32 z = depth;
    ComputeAgcWindowBounds(this, &x, &y, &w, &h);

    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                  GX_AF_NONE);
#ifdef AWL_HOST
    GXColor tint = {u8(color >> 24), u8(color >> 16), u8(color >> 8), u8(color)};
    GXSetChanMatColor(GX_COLOR0A0, tint);
#else
    GXSetChanMatColor(GX_COLOR0A0, color);
#endif
    GXSetCurrentMtx(GX_PNMTX0);

    AgcQuadData* center = atlas->Quad(root, 0, 0, 0);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0);
    WindowTile fill(atlas, center, GX_TEXMAP0);
    fill.Place(x, y, z, w, h);
    DrawTile();

    // The border combines the mask, the center fill and the edge artwork.
    GXSetNumTevStages(3);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD1, GX_TEXMAP2, GX_COLOR0A0);
    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD2, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevOrder(GX_TEVSTAGE2, GX_TEXCOORD0, GX_TEXMAP1, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    GXSetTevOp(GX_TEVSTAGE1, GX_DECAL);
    GXSetTevColorIn(GX_TEVSTAGE2, GX_CC_CPREV, GX_CC_TEXC, GX_CC_TEXA, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE2, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_APREV);
    GXSetTevAlphaOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetNumTexGens(3);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0);
    GXSetTexCoordGen(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX1);
    GXSetTexCoordGen(GX_TEXCOORD2, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX2);

    WindowTile topMask(atlas, atlas->Quad(root, 10, 0, 0), GX_TEXMAP2);
    topMask.Map(GX_TEXMTX1, w, topMask.height);
    WindowTile top(atlas, atlas->Quad(root, 6, 0, 0), GX_TEXMAP1);
    top.Place(x, y - top.height, z, w, top.height);
    fill.Map(GX_TEXMTX2, w, top.height);
    DrawTile();

    WindowTile bottomMask(atlas, atlas->Quad(root, 11, 0, 0), GX_TEXMAP2);
    bottomMask.Map(GX_TEXMTX1, w, bottomMask.height);
    WindowTile bottom(atlas, atlas->Quad(root, 7, 0, 0), GX_TEXMAP1);
    bottom.Place(x, y + h, z, w, bottom.height);
    fill.Map(GX_TEXMTX2, w, bottom.height);
    DrawTile();

    WindowTile leftMask(atlas, atlas->Quad(root, 12, 0, 0), GX_TEXMAP2);
    leftMask.Map(GX_TEXMTX1, leftMask.width, h);
    WindowTile left(atlas, atlas->Quad(root, 8, 0, 0), GX_TEXMAP1);
    left.Place(x - left.width, y, z, left.width, h);
    fill.Map(GX_TEXMTX2, left.width, h);
    DrawTile();

    WindowTile rightMask(atlas, atlas->Quad(root, 13, 0, 0), GX_TEXMAP2);
    rightMask.Map(GX_TEXMTX1, rightMask.width, h);
    WindowTile right(atlas, atlas->Quad(root, 9, 0, 0), GX_TEXMAP1);
    right.Place(x + w, y, z, right.width, h);
    fill.Map(GX_TEXMTX2, right.width, h);
    DrawTile();

    // All four corners share the same rotated mask.
    const f32 quarterTurn = 1.57079632679f;
    WindowTile cornerMask(atlas, atlas->Quad(root, 1, 0, 0), GX_TEXMAP2);
    cornerMask.Map(GX_TEXMTX1, cornerMask.width, cornerMask.height);
    WindowTile topLeft(atlas, atlas->Quad(root, 2, 0, 0), GX_TEXMAP1);
    topLeft.Place(x - topLeft.width, y - topLeft.height, z, topLeft.width, topLeft.height);
    fill.Map(GX_TEXMTX2, topLeft.width, topLeft.height);
    DrawTile();

    cornerMask.Map(GX_TEXMTX1, cornerMask.width, cornerMask.height, 3 * quarterTurn);
    WindowTile topRight(atlas, atlas->Quad(root, 3, 0, 0), GX_TEXMAP1);
    topRight.Place(x + w, y - topRight.height, z, topRight.width, topRight.height);
    fill.Map(GX_TEXMTX2, topRight.width, topRight.height);
    DrawTile();

    cornerMask.Map(GX_TEXMTX1, cornerMask.width, cornerMask.height, 2 * quarterTurn);
    WindowTile bottomRight(atlas, atlas->Quad(root, 5, 0, 0), GX_TEXMAP1);
    bottomRight.Place(x + w, y + h, z, bottomRight.width, bottomRight.height);
    fill.Map(GX_TEXMTX2, bottomRight.width, bottomRight.height);
    DrawTile();

    cornerMask.Map(GX_TEXMTX1, cornerMask.width, cornerMask.height, quarterTurn);
    WindowTile bottomLeft(atlas, atlas->Quad(root, 4, 0, 0), GX_TEXMAP1);
    bottomLeft.Place(x - bottomLeft.width, y + h, z, bottomLeft.width, bottomLeft.height);
    fill.Map(GX_TEXMTX2, bottomLeft.width, bottomLeft.height);
    DrawTile();
}

AgcWindow::~AgcWindow() {}
