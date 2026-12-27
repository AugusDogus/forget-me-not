#include "game/LivestockRecord.h"

#ifdef AWL_HOST
#include "game/FieldEvent.h"
typedef FieldEvent LivestockEvent;
#else
struct LivestockEvent {
    s32 sender, type;
    s32 parameter;
};
#endif

extern "C" {
u8 IsBarnActorId(s32);
u8 IsCalfKind(s32);
u8 IsYoungCattleKind(s32);
u8 IsCoopActorId(s32);
s32 IsFemaleAnimalKind(s32);
void PlayCowActionMotion(AnimalDisplay*, s32, s32, bool);
void SetLivestockModelTextureFrame(AnimalDisplay*, s32, s32);
void ResetLivestockGuideCounters(LivestockGuide*);
void SetLargeAnimalState(CowController*, s32);
void ApplyLivestockAnnoyanceReaction(Livestock*, LivestockAction*, s32);
u8 IsCowMilkingWindowOpen(Livestock*);
u8 IsCowNearCalving(Livestock*);
void SetCowResponseFromTable(Livestock*, LivestockAction*, s32);
u8 IsCowLactationTimerUnset(Livestock*);
void ClearAnimalSlotById(AnimalData*, AnimalSlot*, u32, s32);
u8 IsCurrentMotionFinished(const void*);

void FinishCowCareResponse(CowController* self) {
    if (IsCurrentMotionFinished(AnimalPlayback(self->display))) {
        SetLargeAnimalState(self, self->previous);
    }
}

void BeginCowGuideTurnDelay(CowController* self, s32) {
    SetLivestockModelTextureFrame(self->display, self->animal->kind, 0);
    s32 kind = self->animal->kind;
    PlayCowActionMotion(self->display, kind, 0x1A, self->animal->Sick());
    self->timer = 0;
}

void BeginGuidedCowTurn(CowController* self, s32) {
    s32 kind = self->animal->kind;
    PlayCowActionMotion(self->display, kind, 0x1B, self->animal->Sick());
    ResetLivestockGuideCounters(&self->guide);
}

s32 HandleCowMilkingRequest(CowController* self, const LivestockEvent* event) {
#ifdef AWL_HOST
    if (!event->data) {
#else
    if (!event->parameter) {
#endif
        SetLargeAnimalState(self, 30);
    } else if (self->animal->Sick()) {
        ApplyLivestockAnnoyanceReaction(self->animal, &self->action, 2);
        SetLargeAnimalState(self, 42);
    } else if (IsCalfKind(self->animal->kind) || IsYoungCattleKind(self->animal->kind)) {
        SetCowResponseFromTable(self->animal, &self->action, 8);
        SetLargeAnimalState(self, 42);
    } else if (!IsFemaleAnimalKind(self->animal->kind)) {
        SetCowResponseFromTable(self->animal, &self->action, 7);
        SetLargeAnimalState(self, 42);
    } else if (IsCowLactationTimerUnset(self->animal)) {
        SetCowResponseFromTable(self->animal, &self->action, 8);
        SetLargeAnimalState(self, 42);
    } else if (IsCowNearCalving(self->animal)) {
        SetLargeAnimalState(self, 33);
    } else if (!IsCowMilkingWindowOpen(self->animal)) {
        SetCowResponseFromTable(self->animal, &self->action, 9);
        SetLargeAnimalState(self, 42);
    } else {
        ApplyLivestockAnnoyanceReaction(self->animal, &self->action, 2);
        SetLargeAnimalState(self, 42);
    }
    return 0;
}

void RemoveAnimalRecord(AnimalData* self, s32 actorId) {
    if (IsBarnActorId(actorId)) {
        ClearAnimalSlotById(self, self->livestock, 8, actorId);
        return;
    }
    if (IsCoopActorId(actorId)) {
        ClearAnimalSlotById(self, self->birds, 8, actorId);
    }
}
}
