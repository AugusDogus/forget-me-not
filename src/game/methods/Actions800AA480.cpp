#include "game/Field.h"
#include "game/State.h"

struct AnimalController;
struct AnimalAction;
struct AnimationLookup {};

extern "C" {
s32 SelectPlayerActionMotion(const AnimationLookup*, s32, s32, s32, s32, s32, s32);
void SetHorseState(AnimalController*, s32);
void AdvanceHorseState(AnimalController*);
void PlayHorseAction(AnimalController*, const AnimalAction*);
void ChangeMotionSequence(void*, s32);
extern AnimationLookup lbl_80349144;
extern void* gRuntimeState;

s32 AdvanceHorseTalkOrItemAction(AnimalController* horse, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    AdvanceHorseState(horse);
    return 0;
}

s32 AdvanceHorseCareAction(AnimalController* horse, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    AdvanceHorseState(horse);
    return 1;
}

s32 FinishHorseMount(AnimalController* horse, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    SetHorseState(horse, 13);
    return 1;
}

s32 FinishHorseDismount(AnimalController* horse, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    SetHorseState(horse, 3);
    return 1;
}

void StartMountedHorseReaction(AnimalController* horse) {
    PlayHorseAction(horse, &Field<AnimalAction>(horse, 0x204));
    void* rider = gRuntimeState;
    AnimationLookup lookup = lbl_80349144;
    ChangeMotionSequence(Field<void*>(rider, 0x3E8),
                         SelectPlayerActionMotion(&lookup, 78, 53, 0, 0, 4, 0));
}
}
