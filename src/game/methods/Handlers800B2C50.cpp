#include "game/BirdRecord.h"

extern "C" {
u8 IsGameTimeAfter(const GameTime*, const GameTime*);
void PlaySheepActionMotion(AnimalDisplay*, s32, s32, bool);
void SetLivestockModelTextureFrame(AnimalDisplay*, s32, s32);
void ResetLivestockGuideCounters(LivestockGuide*);
void SetCompanionState(CompanionController*, s32);
void ApplyCompanionMotionCommand(CompanionController*, s32);
void AdvanceCompanionState(CompanionController*);
void ResetSheepGoatInteractions(CompanionData*);
void ApplyCompanionHandFeeding(CompanionData*, s32);
void ApplyCompanionAutoFeeding(CompanionData*, s32);
void RandomizeSheepGoatChaseDrive(CompanionData*);
s32 ChooseCompanionRestMotion(CompanionData*);
u8 IsCurrentMotionFinished(void*);
extern GameTime* gClockAlias;

static inline void PlayCompanionMotion(CompanionController* self, s32 motion) {
    CompanionData* data = self->animal;
    s32 kind = data->kind;
    PlaySheepActionMotion(self->display, kind, motion, data->Sick());
}

static inline void BeginCompanionMotion(CompanionController* self, s32 frame, s32 motion) {
    SetLivestockModelTextureFrame(self->display, self->animal->kind, frame);
    PlayCompanionMotion(self, motion);
}

static inline u8 CompanionMotionFinished(CompanionController* self) {
    return IsCurrentMotionFinished(AnimalPlayback(self->display));
}

void PauseCompanionMovementAnimation(CompanionController* self) {
    if (self->state == 0 || self->state == 9) {
        PlayCompanionMotion(self, 0);
    }
}

s32 IsGoatMilkAvailable(CompanionData* goat) {
    if (!goat->milked && goat->birthday.Days(NULL) <= 40) {
        return 1;
    }
    return 0;
}

void PlayCompanionWalkInterruption(CompanionController* self, s32 motion) {
    PlayCompanionMotion(self, motion);
}

void ResumeCompanionWalkWhenReady(CompanionController* self) {
    if (CompanionMotionFinished(self)) {
        SetCompanionState(self, 0);
    }
}

void BeginCompanionStanding(CompanionController* self) {
    BeginCompanionMotion(self, 0, 0);
}

void BeginCompanionPostRest(CompanionController* self) {
    BeginCompanionMotion(self, 0, 1);
}

void BeginCompanionTimedRest(CompanionController* self) {
    BeginCompanionMotion(self, 4, 8);
}

void CheckCompanionRestDeadline(CompanionController* self) {
    if (!IsGameTimeAfter(&self->animal->restDeadline, gClockAlias)) {
        ResetSheepGoatInteractions(self->animal);
        RandomizeSheepGoatChaseDrive(self->animal);
        if (self->animal->Sick()) {
            ApplyCompanionMotionCommand(self, ChooseCompanionRestMotion(self->animal));
            return;
        }
        SetCompanionState(self, 4);
    }
}

void BeginCompanionIdleRest(CompanionController* self) {
    BeginCompanionMotion(self, 4, 8);
}

void BeginCompanionAutoFeeding(CompanionController* self) {
    BeginCompanionMotion(self, 0, 5);
    ApplyCompanionAutoFeeding(self->animal, self->item);
    self->timer = 0;
}

void AdvanceCompanionFeedFallback(CompanionController* self) {
    if (CompanionMotionFinished(self)) {
        AdvanceCompanionState(self);
    }
}

void FinishCompanionFeedFallback(CompanionController* self) {
    if (CompanionMotionFinished(self)) {
        SetLivestockModelTextureFrame(self->display, self->animal->kind, 0);
        SetCompanionState(self, 5);
    }
}

void FinishCompanionArrivalAction(CompanionController* self) {
    if (CompanionMotionFinished(self)) {
        SetCompanionState(self, 5);
    }
}

static inline void FinishCompanionReaction(CompanionController* self) {
    if (CompanionMotionFinished(self)) {
        SetCompanionState(self, self->previous);
    }
}

void FinishCompanionMedicineReaction(CompanionController* self) {
    FinishCompanionReaction(self);
}

void FinishCompanionTalkReaction(CompanionController* self) {
    FinishCompanionReaction(self);
}

void FinishCompanionPetting(CompanionController* self) {
    FinishCompanionReaction(self);
}

void FinishCompanionWashing(CompanionController* self) {
    FinishCompanionReaction(self);
}

void FinishCompanionBrushing(CompanionController* self) {
    FinishCompanionReaction(self);
}

void StartGoatMilking(CompanionController* self) {
    PlayCompanionMotion(self, 0);
}

void StartCompanionHandFeeding(CompanionController* self) {
    BeginCompanionMotion(self, 0, 5);
    ApplyCompanionHandFeeding(self->animal, self->item);
}

void FinishCompanionAnnoyanceReaction(CompanionController* self) {
    FinishCompanionReaction(self);
}

void FinishCompanionWashingRefusal(CompanionController* self) {
    FinishCompanionReaction(self);
}

void StartCompanionGuideDelay(CompanionController* self) {
    BeginCompanionMotion(self, 0, 11);
    self->timer = 0;
}

void StartCompanionGuideTurn(CompanionController* self) {
    PlayCompanionMotion(self, 26);
    ResetLivestockGuideCounters(&self->guide);
}
}
