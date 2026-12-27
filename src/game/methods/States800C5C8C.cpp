#include "game/Field.h"
#include "game/State.h"
#include "game/states/AnimalStates800D0F9C.h"
#ifdef AWL_HOST
#include "game/AnimalRecord.h"
#endif

extern "C" {

#ifdef AWL_HOST
s32 EndLargeAnimalUpdate(LargeAnimal* self) {
    if (!self->paused) {
        (self->*largeAnimalStateTable[self->state].end)();
    }
    return 0;
}

s32 AdvanceLargeAnimalState(LargeAnimal* self) {
    ++self->state;
    (self->*largeAnimalStateTable[self->state].enter)(0x20);
    return 0;
}
#else
s32 EndLargeAnimalUpdate(AnimalStates800D0F9C* self) {
    if (Field<u8>(self, 0x170) != 0) {
        return 0;
    }
    (self->*animalStates800D0F9CTable[self->state].third)();
    return 0;
}

s32 AdvanceLargeAnimalState(AnimalStates800D0F9C* self) {
    ++self->state;
    return (self->*animalStates800D0F9CTable[self->state].enter)(0x20);
}
#endif
}
