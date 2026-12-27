#include "dolphin/gx.h"
#include "game/Camera.h"
#include "game/DayTimer.h"
#include "game/FileManager.h"
#include "game/LightingTask.h"
#include "game/ShadowManager.h"
#ifdef AWL_HOST
#include "game/Memory.h"
#include "sdk/lighting.h"
#endif

extern "C" {
void AllocateDisplayLight(LightHandle**);
void RelocateLightTable(LightTable*);
LightData* GetLightTableEntry(LightTable*, u32);
void InitializeLightAnimation(LightAnimation*, LightData*);
void RelocateAmbientLightData(AmbientData*);
u32 StartColorTrack(LightCurve*, ColorKeys);
void RelocateFogData(FogData*);
void InitializeFogAnimation(FogAnimation*, FogData*);
}

WorldLighting::WorldLighting() {
    for (u32 i = 0; i < 8; ++i) {
        AllocateDisplayLight(&handles[i]);
    }
}

LightingTask::LightingTask() {}

extern "C" void LoadWorldLighting(WorldLighting* self, const char* lights, const char* ambient,
                            const char* fog) {
    self->table = static_cast<LightTable*>(gFiles->Load(lights));
    RelocateLightTable(self->table);
    self->count = self->table->count < 8 ? self->table->count : 8;
    for (u32 i = 0; i < self->count; ++i) {
        InitializeLightAnimation(&self->animations[i], GetLightTableEntry(self->table, i));
    }

    self->ambient = static_cast<AmbientData*>(gFiles->Load(ambient));
    RelocateAmbientLightData(self->ambient);
    StartColorTrack(&self->ambientColor, self->ambient->colorKeys);

    self->fog = static_cast<FogData*>(gFiles->Load(fog));
    RelocateFogData(self->fog);
    InitializeFogAnimation(&self->fogAnimation, self->fog);
}

#ifdef AWL_HOST
extern "C" void ReleaseWorldLighting(WorldLighting*);

extern "C" Task* AwlCreateLightingTask(const char* file, int line, const char* lights,
                                       const char* ambient, const char* fog) {
    LightingTask* task = new (file, line) LightingTask;
    if (task) LoadWorldLighting(task, lights, ambient, fog);
    return task;
}

extern "C" void AwlReleaseLightingTask(Task* task) {
    ReleaseWorldLighting(static_cast<LightingTask*>(task));
}
#endif

extern "C" {
GXColor sampledAmbientColor;
GXColor lbl_803490DC;
f32 CalculateMoonLightAngle(DayTimer*);
f32 CalculateSunLightAngle(DayTimer*);
void GetSunAndMoonLightCenter(DayTimer*, Vec*);
MtxPtr GetCameraView(Camera*);
f32 CalculateWeatherBrightness(DayTimer*);
void SampleColorTrackAtProgress(LightCurve*, GXColor*, f32 time);
void SetEnvironmentAmbientColor(DayTimer*, GXColor);
void SampleLightColorAtProgress(LightAnimation*, GXColor*, f32 time);
void SetEnvironmentSunlightColor(DayTimer*, GXColor);
#ifdef AWL_HOST
void SetLightColor(LightHandle*, const GXColor*);
#else
void SetLightColor(LightHandle*, GXColor);
#endif
void SetLightPosition(LightHandle*, f32 x, f32 y, f32 z);
void SetLightDirection(LightHandle*, f32 x, f32 y, f32 z);
void TransformLightToView(LightHandle*, MtxPtr);
void SetLightSpotParameters(LightHandle*, s32, f32);
void SetLightDistanceAttenuation(LightHandle*, s32, f32, f32);
void SetEnvironmentShadeColor(DayTimer*, GXColor);
#ifdef AWL_HOST
void SetEnvironmentBrightness(f32);
#else
void SetEnvironmentBrightness(DayTimer*, f32);
#endif
f32 CalculateMoonLightAlpha(DayTimer*);
void SetLightAttenuation(LightHandle*, f32, f32, f32, f32, f32, f32);
}

