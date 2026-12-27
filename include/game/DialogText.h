#ifndef GAME_DIALOG_TEXT_H
#define GAME_DIALOG_TEXT_H

#include "dolphin/gx/GXStruct.h"
#include "dolphin/mtx.h"

struct TextRenderer {
    virtual ~TextRenderer() {}
    virtual void Begin() = 0;
    virtual bool Next(const u8** text) = 0;
    virtual bool HasBreak(const u8* text) = 0;
    virtual bool AtEnd(const u8* text) = 0;
    virtual void NewLine() {}

    Vec origin, position;
    f32 spacing;
    GXColor color, outline, foreground;
    u32 column, count, line;
    f32 glyphWidth, glyphHeight;
};

struct DialogText : TextRenderer {
    DialogText(s32 font, f32 x, f32 y, f32 z, f32 spacing, u32 color, u32 shadow);

    virtual ~DialogText() {}
    void Begin();
    bool Next(const u8** text);
    bool HasBreak(const u8* text);
    bool AtEnd(const u8* text);
    void NewLine();

    s32 initialFont;
    s32 font;
    f32 offset;
};

extern "C" s32 DrawOutlinedText(TextRenderer*, const u8*, u32, u32, u32);

#endif
