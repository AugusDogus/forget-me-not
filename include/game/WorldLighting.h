#ifndef GAME_WORLD_LIGHTING_H
#define GAME_WORLD_LIGHTING_H

#include "game/Task.h"

struct LightCurve {
    const void* data;
    u32 start;
    f32 time, speed;

    LightCurve() : data(0), time(0.0f), speed(1.0f) {}
};

struct LightData;
struct FogData;
struct LightHandle;

struct LightTable {
    u32 relocated;
    u32 count;
};

struct AmbientData {
    u32 relocated;
    const void* colorKeys;
};

struct FogAnimation {
    FogData* data;
    LightCurve start, end;
};

struct LightAnimation {
    LightData* data;
    LightCurve color, angle, width, distance;
    LightCurve x, y, z, rotation;
};

struct WorldLighting {
    AmbientData* ambient;
    LightCurve ambientColor;
    FogData* fog;
    FogAnimation fogAnimation;
    LightHandle* handles[8];
    LightTable* table;
    LightAnimation animations[8];
    u32 count;

    WorldLighting();
    virtual ~WorldLighting();
};

struct RoomLighting : WorldLighting, Task {
    s32 BeginUpdate(u32 events);
    s32 Tick(u32 events);
    s32 EndUpdate(u32 events);
    s32 LateUpdate(u32 events);
    s32 Draw(u32 events);
    ~RoomLighting();

    void Load(LightTable* firstSet, LightTable* secondSet, AmbientData* ambientTrack);
    void Release();

    LightTable* secondary;
    u32 primaryCount;
    u32 secondaryCount;
};

struct MapLighting : WorldLighting, Task {
    MapLighting();
    s32 BeginUpdate(u32 events);
    s32 Tick(u32 events);
    s32 EndUpdate(u32 events);
    s32 LateUpdate(u32 events);
    s32 Draw(u32 events);
    ~MapLighting();

    void Load(const char* lights, const char* colors, const char* fogPath);
    void Release();
};

#endif
