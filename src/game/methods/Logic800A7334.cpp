#ifdef AWL_HOST
#include "game/FieldView.h"
#include "game/MapWorld.h"
#include "game/RideAnimal.h"
#include "game/Room.h"

typedef FieldView RidingCamera;
#else
#include "game/AnimalAction.h"
#include "game/AnimalEvent.h"
#include "game/AnimalMovement.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/MapObject.h"
#include "game/MapWorld.h"
#include "game/Room.h"

namespace {
struct Horse : AnimalType {
    AnimalMovement movement;
};

struct RideAnimal {
    u8 field00[0x14];
    AnimalOwner* owner;
    u8 field18[0x18];
    u8 placement[0x1C];
    Vec position;
    Vec direction;
    s32 room;
    u8 field68[0x68];
    Horse* data;
    s32 mode;
    u8* model;
    u8 fieldDC[0x18];
    f32 slope;
    LinkedMapObject linked;
    MapObject object;
    s32 item;
    void* view;
    f32 targetSpeed;
    f32 speed;
    f32 acceleration;
    Vec velocity;
    AnimalAction action;
    s32 previousState;
    s32 target;
    s32 feedId;
    u8 field220[0x48];
    s32 dialogueStep;
    u8 field26C[4];
    LivestockGuide guide;
    Vec destination;
    s32 changePoint;
    u32 timer;
};

struct RidingCamera {
    Vec position;
    u8 field0C[0x10];
    f32 angle;
    u8 field20[0x78];
    u8 active;
    u8 field99[0x83];
    Vec start;
    Vec target;
    s32 timer;
    s32 duration;
};
} // namespace
#endif

