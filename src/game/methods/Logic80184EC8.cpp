#include "dolphin/gx/GXStruct.h"
#include "dolphin/gx/GXGet.h"
#include "dolphin/gx/GXTransform.h"
#include "game/Directions.h"
#include "game/Message.h"
#include "game/Preload.h"

struct TextLayout {
    virtual ~TextLayout();
    Vec start;
    Vec cursor;
    f32 lineSpacing;
    u32 defaultColor;
    u32 secondaryColor;
    u32 color;
    s32 column;
    s32 total;
    s32 line;
    f32 width;
    f32 height;

    TextLayout(u32 primary, u32 secondary)
        : start(origin), cursor(origin), lineSpacing(0.0f), defaultColor(primary),
          secondaryColor(secondary), color(primary), column(0), total(0), line(0), width(0.0f),
          height(0.0f) {}

    TextLayout(u32 primary, u32 secondary, f32 x, f32 y, f32 z, f32 spacing)
        : start(origin), cursor(origin), lineSpacing(0.0f), defaultColor(primary),
          secondaryColor(secondary), color(primary), column(0), total(0), line(0), width(0.0f),
          height(0.0f) {
        start.x = x;
        start.y = y;
        start.z = z;
        lineSpacing = spacing;
    }
};

struct MessageLayout : TextLayout {
    MessageLayout(s32 font, u32 primary, u32 secondary);
    MessageLayout(s32 font, u32 primary, u32 secondary, f32 x, f32 y, f32 z, f32 spacing);
#ifdef AWL_HOST
    MessageLayout(s32 font, f32 x, f32 y, f32 z, f32 spacing, u32 primary, u32 secondary);
#endif
    virtual ~MessageLayout();

    s32 defaultFont;
    s32 font;
    f32 advance;

    f32 Width() const {
        return width;
    }

    f32 Height() const {
        return height;
    }
};

struct GlyphSize {
    s32 width;
    s32 height;
};

struct MessageLayoutVisitor : Message {
    u8 result;
    MessageLayout* layout;
};

MessageLayout::MessageLayout(s32 font, u32 primary, u32 secondary)
    : TextLayout(primary, secondary), defaultFont(font), font(defaultFont), advance(0.0f) {}

MessageLayout::MessageLayout(s32 font, u32 primary, u32 secondary, f32 x, f32 y, f32 z, f32 spacing)
    : TextLayout(primary, secondary, x, y, z, spacing), defaultFont(font), font(defaultFont),
      advance(0.0f) {}

#ifdef AWL_HOST
// DialogText and MenuRenderer put the coordinates before the colors.
// Win64 assigns registers by argument position, so this is a distinct
// constructor even though the console passes both signatures identically.
MessageLayout::MessageLayout(s32 font, f32 x, f32 y, f32 z, f32 spacing, u32 primary, u32 secondary)
    : TextLayout(primary, secondary, x, y, z, spacing), defaultFont(font), font(defaultFont),
      advance(0.0f) {}
#endif

extern "C" {
extern const GlyphSize fontGlyphSizes[];

static inline void AdvanceGlyph(MessageLayoutVisitor* visitor) {
    f32 width = fontGlyphSizes[visitor->layout->defaultFont].width;
    visitor->layout->advance += fontGlyphSizes[visitor->layout->font].width;
    if (visitor->layout->advance >= width) {
        MessageLayout* layout = visitor->layout;
        layout->column++;
        layout->total++;
        visitor->layout->advance -= width;
    }
    visitor->layout->cursor.x += visitor->layout->width;
}

bool AdvanceMessageLayoutSpace(MessageLayoutVisitor* visitor) {
    AdvanceGlyph(visitor);
    return false;
}

bool SetMessageFontFromToken(MessageLayoutVisitor* visitor, const u8* token) {
    s32 font = visitor->Argument(token, 0);
    MessageLayout* layout = visitor->layout;
    layout->font = font;
    layout->width = fontGlyphSizes[layout->font].width;
    layout->height = fontGlyphSizes[layout->font].height;
    return false;
}
}

static inline void LoadGlyphMatrix(MessageLayout* layout, u32 id, f32 x, f32 y, f32 z) {
    Mtx matrix;
    PSMTXScale(matrix, layout->width - 1.0f, layout->height - 1.0f, 1.0f);
    PSMTXTransApply(matrix, matrix, x, y, z);
    GXLoadPosMtxImm(matrix, id);
}

static inline void PositionGlyph(MessageLayout* layout) {
    f32 x = layout->cursor.x + (1.0f + layout->width) / 2.0f;
    f32 y = layout->cursor.y + (1.0f + layout->height) / 2.0f;
    f32 z = layout->cursor.z;
    LoadGlyphMatrix(layout, GX_PNMTX0, x, y, z);

    // Eight offset copies form the outline.
    LoadGlyphMatrix(layout, GX_PNMTX1, x - 2.0f, y - 2.0f, z + 0.01f);
    LoadGlyphMatrix(layout, GX_PNMTX2, x, y - 2.0f, z + 0.01f);
    LoadGlyphMatrix(layout, GX_PNMTX3, 2.0f + x, y - 2.0f, z + 0.01f);
    LoadGlyphMatrix(layout, GX_PNMTX4, 2.0f + x, y, z + 0.01f);
    LoadGlyphMatrix(layout, GX_PNMTX5, 2.0f + x, 2.0f + y, z + 0.01f);
    LoadGlyphMatrix(layout, GX_PNMTX6, x, 2.0f + y, z + 0.01f);
    LoadGlyphMatrix(layout, GX_PNMTX7, x - 2.0f, 2.0f + y, z + 0.01f);
    LoadGlyphMatrix(layout, GX_PNMTX8, x - 2.0f, y, z + 0.01f);
}

extern "C" bool PrepareOutlinedMessageGlyph(MessageLayoutVisitor* visitor, const u16* token) {
    PreloadTexture* texture = GetPreloadedTexture(gPreloadManager, 0, visitor->layout->font);
    s32 textureWidth = GXGetTexObjWidth(&texture->texture);
    s32 textureHeight = GXGetTexObjHeight(&texture->texture);
    f32 width = visitor->layout->Width();
    f32 height = visitor->layout->Height();
    BindPreloadedTexture(texture, GX_TEXMAP0);
#ifdef AWL_HOST
    // MES stores wide glyphs as two big-endian bytes at arbitrary offsets.
    const u8* bytes = reinterpret_cast<const u8*>(token);
    s32 offset = (s32)width * (((bytes[0] & 0xF) << 8) | bytes[1]);
#else
    s32 offset = (s32)width * (*token & 0xFFF);
#endif
    PositionGlyph(visitor->layout);

    Mtx matrix;
    PSMTXScale(matrix, (visitor->layout->width - 1.0f) / textureWidth,
               (visitor->layout->height - 1.0f) / textureHeight, 1.0f);
    PSMTXTransApply(matrix, matrix, (1.0f + offset % textureWidth) / textureWidth,
                    (1.0f + (s32)height * (offset / textureWidth)) / textureHeight, 1.0f);
    GXLoadTexMtxImm(matrix, GX_TEXMTX0, GX_MTX2x4);
    AdvanceGlyph(visitor);
    visitor->result = 1;
    return false;
}
