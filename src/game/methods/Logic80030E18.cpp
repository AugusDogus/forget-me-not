#include "game/CameraPreset.h"
#include "game/Field.h"
#include "game/Item.h"
#include "game/MapWorld.h"

struct RegionView {
    f32 yaw;
    Vec first;
    Vec second;
};

static RegionView regionViews[] = {
    {0.0f, {173.5f, 0.0f, 120.5f}, {177.6f, 100.0f, 122.3f}},
    {0.0f, {194.5f, 0.0f, 119.6f}, {196.6f, 100.0f, 123.6f}},
    {4.712389f, {211.1f, 0.0f, 115.2f}, {219.6f, 100.0f, 125.8f}},
};

struct ItemStorage {
    u8 unknown[0x27E4C];
    s16 quantity[4];
};

extern "C" {
s32 GetBaseToolId(s32);
void RefreshFieldCameraPlane(void*);
void AdjustFieldCameraForTerrain(void*);
void RotateFieldCameraFromStick(void*);
void SetOrbitCameraBounds(void*, const Vec*, const Vec*);
void SetOrbitCameraBoundsEnabled(void*, u8);
extern void* gRuntimeState;
extern ItemStorage* gSaveGame;
extern CameraPreset* gFieldView;

s32 UpdatePlayerRegionCamera(s32 room, Vec* point) {
    MapWorld* world = gMapWorld;
    CameraPreset* camera = gFieldView;
    s32 region = -1;
    if (room == 1) {
        region = world->CameraRegion(room, point);
        switch (region) {
        case 0:
        case 1:
        case 2: {
            camera->rotation.x = -1.0122909545898438f;
            Field<u8>(camera, 0x98) = 1;
            RegionView& view = regionViews[region];
            f32 yaw = view.yaw;
            if (Field<u8>(camera, 0x98)) {
                camera->rotation.y = yaw;
            }
            SetOrbitCameraBounds(camera, &view.first, &view.second);
            SetOrbitCameraBoundsEnabled(camera, 1);
            Field<u8>(camera, 0x98) = 0;
            camera->position = *point;
            break;
        }
        default:
            if (room == 1 && !Field<u8>(gRuntimeState, 0x3F1)) {
                RotateFieldCameraFromStick(camera);
            }
            camera->rotation.x = -0.1483529806137085f;
            SetOrbitCameraBoundsEnabled(camera, 0);
            Field<u8>(camera, 0x98) = 1;
            camera->position = *point;
            break;
        }
    } else {
        camera->position = *point;
    }
    RefreshFieldCameraPlane(camera);
    AdjustFieldCameraForTerrain(camera);
    return region;
}

void DecrementWateringCanCharge(void*, s32 item) {
    if (int(itemTable[item].category) == 3) {
        ItemStorage* storage = gSaveGame;
        s32 index = GetBaseToolId(item) - 0x4EC;
        s32 count = storage->quantity[index] - 1;
        if (s16(count) < 0) {
            count = 0;
        }
        index = GetBaseToolId(item) - 0x4EC;
        storage->quantity[index] = count;
    }
}
}
