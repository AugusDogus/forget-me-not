#include "game/DisplayList.h"
#include "game/Memory.h"
#include "game/TevSetup.h"
#include "game/Texture.h"

#ifdef AWL_HOST
#include "sdk/shadow_receiver.h"
#else
struct TileShader {
    virtual ~TileShader() {}

    virtual void Begin() {
        Apply();
    }

    virtual void End() {
        Reset();
    }

    virtual void Apply() = 0;
    virtual void Reset() = 0;
};

struct ShaderTileEdge : TileShader {
    ShaderTileEdge();
    virtual ~ShaderTileEdge();
    void Apply();
    void Reset();
};
#endif

ShaderTileEdge::ShaderTileEdge() {}

extern "C" {
extern const TextureBlock lbl_80296738;
extern GXTexObj lbl_80317A20;
f32 tileEdgeStrength[2] = {0.0f, 1.0f};
u8* tileEdgeTextureData;

void GXSetNumIndStages(u8);
void GXSetTevIndirect(GXTevStageID, GXIndTexStageID, GXIndTexFormat, GXIndTexBiasSel, GXIndTexMtxID,
                      GXIndTexWrap, GXIndTexWrap, GXBool, GXBool, GXIndTexAlphaSel);
void GXSetIndTexOrder(GXIndTexStageID, GXTexCoordID, GXTexMapID);
void GXSetIndTexCoordScale(GXIndTexStageID, GXIndTexScale, GXIndTexScale);
void GXSetIndTexMtx(GXIndTexMtxID, const f32[][3], s8);

static inline void FillEdgeLevels() {
    u32 size, x, y;
    u8 s, t;
    u32 level;
    u8* image;
    for (level = 0; level < 2; ++level) {
        u32 offset = GXGetTexBufferSize(16, 16, GX_TF_IA8, GX_TRUE, level);
        image = tileEdgeTextureData + offset;
        size = 16u >> level;
        // Indirect coordinates use a bias of 128. Only the border offsets the sample.
        f32 strength = tileEdgeStrength[level];
        f32 low, high;
        high = 128.0f + 127.0f * strength;
        low = 128.0f - 128.0f * strength;
        for (y = 0; y < size; ++y) {
            if (y == 0) {
                t = high;
            } else if (y == size - 1) {
                t = low;
            } else {
                t = 128;
            }
            for (x = 0; x < size; ++x) {
                if (x == 0) {
                    s = high;
                } else if (x == size - 1) {
                    s = low;
                } else {
                    s = 128;
                }
                u8* texel = image + TextureOffset(x, y, size, &lbl_80296738);
                texel[0] = s;
                texel[1] = t;
            }
        }
        DCFlushRange(image, size * size * 2);
    }
}

void InitializeTileEdgeTexture(ShaderTileEdge*) {
    u32 bytes = GXGetTexBufferSize(16, 16, GX_TF_IA8, GX_TRUE, 2);
    tileEdgeTextureData = new ("ShaderTileEdge.cpp", 84) u8[bytes];
    GXInitTexObj(&lbl_80317A20, tileEdgeTextureData, 16, 16, GX_TF_IA8, GX_REPEAT, GX_REPEAT, GX_TRUE);
    GXInitTexObjLOD(&lbl_80317A20, GX_NEAR_MIP_LIN, GX_NEAR, 0.0f, 1.0f, -1.0f, GX_FALSE, GX_FALSE,
                    GX_ANISO_1);

    FillEdgeLevels();
}

void ConfigureTileEdgeStage(TevSetup* setup) {
    GXTexMapID map = setup->Texture();
    GXLoadTexObj(&lbl_80317A20, map);
    GXSetNumIndStages(1);
    GXSetTevIndirect(GX_TEVSTAGE1, GX_INDTEXSTAGE0, GX_ITF_8, GX_ITB_ST, GX_ITM_0, GX_ITW_OFF,
                     GX_ITW_OFF, GX_FALSE, GX_FALSE, GX_ITBA_OFF);
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD0, map);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_4, GX_ITS_4);

    f32 matrix[2][3];
    matrix[0][0] = 0.5f;
    matrix[0][1] = 0.0f;
    matrix[0][2] = 0.0f;
    matrix[1][0] = 0.0f;
    matrix[1][1] = 0.5f;
    matrix[1][2] = 0.0f;
    GXSetIndTexMtx(GX_ITM_0, matrix, -5);
}
}
