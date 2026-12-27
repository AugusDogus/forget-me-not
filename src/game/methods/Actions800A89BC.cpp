#include "game/FieldActor.h"
#include "game/Horse.h"
#include "game/MapObject.h"

#ifdef AWL_HOST
#include "game/RideAnimal.h"
typedef RideAnimal Mount;
#else
namespace {
struct AnimalModel;
struct AnimalView;

struct AnimalActor : PositionedActor, ListNode<AnimalActor> {
    u8 removed;
    u8 hidden;
    u8 disabled;
};

struct Mount : AnimalActor, TaskLinks {
    enum { Riding = 13 };
    enum { GuideTurnDelay = 30 };

    Horse* data;
    s32 state;
    AnimalModel* model;
    u8 fieldDC[0x1C];
    LinkedMapObject linked;
    MapObject object;
    s32 item;
    AnimalView* view;
    f32 targetSpeed;
    f32 speed;
    f32 acceleration;
    Vec velocity;
    HorseAction action;
    s32 previousState;
    u8 field218[0x2A4 - 0x218];
    u32 timer;
};
} // namespace
#endif

extern "C" {
void UnsetGameTime(GameTime*);
void SetLivestockModelTextureFrame(AnimalModel*, s32, s32);
void SetHorseState(Mount*, s32);
void AdvanceHorseState(Mount*);
void PlayHorseAction(Mount*, const HorseAction*);
void ApplyHorseTalkInteraction(Horse*, HorseAction*, u8, u8);
void ApplyHorsePetInteraction(Horse*, HorseAction*, u8, u8);

void PlayHorseFeedFallbackReaction(Mount* self) {
    HorseAction action;
    CopyHorseActionPreset(self->data, &action, 3);
    PlayHorseAction(self, &action);
}

void PlayHorseTalkReaction(Mount* self) {
    HorseAction action;
    ApplyHorseTalkInteraction(self->data, &action, 0, 0);
    PlayHorseAction(self, &action);
}

void PlayHorsePetReaction(Mount* self) {
    HorseAction action;
    ApplyHorsePetInteraction(self->data, &action, 0, 0);
    PlayHorseAction(self, &action);
}

void PlayHorseBrushReaction(Mount* self) {
    HorseAction action;
    ApplyHorseBrushing(self->data, &action, 0);
    PlayHorseAction(self, &action);
}

void PlayHorseShownItemReaction(Mount* self) {
    HorseAction action;
    ResolveHorseShownItemReaction(self->data, &action, self->item);
    PlayHorseAction(self, &action);
}

void StartHorseAnnoyanceReaction(Mount* self) {
    HorseAction action;
    ApplyHorseAnnoyancePenalty(self->data, &action);
    PlayHorseAction(self, &action);
}

void EnterHorseRidingMotion(Mount* self) {
    SetLivestockModelTextureFrame(self->model, self->data->kind, 0);
}

void CheckHorseBrakingStop(Mount* self) {
    if (self->speed < 1.0f) {
        self->speed = 0.0f;
        SetHorseState(self, Mount::Riding);
    }
}

void PlayMountedHorsePetReaction(Mount* self) {
    ApplyHorsePetInteraction(self->data, &self->action, 0, 0);
    PlayHorseAction(self, &self->action);
}

void FinishHorseMedicineReaction(Mount* self) {
    SetHorseState(self, self->previousState);
}

void CheckHorseGuideTurnDelay(Mount* self) {
    if (self->timer >= Mount::GuideTurnDelay) {
        AdvanceHorseState(self);
    }
}

void CheckHorseDoorArrival(Mount* self) {
    if (self->data->movement.arrived) {
        AdvanceHorseState(self);
    }
}

void ResetHorseDailyInteractions(Horse* horse) {
    UnsetGameTime(&horse->timer);
    horse->talked = false;
    horse->petted = false;
    horse->annoyance.value = horse->annoyance.minimum;
    horse->repeatAllowance.value = horse->repeatAllowance.minimum;
}
}
