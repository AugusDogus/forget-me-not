#pragma once

#include "dolphin/mtx.h"
#include "game/DrawModifier.h"

struct WaterSurface;
struct FoamSurface;
struct WaveLayer;

extern "C" {
void SetWaterSurfaceTextures(WaterSurface*, const GXTexObj*, const GXTexObj*, const GXTexObj*);
void UpdateWaterSurfaceProjection(WaterSurface*, const Vec*);
void ApplyWaterSurfaceShader(WaterSurface*);
void ResetWaterSurfaceShader();
void DeactivateWaterSurface(WaterSurface*);
void ApplyFoamSurfaceShader(FoamSurface*);
void ResetFoamSurfaceShader();
void ApplyWaveLayer(WaveLayer*);
}

// The original game names the same state in several translation units, some
// of which use fixed-size storage. Keep the native material and layer layouts
// with their constructors so allocations include the widened virtual pointers.
struct WaterSurface : DrawModifier {
    WaterSurface() : active(false) {
        tint.r = tint.g = tint.b = tint.a = 255;
    }
    virtual ~WaterSurface() { DeactivateWaterSurface(this); }
    void Apply() { ApplyWaterSurfaceShader(this); }
    void Reset() { ResetWaterSurfaceShader(); }
    void SetTextures(GXTexObj* bump, GXTexObj* base, GXTexObj* detail) {
        SetWaterSurfaceTextures(this, bump, base, detail);
    }
    void Update(Vec* position) { UpdateWaterSurfaceProjection(this, position); }
    void SetColor(GXColor color) { tint = color; }

    bool active;
    GXTexObj textures[3];
    Mtx texMatrix;
    Mtx projection;
    f32 indirect[2][3];
    GXColor tint;
};

struct FoamSurface : DrawModifier {
    void Apply() { ApplyFoamSurfaceShader(this); }
    void Reset() { ResetFoamSurfaceShader(); }
    void SetTexture(GXTexObj*);
    void Update();

    s32 field04;
    GXTexObj texture;
};

struct WaterLayer {
    virtual ~WaterLayer() {}
    virtual void Update() = 0;
    virtual void Begin() { shader->Begin(); Apply(); }
    virtual void End() { shader->End(); Reset(); }
    virtual void Apply() = 0;
    virtual void Reset() {}
    DrawModifier* shader;
};

struct WaveLayer : WaterLayer {
    WaveLayer(WaterSurface*);
    void Update();
    void Apply() { ApplyWaveLayer(this); }
    void SetVelocity(s32 index, const Vec* velocity) { waves[index].velocity = *velocity; }
    void SetScale(s32 index, f32 scale) { waves[index].scale = scale; }
    void SetMode(s32 value) { mode = value; }

    struct Wave {
        Vec offset;
        Vec velocity;
        f32 scale;
        Mtx matrix;
    };

    Wave waves[2];
    s32 mode;
    Mtx projection;
};

struct FadeEffect : WaterLayer {
    explicit FadeEffect(FoamSurface* surface) { shader = surface; }
    void Update();
    void Apply();
    void SetPhase(s32 value) { frame = value; }

    s32 frame;
    f32 offset;
    GXColor color;
};
