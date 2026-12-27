#include "game/Field.h"
#include "game/State.h"
#include "game/states/AnimalStates800BAF24.h"
#include "game/states/AnimalStates800C3C20.h"

#ifdef AWL_HOST
#include "game/AnimalRecord.h"

extern "C" {
s32 EndCompanionUpdate(CompanionActor* self) {
    if (!self->paused) {
        (self->*companionStateTable[self->state].end)();
    }
    return 0;
}

s32 AdvanceCompanionState(CompanionActor* self) {
    ++self->state;
    (self->*companionStateTable[self->state].enter)(0x1D);
    return 0;
}

s32 TickBirdState(SmallAnimal* self) {
    if (!self->paused) {
        (self->*birdStateTable[self->state].tick)();
    }
    return 0;
}

s32 EndBirdUpdate(SmallAnimal* self) {
    if (!self->paused) {
        (self->*birdStateTable[self->state].end)();
    }
    return 0;
}

s32 AdvanceBirdState(SmallAnimal* self) {
    ++self->state;
    (self->*birdStateTable[self->state].enter)(0x13);
    return 0;
}
}
#else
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
#endif
