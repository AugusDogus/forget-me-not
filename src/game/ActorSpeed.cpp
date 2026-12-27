#include "game/ActorSpeed.h"
#ifdef AWL_HOST
#include "game/MotionActor.h"
#include "game/PetController.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#endif
#include "game/FrameEvents.h"
#include "game/Field.h"

extern "C" {
f32 GetCharacterModelScale(s32 id);
void PlayDogActionMotionAtSpeed(void* model, s32 clip, f32 rate, s32 flag);
void PlayCatActionMotionAtSpeed(void* model, s32 clip, s32 variant, f32 rate);
void SetDogModelTextureFrame(void* model, s32 id, s32 mode);
void SetCatModelTextureFrame(void* model, s32 mode);
}

void ActorSpeed::Select(s32 id) {
    value = &actorSpeeds[id];
}

void ActorSpeed::SelectGroup(s32 id) {
    value = &groupSpeeds[id];
}

void ActorSpeed::SelectSmallGroup(s32 id) {
    value = &smallGroupSpeeds[id];
}

void VariantMotion::Restore() {
    SetMode(animationMode);
    Play(animation, variation, rate, true);
}

void VariantMotion::Play(s32 clip, s32 variation, f32 rate, bool force) {
    if (force || animation != clip) {
        animation = clip;
        this->rate = rate;
        this->variation = variation;
        PlayCatActionMotionAtSpeed(model, clip, variation, rate / (1.5f * GetCharacterModelScale(id)));
    }
}

void VariantMotion::SetMode(s32 next) {
    animationMode = next;
    SetCatModelTextureFrame(model, animationMode);
}

void SimpleMotion::Restore() {
    SetMode(mode);
    Play(animation, speed, true);
}

void SimpleMotion::Play(s32 clip, f32 rate, bool force) {
    if (force || animation != clip) {
        animation = clip;
        speed = rate;
        PlayDogActionMotionAtSpeed(model, clip, rate / (1.5f * GetCharacterModelScale(id)), 0);
    }
}

void SimpleMotion::SetMode(s32 next) {
    mode = next;
    SetDogModelTextureFrame(model, id, mode);
}

inline void VariantMotion::Enter(s32 mode, s32 clip, s32 variation) {
    status.active = true;
    SetMode(mode);
    Play(clip, variation, ActorSpeed(id).Get());
}

inline void SimpleMotion::Enter(s32 mode, s32 clip) {
    pose.arrived = true;
    SetMode(mode);
    Play(clip, ActorSpeed(id).Get());
}

// Separate entry callbacks are registered for states that share a clip.
#define STARTVARIANT(name, mode, clip, variant) \
    void name(VariantMotion* actor) { actor->Enter(mode, clip, variant); }

STARTVARIANT(StartVariant0, 0, 0, 0)
STARTVARIANT(StartVariant2, 0, 2, 0)
STARTVARIANT(StartVariant4, 4, 4, 0)
STARTVARIANT(StartVariant5, 4, 5, 0)
STARTVARIANT(StartVariant6, 4, 6, 0)
STARTVARIANT(StartVariant7, 0, 7, 0)
STARTVARIANT(StartVariant8, 0, 8, 0)
STARTVARIANT(StartVariant9, 9, 9, 0)
STARTVARIANT(StartVariant14, 9, 14, 0)
STARTVARIANT(StartVariant2Alt, 0, 2, 0)
STARTVARIANT(StartVariant11_1, 0, 11, 1)
STARTVARIANT(StartVariant11_2, 0, 11, 2)
STARTVARIANT(StartVariant5Alt, 1, 5, 0)

#undef STARTVARIANT

#define STARTMOTION(name, mode, clip) \
    void name(SimpleMotion* actor) { actor->Enter(mode, clip); }

