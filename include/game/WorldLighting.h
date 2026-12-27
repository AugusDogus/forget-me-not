#ifndef GAME_WORLD_LIGHTING_H
#define GAME_WORLD_LIGHTING_H

#include "game/Task.h"

#ifdef AWL_HOST
#include "game/KeyTrack.h"

typedef ColorTrack LightCurve;
typedef ScalarTrack LightScalarCurve;
typedef RotationTrack LightRotationCurve;
typedef ColorTrack::Data* ColorKeys;
typedef ScalarTrack::Data* ScalarKeys;
typedef RotationTrack::Data* RotationKeys;

struct FogData {
    u32 relocated;
    s32 mode;
    ScalarKeys start;
    ScalarKeys end;
    GXColor color;
};

struct LightData {
    u8 spot;
    u8 attenuation;
    u8 reserved[2];
    GXColor color;
    f32 angle, width, distance;
    Vec position;
    Vec direction;
    ColorKeys colorKeys;
    ScalarKeys angleKeys;
    ScalarKeys widthKeys;
    ScalarKeys distanceKeys;
    ScalarKeys xKeys;
    ScalarKeys yKeys;
    ScalarKeys zKeys;
    RotationKeys rotationKeys;
};

#else
struct LightCurve {
    const void* data;
    u32 start;
    f32 time, speed;

    LightCurve() : data(0), time(0.0f), speed(1.0f) {}
};

typedef LightCurve LightScalarCurve;
typedef LightCurve LightRotationCurve;
typedef const void* ColorKeys;
struct LightData;
struct FogData;
#endif

struct LightHandle;

struct LightTable {
    u32 relocated;
    u32 count;
#ifdef AWL_HOST
    LightData* Entry(u32 index) {
        return static_cast<LightData*>(static_cast<void*>(this + 1)) + index;
    }
#endif
};

struct AmbientData {
    u32 relocated;
    ColorKeys colorKeys;
};

struct FogAnimation {
    FogData* data;
    LightScalarCurve start, end;
};

struct LightAnimation {
    LightData* data;
    LightCurve color;
    LightScalarCurve angle, width, distance;
    LightScalarCurve x, y, z;
    LightRotationCurve rotation;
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
