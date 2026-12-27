#ifdef AWL_HOST
#include "game/RideAnimal.h"

extern "C" {
void PlayHorseActionMotion(AnimalModel*, s32, u8);
void AfterHorseFeedFallback(void*);
void QueueLivestockPalette(s32, s32, s32, s32, s32);
void LoadPendingLivestockPalettes();
void RefreshLivestockModelTextures(AnimalModel*);
void PlayHorseAction(RideAnimal*, const AnimalAction*);
void ApplyHorseWashing(Horse*, HorseAction*);

void BeginHorseFeedFallback(RideAnimal* self) {
    PlayHorseActionMotion(self->model, 5, self->data->Sick());
    AfterHorseFeedFallback(self->data);
}

void ApplyHorseWashResult(RideAnimal* self) {
    HorseAction action;
    ApplyHorseWashing(self->data, &action);
    PlayHorseAction(self, &action);
    Horse* horse = self->data;
    QueueLivestockPalette(horse->id - 49, horse->kind, horse->State(), 2, 0);
    LoadPendingLivestockPalettes();
    RefreshLivestockModelTextures(self->model);
}
}
#else
#include "game/Field.h"
#include "game/Virtual.h"

extern "C" {
void PlayHorseActionMotion(void*, s32, s32);
void AfterHorseFeedFallback(void*);

void BeginHorseFeedFallback(void* self) {
    typedef Method0<0x20, 8, s32> Target;
    Target* target = Field<Target*>(self, 0xD0);
    PlayHorseActionMotion(Field<void*>(self, 0xD8), 5, target->Invoke());
    AfterHorseFeedFallback(Field<Target*>(self, 0xD0));
}
}

namespace {
struct Action {
    s32 animation;
    s32 variant;
    u16 sound;
    s32 effect;
};
} // namespace

extern "C" {
void QueueLivestockPalette(s32, s32, s32, s32, s32);
void LoadPendingLivestockPalettes();
void RefreshLivestockModelTextures(void*);
void PlayHorseAction(void*, const Action*);
void ApplyHorseWashing(void*, Action*);

void ApplyHorseWashResult(void* self) {
    Action action;
    ApplyHorseWashing(Field<void*>(self, 0xD0), &action);
    PlayHorseAction(self, &action);
    typedef Method0<0x20, 0xC, s32> Target;
    Target* target = Field<Target*>(self, 0xD0);
    s32 kind = Field<s32>(target, 0);
    s32 id = Field<s32>(target, 8);
    QueueLivestockPalette(id - 0x31, kind, target->Invoke(), 2, 0);
    LoadPendingLivestockPalettes();
    RefreshLivestockModelTextures(Field<void*>(self, 0xD8));
}
}
#endif
