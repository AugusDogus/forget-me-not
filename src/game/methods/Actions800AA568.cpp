#include "game/Field.h"

#ifdef AWL_HOST
#include "game/RideAnimal.h"
#else
struct RideAnimal;
#endif

enum MountedHorseState { PetMountedHorse = 18, DismountHorse = 43 };

#ifdef AWL_HOST
typedef AnimalMessage MountedHorseMessage;
#else
struct MountedHorseMessage {
    s32 sender;
    s32 kind;
    s32 nextState;
};
#endif

extern "C" {
void SetHorseState(RideAnimal*, s32);

s32 HandleMountedHorseMessage(RideAnimal* self, MountedHorseMessage* event) {
#ifdef AWL_HOST
    s32& target = self->target;
#else
    s32& target = Field<s32>(self, 0x218);
#endif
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
#ifdef AWL_HOST
        SetHorseState(self, static_cast<s32>(event->data));
#else
        SetHorseState(self, event->nextState);
#endif
        return 3;
    default:
        target = previousTarget;
        return 3;
    }
}
}
