#include "game/Directions.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/MapWorld.h"
#include "game/VectorMath.h"
#include "game/State.h"
#include "game/TargetEvent.h"

inline TargetEvent::~TargetEvent() {}

extern "C" {
s32 SetActorPosition(void*, void*);
void RefreshPlayerHeldItemModel(void*);
s32 ChangePlayerState(void*, s32);
s32 AdvancePlayerState(void*);
void SetPlayerActionMaskForCarriedActor(void*, s32, s32);
void PlayPlayerActionMotionAtSpeed(s32, s32, s32, f32, s32, s32, s32);
void SetActorDisplayHeldItem(s32, s32);
void RefreshFieldCameraPlane(void*);
void AdjustFieldCameraForTerrain(void*);
void ResetWaypointPath(void*);
void SetWaypointPathData(void*, Vec*, s32, f32);
void StartWaypointPath(void*, Vec*);
void AdvanceWaypointPath(void*, s32);
u8 IsWaypointPathFinished(void*);
const Vec* GetWaypointPathPosition(void*);
const Vec* GetWaypointPathHeading(void*);
void* SetAnimationEventTrack(void*, u32);
s32 GetAnimationEventTrack(s32);
extern void* gDialogTask;
extern void* gFieldView;
}

namespace {
inline s32 HeldItem(const PlayerCommands::Status* status) {
    return status->item;
}

inline s32 CarriedActor(const PlayerCommands::Status* status) {
    return status->carried;
}

struct MoveState {
    u8 data[0x4C];
    Vec position;
    Vec facing;
    s32 room;
    u8 data68[0xBC - 0x68];
    s32 model;
    u8 dataC0[0xC4 - 0xC0];
    u8 animation[0x135C - 0xC4];
    PlayerCommands::Status* status;
    u8 data1360[0x1368 - 0x1360];
    s32 frame;
    u8 data136C[4];
    f32 speed;
    u8 data1374[0x1388 - 0x1374];
    s32 target;
    u8 data138C[0x139C - 0x138C];
    u8 path[0x140C - 0x139C];
    Vec destination;
    Vec points[2];
    u8 side;
    u8 data1431[0x1454 - 0x1431];
    s32 action;

    PlayerCommands::Status* Status() {
        return status;
    }

    Vec* Position() {
        return &position;
    }

    Vec* Facing() {
        return &Field<Vec>(this, 0x58);
    }

    s32 Id() {
        return Field<s32>(Field<void*>(this, 0x14), 4);
    }

    s32 Sign() {
        return side ? -1 : 1;
    }
};

inline s32 SendActionEvent(MoveState* self, s32 kind = 0x1C) {
    TargetEvent event(self->target, self->Id(), kind);
    return SendActorMessage(&event);
}

inline void StartWalk(MoveState* self) {
    PlayPlayerActionMotionAtSpeed(self->model, 2, 0x35, 1.5f, HeldItem(self->status), CarriedActor(self->status), 4);
}

inline void StartPath(MoveState* self) {
    ResetWaypointPath(self->path);
    SetWaypointPathData(self->path, self->points, 2, 1.5f);
    StartWaypointPath(self->path, self->Position());
    StartWalk(self);
}

inline void UpdateView(void* view, const Vec* position) {
    CopyVector(&Field<Vec>(view, 0), position);
    RefreshFieldCameraPlane(view);
    AdjustFieldCameraForTerrain(view);
}

inline void TurnAround(MoveState* self) {
    Vec direction;
    PSVECScale(self->points, &direction, -1.0f);
    CopyVector(self->Facing(), &direction);
}
} // namespace

