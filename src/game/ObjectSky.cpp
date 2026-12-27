#include "dolphin/gx.h"
#include "dolphin/gx/GXFrameBuffer.h"
#include "dolphin/gx/GXImmediate.h"
#include "dolphin/gx/GXManage.h"
#include "game/Camera.h"
#include "game/DayTimer.h"
#include "game/DisplayCache.h"
#include "game/DisplayObject.h"
#include "game/Memory.h"
#include "game/Task.h"
#include "game/TevSetup.h"
#include "game/Texture.h"
#ifdef AWL_HOST
#include "game/TextureRenderer.h"
#include "sdk/modules.h"
#endif

struct SkyCopy : DrawTask {
    virtual ~SkyCopy();
    virtual s32 Draw(u32);
};

static SkyCopy skyCopy;

extern "C" {
s32 GetAsciiKeyFlag(s32);
u16 sourceWidth;
u16 sourceHeight;
u16 copyWidth;
u16 copyHeight;
void* copyBuffer;
u8 reloadSky;
}

s32 SkyCopy::Draw(u32) {
    if (!GetAsciiKeyFlag(0x39)) {
        return 0;
    }
    GXRenderModeObj& mode = GXNtsc480IntDf;
    GXSetCopyFilter(mode.aa, mode.sample_pattern, GX_FALSE, mode.vfilter);
    GXSetTexCopySrc(0, 0, sourceWidth, sourceHeight);
    GXSetTexCopyDst(copyWidth, copyHeight, GX_TF_RGB565, GX_FALSE);
    GXCopyTex(copyBuffer, GX_FALSE);
    GXPixModeSync();
    GXSetCopyFilter(mode.aa, mode.sample_pattern, GX_TRUE, mode.vfilter);
    return 0;
}

#ifndef AWL_HOST
struct TextureRenderer : DrawTask {
    TextureRenderer();
    ~TextureRenderer();
    virtual s32 Draw(u32 events);
    virtual void Render() = 0;

    bool active;
    f32 projection[4][4];
    u16 screenWidth;
    u16 screenHeight;
    u32 width;
    u32 height;
    GXTexFmt format;
    u8* pixels;
    u32 field70;
    u32 bufferSize;
    TextureEntry texture;
    TextureHeader header;
};

extern "C" void QueueTextureRenderer(TextureRenderer*);
#endif

struct SkyRenderer : TextureRenderer {
    SkyRenderer() {}

    virtual ~SkyRenderer();
    virtual void Render();

    GXTexObj* from;
    GXTexObj* to;
    f32 blend;

    void Configure() {
        texture.image->wrapS = GX_REPEAT;
        texture.image->wrapT = GX_CLAMP;
    }

    void SetBlend(GXTexObj* first, GXTexObj* second, f32 weight) {
        from = first;
        to = second;
        blend = weight;
        QueueTextureRenderer(this);
    }
};

struct SkyBlend {
    u32 from;
    u32 to;
    f32 weight;
};

struct ObjectSky : Task {
    ObjectSky();
    virtual ~ObjectSky();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 Draw(u32 events);

    void LoadRenderer();
    void CloseRenderer();

    GplResource* resource;
    GplInstance* model;
    TexturePalette* palette;
    SkyRenderer* renderer;
    GXTexObj from;
    GXTexObj to;
};

extern "C" {
void GXSetCullMode(GXCullMode mode);
void PSMTXTrans(Mtx matrix, f32 x, f32 y, f32 z);
void InitializeTextureRenderer(TextureRenderer*, u32 width, u32 height, GXTexFmt format);
Vec* GetHorizontalCameraPosition(DayTimer*, Vec*);
}

template <GXTevRegID reg> static inline void SetBlendColor(f32 weight) {
    GXColor color = {0, 0, 0, 255};
    color.r = 255.0f * weight;
    color.g = 255.0f * weight;
    color.b = 255.0f * weight;
    GXSetTevColor(reg, color);
}

