#include "dolphin/mtx.h"
#include "game/Texture.h"

extern const Vec unitScale = {1.0f, 1.0f, 1.0f};

struct GlyphSize {
    s32 width;
    s32 height;
};

extern const GlyphSize glyphSizes[] = {
    {24, 24}, {16, 16}, {12, 24}, {16, 32},
};

// Three corners define each of the six frustum planes.
extern const u32 frustumPlaneCorners[6][3] = {
    {0, 1, 2}, {4, 5, 6}, {0, 2, 4}, {1, 3, 5}, {0, 1, 4}, {2, 3, 6},
};

extern const TextureBlock depthMaskBlock = {3, 2, 7, 3, 1};
extern const TextureBlock tileEdgeBlock = {2, 2, 3, 3, 2};
