#include "game/Virtual.h"
#include "game/ShadowManager.h"

extern "C" {
extern Polymorphic<0>* shadowCaptureTexture;
extern bool shadowManagerInitialized;
extern Polymorphic<0>* shadowReceiverShader;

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
