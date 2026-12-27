#include "game/TevSetup.h"
#include "game/GplModifier.h"
#include "dolphin/gx/GXGeometry.h"
#include "dolphin/gx/GXTev.h"

extern "C" {
void GXSetNumChans(u8 count);
void GDSetGenMode(u8 coords, u8 channels, u8 stages);
void GDSetTevOrder(GXTevStageID stage, GXTexCoordID coord0, GXTexMapID map0, GXChannelID channel0,
                   GXTexCoordID coord1, GXTexMapID map1, GXChannelID channel1);
void GDSetTevColorCalc(GXTevStageID stage, GXTevColorArg a, GXTevColorArg b, GXTevColorArg c,
                       GXTevColorArg d, GXTevOp op, GXTevBias bias, GXTevScale scale, u8 clamp,
                       GXTevRegID out);
void GDSetTevAlphaCalcAndSwap(GXTevStageID stage, GXTevAlphaArg a, GXTevAlphaArg b,
                              GXTevAlphaArg c, GXTevAlphaArg d, GXTevOp op, GXTevBias bias,
                              GXTevScale scale, u8 clamp, GXTevRegID out,
                              GXTevSwapSel raster, GXTevSwapSel texture);
void GDSetTexCoordGen(GXTexCoordID coord, GXTexGenType type, GXTexGenSrc src, u8 normalize, u32 post);
void GXSetTexCoordScaleManually(GXTexCoordID coord, u8 enable, u16 width, u16 height);
}

TevSetup::TevSetup(bool useDisplayList)
    : count(0), coordCount(0), channelCount(0), textureCount(0), matrixCount(0),
      registerCount(1), displayList(useDisplayList) {}

void TevSetup::Append(GXTexCoordID coord, GXTexMapID texture, GXChannelID channel) {
    Order& order = orders[count];
    order.coord = coord;
    order.texture = texture;
    order.channel = channel;
    ++count;
}

GXTevStageID TevSetup::Stage() const {
    return static_cast<GXTevStageID>(count);
}

void TevSetup::SetStage(u32 index) {
    count = index;
}

GXTexCoordID TevSetup::Coord() {
    return static_cast<GXTexCoordID>(coordCount++);
}

GXTexMapID TevSetup::Texture() {
    return static_cast<GXTexMapID>(textureCount++);
}

u32 TevSetup::Matrix() {
    return GX_TEXMTX0 + 3 * matrixCount++;
}

GXTevRegID TevSetup::Register() {
    return static_cast<GXTevRegID>(registerCount++);
}

GXChannelID TevSetup::Color() {
    if (channelCount < 1) {
        channelCount = 1;
    }
    return GX_COLOR0A0;
}

