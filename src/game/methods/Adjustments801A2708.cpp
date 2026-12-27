#include "game/VectorMath.h"

struct WaterShader;

struct WaveLayer {
    virtual ~WaveLayer();
    WaterShader* shader;
    struct Wave {
        Vec offset;
        Vec velocity;
        f32 scale;
        Mtx matrix;
    };
    Wave waves[2];
};

extern "C" {
void SetWaveLayerVelocity(WaveLayer* self, s32 index, const Vec* velocity) {
    CopyVector(&self->waves[index].velocity, velocity);
}

void SetWaveLayerScale(WaveLayer* self, s32 index, f32 scale) {
    self->waves[index].scale = scale;
}
}
