#include "game/Field.h"
#include "game/State.h"
#include "game/states/AnimalStates800BAF24.h"
#include "game/states/AnimalStates800C3C20.h"

extern "C" {

s32 EndCompanionUpdate(AnimalStates800BAF24* self) {
    if (Field<u8>(self, 0x138) != 0) {
        return 0;
    }
    (self->*animalStates800BAF24Table[self->state].third)();
    return 0;
}

s32 AdvanceCompanionState(AnimalStates800BAF24* self) {
    ++self->state;
    return (self->*animalStates800BAF24Table[self->state].enter)(0x1d);
}

s32 TickBirdState(AnimalStates800C3C20* self) {
    if (Field<u8>(self, 0x198) != 0) {
        return 0;
    }
    (self->*animalStates800C3C20Table[self->state].second)();
    return 0;
}

s32 EndBirdUpdate(AnimalStates800C3C20* self) {
    if (Field<u8>(self, 0x198) != 0) {
        return 0;
    }
    (self->*animalStates800C3C20Table[self->state].third)();
    return 0;
}

s32 AdvanceBirdState(AnimalStates800C3C20* self) {
    ++self->state;
    return (self->*animalStates800C3C20Table[self->state].enter)(0x13);
}
}
