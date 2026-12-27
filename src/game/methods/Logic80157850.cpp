#include "dolphin/gx/GXStruct.h"
#include "dolphin/gx/GXGeometry.h"
#include "dolphin/gx/GXVert.h"

struct FadeOverlay;

struct FadeEdge {
    int y;
    int alpha;

    void Emit(f32 x, bool bottom) const {
        if (!bottom) {
            GXPosition2f32(x, y);
        } else {
            GXPosition2f32(x, 448 - y);
        }
        GXColor4u8(0, 0, 0, alpha);
    }
};

extern "C" void EmitBlackoutQuad(FadeOverlay*, const FadeEdge*, const FadeEdge*, bool);

extern "C" void DrawBlackoutBands(FadeOverlay* overlay, int height) {
    FadeEdge edges[3];
    edges[0].y = 0;
    edges[0].alpha = 255;
    edges[1].y = height - 128;
    edges[1].alpha = 255;
    if (height > 224)
        height = 224;
    f32 delta = height - edges[1].y;
    edges[2].y = height;
    f32 scaled = 255.0f * delta;
    f32 amount = scaled / 128.0f;
    edges[2].alpha = 255.0f - amount;
    GXBegin(GX_QUADS, GX_VTXFMT0, 16);
    for (int i = 0; i < 2; ++i) {
        EmitBlackoutQuad(overlay, &edges[0], &edges[1], i != 0);
        EmitBlackoutQuad(overlay, &edges[1], &edges[2], i != 0);
    }
    GXEnd();
}

extern "C" void EmitBlackoutQuad(FadeOverlay*, const FadeEdge* outer, const FadeEdge* inner,
                            bool bottom) {
    if (!bottom) {
        outer->Emit(0, bottom);
        outer->Emit(640, bottom);
        inner->Emit(640, bottom);
        inner->Emit(0, bottom);
    } else {
        inner->Emit(0, bottom);
        inner->Emit(640, bottom);
        outer->Emit(640, bottom);
        outer->Emit(0, bottom);
    }
}