static inline void RecordTevStages(TevSetup* self) {
    for (u32 i = 0; i < self->count; i += 2) {
        const TevSetup::Order* pair = &self->orders[i];
        if (i >= self->count - 1) {
            GDSetTevOrder(static_cast<GXTevStageID>(i), pair[0].coord, pair[0].texture, pair[0].channel,
                          GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
        } else {
            GDSetTevOrder(static_cast<GXTevStageID>(i), pair[0].coord, pair[0].texture, pair[0].channel,
                          pair[1].coord, pair[1].texture, pair[1].channel);
        }
    }
    GDSetGenMode(self->coordCount, self->channelCount, self->count);
}

void TevSetup::Apply() {
    if (displayList) {
        // GD writes two stages in one command. An odd final stage has no partner.
        RecordTevStages(this);
    } else {
        for (u32 i = 0; i < count; ++i) {
            Order& entry = orders[i];
            GXSetTevOrder(static_cast<GXTevStageID>(i), entry.coord, entry.texture, entry.channel);
        }
        GXSetNumTexGens(coordCount);
        GXSetNumChans(channelCount);
        GXSetNumTevStages(count);
    }
}

struct MaterialStage {
    GXTevColorArg colorA, colorB, colorC, colorD;
    GXTevOp colorOp;
    GXTevBias colorBias;
    GXTevScale colorScale;
    GXBool colorClamp;
    GXTevRegID colorOut;
    GXTevAlphaArg alphaA, alphaB, alphaC, alphaD;
    GXTevOp alphaOp;
    GXTevBias alphaBias;
    GXTevScale alphaScale;
    GXBool alphaClamp;
    GXTevRegID alphaOut;

    void Init(GXTevStageID stage, int mode);

    void SetColor(GXTevColorArg a, GXTevColorArg b, GXTevColorArg c, GXTevColorArg d, GXTevScale scale) {
        colorA = a;
        colorB = b;
        colorC = c;
        colorD = d;
        colorOp = GX_TEV_ADD;
        colorScale = scale;
    }

    void SetAlpha(GXTevAlphaArg a, GXTevAlphaArg b, GXTevAlphaArg c, GXTevAlphaArg d) {
        alphaA = a;
        alphaB = b;
        alphaC = c;
        alphaD = d;
        alphaOp = GX_TEV_ADD;
    }
};

void MaterialStage::Init(GXTevStageID stage, int mode) {
    GXTevColorArg color;
    GXTevAlphaArg alpha;
    GXTevScale scale;
    if (stage != GX_TEVSTAGE0) {
        color = GX_CC_CPREV;
        alpha = GX_CA_APREV;
        scale = GX_CS_SCALE_1;
    } else {
        color = GX_CC_RASC;
        alpha = GX_CA_RASA;
        scale = GX_CS_SCALE_1;
    }

    switch (mode) {
    case 1:
        SetColor(GX_CC_ZERO, GX_CC_TEXC, color, GX_CC_ZERO, scale);
        SetAlpha(GX_CA_ZERO, GX_CA_TEXA, alpha, GX_CA_ZERO);
        break;
    case 2:
        SetColor(color, GX_CC_TEXC, GX_CC_TEXA, GX_CC_ZERO, GX_CS_SCALE_1);
        SetAlpha(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, alpha);
        break;
    case 3:
        SetColor(color, GX_CC_ONE, GX_CC_TEXC, GX_CC_ZERO, GX_CS_SCALE_1);
        SetAlpha(GX_CA_ZERO, GX_CA_TEXA, alpha, GX_CA_ZERO);
        break;
    case 4:
        SetColor(GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, GX_CS_SCALE_1);
        SetAlpha(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
        break;
    case 5:
        SetColor(GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, color, scale);
        SetAlpha(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, alpha);
        break;
    case 6:
        SetColor(color, GX_CC_ONE, GX_CC_RASA, GX_CC_ZERO, scale);
        SetAlpha(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, alpha);
        break;
    }
    colorBias = GX_TB_ZERO;
    colorClamp = GX_TRUE;
    colorOut = GX_TEVPREV;
    alphaBias = GX_TB_ZERO;
    alphaScale = GX_CS_SCALE_1;
    alphaClamp = GX_TRUE;
    alphaOut = GX_TEVPREV;
}

static inline void SendStage(GXTevStageID stage, int mode) {
    MaterialStage m;
    m.Init(stage, mode);
    GXSetTevColorIn(stage, m.colorA, m.colorB, m.colorC, m.colorD);
    GXSetTevColorOp(stage, m.colorOp, m.colorBias, m.colorScale, m.colorClamp, m.colorOut);
    GXSetTevAlphaIn(stage, m.alphaA, m.alphaB, m.alphaC, m.alphaD);
    GXSetTevAlphaOp(stage, m.alphaOp, m.alphaBias, m.alphaScale, m.alphaClamp, m.alphaOut);
    GXSetTevSwapMode(stage, GX_TEV_SWAP0, GX_TEV_SWAP0);
}

void SetMaterialStage(GXTevStageID stage, int mode) {
    SendStage(stage, mode);
}

static inline void RecordStage(GXTevStageID stage, int mode) {
    MaterialStage m;
    m.Init(stage, mode);
    GDSetTevColorCalc(stage, m.colorA, m.colorB, m.colorC, m.colorD, m.colorOp, m.colorBias,
                      m.colorScale, m.colorClamp, m.colorOut);
    GDSetTevAlphaCalcAndSwap(stage, m.alphaA, m.alphaB, m.alphaC, m.alphaD, m.alphaOp,
                             m.alphaBias, m.alphaScale, m.alphaClamp, m.alphaOut,
                             GX_TEV_SWAP0, GX_TEV_SWAP0);
}

void TevSetup::AddMaterial(MaterialState* material) {
    // Each four-bit field selects one stage. Mode 5 ends the texture chain.
    int mode;
    for (u8 shift = 0; ; shift += 4) {
        mode = (material->mode >> shift) & 15;
        if (!mode) {
            break;
        }
        GXTevStageID stage = Stage();
        if (displayList) {
            RecordStage(stage, mode);
        } else {
            SendStage(stage, mode);
        }
        switch (mode) {
        case 1:
        case 2:
        case 3:
        case 4: {
            GXChannelID channel;
            if (stage != GX_TEVSTAGE0 || mode == 4) {
                channel = GX_COLOR_NULL;
            } else {
                channel = Color();
            }
            GXTexCoordID coord = Coord();
            if (displayList) {
                GDSetTexCoordGen(coord, GX_TG_MTX2x4, GX_TG_TEX0, GX_FALSE, GX_PTIDENTITY);
            } else {
                GXSetTexCoordGen(coord, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
                SetTexCoordScale(coord, material->width, material->height);
            }
            Append(coord, Texture(), channel);
            break;
        }
        case 5:
            Append(GX_TEXCOORD_NULL, GX_TEXMAP_NULL, Color());
            break;
        }
        if (mode == 5) {
            break;
        }
    }
    // The optional final stage uses alpha from the second color channel.
    if (material->enabled) {
        GXTevStageID stage = Stage();
        if (displayList) {
            RecordStage(stage, 6);
        } else {
            SendStage(stage, 6);
        }
        channelCount = 2;
        Append(GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR1A1);
    }
}

static u32 manualScales;

void ResetTexCoordScales() {
    manualScales = 0;
}

void SetTexCoordScale(GXTexCoordID coord, u16 width, u16 height) {
    u32 bits[] = {1, 2, 4, 8, 16, 32, 64, 128};
    manualScales |= bits[coord];
    GXSetTexCoordScaleManually(coord, GX_TRUE, width, height);
}

void RestoreTexCoordScales() {
    if (manualScales) {
        int coord = 0;
        while (manualScales) {
            if (manualScales & 1) {
                GXSetTexCoordScaleManually(static_cast<GXTexCoordID>(coord), GX_FALSE, 1, 1);
            }
            ++coord;
            manualScales >>= 1;
        }
    }
}
