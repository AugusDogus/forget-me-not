#include "game/Field.h"
#include "game/State.h"

#ifdef AWL_HOST
#include "game/BirdRecord.h"
#include "game/FieldEvent.h"
typedef CompanionController CompanionActor;
typedef FieldEvent Signal;
#else
struct CompanionActor;
struct CompanionData;
struct AnimalAction;
typedef StateEvent Signal;
#endif

extern "C" {
void SetCompanionState(CompanionActor*, s32);
s32 AdvanceCompanionState(CompanionActor*);
void PlayCompanionAction(CompanionActor*, const AnimalAction*);
CompanionData* ApplySheepGoatIllnessTransition(CompanionData*);

void UpdateCompanionRestIllness(CompanionActor* self) {
#ifdef AWL_HOST
    ApplySheepGoatIllnessTransition(self->animal);
#else
    ApplySheepGoatIllnessTransition(Field<CompanionData*>(self, 0xD0));
#endif
}

#ifdef AWL_HOST
static inline void PlayStoredAction(CompanionActor* self) {
    PlayCompanionAction(self, &self->action);
}
#else
#define PlayStoredAction(self) PlayCompanionAction(self, &Field<AnimalAction>(self, 0x124))
#endif

void PlayCompanionArrivalAction(CompanionActor* self) {
    PlayStoredAction(self);
}

void PlayCompanionMedicineReaction(CompanionActor* self) {
    PlayStoredAction(self);
}

void FinishSheepShearing(CompanionActor* self) {
    SetCompanionState(self, 5);
}

void PlayCompanionRefusalReaction(CompanionActor* self) {
    PlayStoredAction(self);
}

void PlayCompanionWashingRefusal(CompanionActor* self) {
    PlayStoredAction(self);
}

s32 AdvanceCompanionInteractionOnSignal(CompanionActor* self, Signal* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    AdvanceCompanionState(self);
    return 0;
}

s32 AdvanceCompanionCareOnSignal(CompanionActor* self, Signal* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    AdvanceCompanionState(self);
    return 1;
}
}
