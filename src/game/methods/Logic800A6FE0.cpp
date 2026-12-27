#ifdef AWL_HOST
#include "game/RideAnimal.h"
#else
#include "game/AnimalAction.h"
#include "game/AnimalMovement.h"
#include "game/Directions.h"

namespace {
struct Horse : AnimalType {
    AnimalMovement movement;
};

struct RideAnimal {
    u8 field00[0x4C];
    Vec position;
    Vec direction;
    s32 room;
    u8 field68[0x68];
    Horse* data;
    s32 state;
    u8* model;
    u8 fieldDC[0x11C];
    Vec velocity;
    AnimalAction action;
    u8 field214[0x270 - 0x214];
    LivestockGuide guide;

    s32 Kind() const {
        return data->kind;
    }
};

struct AnimalSave {
    u8 field00[0x29C78];
    Vec positions[65];
};
} // namespace
#endif

extern "C" {
#ifdef AWL_HOST
void PlayHorseActionMotion(AnimalModel*, s32, u8);
void PlayHorseActionMotionAtSpeed(AnimalModel*, s32, u8, f32);
#else
extern AnimalSave* gSaveGame;
f32 GetLivestockModelScale(s32);
void PlayHorseActionMotion(void*, s32, u8);
void PlayHorseActionMotionAtSpeed(void*, s32, u8, f32);
void SetLivestockModelTextureFrame(void*, s32, s32);
#endif
s32 SelectLivestockGuideMotion(const LivestockGuide*, s32, s32, s32);
void SetHorseState(RideAnimal*, s32);

static inline f32 WalkRate(f32 speed, s32 kind) {
    return 30.0f * speed / (1.5f * GetLivestockModelScale(kind));
}

static inline void PlayWalk(RideAnimal* self) {
    f32 rate = WalkRate(self->data->movement.speed, self->Kind());
    PlayHorseActionMotionAtSpeed(self->model, 1, self->data->Sick(), rate);
}

void ResumeRideAnimal(RideAnimal* self) {
    self->velocity = origin;
    if (self->state == 0) {
        PlayWalk(self);
    } else if (self->state == 10) {
        SetHorseState(self, 13);
    } else if (self->state == 11) {
        PlayHorseActionMotion(self->model, 24, self->data->Sick());
    } else if (self->state == 12) {
        PlayHorseActionMotion(self->model, 14, self->data->Sick());
    }
}

void BeginHorseRoaming(RideAnimal* self) {
    SetLivestockModelTextureFrame(self->model, self->data->kind, 0);
    PlayWalk(self);
    AnimalMovement* movement = &self->data->movement;
    if (movement->arrived) {
        ResetAnimalMovement(movement);
        ChooseAnimalWanderTarget(&self->data->movement, self->room, &self->position, &self->direction);
    }
}

void BeginHorsePlayerApproach(RideAnimal* self) {
    SetLivestockModelTextureFrame(self->model, self->data->kind, 0);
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
    SetAnimalPointTarget(&self->data->movement, &target, self->room, &from);
}

void StartGuidingHorse(RideAnimal* self) {
    f32 rate = WalkRate(self->data->movement.speed, self->Kind());
    PlayHorseActionMotionAtSpeed(self->model, SelectLivestockGuideMotion(&self->guide, 0, 1, 14),
                                 self->data->Sick(), rate);
    ResetAnimalMovement(&self->data->movement);
}
}