extern "C" {
void BeginPlayerExitApproach(MoveState* self) {
    gClock->running = false;
    SetPlayerActionMaskForCarriedActor(self, CarriedActor(self->Status()), 0);
    Vec direction = self->points[0];
    Vec offset;
    if (self->room == 1) {
        PSVECScale(&direction, &offset, 1.3f);
    } else {
        PSVECScale(&direction, &offset, 0.9f);
    }
    PSVECAdd(&self->destination, &offset, &self->points[1]);
    self->points[1].y = 0.0f;
    ResetWaypointPath(self->path);
    SetWaypointPathData(self->path, &self->points[1], 1, 1.5f);
    Vec start = *self->Position();
    start.y = 0.0f;
    StartWaypointPath(self->path, &start);
    StartWalk(self);
}

void UpdatePlayerExitApproach(MoveState* self, StateEvent*) {
    void* view = gFieldView;
    AdvanceWaypointPath(self->path, 1);
    Vec position;
    CopyVector(&position, GetWaypointPathPosition(self->path));
    position.y = gMapWorld->GroundHeight(&position);
    SetActorPosition(self->data + 0x30, &position);
    CopyVector(self->Facing(), GetWaypointPathHeading(self->path));
    UpdateView(view, &position);
}

void FinishPlayerExitApproach(MoveState* self, StateEvent*) {
    if (IsWaypointPathFinished(self->path)) {
        TurnAround(self);
        AdvancePlayerState(self);
    }
}

void SignalPlayerDoorOpening(MoveState* self, StateEvent*) {
    if (self->frame >= 30) {
        SendActionEvent(self);
        AdvancePlayerState(self);
    }
}

void SignalPlayerOpenPassage(MoveState* self, StateEvent*) {
    SendActionEvent(self);
    AdvancePlayerState(self);
}

void PutDownCarriedActorAtExit(MoveState* self, StateEvent*) {
    if (IsWaypointPathFinished(self->path)) {
        Mtx rotation;
        TurnAround(self);

        struct DropPose {
            Vec position;
            Vec heading;
            f32 distance;
        };

        DropPose pose = {*self->Position(), unitZ, 0.0f};
        PSMTXRotRad(rotation, 'y', 1.5707964f);
        PSMTXMultVec(rotation, &self->facing, &pose.heading);
        Vec offset;
        PSVECScale(&pose.heading, &offset, 0.2f);
        PSVECAdd(&pose.position, &offset, &pose.position);
        pose.position.y = gMapWorld->GroundHeight(&pose.position);
        {
            TargetEvent event(CarriedActor(self->Status()), self->Id(), 0x14,
                              reinterpret_cast<s32>(&pose));
            SendActorMessage(&event);
        }
        AdvancePlayerState(self);
    }
}

void SignalPlayerPassageArrival(MoveState* self, StateEvent*) {
    if (IsWaypointPathFinished(self->path)) {
        SendActionEvent(self);
        TurnAround(self);
        AdvancePlayerState(self);
    }
}

void MovePlayerThroughPassage(MoveState* self, StateEvent*) {
    Vec offset, position;
    CopyVector(&offset, self->Facing());
    PSVECScale(&offset, &offset, self->speed);
    PSVECAdd(self->Position(), &offset, &position);
    position.y = gMapWorld->GroundHeight(&position);
    SetActorPosition(self->data + 0x30, &position);
}

void ResolveWelcomushPrompt(MoveState* self, StateEvent*) {
    switch (Field<s32>(gDialogTask, 0x1C0)) {
    case 0:
        SendActionEvent(self, 3);
        AdvancePlayerState(self);
        break;
    case 1:
        gClock->running = true;
        ChangePlayerState(self, 0);
        break;
    }
}

void PickUpWelcomush(MoveState* self, StateEvent*) {
    if (self->frame >= 20) {
        SendActionEvent(self);
        self->Status()->item = 0x523;
        RefreshPlayerHeldItemModel(self);
        SetActorDisplayHeldItem(self->model, self->action);
        AdvancePlayerState(self);
    }
}

void BeginOuterBarnGateApproach(MoveState* self) {
    s32 side = self->Sign();
    CopyVector(&self->points[0], &self->destination);
    self->points[0].x += -1.2111f * side;
    self->points[0].z += 1.0601f;
    CopyVector(&self->points[1], &self->destination);
    self->points[1].x += -1.1663f * side;
    self->points[1].z += 1.0209f;
    StartPath(self);
}

void UpdatePlayerBarnGateWalk(MoveState* self, StateEvent*) {
    void* view = gFieldView;
    AdvanceWaypointPath(self->path, 1);
    Vec position;
    CopyVector(&position, GetWaypointPathPosition(self->path));
    SetActorPosition(self->data + 0x30, &position);
    if (!IsWaypointPathFinished(self->path)) {
        CopyVector(self->Facing(), GetWaypointPathHeading(self->path));
    }
    UpdateView(view, &position);
}

void SignalBarnGateArrival(MoveState* self, StateEvent*) {
    if (IsWaypointPathFinished(self->path)) {
        SendActionEvent(self);
        AdvancePlayerState(self);
    }
}

void WalkThroughBarnGateInward(MoveState* self) {
    s32 side = self->Sign();
    CopyVector(&self->points[0], &self->destination);
    CopyVector(&self->points[1], &self->destination);
    self->points[1].x += 0.4677f * side;
    StartPath(self);
    SetAnimationEventTrack(self->animation, GetAnimationEventTrack(0));
}

void BeginInnerBarnGateApproach(MoveState* self) {
    s32 side = self->Sign();
    CopyVector(&self->points[0], &self->destination);
    self->points[0].x += 0.4677f * side;
    CopyVector(&self->points[1], &self->destination);
    self->points[1].x += 0.4577f * side;
    StartPath(self);
    SetAnimationEventTrack(self->animation, GetAnimationEventTrack(0));
}

void WalkThroughBarnGateOutward(MoveState* self) {
    s32 side = self->Sign();
    CopyVector(&self->points[0], &self->destination);
    CopyVector(&self->points[1], &self->destination);
    self->points[1].x += -1.2111f * side;
    self->points[1].z += 1.0601f;
    StartPath(self);
}
}