STARTMOTION(StartMotion0, 0, 0)
STARTMOTION(StartMotion2, 0, 2)
STARTMOTION(StartMotion4, 0, 4)
STARTMOTION(StartMotion5, 0, 5)
STARTMOTION(StartMotion6, 4, 6)
STARTMOTION(StartMotion9, 0, 9)
STARTMOTION(StartMotion10, 0, 10)
STARTMOTION(StartMotion14, 0, 14)
STARTMOTION(StartMotion16, 0, 16)
STARTMOTION(StartMotion17, 0, 17)
STARTMOTION(StartMotion19, 0, 19)
STARTMOTION(StartMotion20, 0, 20)
STARTMOTION(StartMotion2Alt, 0, 2)
STARTMOTION(StartMotion18, 0, 18)
STARTMOTION(StartMotion19Alt, 0, 19)

#undef STARTMOTION

f32 actorSpeeds[49] = {
    1.5f, 1.5f, 1.0200001f, 1.5f, 1.5f, 1.23f, 1.1999999f,
    1.14f, 1.5f, 1.5749999f, 0.9f, 1.9499999f, 1.5f, 1.23f,
    2.3999999f, 1.5f, 1.5f, 0.75f, 0.9f, 1.26f, 1.05f,
    1.26f, 1.6800001f, 1.5f, 1.5f, 1.05f, 1.5f, 1.62f,
    1.5f, 1.0799999f, 1.5f, 1.5f, 1.3199999f, 1.3199999f, 1.3199999f,
    1.0799999f, 1.35f, 37.035f, 37.035f, 1.05f, 1.1999999f, 0.9f,
    0.96000004f, 1.0200001f, 0.9f, 1.8f, 1.1999999f, 0.59999996f, 0.29999998f,
};

f32 groupSpeeds[28] = {
    1.9499999f, 1.9499999f, 1.9499999f, 1.9499999f, 1.9499999f, 1.9499999f, 1.9499999f,
    1.9499999f, 1.9499999f, 1.9499999f, 1.9499999f, 1.9499999f, 1.9499999f, 1.9499999f,
    1.9499999f, 1.9499999f, 1.9499999f, 1.9499999f, 1.9499999f, 1.9499999f, 1.9499999f,
    1.9499999f, 1.9499999f, 1.9499999f, 1.9499999f, 1.9499999f, 1.9499999f, 1.9499999f,
};

f32 smallGroupSpeeds[5] = {
    1.9499999f, 1.9499999f, 1.9499999f, 1.9499999f, 1.9499999f,
};

#ifndef AWL_HOST
extern void* gRuntimeState;
extern void* gSaveGame;
#endif
extern "C" {
void PlayPetMotionSound(VariantMotion*);
void ShowPetReaction(VariantMotion*, s32, f32);
void BeginCatWander(VariantMotion*, s32, s32, f32);
void PlayDogMotionSound(SimpleMotion*);
void ShowDogAffinityReaction(SimpleMotion*, s32, f32);
void BeginDogWander(SimpleMotion*, s32, s32, f32);
}

void StartVariant1(VariantMotion* actor) {
    u32 hour = gClock->Hour();
    BeginCatWander(actor, 1, 5, 1.0f);
    if (hour >= 19 || hour <= 6) {
        actor->SetMode(8);
    } else {
        actor->SetMode(0);
    }
    actor->Play(1, actor->id - 41, ActorSpeed(actor->id).Get());
}

void StartVariant12(VariantMotion* actor) {
    actor->status.active = true;
    actor->SetMode(0);
    actor->Play(12, 0, 3.0f * ActorSpeed(actor->id).Get());
    PlayPetMotionSound(actor);
}

void StartVariant13(VariantMotion* actor) {
    actor->status.active = true;
    actor->SetMode(0);
    actor->Play(13, 0, 3.0f * ActorSpeed(actor->id).Get());
    PlayPetMotionSound(actor);
}

void StartVariant3(VariantMotion* actor) {
    BeginCatWander(actor, 5, 10, 2.0f);
    actor->SetMode(1);
    actor->Play(3, 0, ActorSpeed(actor->id).Get());
}

