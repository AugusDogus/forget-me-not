#ifndef GAME_LIGHT_H
#define GAME_LIGHT_H

#include "dolphin/gx/GXStruct.h"
#include "game/Animation.h"

struct Light {
    GXLightObj object;
    Vec position;
    Vec viewPosition;
    Vec direction;
    Vec viewDirection;
    GXColor color;
    AnimationPose pose;
    MtxPtr parent;
    Light* next;
};

extern u32 lightCount;
extern u32 diffuseLightMask;
extern u32 specularLightMask;
extern u32 alphaLightMask;
extern u32 lbl_80349558; // Cleared with the masks. No reader has been identified.
extern GXColor ambientLight;
extern bool lightingEnabled;
extern u32 alphaLightMode;
extern bool specularOverride;
extern u8 specularIntensity;
extern f32 specularAmount;

#endif
