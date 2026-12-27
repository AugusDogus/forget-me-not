#include "dolphin/gx.h"
#include "game/DisplayObject.h"
#include "game/Field.h"
#include "game/LinkProtocol.h"

#ifdef AWL_HOST
#include "sdk/water.h"
typedef WaterSurface IndirectMaterial;
#else
struct IndirectMaterial {
    u32 field00;
    bool active;
    GXTexObj textures[3];
    Mtx texMatrix;
    Mtx projection;
    f32 indirect[2][3];
    GXColor tint;
};
#endif

#ifdef AWL_HOST
#include "sdk/shadow_receiver.h"
typedef ShaderReceiver ShadowShader;
#else
struct ShadowShader;
#endif

extern "C" {
void GXSetNumIndStages(u8);
void GXSetTevDirect(GXTevStageID);
void EnableDisplayTextures(bool);
void SetDisplayMaterialCallback(MaterialCallback);
void SetAlphaLightMode(u32);
void QueueGbaLinkResponse(u32, s32);
s32 GetGbaLinkResponse();
void CancelGbaLinkTransfer();

void SendCableLinkResponse(CableLink*, s32 response, u8 reset) {
    QueueGbaLinkResponse(response, reset);
}

void CancelCableLinkTransfer(CableLink*) {
    CancelGbaLinkTransfer();
}

s32 GetCableLinkResponse(CableLink*) {
    return GetGbaLinkResponse();
}

void DeactivateWaterSurface(IndirectMaterial* surface) {
    if (surface->active) {
        surface->active = false;
    }
}

void SetWaterSurfaceColor(IndirectMaterial* surface, GXColor* color) {
    surface->tint.r = color->r;
    surface->tint.g = color->g;
    surface->tint.b = color->b;
    surface->tint.a = color->a;
}

void ResetWaterSurfaceShader() {
    GXSetNumIndStages(0);
    GXSetTevDirect(GX_TEVSTAGE0);
    GXSetTevDirect(GX_TEVSTAGE1);
    EnableDisplayTextures(true);
    SetDisplayMaterialCallback(NULL);
}

void ResetFoamSurfaceShader() {
    SetDisplayMaterialCallback(NULL);
}

void RestoreShadowMaterialState() {
    SetDisplayMaterialCallback(NULL);
    EnableDisplayTextures(true);
}

void SetShadowReceiverMatrix(ShadowShader* receiver, const Mtx matrix) {
#ifdef AWL_HOST
    PSMTXCopy(matrix, receiver->matrix);
#else
    PSMTXCopy(matrix, Field<Mtx>(receiver, 0x28));
#endif
}

void DeactivateDepthReceiver() {
    SetDisplayMaterialCallback(NULL);
    SetAlphaLightMode(0);
}

void ResetLampOverlayShader() {
    SetDisplayMaterialCallback(NULL);
}

void ResetColorModifier() {
    SetDisplayMaterialCallback(NULL);
}
}
