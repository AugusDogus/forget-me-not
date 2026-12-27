#include "dolphin/mtx.h"
#include "dolphin/gx/GXStruct.h"
#include "dolphin/gx/GXGeometry.h"
#include "dolphin/gx/GXPixel.h"
#include "dolphin/gx/GXTev.h"
#include "dolphin/gx/GXTransform.h"
#include "dolphin/gx/GXImmediate.h"
#include "game/Message.h"

struct TextRenderer {
    virtual ~TextRenderer();
    virtual void Begin() = 0;
    virtual bool Next(const u8** text) = 0;
    virtual bool HasBreak(const u8* text) = 0;
    virtual bool AtEnd(const u8* text) = 0;
    virtual void NewLine() = 0;

    Vec origin, position;
    f32 spacing;
#ifdef AWL_HOST
    u32 color, outline, foreground;
#else
    GXColor color, outline, foreground;
#endif
    u32 column, count, line;
    f32 glyphWidth, glyphHeight;
};

extern "C" {
void GXSetNumChans(u8 count);
void GXSetChanMatColor(GXChannelID channel, GXColor color);
void GXSetChanCtrl(GXChannelID channel, GXBool enable, GXColorSrc ambient, GXColorSrc material,
                   u32 mask, GXDiffuseFn diffuse, GXAttnFn attenuation);
void DrawGlyphQuad();
void* AdvanceTextLineCounter(void* renderer);
void* AdvanceTextLinePosition(void* renderer);

static inline void DrawGlyph(u32 matrix) {
    GXSetCurrentMtx(matrix);
    DrawGlyphQuad();
}

#ifdef AWL_HOST
// Menu labels and message color tokens store 0xRRGGBBAA words.
static inline void SetGlyphColor(u32 color) {
    GXColor tint = {u8(color >> 24), u8(color >> 16), u8(color >> 8), u8(color)};
    GXSetChanMatColor(GX_COLOR0A0, tint);
}
#endif

s32 DrawOutlinedText(TextRenderer* renderer, const u8* text, u32 maxCount, u32 maxLines, u32 columns) {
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
    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    renderer->Begin();
    renderer->column = 0;
    renderer->count = 0;
    renderer->line = 0;
    renderer->position.x = renderer->origin.x;
    renderer->position.y = renderer->origin.y;
    renderer->position.z = renderer->origin.z;

    while (text) {
        if (renderer->Next(&text)) {
            // Draw the eight offsets behind the centered glyph.
#ifdef AWL_HOST
            SetGlyphColor(renderer->outline);
#else
            GXSetChanMatColor(GX_COLOR0A0, renderer->outline);
#endif
            DrawGlyph(GX_PNMTX8);
            DrawGlyph(GX_PNMTX7);
            DrawGlyph(GX_PNMTX6);
            DrawGlyph(GX_PNMTX5);
            DrawGlyph(GX_PNMTX4);
            DrawGlyph(GX_PNMTX3);
            DrawGlyph(GX_PNMTX2);
            DrawGlyph(GX_PNMTX1);
#ifdef AWL_HOST
            SetGlyphColor(renderer->foreground);
#else
            GXSetChanMatColor(GX_COLOR0A0, renderer->foreground);
#endif
            DrawGlyph(GX_PNMTX0);
        }
        if (text) {
            if (columns && renderer->column >= columns && !renderer->HasBreak(text)) {
                AdvanceTextLineCounter(renderer);
                AdvanceTextLinePosition(renderer);
                renderer->NewLine();
            }
            if (maxLines && renderer->line >= maxLines && !renderer->AtEnd(text)) {
                return 2;
            }
            if (maxCount && renderer->count >= maxCount && !renderer->AtEnd(text)) {
                return 1;
            }
        }
    }
    return 0;
}
}

extern "C" void DrawGlyphQuad() {
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition2f32(-0.5f, -0.5f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition2f32(0.5f, -0.5f);
    GXTexCoord2f32(1.0f, 0.0f);
    GXPosition2f32(0.5f, 0.5f);
    GXTexCoord2f32(1.0f, 1.0f);
    GXPosition2f32(-0.5f, 0.5f);
    GXTexCoord2f32(0.0f, 1.0f);
}

inline Message::~Message() {}

struct MessageProbe : Message {
    MessageProbe() : result(0) {}
    virtual ~MessageProbe();
    virtual bool On00(const u8* token);
    virtual bool On01(const u8* token);
    virtual bool On02(const u8* token);
    virtual bool OnWide(const u8* token);

    s32 result;
};

struct MessageStep : Message {
    MessageStep(TextRenderer* target) : result(false), layout(target) {}
    virtual ~MessageStep();
    virtual bool On01(const u8* token);
    virtual bool On02(const u8* token);
    virtual bool On11(const u8* token);
    virtual bool On14(const u8* token);
    virtual bool On13(const u8* token);
    virtual bool On12(const u8* token);
    virtual bool On10(const u8* token);
    virtual bool On15(const u8* token);
    virtual bool On16(const u8* token);
    virtual bool On17(const u8* token);
    virtual bool On18(const u8* token);
    virtual bool On19(const u8* token);
    virtual bool OnWide(const u8* token);

    bool result;
    TextRenderer* layout;
};

inline MessageProbe::~MessageProbe() {}

inline MessageStep::~MessageStep() {}

extern "C" {
bool StepMessageLayout(TextRenderer* layout, const u8** token) {
    MessageStep visitor(layout);
    *token = visitor.Step(*token);
    return visitor.result;
}

static inline bool CheckMessage(const u8* token, s32 expected) {
    s32 result;
    {
        MessageProbe visitor;
        while (token) {
            token = visitor.Step(token);
        }
        result = visitor.result;
    }
    return result == expected;
}

bool HasMessageLineBreakAhead(void*, const u8* token) {
    return CheckMessage(token, 2);
}

bool IsMessageEndAhead(void*, const u8* token) {
    return CheckMessage(token, 1);
}
}
