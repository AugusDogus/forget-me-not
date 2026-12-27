#include "dolphin/gx/GXEnum.h"
#include "dolphin/gx/GXStruct.h"
#include "game/Directions.h"
#include "game/Memory.h"

namespace {
struct Curve {
    const void* data;
    u32 start;
    f32 time;
    f32 speed;
};

struct FogData {
    u32 relocated;
    s32 mode;
    u32 start;
    u32 end;
    GXColor color;
};

struct FogAnimation {
    FogData* data;
    Curve start;
    Curve end;
};

struct LightData {
    u8 spot;
    u8 attenuation;
    u8 reserved[2];
    GXColor color;
    f32 angle;
    f32 width;
    f32 distance;
    Vec position;
    Vec direction;
    u32 colorKeys;
    u32 angleKeys;
    u32 widthKeys;
    u32 distanceKeys;
    u32 xKeys;
    u32 yKeys;
    u32 zKeys;
    u32 rotationKeys;
};

struct LightTable {
    u32 relocated;
    u32 count;
    LightData lights[1];
};

struct LightAnimation {
    LightData* data;
    Curve color;
    Curve angle;
    Curve width;
    Curve distance;
    Curve x;
    Curve y;
    Curve z;
    Curve rotation;
};

struct AmbientData {
    u32 relocated;
    u32 colorKeys;
};

inline void Relocate(u32& offset, const void* base) {
    if (offset != 0) {
        offset += (size_t)base;
    }
}
} // namespace

extern "C" {
void SetScalarTrackProgress(Curve*, f32);
f32 SampleScalarTrack(Curve*);
void SampleColorTrack(Curve*, GXColor*);
void SampleRotationTrack(Curve*, Quaternion*);
void SetLightAttenuation(void*, f32, f32, f32, f32, f32, f32);
void SetLightPosition(void*, f32, f32, f32);
void SetLightDirection(void*, f32, f32, f32);
void SetLightColor(void*, GXColor);
void ApplyLightAttenuation(LightAnimation*, void*);
f64 cos(f64);

static inline f32 Cos(f32 angle) {
    return (f32)cos(angle);
}

void RelocateFogData(FogData* data) {
    if (data->relocated == 0xFFFFFFFF) {
        return;
    }
    data->relocated = 0xFFFFFFFF;
    data->start += (size_t)data;
    data->end += (size_t)data;
}

void SampleFogAnimation(FogAnimation* self, GXColor* color, GXFogType* type, f32* start, f32* end,
                 f32 time) {
    SetScalarTrackProgress(&self->start, time);
    SetScalarTrackProgress(&self->end, time);
    color->r = self->data->color.r;
    color->g = self->data->color.g;
    color->b = self->data->color.b;
    color->a = 255;
    switch (self->data->mode) {
    case 0:
        *type = GX_FOG_NONE;
        break;
    case 1:
        *type = GX_FOG_LIN;
        break;
    case 2:
        *type = GX_FOG_EXP;
        break;
    case 3:
        *type = GX_FOG_EXP2;
        break;
    }
    *start = SampleScalarTrack(&self->start);
    *end = SampleScalarTrack(&self->end);
}

void RelocateLightTable(LightTable* table) {
    if (table->relocated == 0xFFFFFFFF) {
        return;
    }
    table->relocated = 0xFFFFFFFF;
    for (u32 i = 0; i < table->count; ++i) {
        LightData* light = &table->lights[i];
        Relocate(light->colorKeys, table);
        Relocate(light->angleKeys, table);
        Relocate(light->widthKeys, table);
        Relocate(light->distanceKeys, table);
        Relocate(light->xKeys, table);
        Relocate(light->yKeys, table);
        Relocate(light->zKeys, table);
        Relocate(light->rotationKeys, table);
    }
}

void ApplyLightAnimation(LightAnimation* self, void* light) {
    GXColor color;
    if (self->data->colorKeys) {
        SampleColorTrack(&self->color, &color);
    } else {
        color.r = self->data->color.r;
        color.g = self->data->color.g;
        color.b = self->data->color.b;
        color.a = self->data->color.a;
    }
    SetLightColor(light, color);
    f32 x = self->data->xKeys ? SampleScalarTrack(&self->x) : self->data->position.x;
    f32 y = self->data->yKeys ? SampleScalarTrack(&self->y) : self->data->position.y;
    f32 z = self->data->zKeys ? SampleScalarTrack(&self->z) : self->data->position.z;
    SetLightPosition(light, x, y, z);
    if (self->data->spot) {
        Vec direction;
        if (self->data->rotationKeys) {
            Quaternion rotation;
            Mtx matrix;
            SampleRotationTrack(&self->rotation, &rotation);
            // The game calls the matrix-to-quaternion conversion on an unset matrix here.
            C_QUATMtx(&rotation, matrix);
            PSMTXMultVec(matrix, &unitZ, &direction);
        } else {
            direction.x = self->data->direction.x;
            direction.y = self->data->direction.y;
            direction.z = self->data->direction.z;
        }
        SetLightDirection(light, direction.x, direction.y, direction.z);
    }
    ApplyLightAttenuation(self, light);
}

void ApplyLightAttenuation(LightAnimation* self, void* light) {
    f32 angle, inner;
    f32 a0, a1, a2, k0, k1, k2;
    if (!self->data->spot) {
        a0 = 1.0f;
        a1 = 0.0f;
        a2 = 0.0f;
    } else {
        if (self->data->angleKeys) {
            angle = SampleScalarTrack(&self->angle);
        } else {
            angle = self->data->angle;
        }
        f32 width = self->data->widthKeys ? SampleScalarTrack(&self->width) : self->data->width;
        const f32 minWidth = 0.08726646f;
        inner = angle - (minWidth > width ? minWidth : width);
        a0 = -Cos(angle) / (Cos(inner) - Cos(angle));
        a1 = 1.0f / (Cos(inner) - Cos(angle));
        a2 = 0.0f;
    }
    if (!self->data->attenuation) {
        k0 = 1.0f;
        k1 = 0.0f;
        k2 = 0.0f;
    } else {
        f32 distance =
            self->data->distanceKeys ? SampleScalarTrack(&self->distance) : self->data->distance;
        f32 falloff = (s32)self->data->attenuation != 3 ? 8.0f : 16.0f;
        k0 = 1.0f;
        k1 = (falloff - 1.0f) / distance;
        k2 = 0.0f;
    }
    SetLightAttenuation(light, a0, a1, a2, k0, k1, k2);
}

void RelocateAmbientLightData(AmbientData* data) {
    if (data->relocated == 0xFFFFFFFF) {
        return;
    }
    data->relocated = 0xFFFFFFFF;
    data->colorKeys += (size_t)data;
}
}
