#include "game/BirdRecord.h"
#include "game/LivestockRecord.h"

extern "C" {
u8 IsCalfKind(s32);
u8 IsYoungCattleKind(s32);
u8 IsGameTimeAfter(const GameTime*, const GameTime*);
u8 IsGameTimeAtOrBefore(const GameTime*, const GameTime*);
u8 IsGameTimeUnset(const GameTime*);
void PlayCowActionMotion(AnimalDisplay*, s32, s32, bool);
void SetLivestockModelTextureFrame(AnimalDisplay*, s32, s32);
void SetBirdModelTextureFrame(AnimalDisplay*, s32, s32);
void SetBirdState(BirdController*, s32);
void DispatchBirdCommand(BirdController*, s32);
s32 GetBirdStressMotionMode(const BirdData*);
void BeginBirdRest(BirdData*);
void FinishBirdRest(BirdData*);
s32 TrySelectCarriedBirdCommand(BirdData*);
void SetLargeAnimalState(CowController*, s32);
void AdvanceLargeAnimalState(CowController*);
void MarkLivestockFeedSearchFailed(Livestock*);
void ApplyLivestockMeal(Livestock*, s32);
void PlanCowMovement(Livestock*, Vec*, Vec*, s32, s32, s32);
u32 GetCowPregnancyDays(Livestock*);
u8 IsCurrentMotionFinished(void*);
extern GameTime* gClockAlias;

void ResumeBirdMovementAfterAction(BirdController* self) {
    if (IsCurrentMotionFinished(AnimalPlayback(self->display))) {
        SetBirdState(self, 0);
    }
}

void CheckBirdNightRestDeadline(BirdController* self) {
    if (!IsGameTimeAfter(&self->animal->longDeadline, gClockAlias)) {
        FinishBirdRest(self->animal);
        SetBirdState(self, 5);
    }
}

void FinishBirdArrivalMotion(BirdController* self) {
    if (IsCurrentMotionFinished(AnimalPlayback(self->display))) {
        SetBirdState(self, 6);
    }
}

void UpdateStationaryBirdTexture(BirdController* self) {
    s32 frame = self->animal->Sick() ? 2 : GetBirdStressMotionMode(self->animal);
    SetBirdModelTextureFrame(self->display, self->animal->variant, frame);
}

void UpdateCarriedBirdAction(BirdController* self) {
    if (IsGameTimeAtOrBefore(&self->animal->shortDeadline, gClockAlias)) {
        BeginBirdRest(self->animal);
        SetBirdState(self, 8);
        return;
    }
    DispatchBirdCommand(self, TrySelectCarriedBirdCommand(self->animal));
}

void CheckCarriedBirdNightRestDeadline(BirdController* self) {
    if (!IsGameTimeAfter(&self->animal->longDeadline, gClockAlias)) {
        FinishBirdRest(self->animal);
        SetBirdState(self, 7);
    }
}

void FinishCarriedBirdInteraction(BirdController* self) {
    if (IsCurrentMotionFinished(AnimalPlayback(self->display))) {
        SetBirdState(self, 7);
    }
}

void FinishRestingBirdInteraction(BirdController* self) {
    if (IsCurrentMotionFinished(AnimalPlayback(self->display))) {
        SetBirdState(self, self->previous);
    }
}

static inline void PlayCowMotion(CowController* self, s32 motion) {
    Livestock* cow = self->animal;
    s32 kind = cow->kind;
    PlayCowActionMotion(self->display, kind, motion, cow->Sick());
}

void SetPausedCowMotion(CowController* self) {
    s32 state = self->state;
    if (state == 4 || state == 11 || state == 12) {
        PlayCowMotion(self, 0);
    }
}

s32 TryPlanPriorityCowMovement(CowController* self) {
    if (self->animal->Sick()) {
        return 0;
    }
    ResetAnimalMovement(&self->animal->movement);
    PlanCowMovement(self->animal, &self->position, &self->direction, self->room, 1, self->ActorNumber());
    Livestock* cow = self->animal;
    s32 mode = cow->movement.mode;
    if (IsCalfKind(cow->kind) && mode == 7) {
        return 1;
    }
    if (static_cast<u32>(mode - 12) <= 2 || mode == 6) {
        return 1;
    }
    return 0;
}

s32 IsCowReadyToGrow(Livestock* self) {
    if (IsYoungCattleKind(self->kind) && self->birthday.Days(NULL) >= self->maturityAge) {
        return 1;
    }
    if (IsCalfKind(self->kind) && self->birthday.Days(NULL) >= self->growthAge) {
        return 1;
    }
    return 0;
}

s32 ShouldUseCowCalvingModel(Livestock* self) {
    if (!IsGameTimeUnset(&self->pregnancy) && GetCowPregnancyDays(self) >= 26) {
        return 1;
    }
    if (!IsGameTimeUnset(&self->calving) && self->calving.Days(NULL) <= 3) {
        return 1;
    }
    return 0;
}

s32 IsCowPregnant(Livestock* self) {
    if (self->naturalPregnancy || self->orderedPregnancy || !IsGameTimeUnset(&self->pregnancy)) {
        return 1;
    }
    return 0;
}

u8 HasCowRecentlyCalved(Livestock* self) {
    if (IsGameTimeUnset(&self->calving)) {
        return 0;
    }
    return self->calving.Days(NULL) < 8;
}

void PlayCowWalkInterruption(CowController* self, s32 motion) {
    PlayCowMotion(self, motion);
}

void ResumeCowWalkAfterMotion(CowController* self) {
    if (IsCurrentMotionFinished(AnimalPlayback(self->display))) {
        SetLargeAnimalState(self, 4);
    }
}

static inline void StartCowMotion(CowController* self, s32 frame, s32 motion) {
    SetLivestockModelTextureFrame(self->display, self->animal->kind, frame);
    PlayCowMotion(self, motion);
}

void EnterAlternateCowIdle(CowController* self) {
    StartCowMotion(self, 0, 2);
}

void EnterCowNightRest(CowController* self) {
    StartCowMotion(self, 4, 7);
}

void EnterCowRest(CowController* self) {
    StartCowMotion(self, 4, 7);
}

void EnterCowIdle(CowController* self) {
    StartCowMotion(self, 0, 0);
}

void BeginCowMeal(CowController* self) {
    StartCowMotion(self, 0, 4);
    ApplyLivestockMeal(self->animal, self->item);
    self->timer = 0;
}

void BeginCowFeedSearchFailure(CowController* self) {
    StartCowMotion(self, 0, 4);
    MarkLivestockFeedSearchFailed(self->animal);
}

void CheckCowFeedSearchMotion(CowController* self) {
    if (IsCurrentMotionFinished(AnimalPlayback(self->display))) {
        AdvanceLargeAnimalState(self);
    }
}
}
