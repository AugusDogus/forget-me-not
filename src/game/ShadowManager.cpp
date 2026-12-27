#include "game/CameraFrustum.h"
#include "game/CaptureTexture.h"
#include "game/Memory.h"
#include "game/Screen.h"
#include "game/ShadowManager.h"
#include "game/Directions.h"

bool shadowManagerInitialized;

ShadowManager::ShadowManager() : Singleton<ShadowManager, &gShadowManager>(this) {
    shadowManagerInitialized = false;
}

extern "C" {
extern CameraFrustum lbl_802FBF24;
const Vec* shadowBoundsPoints;
u32 shadowBoundsPointCount;
s32 shadowBoundsInWorldSpace;

void SetShadowCameraFrustum(ShadowManager*, f32 fov, f32 aspect, f32 nearZ, f32 farZ) {
    BuildCameraFrustum(&lbl_802FBF24, fov, aspect, nearZ, farZ);
    shadowBoundsPoints = GetCameraFrustumCorners(&lbl_802FBF24);
    shadowBoundsPointCount = 8;
    shadowBoundsInWorldSpace = 0;
}
}

#ifdef AWL_HOST
#include "sdk/shadow_receiver.h"
typedef ShaderReceiver ShadowShader;
typedef ShaderDepthReceiver DepthReceiver;
#else
struct ShadowShader {
    ShadowShader();
    virtual ~ShadowShader();
    virtual void Begin();
    virtual void End();
    virtual void SetProjection();
    virtual void Draw();
    virtual void Init();
    u8 data[0x58 - 4];
    bool mode1, mode2, mode3;
    void* resource;
};

struct DepthReceiver : ShadowShader {
    DepthReceiver();
    u8 data60[0x98 - 0x60];
};
#endif

CaptureTexture* shadowCaptureTexture;
ShadowShader* shadowReceiverShader;
u16 shadowViewportWidth, shadowViewportHeight, lbl_80349380, lbl_80349382;
extern Vec shadowGroundPoint;
f32 shadowStrength;
bool shadowFogEnabled;
f32 shadowFogStart, shadowFogEnd;

extern "C" void InitializeShadowManager(ShadowManager*, bool depth) {
    if (shadowManagerInitialized) {
        return;
    }
    shadowManagerInitialized = true;
    gScreen->SetClearColor(128, 128, 128, 255);
    shadowViewportWidth = gScreen->mode->fbWidth;
    shadowViewportHeight = gScreen->mode->efbHeight;
    lbl_80349380 = shadowViewportWidth / 2;
    lbl_80349382 = shadowViewportHeight / 2;
    static Vec center = origin;
    shadowBoundsPoints = &center;
    shadowBoundsPointCount = 1;
    shadowBoundsInWorldSpace = 0;
    shadowCaptureTexture = new ("Shadow.cpp", 284)
        CaptureTexture(lbl_80349380, lbl_80349382, GX_TF_RGB5A3, GX_CLAMP, GX_LINEAR);
    shadowCaptureTexture->copyFormat = GX_TF_RGB5A3;
    if (!depth) {
        shadowReceiverShader = new ("Shadow.cpp", 294) ShadowShader;
#ifndef AWL_HOST
        shadowReceiverShader->Init();
#endif
    } else {
        shadowReceiverShader = new ("Shadow.cpp", 299) DepthReceiver;
#ifndef AWL_HOST
        shadowReceiverShader->Init();
#endif
    }
#ifdef AWL_HOST
    shadowReceiverShader->Initialize();
#endif
    shadowFogEnabled = false;
    shadowGroundPoint.x = origin.x;
    shadowGroundPoint.y = origin.y;
    shadowGroundPoint.z = origin.z;
    shadowFogStart = 1.0f;
    shadowFogEnd = 30.0f;
}

extern "C" {
void GXPreLoadEntireTexture(GXTexObj*, GXTexRegion*);
void RestoreShadowMaterialState();
GXTexRegion* GetTexturePreloadRegion();
void SetShadowReceiverTexture(ShadowShader*, const GXTexObj*);
void SetShadowReceiverMatrix(ShadowShader*, const Mtx);

s32 CaptureShadowTexture(DrawTask*, u32) {
    shadowCaptureTexture->capture.Begin();
    shadowCaptureTexture->capture.Copy(shadowCaptureTexture->data, shadowCaptureTexture->x, shadowCaptureTexture->y,
                               shadowCaptureTexture->width, shadowCaptureTexture->height, shadowCaptureTexture->copyFormat,
                               true);
    shadowCaptureTexture->capture.End();
    gScreen->UpdateViewport();
    gScreen->Scissor();
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_CLEAR);
    if (shadowFogEnabled) {
        GXColor color = {0, 0, 0, 0};
        GXSetFog(GX_FOG_NONE, 0.0f, 0.0f, 0.0f, 0.0f, color);
    }
    GXSetProjectionv(ShadowPasses::savedProjection);
    RestoreShadowMaterialState();
    GXTexRegion* region = GetTexturePreloadRegion();
    if (region != NULL) {
        GXPreLoadEntireTexture(&shadowCaptureTexture->texture, region);
    }
    SetShadowReceiverTexture(shadowReceiverShader, &shadowCaptureTexture->texture);
    SetShadowReceiverMatrix(shadowReceiverShader, ShadowPasses::transform);
    return 0;
}

static inline void SetShadowMode(bool first, bool second, bool third) {
#ifdef AWL_HOST
    shadowReceiverShader->sampleGreen = first;
    shadowReceiverShader->alphaOnly = second;
    shadowReceiverShader->tileEdge = third;
#else
    shadowReceiverShader->mode1 = first;
    shadowReceiverShader->mode2 = second;
    shadowReceiverShader->mode3 = third;
#endif
    shadowReceiverShader->Begin();
}

void BeginShadowShader(s32 mode) {
    if (!shadowManagerInitialized) {
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
        return;
    }
    switch (mode) {
    case 0:
    default:
        SetShadowMode(false, false, false);
        break;
    case 3:
        SetShadowMode(false, false, true);
        break;
    case 1:
        SetShadowMode(true, false, false);
        break;
    case 2:
        SetShadowMode(false, true, false);
        break;
    }
}
}
