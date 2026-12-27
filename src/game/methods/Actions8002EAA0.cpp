#include "dolphin/types.h"

extern "C" {
void GetLivestockModelDimensions(s32 variant, f32* scale, f32* height, f32* width, f32* distance);

f32 GetLivestockPreviewScale(s32 variant) {
    f32 distance;
    GetLivestockModelDimensions(variant, NULL, NULL, NULL, &distance);
    return distance;
}
}
