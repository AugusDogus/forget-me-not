#include "dolphin/gx.h"
#include "dolphin/mtx.h"

extern "C" {
Vec lastErasePosition;
Vec lastEraseDirection;

GXColor starColors[8];
Mtx billboardRotation;

f32 savedProjection[GX_PROJECTION_SZ];

GXTexObj* materialTextures[8];
MtxPtr materialMatrices[8];
GXColor materialColors[8];
GXTexGenSrc materialTexCoordSources[8];

Mtx eraseProjection;
Mtx eraseTextureMatrix;
GXTexObj tileEdgeTexture;
}
