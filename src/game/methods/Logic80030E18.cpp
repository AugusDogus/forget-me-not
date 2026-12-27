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

#ifdef AWL_HOST
#include "game/FieldView.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#else
struct ItemStorage {
    u8 unknown[0x27E4C];
    s16 quantity[4];
};

#endif

extern "C" {
s32 GetBaseToolId(s32);
void RefreshFieldCameraPlane(void*);
void AdjustFieldCameraForTerrain(void*);
void RotateFieldCameraFromStick(void*);
#ifdef AWL_HOST
void SetOrbitCameraBounds(OrbitView*, const Vec*, const Vec*);
void SetOrbitCameraBoundsEnabled(OrbitView*, u8);
#else
void SetOrbitCameraBounds(void*, const Vec*, const Vec*);
void SetOrbitCameraBoundsEnabled(void*, u8);
extern void* gRuntimeState;
extern ItemStorage* gSaveGame;
extern CameraPreset* gFieldView;
#endif

s32 UpdatePlayerRegionCamera(s32 room, Vec* point) {
    MapWorld* world = gMapWorld;
#ifdef AWL_HOST
    FieldView* camera = gFieldView;
#define REGION_CAMERA (camera->settings)
#else
    CameraPreset* camera = gFieldView;
#define REGION_CAMERA (*camera)
#endif
    s32 region = -1;
    if (room == 1) {
        region = world->CameraRegion(room, point);
        switch (region) {
        case 0:
        case 1:
        case 2: {
            REGION_CAMERA.rotation.x = -1.0122909545898438f;
#ifdef AWL_HOST
            camera->enabled = true;
#else
            Field<u8>(camera, 0x98) = 1;
#endif
            RegionView& view = regionViews[region];
            f32 yaw = view.yaw;
#ifdef AWL_HOST
            if (camera->enabled) {
#else
            if (Field<u8>(camera, 0x98)) {
#endif
                REGION_CAMERA.rotation.y = yaw;
            }
            SetOrbitCameraBounds(camera, &view.first, &view.second);
            SetOrbitCameraBoundsEnabled(camera, 1);
#ifdef AWL_HOST
            camera->enabled = false;
#else
            Field<u8>(camera, 0x98) = 0;
#endif
            REGION_CAMERA.position = *point;
            break;
        }
        default:
#ifdef AWL_HOST
            if (room == 1 && !gRuntimeState->field3F1) {
#else
            if (room == 1 && !Field<u8>(gRuntimeState, 0x3F1)) {
#endif
                RotateFieldCameraFromStick(camera);
            }
            REGION_CAMERA.rotation.x = -0.1483529806137085f;
            SetOrbitCameraBoundsEnabled(camera, 0);
#ifdef AWL_HOST
            camera->enabled = true;
#else
            Field<u8>(camera, 0x98) = 1;
#endif
            REGION_CAMERA.position = *point;
            break;
        }
    } else {
        REGION_CAMERA.position = *point;
    }
    RefreshFieldCameraPlane(camera);
    AdjustFieldCameraForTerrain(camera);
#undef REGION_CAMERA
    return region;
}

void DecrementWateringCanCharge(void*, s32 item) {
    if (int(itemTable[item].category) == 3) {
#ifdef AWL_HOST
        s16* quantity = gSaveGame->counts;
#else
        ItemStorage* storage = gSaveGame;
#endif
        s32 index = GetBaseToolId(item) - 0x4EC;
#ifdef AWL_HOST
        s32 count = quantity[index] - 1;
#else
        s32 count = storage->quantity[index] - 1;
#endif
        if (s16(count) < 0) {
            count = 0;
        }
        index = GetBaseToolId(item) - 0x4EC;
#ifdef AWL_HOST
        quantity[index] = count;
#else
        storage->quantity[index] = count;
#endif
    }
}
}
