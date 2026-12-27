#include "dolphin/gx.h"
#include "game/Camera.h"
#include "game/DayTimer.h"
#include "game/FileBuffer.h"
#include "game/FrameEvents.h"
#include "game/Gpl.h"
#include "game/Memory.h"
#include "game/ObjectTree.h"
#include "game/TaskCallbacks.inl"
#include "game/TevSetup.h"
#include "game/Texture.h"

struct StarTask : Task {
    StarTask();
    void Load();
    virtual ~StarTask();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 EndUpdate(u32 events);
    virtual s32 Tick(u32 events);
    virtual s32 Draw(u32 events);
};

struct StarTree : ObjectTree {
    explicit StarTree(void* source);
    virtual ~StarTree();
    u8* items;
};

static const char* seasonal[4] = {"star1.oqt", "star2.oqt", "star3.oqt", "star4.oqt"};
static const char* background[4] = {"star0-1.oqt", "star0-2.oqt", "star0-3.oqt", "star0-4.oqt"};

extern "C" {
extern GXColor starDrawColors[8];
extern FileBuffer backgroundStarFile;
extern FileBuffer seasonalStarFile;

StarTree* backgroundStarTree;
StarTree* lbl_8034941C;
TexturePalette* starTexturePalette;
GXTexObj* starTextures;
u8* starPointSizes;
s32 starTwinkleFrame;

void ReleaseStarResources(StarTask*);
}

StarTask::StarTask() {
    Load();
}

StarTask::~StarTask() {
    ReleaseStarResources(this);
}

static inline void InitStarColors() {
    for (s32 i = 0; i < 8; ++i) {
        starDrawColors[i].r = starDrawColors[i].g = starDrawColors[i].b = 255;
        starDrawColors[i].a = 255;
    }
}

void StarTask::Load() {
    backgroundStarFile.Load(background[gClock->Season()]);
    seasonalStarFile.Load(seasonal[gClock->Season()]);
    backgroundStarTree = new ("ObjectStar.cpp", 221) StarTree(backgroundStarFile.buffer);
    lbl_8034941C = new ("ObjectStar.cpp", 222) StarTree(seasonalStarFile.buffer);
    LoadTexturePalette(&starTexturePalette, "star.tpl");
    starTextures = new ("ObjectStar.cpp", 227) GXTexObj[starTexturePalette->count];
    starPointSizes = new ("ObjectStar.cpp", 228) u8[starTexturePalette->count];
    for (u32 i = 0; i < starTexturePalette->count; ++i) {
        starTexturePalette->InitTexture(&starTextures[i], i);
        s32 size = 6.0f * (2.0f * starTexturePalette->Entry(i)->image->width);
        if (size < 0) {
            size = 0;
        }
        if (size > 255) {
            size = 255;
        }
        starPointSizes[i] = size;
    }
    starTwinkleFrame = 0;
    InitStarColors();
}

extern "C" {
void PSMTXTrans(Mtx, f32, f32, f32);
f64 sin(f64);
void GetHorizontalCameraPosition(DayTimer*, Vec*);
f32 CalculateStarVisibility(DayTimer*);
MtxPtr GetCameraView(Camera*);
void GXSetChanCtrl(GXChannelID channel, GXBool enable, GXColorSrc ambient, GXColorSrc material,
                   u32 mask, GXDiffuseFn diffuse, GXAttnFn attenuation);
void DrawFixedTextureStarPoints(StarTask*, StarTree*);
void DrawVariableTextureStarPoints(StarTask*, StarTree*);
}

static inline void SetupStars(TevSetup& setup) {
    GXTexCoordID coord = setup.Coord();
    GXTexMapID map = setup.Texture();
    u32 matrix = setup.Matrix();
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                  GX_AF_NONE);
    Mtx uv;
    PSMTXScale(uv, 0.0f, 0.0f, 0.0f);
    GXLoadTexMtxImm(uv, matrix, GX_MTX2x4);
    GXSetTexCoordGen(coord, GX_TG_MTX2x4, GX_TG_POS, matrix);
    GXTevStageID stage = setup.Stage();
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    SetStageSwap(stage, GX_TEV_SWAP0, GX_TEV_SWAP0);
    setup.Append(coord, map, GX_COLOR_NULL);
    setup.Apply();
}

s32 StarTask::Draw(u32) {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    TevSetup setup(false);
    Mtx model;
    SetupStars(setup);

    Vec center;
    GetHorizontalCameraPosition(gDayTimer, &center);
    PSMTXTrans(model, center.x, center.y, center.z);
    PSMTXConcat(GetCameraView(gCamera), model, model);
    GXLoadPosMtxImm(model, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);

    for (u32 i = 0; i < 8; ++i) {
        f32 phase = starTwinkleFrame / 120.0f + i / 8.0f;
        f32 wave = (f32)sin(6.2831855f * phase);
        s32 alpha = (0.75f + 0.25f * wave) * (255.0f * CalculateStarVisibility(gDayTimer));
        if (alpha < 0) {
            alpha = 0;
        }
        if (alpha > 255) {
            alpha = 255;
        }
        starDrawColors[i].r = starDrawColors[i].g = starDrawColors[i].b = 255;
        starDrawColors[i].a = alpha;
    }

    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR);
    GXLoadTexObj(starTextures, GX_TEXMAP0);
    GXSetPointSize(starPointSizes[0], GX_TO_ONE);
    if (backgroundStarTree->data->format != ObjectTreeData::Positions) {
        return 0;
    }
    DrawFixedTextureStarPoints(this, backgroundStarTree);
    DrawVariableTextureStarPoints(this, lbl_8034941C);
    return 0;
}

StarTree::StarTree(void* source) : ObjectTree(source) {
    items = new ("QuadTree.h", 333) u8[data->root.count];
}

inline ObjectTree::~ObjectTree() {}

inline StarTree::~StarTree() {
    delete[] items;
}
