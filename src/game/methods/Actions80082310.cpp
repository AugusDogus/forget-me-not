#include "game/Camera.h"
#include "game/CameraPreset.h"
#include "game/FieldActor.h"
#include "game/ScreenProjection.h"

struct EventActor : PositionedActor, Task {};

struct OrbitView {
    CameraPreset settings;
    Vec lookRotation;
    Mtx view;
    Vec position;
    Vec orbitRotation;
    bool enabled, limited;
    Vec minimum, maximum;
};

struct FocusView : OrbitView, Task {};
struct PanView : OrbitView, Task {};
struct RoomView : OrbitView, Task {};

struct FishingView : OrbitView, Task {
    u8 field100[0x24];
    f32 yaw;
};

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

struct CropSave;
struct MapChangeData {
    const MapChangeRecord* record;
    s32 index;
};

struct LivestockTransfer : InteractableActor, Task {
    s32 state;
    u32 soundDeadline;
};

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
u32 CountLivestock(void*);
s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
s32 PlaySoundEffect(void*, s32, s32);
u32 GetFrameClockMilliseconds();
extern s32 lbl_80349120;
extern s32 lbl_80349124;
extern void* gDialogTask;
extern u8* gSaveGame;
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
    if (CountLivestock(gSaveGame + 0x27E60) == 0) {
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
    self->soundDeadline = GetFrameClockMilliseconds() + 500;
    return PlaySoundEffect(gSoundManager, 0x114, 0);
}

s32 CheckDoorAccess(DoorActor* self) {
    MapChangeData point;
    return CheckMapChangeAccess(ConstructMapChangePoint(&point, self->pointIndex), -1,
                                &lbl_80349120, &lbl_80349124);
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
