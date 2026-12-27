#include "dolphin/gx.h"
#include "game/DisplayObject.h"
#include "game/ShadowManager.h"

extern const GXColor shadowFogColor;
extern u16 shadowViewportWidth, shadowViewportHeight;
extern bool shadowFogEnabled;
extern f32 shadowFogStart, shadowFogEnd;
extern f32 shadowPassStrength;

extern "C" {
void ConfigureSolidShadowStage(f32, f32);
void ConfigureTexturedShadowStage(f32);
void KeepDualChannelShadowMaterial(MaterialState*);
void KeepTexturedShadowMaterial(MaterialState*);
void KeepRedChannelShadowMaterial(MaterialState*);
}

s32 ShadowManager::Draw(u32) {
    using namespace ShadowPasses;
    GXSetViewport(0.0f, 0.0f, shadowViewportWidth, shadowViewportHeight, 0.0f, 1.0f);
    GXSetScissor(2, 2, shadowViewportWidth - 4, shadowViewportHeight - 4);
    GXGetProjectionv(savedProjection);
    GXSetProjection(projectionCamera.projection, projectionCamera.kind);
    GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_OR, GX_GREATER, 0);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    if (shadowFogEnabled) {
        GXSetFog(GX_FOG_ORTHO_LIN, shadowFogStart, shadowFogEnd, 1.0f, 1024.0f, shadowFogColor);
    }
    return 0;
}

extern "C" void SetShadowOrthographicProjection(ShadowManager*, f32 top, f32 bottom, f32 left, f32 right,
                                               f32 nearZ, f32 farZ) {
    using ShadowPasses::projectionCamera;
    C_MTXOrtho(projectionCamera.projection, top, bottom, left, right, nearZ, farZ);
    C_MTXLightOrtho(projectionCamera.texture, top, bottom, left, right, 0.5f, -0.5f, 0.5f, 0.5f);
    projectionCamera.kind = GX_ORTHOGRAPHIC;
}

s32 ShadowPasses::Pass40::Draw(u32) {
    ConfigureSolidShadowStage(shadowPassStrength, shadowPassStrength);
    SetMaterialCallback(KeepDualChannelShadowMaterial);
    EnableTextures(false);
    return 0;
}

s32 ShadowPasses::Pass50::Draw(u32) {
    ConfigureTexturedShadowStage(shadowPassStrength);
    SetMaterialCallback(KeepTexturedShadowMaterial);
    EnableTextures(true);
    return 0;
}

s32 ShadowPasses::Pass20::Draw(u32) {
    ConfigureSolidShadowStage(shadowPassStrength, 0.0f);
    SetMaterialCallback(KeepRedChannelShadowMaterial);
    EnableTextures(false);
    return 0;
}

extern "C" ShadowExtents* SetShadowExtents(f32 halfWidth, f32 halfHeight, f32 nearZ, f32 farZ) {
    using ShadowPasses::extents;
    extents.halfWidth = halfWidth;
    extents.halfHeight = halfHeight;
    extents.nearZ = nearZ;
    extents.farZ = farZ;
    return &extents;
}
