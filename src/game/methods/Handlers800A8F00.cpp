#include "game/FieldActor.h"
#include "game/Horse.h"
#include "game/MapObject.h"
#include "game/Motion.h"
#include "game/RoomActors.h"

namespace {
struct ItemMotion {
    Vec position;
    Vec velocity;
    Vec acceleration;
    f32 speed;
    bool stopped;
    s32 frame;
    s32 duration;
};

struct Transition {
    Vec position;
    Vec direction;
    s32 mode;
    s32 elapsed;
    s32 turns;
};

struct AnimalView;

struct AnimalModel {
    u8 field00[0x54];
    u8 motion[0x3C];
};

struct AnimalActor : PositionedActor, ListNode<AnimalActor> {
    u8 removed;
    u8 hidden;
    u8 disabled;
};

struct Mount : AnimalActor, TaskLinks {
    Horse* animal;
    s32 state;
    AnimalModel* model;
    u8 fieldDC[0x1C];
    LinkedMapObject linked;
    MapObject object;
    s32 item;
    AnimalView* view;
    f32 targetSpeed;
    f32 speed;
    f32 acceleration;
    Vec velocity;
    HorseAction action;
    s32 previousState;
    u8 field218[0x18];
    ItemMotion jump;
    u8 field264[0xC];
    Transition transition;
    Vec destination;
    s32 changePoint;
    u32 timer;
};

struct AnimationLookup {};
struct MotionSequence;

struct RuntimeState {
    u8 field00[0x3E8];
    MotionSequence* riderMotion;
};
} // namespace

extern "C" {
const MotionStep* SelectPlayerActionMotion(AnimationLookup*, s32, s32, s32, s32, s32, u8);
void SetChildInterestFlags(RoomActors*, u32);
void PlayHorseActionMotion(AnimalModel*, s32, bool);
void SetLivestockModelTextureFrame(AnimalModel*, s32, s32);
void ResetLivestockGuideCounters(Transition*);
void SetHorseState(Mount*, s32);
s32 PlayRumblePattern(s32);
void ChangeMotionSequence(MotionSequence*, const MotionStep*);
void SetMotionSequenceSpeed(MotionSequence*, f32);
u8 IsCurrentMotionFinished(const void*);
void ScaleVectorComponents(const Vec*, Vec*, f32);
extern s32 lbl_80347054;
extern s32 lbl_80347058;
extern AnimationLookup lbl_80349130;
extern AnimationLookup lbl_80349134;
extern AnimationLookup lbl_80349140;
extern AnimationLookup lbl_80349148;
extern RoomActors* roomActorsAlias;
extern RuntimeState* gRuntimeState;

void FinishHorseAnnoyanceReaction(Mount* self) {
    if (IsCurrentMotionFinished(self->model->motion)) {
        SetHorseState(self, self->previousState);
    }
}

void StartHorseGuideTurnDelay(Mount* self) {
    SetLivestockModelTextureFrame(self->model, self->animal->kind, 0);
    PlayHorseActionMotion(self->model, 13, self->animal->Sick());
    self->timer = 0;
}

void StartHorseGuideTurn(Mount* self) {
    PlayHorseActionMotion(self->model, 14, self->animal->Sick());
    ResetLivestockGuideCounters(&self->transition);
}

void StartHorseDoorCrossing(Mount* self) {
    Vec target;
    ScaleVectorComponents(&self->destination, &target, 2.0f);
    const Vec* position = &self->position;
    PSVECAdd(position, &target, &target);
    SetAnimalPointTarget(&self->animal->movement, &target, self->room, position);
}

static inline void PlayRider(AnimationLookup clip, s32 animation) {
    RuntimeState* rider = gRuntimeState;
    const MotionStep* steps = SelectPlayerActionMotion(&clip, animation, 53, 0, 0, 4, 0);
    ChangeMotionSequence(rider->riderMotion, steps);
}

void StartHorseReverse(Mount* self) {
    PlayHorseActionMotion(self->model, 24, self->animal->Sick());
    PlayRider(lbl_80349130, 80);
}

void StartMountedHorseTurn(Mount* self) {
    PlayHorseActionMotion(self->model, 14, self->animal->Sick());
    PlayRider(lbl_80349134, 81);
    SetMotionSequenceSpeed(gRuntimeState->riderMotion, self->speed / 1.5f);
}

void CheckMountedLanding(Mount* self) {
    if (self->jump.stopped) {
        PlayRumblePattern(4);
        self->object.Detach();
        SetHorseState(self, 13);
    }
}

void StartHorseBraking(Mount* self) {
    PlayHorseActionMotion(self->model, 23, self->animal->Sick());
    PlayRider(lbl_80349140, 83);
    SetChildInterestFlags(roomActorsAlias, 10);
}

void FinishMountedHorseReaction(Mount* self) {
    if (IsCurrentMotionFinished(self->model->motion)) {
        SetHorseState(self, 13);
    }
}

void HoldHorseForBlockedDismount(Mount* self) {
    PlayHorseActionMotion(self->model, 0, self->animal->Sick());
    PlayRider(lbl_80349148, 78);
}

void FinishMountedHorsePetting(Mount* self) {
    if (IsCurrentMotionFinished(self->model->motion)) {
        SetHorseState(self, 13);
    }
}

void PrepareHorseForBrushing(Mount* self) {
    PlayHorseActionMotion(self->model, 0, self->animal->Sick());
}

void FinishHorseBrushing(Mount* self) {
    if (IsCurrentMotionFinished(self->model->motion)) {
        SetHorseState(self, 3);
    }
}

void PrepareHorseForHandFeeding(Mount* self) {
    PlayHorseActionMotion(self->model, 0, self->animal->Sick());
}

void BeginHorseHandFeeding(Mount* self) {
    PlayHorseActionMotion(self->model, 5, self->animal->Sick());
    ApplyHorseHandFeeding(self->animal, self->item);
}

s32 GetHorseTalkLongDelay(const Horse* self, u8 largeDelay, u8 smallDelay) {
    s32 adjustment;
    if (self->Sick()) {
        adjustment = 25;
    } else if (largeDelay) {
        adjustment = -60;
    } else if (smallDelay) {
        adjustment = -40;
    } else {
        adjustment = 0;
    }
    return 360 - lbl_80347054 * self->affection.value / 100 - adjustment;
}

s32 GetHorseTalkShortDelay(const Horse* self, u8 largeDelay, u8 smallDelay) {
    s32 adjustment;
    if (self->Sick()) {
        adjustment = 25;
    } else if (largeDelay) {
        adjustment = -50;
    } else if (smallDelay) {
        adjustment = -30;
    } else {
        adjustment = 0;
    }
    return 180 - lbl_80347058 * self->affection.value / 100 - adjustment;
}
}
