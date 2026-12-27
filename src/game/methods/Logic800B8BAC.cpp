#ifdef AWL_HOST
#include "game/BirdRecord.h"
typedef AnimalDisplay CompanionModel;
typedef CompanionController CompanionActor;
typedef CompanionData AnimalType;
#else
#include "game/AnimalAction.h"

struct CompanionModel;

struct CompanionActor {
    u8 field00[0xD0];
    AnimalType* animal;
    s32 state;
    CompanionModel* display;
};
#endif

extern "C" {
void QueueLivestockPalette(s32, s32, u8, s32, u8);
void LoadPendingLivestockPalettes();
void PlaySheepActionMotion(CompanionModel*, s32, s32, u8);
void SetLivestockModelTextureFrame(CompanionModel*, s32, s32);
void RefreshLivestockModelTextures(CompanionModel*);
void PlayCompanionAction(CompanionActor*, const AnimalAction*);
void AfterCompanionFeedFallback(AnimalType*);
void ApplyCompanionWashing(AnimalType*, AnimalAction*);
u8 IsSheepWoolReady(const AnimalType*);
bool HasPartialSheepWool(const AnimalType*);

void BeginCompanionFeedFallback(CompanionActor* self) {
    SetLivestockModelTextureFrame(self->display, self->animal->kind, 0);
    AnimalType* animal = self->animal;
    s32 kind = animal->kind;
    PlaySheepActionMotion(self->display, kind, 5, animal->Sick());
    AfterCompanionFeedFallback(self->animal);
}

void BeginCompanionWashing(CompanionActor* self) {
    AnimalAction action;
    ApplyCompanionWashing(self->animal, &action);
    PlayCompanionAction(self, &action);

    s32 kind;
    s32 id;
    s32 wool;
    if (IsSheepWoolReady(self->animal)) {
        wool = 2;
    } else if (HasPartialSheepWool(self->animal)) {
        wool = 1;
    } else {
        wool = 0;
    }

    AnimalType* animal = self->animal;
    kind = animal->kind;
    id = animal->id;
    QueueLivestockPalette(id - 0x31, kind, animal->State(), wool, 0);
    LoadPendingLivestockPalettes();
    RefreshLivestockModelTextures(self->display);
}
}
