#include "game/Field.h"

struct RideAnimal;

enum MountedHorseState { PetMountedHorse = 18, DismountHorse = 43 };

struct MountedHorseMessage {
    s32 sender;
    s32 kind;
    s32 nextState;
};

extern "C" {
void SetHorseState(RideAnimal*, s32);

s32 HandleMountedHorseMessage(RideAnimal* self, MountedHorseMessage* event) {
    s32& target = Field<s32>(self, 0x218);
    s32 previousTarget = target;
    target = event->sender;
    switch (event->kind) {
    case 8:
        SetHorseState(self, DismountHorse);
        return 0;
    case 9:
        SetHorseState(self, PetMountedHorse);
        return 0;
    case 49:
        SetHorseState(self, event->nextState);
        return 3;
    default:
        target = previousTarget;
        return 3;
    }
}
}
