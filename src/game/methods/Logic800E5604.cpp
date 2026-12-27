#include "game/Agc.h"
#include "dolphin/gx/GXGeometry.h"
#include "dolphin/gx/GXImmediate.h"

#ifdef AWL_HOST
#include "game/AgcSprite.h"
#else
struct AgcSprite {
    virtual ~AgcSprite();

    u8 frame;
    GXTexObj* texture;
    Agc* resource;
    AgcGroup group;
    AgcAnimation animation;
};
#endif

extern "C" {
u32 GetAgcSpriteFrameCount(AgcSprite* self) {
    return self->resource->Group(self->animation.rootIndex, self->animation.groupIndex)->frameCount;
}

u32 GetAgcSpriteQuadCount(AgcSprite* self, u32 frame) {
    return self->resource->Frame(self->animation.rootIndex, self->animation.groupIndex, frame)
        ->quadCount;
}

void DrawAgcSpriteQuad(AgcSprite* self, u32 frameIndex, u32 quadIndex) {
    AgcFrameData* frame =
        self->resource->Frame(self->animation.rootIndex, self->animation.groupIndex, frameIndex);
    AgcQuadData* quad = self->resource->Quad(self->animation.rootIndex, self->animation.groupIndex,
                                             frameIndex, quadIndex);
    f32 x = frame->x + quad->left;
    f32 y = frame->y + quad->top;
    f32 width = quad->right - quad->left;
    f32 height = quad->bottom - quad->top;
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition2f32(x, y);
    GXTexCoord2f32(quad->u0, quad->v0);
    GXPosition2f32(x + width, y);
    GXTexCoord2f32(quad->u1, quad->v0);
    GXPosition2f32(x + width, y + height);
    GXTexCoord2f32(quad->u1, quad->v1);
    GXPosition2f32(x, y + height);
    GXTexCoord2f32(quad->u0, quad->v1);
    GXEnd();
}
}
