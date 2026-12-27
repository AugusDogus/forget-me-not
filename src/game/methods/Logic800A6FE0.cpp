#include "game/AnimalAction.h"
#include "game/AnimalMovement.h"
#include "game/Directions.h"

namespace {
struct AnimalData : AnimalType {
    AnimalMovement movement;
};

struct AnimalController {
    u8 field00[0x4C];
    Vec position;
    Vec direction;
    s32 room;
    u8 field68[0x68];
    AnimalData* animal;
    s32 mode;
    u8* model;
    u8 fieldDC[0x11C];
    Vec velocity;
    AnimalAction action;
    u8 field214[0x270 - 0x214];
    LivestockGuide guide;

    s32 Kind() const {
        return animal->kind;
    }
};

struct AnimalSave {
    u8 field00[0x29C78];
    Vec positions[65];
};
} // namespace

extern "C" {
extern AnimalSave* gSaveGame;
f32 GetLivestockModelScale(s32);
void PlayHorseActionMotion(void*, s32, u8);
void PlayHorseActionMotionAtSpeed(void*, s32, u8, f32);
void SetLivestockModelTextureFrame(void*, s32, s32);
s32 SelectLivestockGuideMotion(const LivestockGuide*, s32, s32, s32);
void SetHorseState(AnimalController*, s32);

static inline f32 WalkRate(f32 speed, s32 kind) {
    return 30.0f * speed / (1.5f * GetLivestockModelScale(kind));
}

static inline void PlayWalk(AnimalController* self) {
    f32 rate = WalkRate(self->animal->movement.speed, self->Kind());
    PlayHorseActionMotionAtSpeed(self->model, 1, self->animal->Sick(), rate);
}

void ResumeRideAnimal(AnimalController* self) {
    self->velocity = origin;
    if (self->mode == 0) {
        PlayWalk(self);
    } else if (self->mode == 10) {
        SetHorseState(self, 13);
    } else if (self->mode == 11) {
        PlayHorseActionMotion(self->model, 24, self->animal->Sick());
    } else if (self->mode == 12) {
        PlayHorseActionMotion(self->model, 14, self->animal->Sick());
    }
}

void BeginHorseRoaming(AnimalController* self) {
    SetLivestockModelTextureFrame(self->model, self->animal->kind, 0);
    PlayWalk(self);
    AnimalMovement* movement = &self->animal->movement;
    if (movement->arrived) {
        ResetAnimalMovement(movement);
        ChooseAnimalWanderTarget(&self->animal->movement, self->room, &self->position, &self->direction);
    }
}

void BeginHorsePlayerApproach(AnimalController* self) {
    SetLivestockModelTextureFrame(self->model, self->animal->kind, 0);
    PlayWalk(self);
    Vec* current = &self->position;
    Vec target = gSaveGame->positions[0];
    Vec from = *current;
    Vec direction;
    f32 distance = PSVECDistance(&target, &from);
    PSVECSubtract(&target, &from, &direction);
    PSVECNormalize(&direction, &direction);
    self->direction = direction;
    if (distance > 1.5f) {
        PSVECScale(&direction, &direction, distance - 1.5f);
        PSVECAdd(&direction, &from, &target);
    } else {
        Vec back;
        PSVECSubtract(current, &gSaveGame->positions[0], &back);
        PSVECNormalize(&back, &back);
        PSVECScale(&back, &back, 1.5f);
        PSVECAdd(&back, &target, &target);
    }
    SetAnimalPointTarget(&self->animal->movement, &target, self->room, &from);
}

void StartGuidingHorse(AnimalController* self) {
    f32 rate = WalkRate(self->animal->movement.speed, self->Kind());
    PlayHorseActionMotionAtSpeed(self->model, SelectLivestockGuideMotion(&self->guide, 0, 1, 14),
                                 self->animal->Sick(), rate);
    ResetAnimalMovement(&self->animal->movement);
}
}