void StartVariant11(VariantMotion* actor) {
    actor->Enter(0, 11, 0);
#ifdef AWL_HOST
    gRuntimeState->field3F5 = true;
#else
    Field<bool>(gRuntimeState, 0x3F5) = true;
#endif
    actor->frames = 0;
}

void StartVariant10(VariantMotion* actor) {
    actor->Enter(4, 10, 1);
#ifdef AWL_HOST
    actor->status.room = gSaveGame->rooms[0];
    actor->object.enabled = false;
#else
    actor->status.room = Field<s32>(gSaveGame, 0x2A290);
    actor->fieldD8 = false;
#endif
}

void StartVariant17(VariantMotion* actor) {
    actor->status.active = true;
    actor->SetMode(3);
    actor->Play(17, 1, 4.0f * ActorSpeed(actor->id).Get());
#ifdef AWL_HOST
    actor->object.enabled = false;
#else
    actor->fieldD8 = false;
#endif
    ShowPetReaction(actor, 3, 1.0f);
}

void ResumeVariant10(VariantMotion* actor) {
    actor->status.active = true;
    actor->Play(10, 1, ActorSpeed(actor->id).Get());
    actor->frames = 0;
}

s32 TickVariant2(VariantMotion* actor) {
    if (++actor->frames == 8) {
        actor->Play(2, 0, ActorSpeed(actor->id).Get());
    }
    return 0;
}

void ResumeVariant13(VariantMotion* actor) {
    actor->status.active = true;
    actor->Play(13, 0, 3.0f * ActorSpeed(actor->id).Get());
    PlayPetMotionSound(actor);
}

void StartMotion3(SimpleMotion* actor) {
    actor->pose.arrived = true;
    actor->SetMode(0);
    actor->Play(3, 0.5f * ActorSpeed(actor->id).Get());
#ifdef AWL_HOST
    gRuntimeState->field3F5 = true;
#else
    Field<bool>(gRuntimeState, 0x3F5) = true;
#endif
}

void StartMotion1(SimpleMotion* actor) {
    BeginDogWander(actor, 2, 5, 1.0f);
    actor->SetMode(0);
    actor->Play(1, ActorSpeed(actor->id).Get());
}

void StartMotion7(SimpleMotion* actor) {
    BeginDogWander(actor, 3, 6, 2.5f);
    actor->SetMode(0);
    actor->Play(7, 2.5f * ActorSpeed(actor->id).Get());
}

void StartMotion8(SimpleMotion* actor) {
    BeginDogWander(actor, 5, 10, 3.5f);
    actor->SetMode(0);
    actor->Play(8, 3.5f * ActorSpeed(actor->id).Get());
}

void StartMotion11(SimpleMotion* actor) {
    actor->Enter(0, 11);
#ifdef AWL_HOST
    actor->pose.room = gSaveGame->rooms[0];
    actor->collider.enabled = false;
#else
    actor->pose.room = Field<s32>(gSaveGame, 0x2A290);
    actor->fieldD8 = false;
#endif
}

void StartMotion12(SimpleMotion* actor) {
    actor->Enter(3, 12);
#ifdef AWL_HOST
    actor->collider.enabled = false;
#else
    actor->fieldD8 = false;
#endif
    ShowDogAffinityReaction(actor, 3, 1.0f);
}

void ResumeMotion11(SimpleMotion* actor) {
    actor->pose.arrived = true;
    actor->Play(11, ActorSpeed(actor->id).Get());
    actor->timer = 0;
}

s32 TickMotion2(SimpleMotion* actor) {
    if (++actor->timer == 8) {
        actor->Play(2, ActorSpeed(actor->id).Get());
    }
    return 0;
}

void ResumeMotion17(SimpleMotion* actor) {
    actor->pose.arrived = true;
    actor->Play(17, ActorSpeed(actor->id).Get());
    PlayDogMotionSound(actor);
}
