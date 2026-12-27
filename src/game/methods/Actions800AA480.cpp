#include "game/Field.h"
#include "game/State.h"

#ifdef AWL_HOST
#include "game/RideAnimal.h"
#else
struct RideAnimal;
typedef StateEvent AnimalMessage;
struct AnimalAction;
struct AnimationLookup {};
#endif

extern "C" {
#ifndef AWL_HOST
s32 SelectPlayerActionMotion(const AnimationLookup*, s32, s32, s32, s32, s32, s32);
#endif
void SetHorseState(RideAnimal*, s32);
void AdvanceHorseState(RideAnimal*);
void PlayHorseAction(RideAnimal*, const AnimalAction*);
#ifndef AWL_HOST
void ChangeMotionSequence(void*, s32);
extern AnimationLookup lbl_80349144;
extern void* gRuntimeState;
#endif

s32 AdvanceHorseTalkOrItemAction(RideAnimal* horse, AnimalMessage* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    AdvanceHorseState(horse);
    return 0;
}

s32 AdvanceHorseCareAction(RideAnimal* horse, AnimalMessage* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    AdvanceHorseState(horse);
    return 1;
}

s32 FinishHorseMount(RideAnimal* horse, AnimalMessage* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    SetHorseState(horse, 13);
    return 1;
}

s32 FinishHorseDismount(RideAnimal* horse, AnimalMessage* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    SetHorseState(horse, 3);
    return 1;
}

void StartMountedHorseReaction(RideAnimal* horse) {
#ifdef AWL_HOST
    PlayHorseAction(horse, &horse->action);
    horse->SetRiderMotion(78);
#else
    PlayHorseAction(horse, &Field<AnimalAction>(horse, 0x204));
    void* rider = gRuntimeState;
    AnimationLookup lookup = lbl_80349144;
    ChangeMotionSequence(Field<void*>(rider, 0x3E8),
                         SelectPlayerActionMotion(&lookup, 78, 53, 0, 0, 4, 0));
#endif
}
}
