#include "dolphin/gx.h"
#include "game/DisplayList.h"
#include "game/DisplayObject.h"
#include "game/DrawModifier.h"
#include "game/Memory.h"
#include "game/RuntimeTexture.h"
#include "game/TevSetup.h"

#ifdef AWL_HOST
#include "sdk/shadow_receiver.h"
#else
struct ShaderReceiver : MaterialHook {
    virtual ~ShaderReceiver();
    virtual void Begin();
    virtual void End();
    virtual void Activate();
    virtual void Deactivate();
    virtual void Init();
    virtual void Release();

    bool enabled;
    GXTexObj texture;
    Mtx matrix;
    u8 channel;
    u32 field5C;
};

struct ShaderDepthReceiver : ShaderReceiver {
    virtual ~ShaderDepthReceiver();
    virtual void Activate();
    virtual void Deactivate();
    virtual void Init();
    virtual void Release();

    bool initialized;
    RuntimeTexture* mask;
    Mtx maskMatrix;
};
#endif

extern "C" {
extern GXTexObj* materialTextureSlots[8];
extern MtxPtr materialTextureMatrices[8];
extern GXColor materialTevColors[8];
extern u32 materialShaderOptions[8];
extern const TextureBlock lbl_80296720;

void ConfigureDepthReceiverMaterial(MaterialState*);
void FillDepthReceiverMask(RuntimeTexture*);
void ConfigureColorModifierMaterial(MaterialState*);
void SetAlphaLightMode(u32);
void* GXGetTexObjUserData(const GXTexObj*);
void GXLoadTexObjPreLoaded(GXTexObj*, GXTexRegion*, GXTexMapID);
}

ShaderDepthReceiver::~ShaderDepthReceiver() {
    Release();
}

