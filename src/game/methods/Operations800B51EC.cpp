#ifdef AWL_HOST
#include "game/BirdRecord.h"

typedef AnimalDisplay CompanionModel;
#else
#include "game/GameTime.h"

namespace {
struct AnimalRecord {
    s32 kind;
    s32 variant;
    s32 id;
    s32 sex;
    GameTime birthday;
    GameTime created;
    virtual u8 Sick() const = 0;
};

struct CompanionData : AnimalRecord {
    u8 movement[0x48];
    u8 field6C[0x161 - 0x6C];
    u8 talked;
    u8 petted;
};

struct AnimalAction;
struct CompanionModel;

struct CompanionActor {
    u8 field00[0xD0];
    CompanionData* data;
    s32 state;
    CompanionModel* model;
    u8 fieldDC[0x13C - 0xDC];
    u8 transition[0x24];
};
} // namespace
#endif

extern "C" {
void PlaySheepActionMotion(CompanionModel*, s32, s32, u8);
s32 SelectLivestockGuideMotion(const void*, s32, s32, s32);
void ResolveCompanionAffectionInteraction(CompanionData*, AnimalAction*, s32, s32, s32, u8);
s32 GetSheepGoatLongTalkDelayLimit(const CompanionData*, u8, u8);
s32 GetSheepGoatShortTalkDelayLimit(const CompanionData*, u8, u8);
s32 GetSheepGoatLongPetDelayLimit(const CompanionData*, u8, u8);
s32 GetSheepGoatShortPetDelayLimit(const CompanionData*, u8, u8);
#ifndef AWL_HOST
void ResetAnimalMovement(void*);
#endif

void ApplyCompanionTalkInteraction(CompanionData* self, AnimalAction* action, u8 largeDelay, u8 smallDelay) {
    ResolveCompanionAffectionInteraction(self, action, 10,
        GetSheepGoatLongTalkDelayLimit(self, largeDelay, smallDelay),
        GetSheepGoatShortTalkDelayLimit(self, largeDelay, smallDelay), self->talked);
    self->talked = 1;
}

void ApplyCompanionPetInteraction(CompanionData* self, AnimalAction* action, u8 largeDelay, u8 smallDelay) {
    ResolveCompanionAffectionInteraction(self, action, 15,
        GetSheepGoatLongPetDelayLimit(self, largeDelay, smallDelay),
        GetSheepGoatShortPetDelayLimit(self, largeDelay, smallDelay), self->petted);
    self->petted = 1;
}

#ifdef AWL_HOST
void StartCompanionGuide(CompanionController* self) {
    CompanionData* animal = self->animal;
    PlaySheepActionMotion(self->display, animal->kind, SelectLivestockGuideMotion(&self->guide, 0, 2, 26),
                          animal->Sick());
    ResetAnimalMovement(&animal->movement);
#else
void StartCompanionGuide(CompanionActor* self) {
    CompanionData* animal = self->data;
    s32 kind = animal->kind;
    PlaySheepActionMotion(self->model, kind, SelectLivestockGuideMotion(self->transition, 0, 2, 26),
                          animal->Sick());
    ResetAnimalMovement(self->data->movement);
#endif
}
}