extern "C" {
#ifdef AWL_HOST
bool IsDialogueWindowActive();
s32 SendActorMessage(FieldEvent*);
void AdvanceLivestockGuide(LivestockGuide*, MapObjectBase*, Vec*, Vec*, const Vec*, const Vec*);
u8 FindLivestockGuideExit(LivestockGuide*, u8, s32*, Vec*, Vec*, const Vec*, const Vec*, const s32*);
void TurnLivestockGuide(LivestockGuide*, Vec*, const Vec*);
#else
extern void* gDialogTask;

struct AnimalSave {
    u8 field00[0x11CF0];
    Vec player;
    u8 field11CFC[0x29C78 - 0x11CFC];
    Vec positions[65];
};

extern AnimalSave* gSaveGame;
#endif
extern void* gIconManager;
#ifndef AWL_HOST
extern RidingCamera* gFieldView;
#endif
extern const u32 padCopyStatus[];
double atan2(double, double);
#ifdef AWL_HOST
void PlayHorseActionMotion(AnimalModel*, s32, u8);
#else
f32 GetLivestockModelHeight(s32);
void PlayHorseActionMotion(void*, s32, u8);
void SetLivestockModelTextureFrame(void*, s32, s32);
#endif
void RefreshFieldCameraPlane(RidingCamera*);
void AdjustFieldCameraForTerrain(RidingCamera*);
void UpdateFieldCameraPointPlane(RidingCamera*, const Vec*);
#ifndef AWL_HOST
void PlayAnimalSoundInCurrentRoom(u16, s32, const Vec*, s32, s32, u32*, f32);
#endif
void CreateObjectIconForRoom(void*, s32, s32, const Vec*, s32, f32, f32);
void SetHorseState(RideAnimal*, s32);
void ExecuteHorseCommand(RideAnimal*, s32);
void AdvanceHorseState(RideAnimal*);
u8 ShouldResumeHorseMovement(Horse*);
s32 ChooseIdleHorseMotion(Horse*);
u8 IsCurrentMotionFinished(void*);
#ifdef AWL_HOST
s32 SetActorPosition(ItemGroup59*, Vec*);
#else
s32 SetActorPosition(void*, Vec*);
s32 SetActorLocation(void*, s32, Vec*);
#endif
void FindNearbyMapPlacement(MapWorld*, Vec*, s32, Vec, s32, s32, s32, s32, Vec, f32, f32, f32);

static inline void NotifyTarget(RideAnimal* self, s32 code, s32 target, void* data = NULL) {
#ifdef AWL_HOST
    FieldEvent event(target, code, self->id, data);
#else
    AnimalEvent event(self->owner->id, code, data, target, 0, origin, 0.0f);
#endif
    SendActorMessage(&event);
}

void NotifyHorseFeedSource(RideAnimal* self) {
    if (self->timer % 10 == 0) {
        NotifyTarget(self, 28, self->feedId);
    }
    ++self->timer;
}

#ifdef AWL_HOST
static inline u8 HorseMotionFinished(RideAnimal* self) {
    return IsCurrentMotionFinished(&self->model->playback);
}
#else
#define HorseMotionFinished(self) IsCurrentMotionFinished((self)->model + 0x54)
#endif

void FinishHorseAutoFeeding(RideAnimal* self) {
    if (HorseMotionFinished(self)) {
        NotifyTarget(self, 27, self->feedId);
        SetHorseState(self, 3);
    }
}

void AdvanceHorseDialogue(RideAnimal* self) {
#ifdef AWL_HOST
    if (!IsDialogueWindowActive()) {
#else
    if (Field<s32>(gDialogTask, 0x48) == 0) {
#endif
        if (self->dialogueStep >= 0) {
            SetHorseState(self, 25);
        } else {
            NotifyTarget(self, 28, self->target);
            AdvanceHorseState(self);
        }
    }
}

static inline void FinishAction(RideAnimal* self) {
    if (HorseMotionFinished(self)) {
        NotifyTarget(self, 28, self->target);
        SetHorseState(self, self->previousState);
    }
}

void FinishHorseShownItemReaction(RideAnimal* self) {
    FinishAction(self);
}

void FinishHorseHandFeeding(RideAnimal* self) {
    if (HorseMotionFinished(self)) {
        NotifyTarget(self, 28, self->target);
        NotifyTarget(self, 30, self->target);
        SetHorseState(self, self->previousState);
    }
}

void FinishHorseFeedOfferReaction(RideAnimal* self) {
    FinishAction(self);
}

void UpdateGuidedHorse(RideAnimal* self) {
    Vec position;
    Vec direction;
    AdvanceLivestockGuide(&self->guide, &self->linked, &position, &direction,
                          &self->position, &self->direction);
#ifdef AWL_HOST
    SetActorPosition(self, &position);
#else
    SetActorPosition(self->placement, &position);
#endif
    self->direction = direction;
}

void CheckGuidedHorseExit(RideAnimal* self) {
    Vec position;
    Vec direction;
    Vec* current = &self->position;
    if (FindLivestockGuideExit(&self->guide, 0, &self->changePoint, &position, &direction,
#ifdef AWL_HOST
                               current, &self->direction, &self->group)) {
#else
                               current, &self->direction, &self->owner->area)) {
#endif
        SetAnimalPointTarget(&self->data->movement, &position, self->room, current);
        self->destination = direction;
        SetHorseState(self, 52);
    }
}

void UpdateHorseGuideTurn(RideAnimal* self) {
    Vec direction;
    TurnLivestockGuide(&self->guide, &direction, &self->direction);
    self->direction = direction;
}

void RequestDoorOpenForHorse(RideAnimal* self) {
#ifdef AWL_HOST
    NotifyTarget(self, 46, MapChangePoint(self->changePoint).ObjectId());
#else
    s32 sender = self->owner->id;
    AnimalEvent event(sender, 46, NULL, MapChangePoint(self->changePoint).ObjectId(), 0, origin,
                      0.0f);
    SendActorMessage(&event);
#endif
}

void FinishHorseRoomChange(RideAnimal* self) {
    if (self->data->movement.arrived) {
        MapChangePoint point(self->changePoint);
        Vec position = point.record->position;
        s32 room = point.Room();
        position.y = gMapWorld->RoomHeight(room, &position);
#ifdef AWL_HOST
        self->SetLocation(room, &position);
        self->direction = point.record->direction;
        NotifyTarget(self, 47, point.ObjectId());
        NotifyTarget(self, 27, point.ObjectId());
#else
        SetActorLocation(self->placement, room, &position);
        self->direction = point.record->direction;
        {
            s32 sender = self->owner->id;
            AnimalEvent event(sender, 47, NULL, point.ObjectId(), 0, origin, 0.0f);
            SendActorMessage(&event);
        }
        {
            s32 sender = self->owner->id;
            AnimalEvent event(sender, 27, NULL, point.ObjectId(), 0, origin, 0.0f);
            SendActorMessage(&event);
        }
#endif
        Vec result;
        FindNearbyMapPlacement(gMapWorld, &result, self->room, position, 45, 2, 4, 0, unitZ, 2.0f, 10.0f,
                    1.5f);
        result.y = gMapWorld->RoomHeight(room, &result);
#ifdef AWL_HOST
        SetActorPosition(self, &result);
#else
        SetActorPosition(self->placement, &result);
#endif
        ResetAnimalMovement(&self->data->movement);
        SetHorseState(self, 3);
    }
}

void PlayHorseAction(RideAnimal* self, const AnimalAction* action) {
    if (action->motion != 27) {
        PlayHorseActionMotion(self->model, action->motion, self->data->Sick());
    }
    s32 room;
    void* effects;
    Vec* position = &self->position;
    PlayAnimalSoundInCurrentRoom(action->sound, self->room, position, 127, 0, 0, 60.0f);
    room = self->room;
    effects = gIconManager;
    CreateObjectIconForRoom(effects, action->effect, room, position, 1, GetLivestockModelHeight(self->data->kind), 1.0f);
    SetLivestockModelTextureFrame(self->model, self->data->kind, action->mode);
}

static inline void Advance(RideAnimal* self) {
    if (!AdvanceAnimalMovement(&self->data->movement, false)) {
        ResetAnimalMovement(&self->data->movement);
        SetHorseState(self, 3);
    }
    Vec position = self->data->movement.position;
#ifdef AWL_HOST
    SetActorPosition(self, &position);
#else
    SetActorPosition(self->placement, &position);
#endif
    self->direction = self->data->movement.direction;
}

void AdvanceRoamingHorse(RideAnimal* self) {
    Advance(self);
}

void ChooseHorseIdleAction(RideAnimal* self) {
    if (ShouldResumeHorseMovement(self->data)) {
        SetHorseState(self, 0);
    } else {
        ExecuteHorseCommand(self, ChooseIdleHorseMotion(self->data));
    }
}

void AdvanceHorsePlayerApproach(RideAnimal* self) {
    Advance(self);
}

void BeginHorseMountCamera(RideAnimal* self) {
    PlayHorseActionMotion(self->model, 0, self->data->Sick());
    self->targetSpeed = 0.0f;
    self->speed = 0.0f;
    self->acceleration = 0.0f;
    RidingCamera* const camera = gFieldView;
    Vec* position = &self->position;
#ifdef AWL_HOST
    camera->from = camera->settings.position;
    camera->to = self->position;
#else
    camera->start = camera->position;
    camera->target = self->position;
#endif
    camera->duration = 20;
    camera->timer = 20;
    RefreshFieldCameraPlane(camera);
    AdjustFieldCameraForTerrain(camera);
    if (padCopyStatus[2] & 0x01000000) {
        f32 angle = atan2(-self->direction.x, -self->direction.z);
#ifdef AWL_HOST
        camera->SetYaw(angle);
#else
        if (camera->active) {
            camera->angle = angle;
        }
#endif
    }
    UpdateFieldCameraPointPlane(camera, position);
}

static inline void PanFrom(RidingCamera* camera, Vec start, const Vec& target) {
#ifdef AWL_HOST
    camera->settings.position = start;
    camera->from = start;
    camera->to = target;
#else
    camera->position = start;
    camera->start = start;
    camera->target = target;
#endif
    camera->timer = camera->duration = 20;
    RefreshFieldCameraPlane(camera);
    AdjustFieldCameraForTerrain(camera);
}

void BeginHorseDismountCamera(RideAnimal* self) {
    PlayHorseActionMotion(self->model, 0, self->data->Sick());
    ResetAnimalMovement(&self->data->movement);
    AnimalSave* save = gSaveGame;
#ifdef AWL_HOST
    Vec target = save->player.position;
#else
    Vec target = save->player;
#endif
    self->slope = 0.0f;
    Vec* saved = &save->positions[self->data->id];
    PanFrom(gFieldView, *saved, target);
}
}
