#include "game/Field.h"
#include "dolphin/gx/GXTexture.h"
#include "dolphin/mtx.h"

#ifdef AWL_HOST
#include "game/WorldLighting.h"
#else
struct LightData {
    u8 spot;
    u8 attenuation;
    u8 reserved[2];
    GXColor color;
    f32 angle, width, distance;
    Vec position, direction;
    u32 colorKeys, angleKeys, widthKeys, distanceKeys;
    u32 xKeys, yKeys, zKeys, rotationKeys;
};

struct LightTable {
    u32 relocated;
    u32 count;
    LightData lights[1];
};
#endif

struct Billboard;
enum BillboardMode { Fixed, Screen, LockY, LockX, Rolled, Facing, PivotY, PivotX };

extern "C" {
LightData* GetLightTableEntry(LightTable* table, s32 index) {
#ifdef AWL_HOST
    return table->Entry(index);
#else
    return &table->lights[index];
#endif
}

Billboard* ConstructBillboard(Billboard* sprite) {
    Field<BillboardMode>(sprite, 0) = Screen;
    GXInitTexObjData(&Field<GXTexObj>(sprite, 0x3C), NULL);
    Vec& position = Field<Vec>(sprite, 4);
    Vec& rotation = Field<Vec>(sprite, 0x10);
    Vec& scale = Field<Vec>(sprite, 0x1C);
    GXColor& color = Field<GXColor>(sprite, 0x38);
    position.x = 0.0f;
    position.y = 0.0f;
    position.z = 0.0f;
    rotation.x = 0.0f;
    rotation.y = 0.0f;
    rotation.z = 0.0f;
    scale.x = 1.0f;
    scale.y = 1.0f;
    scale.z = 1.0f;
    color.r = 0;
    color.g = 0;
    color.b = 0;
    color.a = 0xFF;
    Field<f32>(sprite, 0x5C) = 0.0f;
    Field<f32>(sprite, 0x60) = 1.0f;
    Field<f32>(sprite, 0x64) = 0.0f;
    Field<f32>(sprite, 0x68) = 1.0f;
    return sprite;
}
}
