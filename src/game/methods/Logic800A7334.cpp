#include "game/AnimalAction.h"
#include "game/AnimalEvent.h"
#include "game/AnimalMovement.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/MapObject.h"
#include "game/MapWorld.h"
#include "game/Room.h"

namespace {
struct AnimalData : AnimalType {
    AnimalMovement movement;
};

struct AnimalController {
    u8 field00[0x14];
    AnimalOwner* owner;
    u8 field18[0x18];
    u8 placement[0x1C];
    Vec position;
    Vec direction;
    s32 room;
    u8 field68[0x68];
    AnimalData* animal;
    s32 mode;
    u8* model;
    u8 fieldDC[0x18];
    f32 slope;
    LinkedMapObject collision;
    MapObject object;
    s32 item;
    void* view;
    f32 targetSpeed;
    f32 speed;
    f32 difference;
    Vec velocity;
    AnimalAction action;
    s32 previousMode;
    s32 target;
    s32 source;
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

extern "C" {
extern void* gDialogTask;

struct AnimalSave {
    u8 field00[0x11CF0];
    Vec player;
    u8 field11CFC[0x29C78 - 0x11CFC];
    Vec positions[65];
};

extern AnimalSave* gSaveGame;
extern void* gIconManager;
extern RidingCamera* gFieldView;
extern const u32 padCopyStatus[];
double atan2(double, double);
f32 GetLivestockModelHeight(s32);
void PlayHorseActionMotion(void*, s32, u8);
void SetLivestockModelTextureFrame(void*, s32, s32);
void RefreshFieldCameraPlane(RidingCamera*);
void AdjustFieldCameraForTerrain(RidingCamera*);
void UpdateFieldCameraPointPlane(RidingCamera*, const Vec*);
void PlayAnimalSoundInCurrentRoom(u16, s32, const Vec*, s32, s32, s32, f32);
void CreateObjectIconForRoom(void*, s32, s32, const Vec*, s32, f32, f32);
void SetHorseState(AnimalController*, s32);
void ExecuteHorseCommand(AnimalController*, s32);
void AdvanceHorseState(AnimalController*);
u8 ShouldResumeHorseMovement(AnimalData*);
s32 ChooseIdleHorseMotion(AnimalData*);
u8 IsCurrentMotionFinished(void*);
s32 SetActorPosition(void*, Vec*);
s32 SetActorLocation(void*, s32, Vec*);
void FindNearbyMapPlacement(MapWorld*, Vec*, s32, Vec, s32, s32, s32, s32, Vec, f32, f32, f32);

static inline void NotifyTarget(AnimalController* self, s32 code, s32 target, void* data = NULL) {
    AnimalEvent event(self->owner->id, code, data, target, 0, origin, 0.0f);
    SendActorMessage(&event);
}

void NotifyHorseFeedSource(AnimalController* self) {
    if (self->timer % 10 == 0) {
        NotifyTarget(self, 28, self->source);
    }
    ++self->timer;
}

void FinishHorseAutoFeeding(AnimalController* self) {
    if (IsCurrentMotionFinished(self->model + 0x54)) {
        NotifyTarget(self, 27, self->source);
        SetHorseState(self, 3);
    }
}

void AdvanceHorseDialogue(AnimalController* self) {
    if (Field<s32>(gDialogTask, 0x48) == 0) {
        if (self->dialogueStep >= 0) {
            SetHorseState(self, 25);
        } else {
            NotifyTarget(self, 28, self->target);
            AdvanceHorseState(self);
        }
    }
}

static inline void FinishAction(AnimalController* self) {
    if (IsCurrentMotionFinished(self->model + 0x54)) {
        NotifyTarget(self, 28, self->target);
        SetHorseState(self, self->previousMode);
    }
}

void FinishHorseShownItemReaction(AnimalController* self) {
    FinishAction(self);
}

void FinishHorseHandFeeding(AnimalController* self) {
    if (IsCurrentMotionFinished(self->model + 0x54)) {
        NotifyTarget(self, 28, self->target);
        NotifyTarget(self, 30, self->target);
        SetHorseState(self, self->previousMode);
    }
}

void FinishHorseFeedOfferReaction(AnimalController* self) {
    FinishAction(self);
}

void UpdateGuidedHorse(AnimalController* self) {
    Vec position;
    Vec direction;
    AdvanceLivestockGuide(&self->guide, &self->collision, &position, &direction,
                          &self->position, &self->direction);
    SetActorPosition(self->placement, &position);
    self->direction = direction;
}

void CheckGuidedHorseExit(AnimalController* self) {
    Vec position;
    Vec direction;
    Vec* current = &self->position;
    if (FindLivestockGuideExit(&self->guide, 0, &self->changePoint, &position, &direction,
                               current, &self->direction, &self->owner->area)) {
        SetAnimalPointTarget(&self->animal->movement, &position, self->room, current);
        self->destination = direction;
        SetHorseState(self, 52);
    }
}

void UpdateHorseGuideTurn(AnimalController* self) {
    Vec direction;
    TurnLivestockGuide(&self->guide, &direction, &self->direction);
    self->direction = direction;
}

void RequestDoorOpenForHorse(AnimalController* self) {
    s32 sender = self->owner->id;
    AnimalEvent event(sender, 46, NULL, MapChangePoint(self->changePoint).ObjectId(), 0, origin,
                      0.0f);
    SendActorMessage(&event);
}

void FinishHorseRoomChange(AnimalController* self) {
    if (self->animal->movement.arrived) {
        MapChangePoint point(self->changePoint);
        Vec position = point.record->position;
        s32 room = point.Room();
        position.y = gMapWorld->RoomHeight(room, &position);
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
        Vec result;
        FindNearbyMapPlacement(gMapWorld, &result, self->room, position, 45, 2, 4, 0, unitZ, 2.0f, 10.0f,
                    1.5f);
        result.y = gMapWorld->RoomHeight(room, &result);
        SetActorPosition(self->placement, &result);
        ResetAnimalMovement(&self->animal->movement);
        SetHorseState(self, 3);
    }
}

void PlayHorseAction(AnimalController* self, const AnimalAction* action) {
    if (action->motion != 27) {
        PlayHorseActionMotion(self->model, action->motion, self->animal->Sick());
    }
    s32 room;
    void* effects;
    Vec* position = &self->position;
    PlayAnimalSoundInCurrentRoom(action->sound, self->room, position, 127, 0, 0, 60.0f);
    room = self->room;
    effects = gIconManager;
    CreateObjectIconForRoom(effects, action->effect, room, position, 1, GetLivestockModelHeight(self->animal->kind), 1.0f);
    SetLivestockModelTextureFrame(self->model, self->animal->kind, action->mode);
}

static inline void Advance(AnimalController* self) {
    if (!AdvanceAnimalMovement(&self->animal->movement, false)) {
        ResetAnimalMovement(&self->animal->movement);
        SetHorseState(self, 3);
    }
    Vec position = self->animal->movement.position;
    SetActorPosition(self->placement, &position);
    self->direction = self->animal->movement.direction;
}

void AdvanceRoamingHorse(AnimalController* self) {
    Advance(self);
}

void ChooseHorseIdleAction(AnimalController* self) {
    if (ShouldResumeHorseMovement(self->animal)) {
        SetHorseState(self, 0);
    } else {
        ExecuteHorseCommand(self, ChooseIdleHorseMotion(self->animal));
    }
}

void AdvanceHorsePlayerApproach(AnimalController* self) {
    Advance(self);
}

void BeginHorseMountCamera(AnimalController* self) {
    PlayHorseActionMotion(self->model, 0, self->animal->Sick());
    self->targetSpeed = 0.0f;
    self->speed = 0.0f;
    self->difference = 0.0f;
    RidingCamera* const camera = gFieldView;
    Vec* position = &self->position;
    camera->start = camera->position;
    camera->target = self->position;
    camera->duration = 20;
    camera->timer = 20;
    RefreshFieldCameraPlane(camera);
    AdjustFieldCameraForTerrain(camera);
    if (padCopyStatus[2] & 0x01000000) {
        f32 angle = atan2(-self->direction.x, -self->direction.z);
        if (camera->active) {
            camera->angle = angle;
        }
    }
    UpdateFieldCameraPointPlane(camera, position);
}

static inline void PanFrom(RidingCamera* camera, Vec start, const Vec& target) {
    camera->position = start;
    camera->start = start;
    camera->target = target;
    camera->timer = camera->duration = 20;
    RefreshFieldCameraPlane(camera);
    AdjustFieldCameraForTerrain(camera);
}

void BeginHorseDismountCamera(AnimalController* self) {
    PlayHorseActionMotion(self->model, 0, self->animal->Sick());
    ResetAnimalMovement(&self->animal->movement);
    AnimalSave* save = gSaveGame;
    Vec target = save->player;
    self->slope = 0.0f;
    Vec* saved = &save->positions[self->animal->id];
    PanFrom(gFieldView, *saved, target);
}
}
