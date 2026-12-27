#include "game/Field.h"
#include "game/State.h"
#include "game/states/VariantMotionStates.h"

extern "C" {
u8 CanPetContinueMotionNearPlayer(void*);
u8 CanCatCheckNearbyActors(void*);
extern void* gSceneController;

s32 AdvancePetMotionState(VariantMotionStates* self) {
    ++self->state;
    return (self->*variantMotionStatesTable[self->state].enter)(0x13);
}

s32 TickCatActor(VariantMotionStates* self, StateEvent* event) {
    if (Field<u8>(self, 0x1DC) != 0) {
        return 0;
    }
    if (Field<s32>(gSceneController, 0x5C) == 0x27) {
        return 0;
    }
    if ((CanCatCheckNearbyActors(self) != 0) && (CanPetContinueMotionNearPlayer(self) == 0)) {
        return 0;
    }
    return (self->*variantMotionStatesTable[self->state].handlers[1])(event);
}

s32 EndCatActorUpdate(VariantMotionStates* self, StateEvent* event) {
    if (Field<u8>(self, 0x1DC) != 0) {
        return 0;
    }
    if (Field<s32>(gSceneController, 0x5C) == 0x27) {
        return 0;
    }
    return (self->*variantMotionStatesTable[self->state].handlers[2])(event);
}
}
