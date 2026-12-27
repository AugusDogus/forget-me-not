#include "dolphin/gx.h"
#include "dolphin/gx/GXVert.h"
#include "dolphin/mtx.h"

struct OutlineVertex {
    u8 x, y, z;
};

static const OutlineVertex outlineVertices[4] __attribute__((aligned(32))) = {
    {0, 0, 0}, {1, 0, 0}, {1, 0, 1}, {0, 0, 1},
};
static const GXColor outlineColors[4] __attribute__((aligned(32))) = {
    {241, 245, 15, 243}, {241, 245, 15, 243}, {241, 245, 15, 243}, {241, 245, 15, 243},
};

static inline void OutlineCorner(u8 index) {
    GXWGFifo.u8 = index;
    GXWGFifo.u8 = index;
}

struct ObjectFarm;
struct CropSave;

extern "C" {
void GXSetChanCtrl(GXChannelID, GXBool, GXColorSrc, GXColorSrc, u32, GXDiffuseFn, GXAttnFn);
void GXSetNumChans(u8);
void PSMTXTrans(Mtx, f32, f32, f32);
CropSave* GetCropActorSave(ObjectFarm*);
u32 CalculateSoilWaterLoss();
s32 GetSoilFertilizerLoss();
u32 ConsumeCropWater(CropSave*, u32);
u32 ConsumeCropFertilizer(CropSave*, u32);

void DrawCropTileOutline(const Vec* point, MtxPtr view) {
    Mtx matrix;

    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX8);
    GXSetVtxDesc(GX_VA_CLR0, GX_INDEX8);
#ifdef AWL_HOST
    AWLGXSetArray(GX_VA_POS, outlineVertices, sizeof(outlineVertices), sizeof(OutlineVertex));
    AWLGXSetArray(GX_VA_CLR0, outlineColors, sizeof(outlineColors), sizeof(GXColor));
#else
    GXSetArray(GX_VA_POS, outlineVertices, sizeof(OutlineVertex));
    GXSetArray(GX_VA_CLR0, outlineColors, sizeof(GXColor));
#endif
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_U8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    PSMTXTrans(matrix, point->x - 0.5f, 0.05f + point->y, point->z - 0.5f);
    PSMTXConcat(view, matrix, matrix);
    GXLoadPosMtxImm(matrix, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXBegin(GX_LINESTRIP, GX_VTXFMT0, 5);
    OutlineCorner(0);
    OutlineCorner(1);
    OutlineCorner(2);
    OutlineCorner(3);
    OutlineCorner(0);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_CLEAR);
}

void UpdateUntilledPlotSoil(ObjectFarm* self, u32 events) {
    if (events & 4) {
        CropSave* soil = GetCropActorSave(self);
        ConsumeCropWater(soil, CalculateSoilWaterLoss());
        ConsumeCropFertilizer(soil, GetSoilFertilizerLoss());
    }
}
}
