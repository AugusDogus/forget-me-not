#include "dolphin/gx.h"
#include "game/Camera.h"
#include "game/DayTimer.h"
#include "game/FileManager.h"
#include "game/WorldLighting.h"

struct ShadowManager;

extern "C" {
void LoadMapLightTable(WorldLighting*, LightTable**, const char*);
void LoadMapAmbientData(WorldLighting*, AmbientData**, const char*);
void LoadMapFogData(WorldLighting*, FogData**, const char*);
u32 StartColorTrack(LightCurve*, ColorKeys);
void InitializeFogAnimation(FogAnimation*, FogData*);
void SampleFogAnimation(FogAnimation*, GXColor*, GXFogType*, f32*, f32*, f32);
void RelocateLightTable(LightTable*);
LightData* GetLightTableEntry(LightTable*, u32);
void InitializeLightAnimation(LightAnimation*, LightData*);
void RelocateAmbientLightData(AmbientData*);

extern ShadowManager* gShadowManager;
void PrepareShadowPasses(ShadowManager*, MtxPtr, const Vec*, const Vec*, f32);
MtxPtr GetCameraView(Camera*);
void TickLightAnimation(LightAnimation*);
void SetLightAnimationProgress(LightAnimation*, f32);
void ApplyLightAnimation(LightAnimation*, LightHandle*);
void SampleColorTrackAtProgress(LightCurve*, GXColor*, f32);
void SetLightSpotParameters(LightHandle*, s32, f32);
void SetLightDistanceAttenuation(LightHandle*, s32, f32, f32);
void SetLightPosition(LightHandle*, f32, f32, f32);
void SetLightDirection(LightHandle*, f32, f32, f32);
#ifdef AWL_HOST
void SetLightColor(LightHandle*, const GXColor*);
#else
void SetLightColor(LightHandle*, GXColor);
#endif
void TransformLightToView(LightHandle*, MtxPtr);
void ClearDisplayLights();
void AddDiffuseLight(LightHandle*);
void AddSpecularLight(LightHandle*);
void AddAlphaLight(LightHandle*);
void SetAmbientLighting(GXColor);
}

void RoomLighting::Load(LightTable* firstSet, LightTable* secondSet, AmbientData* ambientTrack) {
    table = firstSet;
    RelocateLightTable(table);
    u32 first = 8;
    const u32 available = table->count;
    if (available < first) {
        first = available;
    }
    primaryCount = first;
    for (u32 i = 0; i < primaryCount; ++i) {
        InitializeLightAnimation(&animations[i], GetLightTableEntry(table, i));
    }

    secondary = secondSet;
    RelocateLightTable(secondary);
    u32 second = 8 - primaryCount;
    if (secondary->count < second) {
        second = secondary->count;
    }
    secondaryCount = second;
    for (u32 i = 0; i < secondaryCount; ++i) {
        InitializeLightAnimation(&animations[i + primaryCount], GetLightTableEntry(secondary, i));
    }

    count = primaryCount + secondaryCount;
    ambient = ambientTrack;
    RelocateAmbientLightData(ambient);
    StartColorTrack(&ambientColor, ambient->colorKeys);
}

void RoomLighting::Release() {
    table = 0;
    secondary = 0;
    ambient = 0;
    count = 0;
    primaryCount = 0;
    secondaryCount = 0;
}

s32 RoomLighting::BeginUpdate(u32) {
    gTasks->UpdateQueue::Register(this, 0xFF);
    return 0;
}