void SkyRenderer::Render() {
    Mtx matrix;
    PSMTXIdentity(matrix);
    GXLoadPosMtxImm(matrix, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_F32, 0);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);

    TevSetup setup(false);
    GXTexCoordID coord = setup.Coord();
    GXTexMapID first = setup.Texture();
    GXTexMapID second = setup.Texture();
    GXSetTexCoordGen(coord, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXLoadTexObj(from, first);
    GXLoadTexObj(to, second);

    SetBlendColor<GX_TEVREG0>(1.0f - blend);
    SetBlendColor<GX_TEVREG1>(blend);

    GXTevStageID stage = setup.Stage();
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_ZERO);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    SetStageSwap(stage, GX_TEV_SWAP0, GX_TEV_SWAP0);
    setup.Append(coord, first, GX_COLOR_NULL);

    stage = setup.Stage();
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C1, GX_CC_CPREV);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    SetStageSwap(stage, GX_TEV_SWAP0, GX_TEV_SWAP0);
    setup.Append(coord, second, GX_COLOR_NULL);
    setup.Apply();

    f32 w = width;
    f32 h = height;
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition2f32(0, 0);
    GXTexCoord2f32(0, 0);
    GXPosition2f32(w, 0);
    GXTexCoord2f32(1, 0);
    GXPosition2f32(w, h);
    GXTexCoord2f32(1, 1);
    GXPosition2f32(0, h);
    GXTexCoord2f32(0, 1);
    GXEnd();
}

extern "C" void UpdateSkyBlend(SkyBlend* blend) {
    s32 time = gDayTimer->Seconds();
    u32 from, to;
    f32 weight;
    if (time < 5 * 3600) {
        from = 3;
        to = 3;
        weight = 0.0f;
    } else if (time < 6 * 3600) {
        from = 3;
        to = 0;
        weight = (time - 5 * 3600) / 3600.0f;
    } else if (time < 9 * 3600) {
        from = 0;
        to = 1;
        weight = (time - 6 * 3600) / 10800.0f;
    } else if (time < 15 * 3600) {
        from = 1;
        to = 1;
        weight = 0.0f;
    } else if (time < 18 * 3600) {
        from = 1;
        to = 2;
        weight = (time - 15 * 3600) / 10800.0f;
    } else if (time < 19 * 3600) {
        from = 2;
        to = 3;
        weight = (time - 18 * 3600) / 3600.0f;
    } else {
        from = 3;
        to = 3;
        weight = 0.0f;
    }
    blend->from = from;
    blend->to = to;
    blend->weight = weight;
}

ObjectSky::ObjectSky() {
    LoadGpl(&resource, "mapdome.gpl");
    CreateDisplayObject(&model, resource, 0, 0);
    LoadRenderer();
}

#ifdef AWL_HOST
extern "C" Task* AwlCreateSkyTask(const char* source, int line) {
    return new (source, line) ObjectSky;
}
#endif

ObjectSky::~ObjectSky() {
    CloseRenderer();
    ReleaseDisplayObject(&model);
    CloseGpl(&resource);
}

inline void ObjectSky::LoadRenderer() {
    LoadTexturePalette(&palette, "mapdome-blend.tpl");
    TextureHeader* image = palette->Entry(0)->image;
    u32 width = image->width;
    u32 height = image->height;
    renderer = new ("ObjectSky.cpp", 419) SkyRenderer;
    InitializeTextureRenderer(renderer, width, height, GX_TF_RGBA8);
    renderer->Configure();
    resource->Bind(-1, &renderer->texture);
}

inline void ObjectSky::CloseRenderer() {
    delete renderer;
    CloseTexturePalette(&palette);
}

SkyRenderer::~SkyRenderer() {}

s32 ObjectSky::BeginUpdate(u32) {
    if (reloadSky) {
        reloadSky = 0;
        SetDisplayCacheMode(2);
        CloseRenderer();
        LoadRenderer();
        SetDisplayCacheMode(0);
    }
    SkyBlend blend;
    UpdateSkyBlend(&blend);
    InitTexture(&from, palette->Entry(blend.from), GX_CLAMP, GX_NEAR);
    InitTexture(&to, palette->Entry(blend.to), GX_CLAMP, GX_NEAR);
    renderer->SetBlend(&from, &to, blend.weight);
    gTasks->DrawQueue::Register(this, 0x1001);
    return 0;
}

s32 ObjectSky::Draw(u32) {
    MtxPtr matrix = model->Matrix();
    Vec position;
    GetHorizontalCameraPosition(gDayTimer, &position);
    PSMTXTrans(matrix, position.x, position.y, position.z);
    GXSetCullMode(GX_CULL_FRONT);
    model->Draw(gCamera->View(), 0);
    GXSetCullMode(GX_CULL_BACK);
    return 0;
}

SkyCopy::~SkyCopy() {}
