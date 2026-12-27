#include "game/ActorModel.h"
#include "game/Directions.h"
#include "game/PlayerFields.h"
#include "game/MapObject.h"
#include "game/State.h"

#ifdef AWL_HOST
#include "game/FieldView.h"
#include "game/RuntimeState.h"
typedef FieldView PlayerView;
typedef PlayerActor LookPlayer;
#define LOOK_SETTINGS(view) ((view)->settings)
#define LOOK_DIRECTION(self) ((self)->direction)
#define LOOK_ROOM(self) ((self)->room)
#else
typedef MapObjectPose LookPlayer;
#define LOOK_SETTINGS(view) (*(view))
#define LOOK_DIRECTION(self) ((self)->heading)
#define LOOK_ROOM(self) ((self)->kind)
struct PlayerView {
    Vec position;
    Vec target;
    Vec rotation;
    u8 data24[0x30 - 0x24];
    f32 distance;
    u8 data34[0x44 - 0x34];
    Vec lookRotation;
    u8 data50[0x8C - 0x50];
    Vec orbitRotation;
    u8 enabled;
};
#endif

extern "C" {
double atan2(double, double);
#ifdef AWL_HOST
s32 SetActorPosition(ItemGroup59*, Vec*);
s32 UpdatePlayerRegionCamera(s32, Vec*);
void SetOrbitCameraBoundsEnabled(OrbitView*, u8);
#else
s32 SetActorPosition(void*, Vec*);
void UpdatePlayerRegionCamera(s32, Vec*);
void SetOrbitCameraBoundsEnabled(void*, u8);
extern void* gRuntimeState;
extern PlayerView* gFieldView;
#endif
void StopPlayerMovement(void*, s32);
void ChangePlayerState(void*, s32);
void RefreshFieldCameraPlane(void*);
void AdjustFieldCameraForTerrain(void*);
void* SaveFieldCameraSnapshot(void*);
void RestoreFieldCameraSnapshot(void*);
void OnPlayerViewChange(void*);
extern u32 padCopyStatus[];
extern void* gEraseManager;
}

static inline PlayerView* CurrentView() {
    return gFieldView;
}

extern "C" {
void EnterPlayerLookMode(LookPlayer* self) {
    StopPlayerMovement(self, 1);
    PlayerView* camera = CurrentView();
    SaveFieldCameraSnapshot(camera);
    Vec* heading = &LOOK_DIRECTION(self);
    Vec position;
    PSVECScale(heading, &position, LOOK_SETTINGS(camera).distance);
    Vec* playerPosition = &self->position;
    PSVECAdd(playerPosition, &position, &position);
    position.y = 1.1f + playerPosition->y;
    LOOK_SETTINGS(camera).position = position;
    LOOK_SETTINGS(camera).target = origin;
    Vec rotation = {0.0f, 0.0f, 0.0f};
    rotation.y = atan2(-heading->x, -heading->z);
    LOOK_SETTINGS(camera).rotation = rotation;
    camera->orbitRotation = origin;
    SetOrbitCameraBoundsEnabled(camera, 0);
    camera->enabled = 0;
    PLAYER_FIELD(self, yaw, f32, 0x1394) = PLAYER_FIELD(self, pitch, f32, 0x1398) = 0.0f;
    Vec turn = {0.0f, 0.0f, 0.0f};
    turn.x = PLAYER_FIELD(self, pitch, f32, 0x1398);
    turn.y = PLAYER_FIELD(self, yaw, f32, 0x1394);
    camera->lookRotation = turn;
#ifdef AWL_HOST
    if (self->status->carried && gRuntimeState->carriedModel) {
        gRuntimeState->carriedModel->Hide();
    }
#else
    if (Field<s32>(Field<void*>(self, 0x135C), 0x148)) {
        Field<ActorModel*>(gRuntimeState, 0x3EC)->Hide();
    }
#endif
}

void UpdatePlayerLookCamera(LookPlayer* self, StateEvent*) {
    PlayerView* camera = CurrentView();
    f32 x = Field<s8>(padCopyStatus, 0x18) / 256.0f;
    f32 y = Field<s8>(padCopyStatus, 0x19) / 256.0f;
    f32 xx = x * x;
    f32 yy = y * y;
    PLAYER_FIELD(self, yaw, f32, 0x1394) += x >= 0.0f ? -xx : xx;
    PLAYER_FIELD(self, pitch, f32, 0x1398) += y >= 0.0f ? -yy : yy;
    const f32 maxPitch = 1.5533430576324463f; // 89 degrees
    if (PLAYER_FIELD(self, pitch, f32, 0x1398) >= maxPitch) {
        PLAYER_FIELD(self, pitch, f32, 0x1398) = maxPitch;
    }
    if (PLAYER_FIELD(self, pitch, f32, 0x1398) <= -maxPitch) {
        PLAYER_FIELD(self, pitch, f32, 0x1398) = -maxPitch;
    }
    Vec* playerPosition = &self->position;
    Vec position;
    PLAYER_FIELD(self, linked, MapObjectBase, 0x14CC).Move(&position, playerPosition, playerPosition);
#ifdef AWL_HOST
    SetActorPosition(self, &position);
#else
    SetActorPosition(&Field<u8>(self, 0x30), &position);
#endif
    PSVECScale(&LOOK_DIRECTION(self), &position, LOOK_SETTINGS(camera).distance);
    PSVECAdd(playerPosition, &position, &position);
    position.y = 1.1f + playerPosition->y;
    LOOK_SETTINGS(camera).position = position;
    Vec turn = {0.0f, 0.0f, 0.0f};
    turn.x = PLAYER_FIELD(self, pitch, f32, 0x1398);
    turn.y = PLAYER_FIELD(self, yaw, f32, 0x1394);
    camera->lookRotation = turn;
    RefreshFieldCameraPlane(camera);
}

void ExitPlayerLookModeOnInput(LookPlayer* self, StateEvent*) {
    if (padCopyStatus[2] & 0x310) {
        PlayerView* camera = CurrentView();
        RestoreFieldCameraSnapshot(camera);
        RefreshFieldCameraPlane(camera);
        AdjustFieldCameraForTerrain(camera);
        Mtx matrix;
        Vec heading;
        PSMTXRotRad(matrix, 'y', 3.14159265f + (camera->lookRotation.y + LOOK_SETTINGS(camera).rotation.y));
        PSMTXMultVec(matrix, &unitZ, &heading);
        LOOK_DIRECTION(self) = heading;
        UpdatePlayerRegionCamera(LOOK_ROOM(self), &self->position);
        OnPlayerViewChange(gEraseManager);
#ifdef AWL_HOST
        if (self->status->carried && gRuntimeState->carriedModel) {
            gRuntimeState->carriedModel->Show();
        }
#else
        if (Field<s32>(Field<void*>(self, 0x135C), 0x148)) {
            Field<ActorModel*>(gRuntimeState, 0x3EC)->Show();
        }
#endif
        ChangePlayerState(self, 1);
    }
}
}
