#include "game/Camera.h"
#include "game/CameraPreset.h"
#include "game/FieldActor.h"
#include "game/ScreenProjection.h"

struct EventActor : PositionedActor, Task {};

#ifdef AWL_HOST
#include "game/FishingManager.h"
#else
struct OrbitView {
    CameraPreset settings;
    Vec lookRotation;
    Mtx view;
    Vec position;
    Vec orbitRotation;
    bool enabled, limited;
    Vec minimum, maximum;
};
#endif

#ifndef AWL_HOST
struct FocusView : OrbitView, Task {};
#endif

struct PanView : OrbitView, Task {};
struct RoomView : OrbitView, Task {};

#ifndef AWL_HOST
struct FishingView : OrbitView, Task {
    u8 field100[0x24];
    f32 yaw;
};
#endif

extern "C" {
void UpdateFocusCameraView(FocusView*);
void UpdatePanCameraView(PanView*);
void UpdateRoomCameraView(RoomView*);
MtxPtr GetOrbitCameraView(OrbitView*);
void SetCameraView(Camera*, MtxPtr);
void RegisterDrawTask(DrawQueue&, DrawTask*, u32);
void RegisterUpdateTask(UpdateQueue&, UpdateTask*, u32);
extern Camera* gCameraAlias;
extern TaskManager* gTasksAlias;

#ifdef AWL_HOST
void AdjustFishingCameraYaw(FocusView* self, f32 delta) {
    f32& yaw = self->offset.y;
    yaw += delta;
    if (yaw < -30.0f) yaw = -30.0f;
    if (yaw > 30.0f) yaw = 30.0f;
}
#else
void AdjustFishingCameraYaw(FishingView* self, f32 delta) {
    const f32 maxYaw = 30.0f;
    self->yaw += delta;
    if (self->yaw < -maxYaw) {
        self->yaw = -maxYaw;
    }
    if (self->yaw > maxYaw) {
        self->yaw = maxYaw;
    }
}
#endif

s32 QueueEventActorClipUpdate(EventActor* self, u32) {
    RegisterUpdateTask(*gTasksAlias, self, 0x1000);
    return 0;
}

s32 QueueScreenProjection(ScreenProjection* self, u32) {
    RegisterUpdateTask(*gTasksAlias, self, 0x8001);
    RegisterDrawTask(*gTasksAlias, self, 0xC000);
    return 0;
}

void OffsetScreenProjectionBounds(ScreenProjection* self, f32 vertical, f32 horizontal) {
    self->top += vertical;
    self->bottom += vertical;
    self->left += horizontal;
    self->right += horizontal;
}

s32 BeginFocusCameraUpdate(FocusView* self, u32) {
    UpdateFocusCameraView(self);
    RegisterUpdateTask(*gTasksAlias, self, 2);
    RegisterDrawTask(*gTasksAlias, self, 2);
    return 0;
}

s32 ApplyFocusCameraView(FocusView* self, u32) {
    Camera* camera = gCameraAlias;
    SetCameraView(camera, GetOrbitCameraView(self));
    return 0;
}

s32 BeginPanCameraUpdate(PanView* self, u32) {
    UpdatePanCameraView(self);
    RegisterUpdateTask(*gTasksAlias, self, 2);
    RegisterDrawTask(*gTasksAlias, self, 2);
    return 0;
}

s32 ApplyPanCameraView(PanView* self, u32) {
    Camera* camera = gCameraAlias;
    SetCameraView(camera, GetOrbitCameraView(self));
    return 0;
}

s32 BeginRoomCameraUpdate(RoomView* self, u32) {
    UpdateRoomCameraView(self);
    RegisterUpdateTask(*gTasksAlias, self, 2);
    RegisterDrawTask(*gTasksAlias, self, 2);
    return 0;
}

s32 ApplyRoomCameraView(RoomView* self, u32) {
    Camera* camera = gCameraAlias;
    SetCameraView(camera, GetOrbitCameraView(self));
    return 0;
}

}

#include "game/AnimalCare.h"
#include "game/BroadcastSchedule.h"
#include "game/FrameEvents.h"
#include "game/GameTime.h"
#include "game/Room.h"
#include "game/states/ObjectFarm.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

