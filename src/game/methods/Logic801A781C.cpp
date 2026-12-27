#include "game/Light.h"

u32 lightCount;
u32 diffuseLightMask;
u32 specularLightMask;
u32 alphaLightMask;
u32 lbl_80349558;
GXColor ambientLight;
bool lightingEnabled;
u32 alphaLightMode;
bool specularOverride;
u8 specularIntensity;
f32 specularAmount;

Light specularLights[8];

extern "C" {
void GXInitLightColor(GXLightObj*, GXColor);
void GXInitLightPos(GXLightObj*, f32, f32, f32);
void GXInitLightDir(GXLightObj*, f32, f32, f32);
void GXInitSpecularDir(GXLightObj*, f32, f32, f32);
void GXInitLightAttn(GXLightObj*, f32, f32, f32, f32, f32, f32);
void GXInitLightSpot(GXLightObj*, f32, GXSpotFn);
void GXInitLightDistAttn(GXLightObj*, f32, f32, GXDistAttnFn);
void GXLoadLightObjImm(GXLightObj*, GXLightID);
void GXSetChanAmbColor(GXChannelID, GXColor);
void GXSetChanMatColor(GXChannelID, GXColor);
void GXSetChanCtrl(GXChannelID, GXBool, GXColorSrc, GXColorSrc, u32, GXDiffuseFn, GXAttnFn);

void AddDiffuseLight(Light* light) {
    if (lightCount >= 8) {
        return;
    }
    GXColor color;
    color.r = light->color.r;
    color.g = light->color.g;
    color.b = light->color.b;
    color.a = 255;
    GXInitLightColor(&light->object, color);
    GXInitLightPos(&light->object, light->viewPosition.x, light->viewPosition.y,
                   light->viewPosition.z);
    GXInitLightDir(&light->object, light->viewDirection.x, light->viewDirection.y,
                   light->viewDirection.z);
    GXInitLightSpot(&light->object, 0.0f, GX_SP_OFF);
    GXInitLightDistAttn(&light->object, 0.0f, 0.0f, GX_DA_OFF);
    GXLightID id = static_cast<GXLightID>(1 << lightCount);
    GXLoadLightObjImm(&light->object, id);
    diffuseLightMask |= id;
    ++lightCount;
}

void AddSpecularLight(Light* light) {
    if (lightCount >= 8) {
        return;
    }
    specularLights[lightCount] = *light;
    GXColor& color = specularLights[lightCount].color;
    color.a = (color.r + color.g + color.b) / 3;
    GXLightID id = static_cast<GXLightID>(1 << lightCount);
    specularLightMask |= id;
    ++lightCount;
}

void AddAlphaLight(Light* light) {
    if (lightCount >= 8) {
        return;
    }
    GXInitLightColor(&light->object, light->color);
    GXInitLightPos(&light->object, light->viewPosition.x, light->viewPosition.y,
                   light->viewPosition.z);
    GXInitLightDir(&light->object, light->viewDirection.x, light->viewDirection.y,
                   light->viewDirection.z);
    GXInitLightAttn(&light->object, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);
    GXLightID id = static_cast<GXLightID>(1 << lightCount);
    GXLoadLightObjImm(&light->object, id);
    alphaLightMask |= id;
    ++lightCount;
}

void SetAmbientLighting(GXColor ambient) {
    lightingEnabled = true;
    ambient.a = 0;
    ambientLight.r = ambient.r;
    ambientLight.g = ambient.g;
    ambientLight.b = ambient.b;
    ambientLight.a = ambient.a;
    GXSetChanAmbColor(GX_COLOR0A0, ambientLight);

    // GX_ALPHA1 reads only the alpha byte.
    GXColor alpha;
    alpha.a = 0;
    GXSetChanAmbColor(GX_ALPHA1, alpha);
    alpha.a = 255;
    GXSetChanMatColor(GX_ALPHA1, alpha);
}

#ifdef AWL_HOST
void ConfigureDisplayLightChannels(bool lit, bool vertexColors) {
    const GXColorSrc material = vertexColors ? GX_SRC_VTX : GX_SRC_REG;
#else
void ConfigureDisplayLightChannels(bool lit, GXColorSrc material) {
#endif
    if (!lit || !lightingEnabled) {
        GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, material, GX_LIGHT_NULL, GX_DF_NONE,
                      GX_AF_NONE);
        return;
    }
    GXSetChanCtrl(GX_COLOR0, GX_TRUE, GX_SRC_REG, material, diffuseLightMask, GX_DF_CLAMP, GX_AF_SPOT);
    switch (alphaLightMode) {
    default:
    case 0:
        GXSetChanCtrl(GX_ALPHA0, GX_FALSE, GX_SRC_REG, material, GX_LIGHT_NULL, GX_DF_CLAMP,
                      GX_AF_SPOT);
        break;
    case 1:
        GXSetChanCtrl(GX_ALPHA0, GX_TRUE, GX_SRC_REG, material, alphaLightMask, GX_DF_CLAMP,
                      GX_AF_SPOT);
        break;
    case 2:
        GXSetChanCtrl(GX_ALPHA0, GX_TRUE, GX_SRC_REG, material, alphaLightMask, GX_DF_CLAMP,
                      GX_AF_SPOT);
        break;
    }
}

void ApplySpecularLighting(u8 intensity, f32 amount) {
    u32 i;
    GXLightID id;
    GXLightID mask;
    if (!intensity) {
        GXSetChanCtrl(GX_ALPHA1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                      GX_AF_NONE);
        return;
    }
    mask = static_cast<GXLightID>(specularLightMask);
    GXSetChanCtrl(GX_ALPHA1, GX_TRUE, GX_SRC_REG, GX_SRC_REG, mask, GX_DF_NONE, GX_AF_SPEC);
    if (specularOverride) {
        intensity = specularIntensity;
        amount = specularAmount;
    }
    for (i = 0; i < 8; ++i) {
        id = static_cast<GXLightID>(1 << i);
        if (mask & id) {
            Light* light = &specularLights[i];
            // The specular channel uses just the light's alpha.
            GXColor alpha;
            alpha.a = light->color.a * intensity / 255;
            GXInitLightColor(&light->object, alpha);
            GXInitSpecularDir(&light->object, light->viewDirection.x, light->viewDirection.y,
                              light->viewDirection.z);
            GXInitLightAttn(&light->object, 0.0f, 0.0f, 1.0f, amount / 2.0f, 0.0f,
                            1.0f - amount / 2.0f);
            GXLoadLightObjImm(&light->object, id);
        }
    }
}
}
