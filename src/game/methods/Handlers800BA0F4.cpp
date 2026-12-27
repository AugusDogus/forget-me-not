#include "game/BirdActions.h"
#include "game/BirdRecord.h"

namespace {
enum CompanionState { Standing = 5 };
} // namespace

extern "C" {
void PlayBirdActionMotion(AnimalDisplay*, s32, s32, bool, u8);
u8 HasLivestockGuideTimedOut(const LivestockGuide*);
void SetCompanionState(CompanionController*, s32);
u8 RollBirdGradeReaction(const BirdData*);
void GetBirdAction(BirdData*, BirdActions::Action*, s32);
void ScaleVectorComponents(const Vec*, Vec*, f32);

void CheckCompanionGuideTimeout(CompanionController* self) {
    if (HasLivestockGuideTimedOut(&self->guide)) {
        SetCompanionState(self, Standing);
    }
}

void StartCompanionExitCrossing(CompanionController* self) {
    Vec target;
    ScaleVectorComponents(&self->exitDirection, &target, 2.0f);
    Vec* current = &self->position;
    PSVECAdd(current, &target, &target);
    SetAnimalPointTarget(&self->animal->movement, &target, self->room, current);
}

void ApplyBirdPauseMotion(BirdController* self) {
    enum BirdState { Moving = 0, LandingWalk = 27, AlternateLandingWalk = 32 };
    if (self->state == Moving || self->state == LandingWalk || self->state == AlternateLandingWalk) {
        BirdData* bird = self->animal;
        s32 variant = bird->variant;
        PlayBirdActionMotion(self->display, variant, 0, bird->Sick(), 0);
    }
}

void ChooseRestingBirdReaction(BirdData* bird, BirdActions::Action* action) {
    if (RollBirdGradeReaction(bird)) {
        GetBirdAction(bird, action, 0);
        return;
    }
    GetBirdAction(bird, action, 1);
}
}