struct CropSave;
struct MapChangeData {
    const MapChangeRecord* record;
    s32 index;
};

#ifdef AWL_HOST
typedef FieldActor80 LivestockTransfer;
#else
struct LivestockTransfer : InteractableActor, Task {
    s32 state;
    u32 soundDeadline;
};
#endif

struct LivestockGuide {
    Vec position, direction;
    s32 mode;
    u32 elapsed, turns;
};

extern "C" {
CropSave* GetSavedCropRecord(void*, u32);
void UnsetGameTime(GameTime*);
MapChangePoint* ConstructMapChangePoint(MapChangeData*, s32);
s32 CheckMapChangeAccess(const MapChangePoint*, s32, s32*, s32*);
void RandomizeBroadcastChoices(BroadcastSchedule*);
void AdvanceWatchedBroadcastEpisodes(BroadcastSchedule*);
void ScheduleDailyBroadcast(BroadcastSchedule*);
void ClearFarmAction(ObjectFarm*);
#ifndef AWL_HOST
u32 CountLivestock(void*);
#endif
#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#else
s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
#endif
s32 PlaySoundEffect(void*, s32, s32);
u32 GetFrameClockMilliseconds();
extern s32 lbl_80349120;
extern s32 lbl_80349124;
extern void* gDialogTask;
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif
extern void* gSoundManager;

s32 HasLivestockGuideTimedOut(const LivestockGuide* guide) {
    if (guide->elapsed > 16 || guide->turns > 60) {
        return 1;
    }
    return 0;
}

void StartEggIncubation(EggIncubator* self) {
    self->deadline = *gClock;
    self->deadline.AddMinutes(7000);
    self->active = true;
}

void ResetEggIncubation(EggIncubator* self) {
    UnsetGameTime(&self->deadline);
    self->active = false;
}

s32 OpenWaterSourceDialogue() {
    return TryOpenDialogueWindow(gDialogTask, 1, 0x33, 0xC6, -1, 0x70, 0, 0);
}

s32 OpenLivestockTransferPrompt(LivestockTransfer* self) {
    s32 room = self->room;
    s32 message;
#ifdef AWL_HOST
    if (CountLivestock(&gSaveGame->animals) == 0) {
#else
    if (CountLivestock(gSaveGame + 0x27E60) == 0) {
#endif
        if (room == 1) {
            message = 0x1F5;
        } else {
            message = 0x1F3;
        }
    } else if (room == 1) {
        message = 0x1F6;
    } else {
        message = 0x1F4;
    }
    return TryOpenDialogueWindow(gDialogTask, 1, 0x33, message, -1, 0x70, 0, 0);
}

s32 PlayLivestockTransferSound(LivestockTransfer* self) {
#ifdef AWL_HOST
    self->deadline = GetFrameClockMilliseconds() + 500;
#else
    self->soundDeadline = GetFrameClockMilliseconds() + 500;
#endif
    return PlaySoundEffect(gSoundManager, 0x114, 0);
}

s32 CheckDoorAccess(DoorActor* self) {
#ifdef AWL_HOST
    // A native constructor does not return the constructed object's address.
    const MapChangePoint point(self->pointIndex);
    return point.Check(-1, &lbl_80349120, &lbl_80349124);
#else
    MapChangeData point;
    return CheckMapChangeAccess(ConstructMapChangePoint(&point, self->pointIndex), -1,
                                &lbl_80349120, &lbl_80349124);
#endif
}

CropSave* GetCropActorSave(ObjectFarm* self) {
    return GetSavedCropRecord(gSaveGame, self->index);
}

s32 FinishFarmSoilTreatment(ObjectFarm* self, StateEvent*) {
    ClearFarmAction(self);
    return 1;
}

ObjectFarm* BeginFarmAction(ObjectFarm* self, s8 action) {
    self->action = action;
    self->phase = 1;
    return self;
}
}

void BroadcastSchedule::Refresh() {
    RandomizeBroadcastChoices(this);
    AdvanceWatchedBroadcastEpisodes(this);
    ScheduleDailyBroadcast(this);
}
