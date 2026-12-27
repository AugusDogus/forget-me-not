#include "game/ActorSpeed.h"
#ifdef AWL_HOST
#include "game/MotionActor.h"
#endif
#include "game/Field.h"
#include "game/states/SimpleMotionStates.h"
#include "game/states/VariantMotionStates.h"

#ifdef AWL_HOST
typedef MotionPose ActorPath;
#else
struct ActorPath;
#endif

extern "C" {
s32 AdvancePetMotionState(VariantMotionStates*);
void SetPetMotionState(VariantMotion*, s32, u32, u32);
bool AdvanceActorPath(ActorPath*, u8);
void SetActorPathCollider(ActorPath*, void*);
s32 EnterNextDogMotionState(SimpleMotionStates*);
void BeginTimedDogMotion(SimpleMotion*, s32, u32, u32);
void SelectNextDogMotion(SimpleMotion*);

s32 EnterCarriedCatState(VariantMotion* cat, StateEvent*) {
    SetPetMotionState(cat, 18, 10, 10);
    return 0;
}

s32 AdvanceCatOfferOrJump(VariantMotionStates* cat, StateEvent* event) {
    if (event->kind != 28) {
        return 3;
    }
    AdvancePetMotionState(cat);
    return 0;
}

s32 AdvanceCatPickupOrPutDown(VariantMotionStates* cat, StateEvent* event) {
    if (event->kind != 28) {
        return 3;
    }
    AdvancePetMotionState(cat);
    return 1;
}

s32 CheckDogCarryLimit(SimpleMotion* dog, StateEvent*) {
#ifdef AWL_HOST
    u32 minutes = dog->minutes;
    u32 minuteLimit = dog->minuteLimit;
#else
    u32 minutes = Field<u32>(dog, 0x160);
    u32 minuteLimit = Field<u32>(dog, 0x164);
#endif
    if (minutes < minuteLimit) {
        return 0;
    }
    BeginTimedDogMotion(dog, 18, 10, 10);
    return 0;
}

s32 FinishDogRunToRestArea(SimpleMotion* dog, StateEvent*) {
    if (!dog->pose.arrived) {
        return 0;
    }
    BeginTimedDogMotion(dog, 35, 10, 10);
    return 0;
}

s32 FinishDogWalkToRestSpot(SimpleMotion* dog, StateEvent*) {
    if (!dog->pose.arrived) {
        return 0;
    }
#ifdef AWL_HOST
    dog->variant = true;
#else
    Field<bool>(dog, 0x17C) = true;
#endif
    SelectNextDogMotion(dog);
    return 0;
}

s32 FinishDogWalkFromRestSpot(SimpleMotion* dog, StateEvent*) {
    if (!dog->pose.arrived) {
        return 0;
    }
#ifdef AWL_HOST
    dog->variant = false;
    dog->pose.collider = &dog->collider;
#else
    Field<bool>(dog, 0x17C) = false;
    SetActorPathCollider(&Field<ActorPath>(dog, 0xFC), dog->fieldC4);
#endif
    SelectNextDogMotion(dog);
    return 0;
}

s32 AdvanceDogRunToPlayer(SimpleMotion* dog, StateEvent*) {
#ifdef AWL_HOST
    AdvanceActorPath(&dog->pose, 0);
#else
    AdvanceActorPath(&Field<ActorPath>(dog, 0xFC), 0);
#endif
    ++dog->timer;
    return 0;
}

s32 FinishDogRunToPlayer(SimpleMotion* dog, StateEvent*) {
    if (dog->timer < 15) {
        return 0;
    }
    BeginTimedDogMotion(dog, 2, 5, 10);
    return 0;
}

s32 AdvanceDogReactionOrJump(SimpleMotionStates* dog, StateEvent* event) {
    if (event->kind != 28) {
        return 3;
    }
    EnterNextDogMotionState(dog);
    return 0;
}

s32 AdvanceDogPickupOrPlacement(SimpleMotionStates* dog, StateEvent* event) {
    if (event->kind != 28) {
        return 3;
    }
    EnterNextDogMotionState(dog);
    return 1;
}
}
