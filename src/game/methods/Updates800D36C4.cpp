#include "dolphin/mtx.h"
#include "game/Field.h"
#include "game/SaveGame.h"
#ifdef AWL_HOST
#include "game/RuntimeState.h"
#endif

struct ItemMotion {
    Vec position;
    Vec velocity;
};

extern "C" {
bool HasDigTablet(const DigFindBox*);
s32 CountDigFinds(const DigFindBox*);
s32 GetLastDigFind(const DigFindBox*);
bool AddDigFindsToRucksack(DigFindBox*);
void InitializeAnimalSlots(AnimalData*, AnimalSlot*, u32, s32);
void ScaleVectorComponents(const Vec*, Vec*, f32);
#ifndef AWL_HOST
extern void* gRuntimeState;
#endif

void FinishReportSession(ReportRecord* self) {
    SaveGame* save = gSaveGame;
    DigFindBox* finds = &save->digFindBox;
    if (self->active) {
#ifdef AWL_HOST
        save->player.item = gRuntimeState->field4C;
#else
        save->player.item = Field<s32>(gRuntimeState, 0x4C);
#endif
        self->hasTablet = HasDigTablet(finds);
        self->lastFind = GetLastDigFind(finds);
        self->findCount = CountDigFinds(finds);
        self->addedAll = AddDigFindsToRucksack(finds);
        self->active = false;
    }
}

void SetJumpVelocity(ItemMotion* motion, const Vec* direction, f32 speed) {
    Vec normalized;
    PSVECNormalize(direction, &normalized);
    // The original scales the input direction even after normalizing a copy.
    ScaleVectorComponents(direction, &motion->velocity, speed);
}
}

AnimalData::AnimalData() {
    InitializeAnimalSlots(this, birds, 8, 57);
    InitializeAnimalSlots(this, livestock, 8, 49);
}