#ifdef AWL_HOST
void ShaderDepthReceiver::Initialize() {
#else
void ShaderDepthReceiver::Init() {
#endif
    if (!initialized) {
        initialized = true;
        mask =
            new ("ShaderDepthReceiver.cpp", 43) RuntimeTexture(8, 4, GX_TF_I8, GX_CLAMP, GX_NEAR);
        FillDepthReceiverMask(mask);
        PSMTXScale(maskMatrix, 0.0f, 0.25f, 0.0f);
    }
}

void ShaderDepthReceiver::Release() {
    if (initialized) {
        initialized = false;
        delete mask;
        mask = NULL;
    }
}

#ifdef AWL_HOST
void ShaderDepthReceiver::Apply() {
    const bool channel = sampleGreen;
#else
void ShaderDepthReceiver::Activate() {
#endif
    if (enabled) {
        SetMaterialCallback(ConfigureDepthReceiverMaterial);
        materialTextureSlots[0] = &texture;
        materialTextureMatrices[0] = matrix;
        materialShaderOptions[0] = channel;
        materialTextureSlots[1] = &mask->texture;
        materialTextureMatrices[1] = maskMatrix;
        SetAlphaLightMode(channel ? 1 : 2);
    }
}

extern "C" void FillDepthReceiverMask(RuntimeTexture* texture) {
    u32 x, y;
    u32 width = texture->width;
    u32 height = texture->height;
    u8* data = texture->data;
    for (y = 0; y < height; ++y) {
        for (x = 0; x < width; ++x) {
            u8 value = (x == 0 && y == 0) ? 255 : 0;
            u32 offset = TextureOffset(x, y, width, &lbl_80296720);
            data[offset] = value;
        }
    }
    DCFlushRange(data, texture->size);
}

void ColorModifier::Apply() {
    GXColor value = color;
    materialTevColors[0] = value;
    SetMaterialCallback(ConfigureColorModifierMaterial);
}

static inline void LoadTexture(GXTexObj* texture, GXTexMapID map) {
    GXTexRegion* region = static_cast<GXTexRegion*>(GXGetTexObjUserData(texture));
    if (region) {
        GXLoadTexObjPreLoaded(texture, region, map);
    } else {
        GXLoadTexObj(texture, map);
    }
}

static inline void FinishColor(GXTevStageID stage) {
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    SetStageSwap(stage, GX_TEV_SWAP0, GX_TEV_SWAP0);
}

static inline void LoadProjection(u32 i, GXTexCoordID coord, GXTexMapID texture, u32 matrix,
                                  Mtx transform) {
    LoadTexture(materialTextureSlots[i], texture);
    GXSetTexCoordGen(coord, GX_TG_MTX2x4, GX_TG_POS, matrix);
    MtxPtr source = materialTextureMatrices[i];
    PSMTXConcat(source, GetDisplayMatrix(0), transform);
    GXLoadTexMtxImm(transform, matrix, GX_MTX3x4);
}

extern "C" void ConfigureDepthReceiverMaterial(MaterialState* material) {
    TevSetup setup(false);
    setup.SetStage(2);
    setup.AddMaterial(material);
    GXTevStageID end = setup.Stage();
    setup.SetStage(0);

    GXTexCoordID coord = setup.Coord();
    GXTexMapID texture = setup.Texture();
    u32 matrix = setup.Matrix();
    GXTevSwapSel swap;
    GXChannelID color = setup.Color();
    swap = static_cast<GXTevSwapSel>(setup.Register());
    GXTexCoordID maskCoord = setup.Coord();
    GXTexMapID mask = setup.Texture();
    u32 maskMatrix = setup.Matrix();

    Mtx transform;
    LoadProjection(0, coord, texture, matrix, transform);
    LoadProjection(1, maskCoord, mask, maskMatrix, transform);

    GXTevStageID stage = setup.Stage();
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA, GX_CA_ZERO);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevSwapMode(stage, GX_TEV_SWAP0, GX_TEV_SWAP0);
    setup.Append(maskCoord, mask, color);

    stage = setup.Stage();
    if (materialShaderOptions[0] == 0) {
        GXSetTevColorIn(stage, GX_CC_TEXA, GX_CC_TEXC, GX_CC_APREV, GX_CC_CPREV);
        GXSetTevSwapModeTable(swap, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_BLUE);
    } else {
        GXSetTevColorIn(stage, GX_CC_TEXA, GX_CC_TEXC, GX_CC_APREV, GX_CC_CPREV);
        GXSetTevSwapModeTable(swap, GX_CH_GREEN, GX_CH_GREEN, GX_CH_GREEN, GX_CH_BLUE);
    }
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_SUBHALF, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    SetStageSwap(stage, GX_TEV_SWAP0, swap);
    setup.Append(coord, texture, GX_COLOR_NULL);
    setup.SetStage(end);
    setup.Apply();
}

extern "C" void ConfigureLampOverlayMaterial(MaterialState* material) {
    TevSetup setup(false);
#ifdef AWL_HOST
    // A window's lamp hook can remain active for the next primitive. A leading
    // mode 5 uses vertex color only, so that primitive supplies no TEX0 to sample.
    if ((material->mode & 15) == 5) {
        setup.AddMaterial(material);
        ApplyStages(&setup, material);
        return;
    }
#endif
    GXTevStageID stage;
    GXTexCoordID coord = setup.Coord();
    GXTexMapID base = setup.Texture();
    GXTexMapID overlay = setup.Texture();
    GXChannelID color = setup.Color();
    GXSetTexCoordGen(coord, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    SetTexCoordScale(coord, material->width, material->height);
    LoadTexture(materialTextureSlots[0], overlay);

    stage = setup.Stage();
    GXSetTevColorIn(stage, GX_CC_RASC, GX_CC_ONE, GX_CC_TEXC, GX_CC_ZERO);
    FinishColor(stage);
    setup.Append(coord, overlay, color);
    stage = setup.Stage();
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO);
    FinishColor(stage);
    setup.Append(coord, base, GX_COLOR_NULL);
    ApplyStages(&setup, material);
}

extern "C" void ConfigureColorModifierMaterial(MaterialState* material) {
    TevSetup setup(false);
    GXTevStageID stage;
    GXTexCoordID coord = setup.Coord();
    GXTexMapID texture = setup.Texture();
    GXChannelID color = setup.Color();
    GXSetTexCoordGen(coord, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    SetTexCoordScale(coord, material->width, material->height);

    stage = setup.Stage();
    GXSetTevColor(GX_TEVREG0, materialTevColors[0]);
    GXSetTevColorIn(stage, GX_CC_RASC, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
    FinishColor(stage);
    setup.Append(GX_TEXCOORD_NULL, GX_TEXMAP_NULL, color);
    stage = setup.Stage();
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO);
    FinishColor(stage);
    setup.Append(coord, texture, GX_COLOR_NULL);
    ApplyStages(&setup, material);
}