s32 RoomLighting::LateUpdate(u32) {
    u32 i;
    Vec direction;
    direction.x = 0.0f;
    direction.y = -1.0f;
    direction.z = 0.0f;
    Vec up;
    up.x = 0.0f;
    up.y = 0.0f;
    up.z = -1.0f;
    ShadowManager* shadow = Singleton<ShadowManager, &gShadowManager>::Instance();
    PrepareShadowPasses(shadow, GetCameraView(gCamera), &direction, &up, 1.0f);

    const f32 time = gDayTimer->Seconds() / 86400.0f;
    for (i = 0; i < primaryCount; ++i) {
        SetLightAnimationProgress(&animations[i], time);
        ApplyLightAnimation(&animations[i], handles[i]);
    }
    for (i = primaryCount; i < count; ++i) {
        TickLightAnimation(&animations[i]);
        ApplyLightAnimation(&animations[i], handles[i]);
    }
    gTasks->DrawQueue::Register(this, 0x2000);
    return 0;
}

s32 RoomLighting::Draw(u32) {
    GXColor color;
    SampleColorTrackAtProgress(&ambientColor, &color, gDayTimer->Seconds() / 86400);
    SetAmbientLighting(color);

    MtxPtr view = GetCameraView(gCamera);
    ClearDisplayLights();
    for (u32 i = 0; i < count; ++i) {
        TransformLightToView(handles[i], view);
        AddDiffuseLight(handles[i]);
    }
    if (primaryCount == 1) {
        AddSpecularLight(handles[0]);
    }

    LightHandle* light = handles[0];
    const GXColor black = {0, 0, 0, 255};
#ifdef AWL_HOST
    SetLightColor(light, &black);
#else
    SetLightColor(light, black);
#endif
    SetLightPosition(light, 0.0f, 10000.0f, 0.0f);
    SetLightDirection(light, 0.0f, -1.0f, 0.0f);
    TransformLightToView(light, GetCameraView(gCamera));
    SetLightSpotParameters(light, 0, 0.0f);
    SetLightDistanceAttenuation(light, 0, 0.0f, 0.0f);
    AddAlphaLight(light);
    return 0;
}

MapLighting::MapLighting() {}

MapLighting::~MapLighting() {}

void MapLighting::Load(const char* lights, const char* colors, const char* fogPath) {
    LoadMapLightTable(this, &table, lights);
    u32 total = 8;
    const u32 available = table->count;
    if (available < total) {
        total = available;
    }
    count = total;
    for (u32 i = 0; i < count; ++i) {
        InitializeLightAnimation(&animations[i], GetLightTableEntry(table, i));
    }
    LoadMapAmbientData(this, &ambient, colors);
    StartColorTrack(&ambientColor, ambient->colorKeys);
    LoadMapFogData(this, &fog, fogPath);
    InitializeFogAnimation(&fogAnimation, fog);
}

void MapLighting::Release() {
    FileManager* files = FileManager::Instance();
    files->Release(table);
    table = 0;
    files->Release(ambient);
    ambient = 0;
    files->Release(fog);
    fog = 0;
    count = 0;
}

s32 MapLighting::BeginUpdate(u32) {
    gTasks->UpdateQueue::Register(this, 0xFF);
    return 0;
}

s32 MapLighting::LateUpdate(u32) {
    gTasks->DrawQueue::Register(this, 0x2800);
    return 0;
}

static inline void ApplyFog(FogAnimation* animation, f32 time) {
    f32 start;
    f32 end;
    GXColor fog;
    GXFogType type;
    SampleFogAnimation(animation, &fog, &type, &start, &end, time);
    GXSetFog(type, start, end, 1.0f, 1024.0f, fog);
}

s32 MapLighting::Draw(u32) {
    GXColor color;
    f32 time = gDayTimer->Seconds() / 86400.0f;
    ClearDisplayLights();
    SampleColorTrackAtProgress(&ambientColor, &color, time);
    SetAmbientLighting(color);
    ApplyFog(&fogAnimation, time);
    return 0;
}

s32 MapLighting::Tick(u32) {
    return 0;
}

s32 MapLighting::EndUpdate(u32) {
    return 0;
}

s32 RoomLighting::Tick(u32) {
    return 0;
}

s32 RoomLighting::EndUpdate(u32) {
    return 0;
}
