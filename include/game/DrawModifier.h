#ifndef GAME_DRAW_MODIFIER_H
#define GAME_DRAW_MODIFIER_H

#include "dolphin/gx/GXStruct.h"

struct DrawModifier {
    virtual ~DrawModifier() {}
    virtual void Begin() { Apply(); }
    virtual void End() { Reset(); }
    virtual void Apply() = 0;
    virtual void Reset() = 0;
};

struct ColorModifier : DrawModifier {
    ColorModifier() {
        color.r = color.g = color.b = color.a = 255;
    }
    virtual ~ColorModifier() {}
    void Apply();
    void Reset();
    void SetColor(GXColor rgb) { color = rgb; }

    GXColor color;
};

#endif
