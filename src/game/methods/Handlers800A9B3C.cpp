#include "game/Field.h"
#include "game/Virtual.h"

struct RideAnimal;
struct AnimalModel;
struct LivestockGuide;

extern "C" {
void PlayHorseActionMotion(AnimalModel*, s32, s32);
u8 HasLivestockGuideTimedOut(LivestockGuide*);
void SetHorseState(RideAnimal*, s32);
void* SetAnimationEventTrack(void*, u32);

void CheckHorseGuideTurnTimeout(RideAnimal* self) {
    if (HasLivestockGuideTimedOut(&Field<LivestockGuide>(self, 0x270))) {
        SetHorseState(self, 3);
    }
}

void PrepareMountedHorsePetting(RideAnimal* self) {
    typedef Method0<0x20, 8, s32> AnimalAnimation;
    AnimalAnimation* animal = Field<AnimalAnimation*>(self, 0xD0);
    AnimalModel*& model = Field<AnimalModel*>(self, 0xD8);
    PlayHorseActionMotion(model, 0, animal->Invoke());
    SetAnimationEventTrack(Field<void*>(model, 0x90), 0);
}
}
