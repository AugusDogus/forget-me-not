#include "game/Field.h"
#include "game/State.h"
#include "game/states/AnimalStates800D0F9C.h"

extern "C" {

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
}
