#include "game/BirdRecord.h"
#include "game/FrameEvents.h"
#include "game/Horse.h"
#include "game/MapWorld.h"
#include "game/State.h"
#ifdef AWL_HOST
#include "game/FieldEvent.h"
#endif

extern "C" {
s32 SetActorLocation(void*, s32, Vec*);
void MoveMapObject(MapObjectBase*, Vec*, const Vec*, const Vec*);
}

template <class Data>
inline s32 AnimalController<Data>::CheckPosition(s32 targetRoom, Vec* point) {
    Vec* current = &position;
    s32 previousRoom = room;
    SetActorLocation(LocationLink(), targetRoom, current);
    MoveMapObject(&collision, point, point, point);
    SetActorLocation(LocationLink(), previousRoom, current);
    return 1;
}

extern "C" {
void AddGameTimeMinutes(GameTime*, u32);
void UnsetGameTime(GameTime*);
bool IsPointInFieldObstacles(MapWorld*, s32, const Vec*);
void DrawActorDisplay(AnimalDisplay*);
void SetCompanionState(CompanionController*, s32);
void ApplyCompanionMotionCommand(CompanionController*, s32);
void AdvanceCompanionState(CompanionController*);
void PlayCompanionAction(CompanionController*, const AnimalAction*);
void ApplyCompanionBrushing(CompanionData*, AnimalAction*);
void ApplyCompanionTalkInteraction(CompanionData*, AnimalAction*, u8, u8);
void ApplyCompanionPetInteraction(CompanionData*, AnimalAction*, u8, u8);
void ResolveCompanionShownItemReaction(CompanionData*, AnimalAction*, s32);
void ApplyCompanionAnnoyancePenalty(CompanionData*);
s32 ChooseCompanionIdleMotion(CompanionData*);
void CopyCompanionActionPreset(CompanionData*, AnimalAction*, s32);
void RecoverBirdHealthByStressLevel(BirdData*);
u32 NextRandomWord();
extern s32 lbl_80347134;
extern s32 lbl_80347138;
extern s32 lbl_8034713C;
extern s32 lbl_803471C8;
extern s32 lbl_803471CC;
extern s32 lbl_8034722C;
extern s32 lbl_80347230;
extern s32 lbl_80347308;
extern MapWorld* gMapWorldAlias;
extern GameClock* gClockAlias;
extern s32 lbl_8034A9F4;
extern s32 lbl_8034A9F8;

s32 ChooseNextHorseDialogue(Horse* horse, s32* phase) {
    s32 message = -1;
    u32 roll = NextRandomWord();
    switch (*phase) {
    case 0:
        *phase = 1;
        if (!horse->illness.Empty()) {
            if (horse->treated) {
                message = 0x43;
            } else if (horse->stat140.Empty()) {
                message = 0x44;
            } else {
                message = 0x45;
            }
            break;
        }
        // Fall through.
    case 1:
        *phase = 2;
        if (horse->stress.value >= lbl_80347134) {
            if (horse->illness.value != horse->illness.minimum) {
                message = roll % 3 + 0x81;
            } else {
                message = roll % 3 + 0x7E;
            }
            *phase = -1;
            break;
        }
        // Fall through.
    case 2:
        if (horse->health.value > lbl_80347138 && horse->affection.value >= lbl_8034713C) {
            message = roll % 5 + 0x84;
        } else {
            message = roll % 5 + 0x89;
        }
        *phase = -1;
        break;
    default:
        *phase = -1;
        break;
    }
    return message;
}

s32 DrawCompanionActor(CompanionController* self) {
    DrawActorDisplay(self->display);
    return 0;
}

s32 CheckCompanionPosition(CompanionController* self, s32 room, Vec* point) {
    return self->CheckPosition(room, point);
}

void ResetSheepGoatInteractions(CompanionData* self) {
    UnsetGameTime(&self->restDeadline);
    self->talked = 0;
    self->petted = 0;
    self->statD0.Reset();
    self->statB4.Reset();
}

void ApplySheepGoatIllnessTransition(CompanionData* self) {
    if (self->becomingIll && self->illnessCountdown.Empty() && self->illness.Empty()) {
        self->illness.Set(lbl_803471C8);
    }
    if (!self->becomingIll && self->illnessCountdown.Empty() && !self->illness.Empty()) {
        self->health.Set(lbl_803471CC);
        self->stress.Reset();
        self->illness.Reset();
        self->treatments.Reset();
    }
}

s32 GetSheepGoatLongTalkDelayLimit(const CompanionData* self, u8 first, u8 second) {
    s32 adjustment;
    if (!self->illness.Empty()) {
        adjustment = 25;
    } else if (first) {
        adjustment = -60;
    } else if (second) {
        adjustment = -40;
    } else {
        adjustment = 0;
    }
    return 360 - lbl_8034722C * self->affection.value / 100 - adjustment;
}

s32 GetSheepGoatShortTalkDelayLimit(const CompanionData* self, u8 first, u8 second) {
    s32 adjustment;
    if (!self->illness.Empty()) {
        adjustment = 25;
    } else if (first) {
        adjustment = -50;
    } else if (second) {
        adjustment = -30;
    } else {
        adjustment = 0;
    }
    return 180 - lbl_80347230 * self->affection.value / 100 - adjustment;
}

s32 IsSheepGoatCoatDirty(const CompanionData* self) {
    return self->cleanliness.value < lbl_80347308;
}

void ResetSheepAfterShearing(CompanionData* self) {
    self->woolReady = 0;
    self->woolScore.Set(lbl_8034A9F4);
    self->woolGrade.Set(lbl_8034A9F8);
    CopyCurrentGameTime(&self->lastShearing);
}

void UpdateCompanionIdleRest(CompanionController* self) {
    ApplyCompanionMotionCommand(self, ChooseCompanionIdleMotion(self->animal));
}

void PlayCompanionFeedFallbackReaction(CompanionController* self) {
    AnimalAction action;
    CopyCompanionActionPreset(self->animal, &action, 9);
    PlayCompanionAction(self, &action);
}

void BeginCompanionTalkReaction(CompanionController* self) {
    AnimalAction action;
    ApplyCompanionTalkInteraction(self->animal, &action, 0, 0);
    PlayCompanionAction(self, &action);
}

void RestoreCompanionAfterDialogue(CompanionController* self) {
    SetCompanionState(self, self->previous);
}

void BeginCompanionPetting(CompanionController* self) {
    AnimalAction action;
    ApplyCompanionPetInteraction(self->animal, &action, 0, 0);
    PlayCompanionAction(self, &action);
}

void BeginCompanionBrushing(CompanionController* self) {
    AnimalAction action;
    ApplyCompanionBrushing(self->animal, &action);
    PlayCompanionAction(self, &action);
}

void StartCompanionShownItemReaction(CompanionController* self) {
    AnimalAction action;
    ResolveCompanionShownItemReaction(self->animal, &action, self->item);
    PlayCompanionAction(self, &action);
}

void StartCompanionAnnoyance(CompanionController* self) {
    ApplyCompanionAnnoyancePenalty(self->animal);
}

void PlayCompanionAnnoyanceReaction(CompanionController* self) {
    AnimalAction action;
    CopyCompanionActionPreset(self->animal, &action, 1);
    PlayCompanionAction(self, &action);
}

void FinishCompanionGuideDelay(CompanionController* self) {
    if (self->timer >= 30) {
        AdvanceCompanionState(self);
    }
}

void FinishCompanionExitApproach(CompanionController* self) {
    if (self->animal->movement.arrived) {
        AdvanceCompanionState(self);
    }
}

#ifdef AWL_HOST
s32 ResumeCompanionOnSignal(CompanionController* self, const FieldEvent* event) {
#else
s32 ResumeCompanionOnSignal(CompanionController* self, const StateEvent* event) {
#endif
    if (event->kind != 28) {
        return 3;
    }
    SetCompanionState(self, self->previous);
    return 1;
}

s32 DrawBirdActor(BirdController* self) {
    DrawActorDisplay(self->display);
    return 0;
}

bool IsBirdInFieldObstacles(BirdController*, s32 room, const Vec* point) {
    return IsPointInFieldObstacles(gMapWorldAlias, room, point);
}

s32 CheckBirdPosition(BirdController* self, s32 room, Vec* point) {
    return self->CheckPosition(room, point);
}

void UpdateBirdAtNoon(BirdData* self) {
    if (self->illness.Empty()) {
        RecoverBirdHealthByStressLevel(self);
    }
    self->handFed = 0;
}

void BeginBirdRest(BirdData* self) {
    UnsetGameTime(&self->shortDeadline);
    ResetAnimalMovement(&self->movement);
    self->resting = 1;
}

u8 CanHenLayEgg(const BirdData* self) {
    if (self->variant != 1) {
        return 0;
    }
    if (!self->feed.Empty() && self->health.value - self->stress.value >= 3000) {
        return 1;
    }
    return 0;
}

s32 GetBirdInteractionDelayLimit(const BirdData* self) {
    return (self->affection.value - self->stress.value) / 1000 + 360;
}

void StartBirdIncubationTimer(BirdData* self) {
    self->incubationTimer.ticks = gClockAlias->ticks;
    AddGameTimeMinutes(&self->incubationTimer, 7000);
}
}
