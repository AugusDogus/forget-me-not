#include "dolphin/mtx.h"
#include "game/Memory.h"
#include "game/Screen.h"
#include "game/Task.h"
#include "game/Texture.h"
#include "game/TevSetup.h"
#include "dolphin/gx.h"

#ifdef AWL_HOST
#include "game/TextureRenderer.h"
#else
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

extern "C" void ReleaseTextureRenderer(TextureRenderer* renderer);
#endif

TextureRenderer::TextureRenderer() : active(false) {}

TextureRenderer::~TextureRenderer() {
    ReleaseTextureRenderer(this);
}

extern "C" void InitializeTextureRenderer(TextureRenderer* self, u32 width, u32 height, GXTexFmt format) {
    if (self->active) {
        return;
    }
    self->active = true;
    Screen* screen = gScreen;
    self->screenWidth = screen->mode->fbWidth;
    self->screenHeight = screen->mode->efbHeight;
    C_MTXOrtho(self->projection, 0.0f, self->screenHeight, 0.0f, self->screenWidth, 0.0f, 1.0f);

    self->width = width;
    self->height = height;
    self->format = format;
    self->bufferSize = GXGetTexBufferSize(self->width, self->height, self->format, GX_FALSE, 0);
    self->pixels = new ("TextureRenderer.cpp", 62) u8[self->bufferSize];

    self->texture.image = &self->header;
    self->texture.clut = NULL;
    self->header.height = self->height;
    self->header.width = self->width;
    self->header.format = self->format;
    self->header.data = self->pixels;
    self->header.wrapS = GX_CLAMP;
    self->header.wrapT = GX_CLAMP;
    self->header.minFilter = GX_LINEAR;
    self->header.magFilter = GX_LINEAR;
    self->header.lodBias = 0.0f;
    self->header.edgeLod = GX_FALSE;
    self->header.minLod = 0;
    self->header.maxLod = 0;
    self->header.unpacked = false;
}

extern "C" void SetupTextureDisplayStage(void*, TextureEntry* entry) {
    Mtx model;
    PSMTXIdentity(model);
    GXLoadPosMtxImm(model, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_F32, 0);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);

    TevSetup setup(false);
    GXTexCoordID coord = setup.Coord();
    GXTexMapID map = setup.Texture();
    GXSetTexCoordGen(coord, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);

    GXTexObj texture;
    InitTexture(&texture, entry);
    GXLoadTexObj(&texture, map);

    GXTevStageID stage = setup.Stage();
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_ZERO, GX_CC_TEXC);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    SetStageSwap(stage, GX_TEV_SWAP0, GX_TEV_SWAP0);
    setup.Append(coord, map, GX_COLOR_NULL);
    setup.Apply();
}
