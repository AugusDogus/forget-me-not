#include "game/FieldActor.h"
#include "game/Horse.h"
#include "game/MapObject.h"
#include "game/Motion.h"
#include "game/RoomActors.h"

#ifdef AWL_HOST
#include "game/RideAnimal.h"
typedef RideAnimal Mount;
typedef LivestockGuide Transition;
#else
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
    Horse* data;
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
    ItemMotion motion;
    u8 field264[0xC];
    Transition guide;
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
#endif

extern "C" {
#ifndef AWL_HOST
const MotionStep* SelectPlayerActionMotion(AnimationLookup*, s32, s32, s32, s32, s32, u8);
#endif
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
#ifndef AWL_HOST
extern AnimationLookup lbl_80349130;
extern AnimationLookup lbl_80349134;
extern AnimationLookup lbl_80349140;
extern AnimationLookup lbl_80349148;
#endif
extern RoomActors* roomActorsAlias;
#ifndef AWL_HOST
extern RuntimeState* gRuntimeState;
#endif

void FinishHorseAnnoyanceReaction(Mount* self) {
#ifdef AWL_HOST
    if (IsCurrentMotionFinished(&self->model->playback)) {
#else
    if (IsCurrentMotionFinished(self->model->motion)) {
#endif
        SetHorseState(self, self->previousState);
    }
}

void StartHorseGuideTurnDelay(Mount* self) {
    SetLivestockModelTextureFrame(self->model, self->data->kind, 0);
    PlayHorseActionMotion(self->model, 13, self->data->Sick());
    self->timer = 0;
}

void StartHorseGuideTurn(Mount* self) {
    PlayHorseActionMotion(self->model, 14, self->data->Sick());
    ResetLivestockGuideCounters(&self->guide);
}

void StartHorseDoorCrossing(Mount* self) {
    Vec target;
    ScaleVectorComponents(&self->destination, &target, 2.0f);
    const Vec* position = &self->position;
    PSVECAdd(position, &target, &target);
    SetAnimalPointTarget(&self->data->movement, &target, self->room, position);
}

#ifndef AWL_HOST
static inline void PlayRider(AnimationLookup clip, s32 animation) {
    RuntimeState* rider = gRuntimeState;
    const MotionStep* steps = SelectPlayerActionMotion(&clip, animation, 53, 0, 0, 4, 0);
    ChangeMotionSequence(rider->riderMotion, steps);
}
#endif

void StartHorseReverse(Mount* self) {
    PlayHorseActionMotion(self->model, 24, self->data->Sick());
#ifdef AWL_HOST
    self->SetRiderMotion(80);
#else
    PlayRider(lbl_80349130, 80);
#endif
}

void StartMountedHorseTurn(Mount* self) {
    PlayHorseActionMotion(self->model, 14, self->data->Sick());
#ifdef AWL_HOST
    self->SetRiderMotion(81);
#else
    PlayRider(lbl_80349134, 81);
#endif
#ifdef AWL_HOST
    SetMotionSequenceSpeed(gRuntimeState->field3E8, self->speed / 1.5f);
#else
    SetMotionSequenceSpeed(gRuntimeState->riderMotion, self->speed / 1.5f);
#endif
}

void CheckMountedLanding(Mount* self) {
    if (self->motion.stopped) {
        PlayRumblePattern(4);
        self->object.Detach();
        SetHorseState(self, 13);
    }
}

void StartHorseBraking(Mount* self) {
    PlayHorseActionMotion(self->model, 23, self->data->Sick());
#ifdef AWL_HOST
    self->SetRiderMotion(83);
#else
    PlayRider(lbl_80349140, 83);
#endif
    SetChildInterestFlags(roomActorsAlias, 10);
}

void FinishMountedHorseReaction(Mount* self) {
#ifdef AWL_HOST
    if (IsCurrentMotionFinished(&self->model->playback)) {
#else
    if (IsCurrentMotionFinished(self->model->motion)) {
#endif
        SetHorseState(self, 13);
    }
}

void HoldHorseForBlockedDismount(Mount* self) {
    PlayHorseActionMotion(self->model, 0, self->data->Sick());
#ifdef AWL_HOST
    self->SetRiderMotion(78);
#else
    PlayRider(lbl_80349148, 78);
#endif
}

void FinishMountedHorsePetting(Mount* self) {
#ifdef AWL_HOST
    if (IsCurrentMotionFinished(&self->model->playback)) {
#else
    if (IsCurrentMotionFinished(self->model->motion)) {
#endif
        SetHorseState(self, 13);
    }
}

void PrepareHorseForBrushing(Mount* self) {
    PlayHorseActionMotion(self->model, 0, self->data->Sick());
}

void FinishHorseBrushing(Mount* self) {
#ifdef AWL_HOST
    if (IsCurrentMotionFinished(&self->model->playback)) {
#else
    if (IsCurrentMotionFinished(self->model->motion)) {
#endif
        SetHorseState(self, 3);
    }
}

void PrepareHorseForHandFeeding(Mount* self) {
    PlayHorseActionMotion(self->model, 0, self->data->Sick());
}

void BeginHorseHandFeeding(Mount* self) {
    PlayHorseActionMotion(self->model, 5, self->data->Sick());
    ApplyHorseHandFeeding(self->data, self->item);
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
