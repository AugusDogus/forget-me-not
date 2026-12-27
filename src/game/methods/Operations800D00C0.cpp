#include "game/GameTime.h"

struct AnimalActors;
struct LargeAnimalModel;

struct AnimalRecord {
    s32 kind;
    s32 variant;
    s32 id;
    s32 sex;
    GameTime birthday;
    GameTime created;
    virtual u8 Sick() const = 0;
};

struct LargeAnimalData : AnimalRecord {
    u8 movement[0x48];
};

struct LargeAnimal {
    u8 field00[0xD0];
    LargeAnimalData* data;
    s32 state;
    LargeAnimalModel* model;
    u8 fieldDC[0x138 - 0xDC];
    u8 transition[0x1C];
};

extern "C" {
void PlayCowActionMotion(LargeAnimalModel*, s32, s32, u8);
s32 SelectLivestockGuideMotion(const void*, s32, s32, s32);
void ResetAnimalMovement(void*);
void ReleaseRingBufferStorage(void*);
extern u8 birdActorPool[];
extern u8 barnActorPool[];
extern AnimalActors* gAnimalActors;

void BeginGuidedCowMovement(LargeAnimal* self) {
    LargeAnimalData* animal = self->data;
    s32 kind = animal->kind;
    PlayCowActionMotion(self->model, kind, SelectLivestockGuideMotion(self->transition, 0, 1, 27),
                        animal->Sick());
    ResetAnimalMovement(self->data->movement);
}

AnimalActors* DestroyAnimalActors(AnimalActors* self, s16 deleteFlag) {
    if (self) {
        ReleaseRingBufferStorage(birdActorPool);
        ReleaseRingBufferStorage(barnActorPool);
        // The singleton base destructor repeats the null check.
        if (self) {
            gAnimalActors = NULL;
        }
        if (deleteFlag > 0) {
            ::operator delete(self);
        }
    }
    return self;
}
}
