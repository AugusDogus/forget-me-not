#include "game/Virtual.h"
#include "game/ShadowManager.h"
#ifdef AWL_HOST
#include "game/CaptureTexture.h"
#include "sdk/shadow_receiver.h"
#endif

extern "C" {
#ifdef AWL_HOST
extern CaptureTexture* shadowCaptureTexture;
extern ShaderReceiver* shadowReceiverShader;
#else
extern Polymorphic<0>* shadowCaptureTexture;
extern Polymorphic<0>* shadowReceiverShader;
#endif
extern bool shadowManagerInitialized;

void ReleaseShadowResources(ShadowManager*) {
    if (shadowManagerInitialized) {
        shadowManagerInitialized = false;
        delete shadowCaptureTexture;
        delete shadowReceiverShader;
    }
}

extern Vec shadowGroundPoint;

void SetShadowGroundPoint(ShadowManager*, const Vec& value) {
    shadowGroundPoint = value;
}
}
