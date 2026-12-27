#include "game/ActorSpeed.h"
#include "game/Field.h"
#include "game/states/SimpleMotionStates.h"
#include "game/states/VariantMotionStates.h"

struct ActorPath;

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
    u32 minutes = Field<u32>(dog, 0x160);
    u32 minuteLimit = Field<u32>(dog, 0x164);
    if (minutes < minuteLimit) {
        return 0;
    }
    BeginTimedDogMotion(dog, 18, 10, 10);
    return 0;
}

s32 FinishDogRunToRestArea(SimpleMotion* dog, StateEvent*) {
    if (!dog->active) {
        return 0;
    }
    BeginTimedDogMotion(dog, 35, 10, 10);
    return 0;
}

s32 FinishDogWalkToRestSpot(SimpleMotion* dog, StateEvent*) {
    if (!dog->active) {
        return 0;
    }
    Field<bool>(dog, 0x17C) = true;
    SelectNextDogMotion(dog);
    return 0;
}

s32 FinishDogWalkFromRestSpot(SimpleMotion* dog, StateEvent*) {
    if (!dog->active) {
        return 0;
    }
    Field<bool>(dog, 0x17C) = false;
    SetActorPathCollider(&Field<ActorPath>(dog, 0xFC), dog->fieldC4);
    SelectNextDogMotion(dog);
    return 0;
}

s32 AdvanceDogRunToPlayer(SimpleMotion* dog, StateEvent*) {
    AdvanceActorPath(&Field<ActorPath>(dog, 0xFC), 0);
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
