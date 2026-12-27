#include "dolphin/gx.h"
#include "game/Camera.h"
#include "game/DayTimer.h"
#include "game/LightingTask.h"

extern "C" {
extern GXColor sampledAmbientColor;
extern GXColor lbl_803490DC;
void SetAmbientLighting(GXColor);
void ClearDisplayLights();
MtxPtr GetCameraView(Camera*);
void TransformLightToView(LightHandle*, MtxPtr);
void AddDiffuseLight(LightHandle*);
void AddSpecularLight(LightHandle*);
void AddAlphaLight(LightHandle*);
void SampleFogAnimation(FogAnimation*, GXColor*, GXFogType*, f32*, f32*, f32);
f32 CalculateWeatherFog(DayTimer*);
}

#ifdef AWL_HOST
#include "game/CameraPreset.h"
#include "sdk/lighting.h"
#else
struct ClipPlanes {
    u8 field00[0x3C];
    f32 nearPlane, farPlane;
};

extern "C" ClipPlanes* gFieldView;
#endif

static inline void SetFog(FogAnimation* animation, f32 time, const GXColor* overrideColor) {
    f32 start;
    f32 end;
    GXColor fog;
    GXFogType type;
    SampleFogAnimation(animation, &fog, &type, &start, &end, time);
    if (overrideColor) {
        fog.r = overrideColor->r;
        fog.g = overrideColor->g;
        fog.b = overrideColor->b;
        fog.a = overrideColor->a;
    }

    f32 amount = CalculateWeatherFog(gDayTimer);
    GXColor target = {64, 64, 64, 255};
    // GXSetFog consumes only the RGB channels.
    GXColor color;
    color.r = fog.r + amount * (target.r - fog.r);
    color.g = fog.g + amount * (target.g - fog.g);
    color.b = fog.b + amount * (target.b - fog.b);
#ifdef AWL_HOST
    const CameraPreset* view = AwlFieldViewSettings();
    f32 nearZ = view->nearPlane;
    f32 farZ = view->farPlane;
#else
    f32 nearZ = gFieldView->nearPlane;
    f32 farZ = gFieldView->farPlane;
#endif
    GXSetFog(type, start + amount * (-100.0f - start), end + amount * (60.0f - end), nearZ, farZ,
             color);
}

s32 LightingTask::Draw(u32) {
    f32 time = gDayTimer->Seconds() / 86400.0f;
    SetAmbientLighting(sampledAmbientColor);
    ClearDisplayLights();
    TransformLightToView(handles[0], GetCameraView(gCamera));
    AddDiffuseLight(handles[0]);
    AddSpecularLight(handles[0]);
    AddAlphaLight(handles[1]);
    SetFog(&fogAnimation, time, &lbl_803490DC);
    return 0;
}

LightingTask::~LightingTask() {}

s32 LightingTask::Tick(u32) {
    return 0;
}

s32 LightingTask::EndUpdate(u32) {
    return 0;
}
