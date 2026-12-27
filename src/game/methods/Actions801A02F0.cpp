#include "game/Light.h"

extern "C" {
void GXInitLightAttn(GXLightObj*, f32, f32, f32, f32, f32, f32);
void GXInitLightDistAttn(GXLightObj*, f32, f32, GXDistAttnFn);
void GXInitLightSpot(GXLightObj*, f32, GXSpotFn);

void SetLightAttenuation(Light* light, f32 a0, f32 a1, f32 a2, f32 k0, f32 k1, f32 k2) {
    GXInitLightAttn(&light->object, a0, a1, a2, k0, k1, k2);
}

void SetLightSpotParameters(Light* light, GXSpotFn spot, f32 cutoff) {
    GXInitLightSpot(&light->object, cutoff, spot);
}

void SetLightDistanceAttenuation(Light* light, GXDistAttnFn attenuation, f32 distance, f32 brightness) {
    GXInitLightDistAttn(&light->object, distance, brightness, attenuation);
}

#ifdef AWL_HOST
void SetLightColor(Light* light, const GXColor* color) {
#else
void SetLightColor(Light* light, GXColor* color) {
#endif
    light->color.r = color->r;
    light->color.g = color->g;
    light->color.b = color->b;
    light->color.a = color->a;
}
}
