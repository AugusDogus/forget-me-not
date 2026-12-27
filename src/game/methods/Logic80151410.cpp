#include "dolphin/mtx.h"

// The sway calculation initializes a position before copying the matrix translation.
extern const Vec initialSwayPosition = {0.0f, 0.0f, 0.0f};

struct WindSway {
    enum Mode { Periodic, Spatial };

    virtual ~WindSway();
    Mode mode;
    s32 frame;
    s32 period;
    Vec axis;
    Vec direction;
    f32 amplitude;
    Vec first;
    Vec second;
    f32 blend;
};

extern "C" {
f64 floor(f64);
f64 sin(f64);
f64 cos(f64);
f32 SampleSpatialWindSway(WindSway*, const Vec&, const Vec&);
void BuildWindSwayMatrix(WindSway*, Mtx, f32);
void ComposeWindSwayTransform(WindSway*, const Mtx, const Mtx, Mtx);

void SetWindSwayAngle(WindSway* self, f32 angle) {
    f32 c = cos(angle);
    f32 s = sin(angle);
    self->direction.x = self->axis.x * c;
    self->direction.y = -s;
    self->direction.z = self->axis.z * c;
}

void ApplyWindSway(WindSway* self, const Mtx input, Mtx output) {
    Mtx sway;
    f32 amount;

    // The constructor and crops select Periodic. The wind manager uses both modes.
    switch (self->mode) {
    case WindSway::Periodic: {
        f32 phase = (f32)self->frame / self->period;
        f32 sample = (f32)sin(6.2831855f * phase);
        amount = self->amplitude * ((1.0f + sample) / 2.0f);
        break;
    }
    case WindSway::Spatial: {
        Vec position = initialSwayPosition;
        position.x = input[0][3];
        position.y = input[1][3];
        position.z = input[2][3];
        f32 wave;
        if (0.0f == self->blend) {
            wave = SampleSpatialWindSway(self, self->first, position);
        } else {
            f32 first = SampleSpatialWindSway(self, self->first, position);
            f32 second = SampleSpatialWindSway(self, self->second, position);
            wave = first + self->blend * (second - first);
        }
        amount = (0.25f + 0.75f * wave) * self->amplitude;
        break;
    }
    }
    BuildWindSwayMatrix(self, sway, amount);
    ComposeWindSwayTransform(self, sway, input, output);
}

f32 SampleSpatialWindSway(WindSway* self, const Vec& axis, const Vec& position) {
    f32 phase = (f32)self->frame / self->period;
    phase += -PSVECDotProduct(&axis, &position) / 4.0f;
    f32 offset = (axis.x * position.z + (axis.z * position.x + axis.y * position.y)) / 0.7f;
    offset -= (f32)floor(offset);
    phase += 0.25f * (f32)sin(6.2831855f * offset);
    phase -= (f32)floor(phase);
    return (1.0f + (f32)sin(6.2831855f * phase)) / 2.0f;
}

void BuildWindSwayMatrix(WindSway* self, Mtx matrix, f32 amount) {
    PSMTXIdentity(matrix);
    matrix[0][0] += amount * (self->axis.x * self->direction.x);
    matrix[0][1] += amount * (self->axis.y * self->direction.x);
    matrix[0][2] += amount * (self->axis.z * self->direction.x);
    matrix[1][0] += amount * (self->axis.x * self->direction.y);
    matrix[1][1] += amount * (self->axis.y * self->direction.y);
    matrix[1][2] += amount * (self->axis.z * self->direction.y);
    matrix[2][0] += amount * (self->axis.x * self->direction.z);
    matrix[2][1] += amount * (self->axis.y * self->direction.z);
    matrix[2][2] += amount * (self->axis.z * self->direction.z);
}

void ComposeWindSwayTransform(WindSway*, const Mtx sway, const Mtx input, Mtx output) {
    Mtx rotation;
    f32 translation[3];
    for (s32 i = 0; i < 3; ++i) {
        for (s32 j = 0; j < 3; ++j) {
            rotation[i][j] = input[i][j];
        }
        rotation[i][3] = 0.0f;
        translation[i] = input[i][3];
    }
    PSMTXConcat(sway, rotation, output);
    PSMTXTransApply(output, output, translation[0], translation[1], translation[2]);
}
}
