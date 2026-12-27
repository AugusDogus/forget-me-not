#include "game/Field.h"
#include "game/State.h"

struct CompanionActor;
struct CompanionData;
struct AnimalAction;

extern "C" {
void SetCompanionState(CompanionActor*, s32);
s32 AdvanceCompanionState(CompanionActor*);
void PlayCompanionAction(CompanionActor*, const AnimalAction*);
CompanionData* ApplySheepGoatIllnessTransition(CompanionData*);

void UpdateCompanionRestIllness(CompanionActor* self) {
    ApplySheepGoatIllnessTransition(Field<CompanionData*>(self, 0xD0));
}

void PlayCompanionArrivalAction(CompanionActor* self) {
    PlayCompanionAction(self, &Field<AnimalAction>(self, 0x124));
}

void PlayCompanionMedicineReaction(CompanionActor* self) {
    PlayCompanionAction(self, &Field<AnimalAction>(self, 0x124));
}

void FinishSheepShearing(CompanionActor* self) {
    SetCompanionState(self, 5);
}

void PlayCompanionRefusalReaction(CompanionActor* self) {
    PlayCompanionAction(self, &Field<AnimalAction>(self, 0x124));
}

void PlayCompanionWashingRefusal(CompanionActor* self) {
    PlayCompanionAction(self, &Field<AnimalAction>(self, 0x124));
}

s32 AdvanceCompanionInteractionOnSignal(CompanionActor* self, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    AdvanceCompanionState(self);
    return 0;
}

s32 AdvanceCompanionCareOnSignal(CompanionActor* self, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    AdvanceCompanionState(self);
    return 1;
}
}
