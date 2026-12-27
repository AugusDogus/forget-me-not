#include "game/ActorModel.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/MapObject.h"
#include "game/State.h"

struct PlayerView {
    Vec position;
    Vec offset;
    Vec rotation;
    u8 data24[0x30 - 0x24];
    f32 distance;
    u8 data34[0x44 - 0x34];
    Vec turn;
    u8 data50[0x8C - 0x50];
    Vec adjustment;
    u8 enabled;
};

extern "C" {
double atan2(double, double);
s32 SetActorPosition(void*, Vec*);
void UpdatePlayerRegionCamera(s32, Vec*);
void StopPlayerMovement(void*, s32);
void ChangePlayerState(void*, s32);
void RefreshFieldCameraPlane(void*);
void AdjustFieldCameraForTerrain(void*);
void* SaveFieldCameraSnapshot(void*);
void RestoreFieldCameraSnapshot(void*);
void OnPlayerViewChange(void*);
void SetOrbitCameraBoundsEnabled(void*, u8);
extern u32 padCopyStatus[];
extern void* gRuntimeState;
extern void* gEraseManager;
extern PlayerView* gFieldView;
}

static inline PlayerView* CurrentView() {
    return gFieldView;
}

extern "C" {
void EnterPlayerLookMode(MapObjectPose* self) {
    StopPlayerMovement(self, 1);
    PlayerView* camera = CurrentView();
    SaveFieldCameraSnapshot(camera);
    Vec* heading = &self->heading;
    Vec position;
    PSVECScale(heading, &position, camera->distance);
    Vec* playerPosition = &self->position;
    PSVECAdd(playerPosition, &position, &position);
    position.y = 1.1f + playerPosition->y;
    camera->position = position;
    camera->offset = origin;
    Vec rotation = {0.0f, 0.0f, 0.0f};
    rotation.y = atan2(-heading->x, -heading->z);
    camera->rotation = rotation;
    camera->adjustment = origin;
    SetOrbitCameraBoundsEnabled(camera, 0);
    camera->enabled = 0;
    Field<f32>(self, 0x1394) = Field<f32>(self, 0x1398) = 0.0f;
    Vec turn = {0.0f, 0.0f, 0.0f};
    turn.x = Field<f32>(self, 0x1398);
    turn.y = Field<f32>(self, 0x1394);
    camera->turn = turn;
    if (Field<s32>(Field<void*>(self, 0x135C), 0x148)) {
        Field<ActorModel*>(gRuntimeState, 0x3EC)->Hide();
    }
}

void UpdatePlayerLookCamera(MapObjectPose* self, StateEvent*) {
    PlayerView* camera = CurrentView();
    f32 x = Field<s8>(padCopyStatus, 0x18) / 256.0f;
    f32 y = Field<s8>(padCopyStatus, 0x19) / 256.0f;
    f32 xx = x * x;
    f32 yy = y * y;
    Field<f32>(self, 0x1394) += x >= 0.0f ? -xx : xx;
    Field<f32>(self, 0x1398) += y >= 0.0f ? -yy : yy;
    const f32 maxPitch = 1.5533430576324463f; // 89 degrees
    if (Field<f32>(self, 0x1398) >= maxPitch) {
        Field<f32>(self, 0x1398) = maxPitch;
    }
    if (Field<f32>(self, 0x1398) <= -maxPitch) {
        Field<f32>(self, 0x1398) = -maxPitch;
    }
    Vec* playerPosition = &self->position;
    Vec position;
    Field<MapObjectBase>(self, 0x14CC).Move(&position, playerPosition, playerPosition);
    SetActorPosition(&Field<u8>(self, 0x30), &position);
    PSVECScale(&self->heading, &position, camera->distance);
    PSVECAdd(playerPosition, &position, &position);
    position.y = 1.1f + playerPosition->y;
    camera->position = position;
    Vec turn = {0.0f, 0.0f, 0.0f};
    turn.x = Field<f32>(self, 0x1398);
    turn.y = Field<f32>(self, 0x1394);
    camera->turn = turn;
    RefreshFieldCameraPlane(camera);
}

void ExitPlayerLookModeOnInput(MapObjectPose* self, StateEvent*) {
    if (padCopyStatus[2] & 0x310) {
        PlayerView* camera = CurrentView();
        RestoreFieldCameraSnapshot(camera);
        RefreshFieldCameraPlane(camera);
        AdjustFieldCameraForTerrain(camera);
        Mtx matrix;
        Vec heading;
        PSMTXRotRad(matrix, 'y', 3.14159265f + (camera->turn.y + camera->rotation.y));
        PSMTXMultVec(matrix, &unitZ, &heading);
        self->heading = heading;
        UpdatePlayerRegionCamera(self->kind, &self->position);
        OnPlayerViewChange(gEraseManager);
        if (Field<s32>(Field<void*>(self, 0x135C), 0x148)) {
            Field<ActorModel*>(gRuntimeState, 0x3EC)->Show();
        }
        ChangePlayerState(self, 1);
    }
}
}
