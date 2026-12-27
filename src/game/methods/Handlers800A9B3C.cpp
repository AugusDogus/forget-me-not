#include "game/Field.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/RideAnimal.h"
#else
struct RideAnimal;
struct AnimalModel;
struct LivestockGuide;
#endif

extern "C" {
void PlayHorseActionMotion(AnimalModel*, s32, s32);
u8 HasLivestockGuideTimedOut(LivestockGuide*);
void SetHorseState(RideAnimal*, s32);
#ifndef AWL_HOST
void* SetAnimationEventTrack(void*, u32);
#endif

void CheckHorseGuideTurnTimeout(RideAnimal* self) {
#ifdef AWL_HOST
    if (HasLivestockGuideTimedOut(&self->guide)) {
#else
    if (HasLivestockGuideTimedOut(&Field<LivestockGuide>(self, 0x270))) {
#endif
        SetHorseState(self, 3);
    }
}

void PrepareMountedHorsePetting(RideAnimal* self) {
#ifdef AWL_HOST
    PlayHorseActionMotion(self->model, 0, self->data->Sick());
    SetAnimationEventTrack(&self->transform, NULL);
#else
    typedef Method0<0x20, 8, s32> AnimalAnimation;
    AnimalAnimation* animal = Field<AnimalAnimation*>(self, 0xD0);
    AnimalModel*& model = Field<AnimalModel*>(self, 0xD8);
    PlayHorseActionMotion(model, 0, animal->Invoke());
    SetAnimationEventTrack(Field<void*>(model, 0x90), 0);
#endif
}
}