static inline void SetMoonColor(LightHandle* moon) {
    GXColor color = {0, 0, 0, 0};
    color.a = 255.0f * CalculateMoonLightAlpha(gDayTimer);
#ifdef AWL_HOST
    SetLightColor(moon, &color);
#else
    SetLightColor(moon, color);
#endif
}

extern "C" s32 UpdateWorldLighting(LightingTask* self) {
    Vec offset;
    Vec up;
    Vec sunCenter, sunDirection;
    Vec moonCenter, moonDirection;
    GXColor sunlight, shade;

    CalculateSkyOrbitOffset(gDayTimer, &offset, CalculateMoonLightAngle(gDayTimer), -500.0f);
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    ShadowManager* shadows = gShadowManager;
    PrepareShadowPasses(shadows, GetCameraView(gCamera), offset, up, 1.0f);

    f32 time = gDayTimer->Seconds() / 86400.0f;
    f32 brightness = CalculateWeatherBrightness(gDayTimer);
    SampleColorTrackAtProgress(&self->ambientColor, &sampledAmbientColor, time);
    SetEnvironmentAmbientColor(gDayTimer, sampledAmbientColor);

    SampleLightColorAtProgress(&self->animations[0], &sunlight, time);
    sunlight.r *= brightness;
    sunlight.g *= brightness;
    sunlight.b *= brightness;
#ifdef AWL_HOST
    SetLightColor(self->handles[0], &sunlight);
#else
    SetLightColor(self->handles[0], sunlight);
#endif
    SetEnvironmentSunlightColor(gDayTimer, sunlight);

    CalculateSkyOrbitOffset(gDayTimer, &sunDirection, CalculateSunLightAngle(gDayTimer), 1.0f);
    GetSunAndMoonLightCenter(gDayTimer, &sunCenter);
    SetLightPosition(self->handles[0], sunCenter.x + 10000.0f * sunDirection.x,
                sunCenter.y + 10000.0f * sunDirection.y, sunCenter.z + 10000.0f * sunDirection.z);
    SetLightDirection(self->handles[0], -sunDirection.x, -sunDirection.y, -sunDirection.z);
    TransformLightToView(self->handles[0], GetCameraView(gCamera));
    SetLightSpotParameters(self->handles[0], 0, 0.0f);
    SetLightDistanceAttenuation(self->handles[0], 0, 0.0f, 0.0f);

    f32 scale = 0.5f;
    brightness = scale + brightness * scale;
    s32 average =
        (sampledAmbientColor.r + sampledAmbientColor.g + sampledAmbientColor.b + sunlight.r + sunlight.g + sunlight.b) /
        6;
    if (average < 0) {
        average = 0;
    }
    if (average > 255) {
        average = 255;
    }
    shade.r = shade.g = shade.b = average;
    shade.a = 255;
    shade.r *= brightness;
    shade.g *= brightness;
    shade.b *= brightness;
    SetEnvironmentShadeColor(gDayTimer, shade);
#ifdef AWL_HOST
    SetEnvironmentBrightness(brightness);
#else
    SetEnvironmentBrightness(gDayTimer, brightness);
#endif

    LightHandle* moon = self->handles[1];
    SetMoonColor(moon);
    CalculateSkyOrbitOffset(gDayTimer, &moonDirection, CalculateMoonLightAngle(gDayTimer), 1.0f);
    GetSunAndMoonLightCenter(gDayTimer, &moonCenter);
    SetLightPosition(moon, moonCenter.x + 10000.0f * moonDirection.x,
                moonCenter.y + 10000.0f * moonDirection.y,
                moonCenter.z + 10000.0f * moonDirection.z);
    SetLightDirection(moon, -moonDirection.x, -moonDirection.y, -moonDirection.z);
    TransformLightToView(moon, GetCameraView(gCamera));
    SetLightAttenuation(moon, 255.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);

    SampleLightColorAtProgress(&self->animations[1], &lbl_803490DC, time);
    gTasks->DrawQueue::Register(self, 0x2000);
    return 0;
}
