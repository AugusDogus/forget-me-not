#include "game/Field.h"
#include "game/Virtual.h"
#ifdef AWL_HOST
#include "game/BirdRecord.h"
#endif

extern "C" {
u8 IsGameTimeUnset(void*);
void SetActorPosition(void*, void*);
#ifndef AWL_HOST
void AdvanceAnimalMovement(void*, s32);
void SetAnimalMovementObject(void*, void*);
#endif

#ifdef AWL_HOST
bool HasPartialSheepWool(CompanionData* self) {
    return !self->woolReady && !IsGameTimeUnset(&self->lastShearing) && self->lastShearing.Days(NULL) >= 6U;
}

void UpdateCompanionExitApproach(CompanionController* self) {
    AnimalMovement& movement = self->animal->movement;
    AdvanceAnimalMovement(&movement, true);
    SetActorPosition(self->LocationLink(), &movement.position);
    self->direction = movement.direction;
}

void UpdateCompanionExitCrossing(CompanionController* self) {
    AnimalMovement& movement = self->animal->movement;
    SetAnimalMovementObject(&movement, NULL);
    AdvanceAnimalMovement(&movement, true);
    SetAnimalMovementObject(&movement, &self->collision);
    SetActorPosition(self->LocationLink(), &movement.position);
    self->direction = movement.direction;
}
#else
bool HasPartialSheepWool(u8* self) {
    if (Field<u8>(self, 0x160) != 0) {
        return 0;
    }
    if (IsGameTimeUnset(self + 0x158) != 0) {
        return 0;
    }
    return reinterpret_cast<Method1<0x4, 0xc, u32, s32>*>(self + 0x158)->Invoke(0) >= 6U;
}
void UpdateCompanionExitApproach(u8* self) {
    u8* value;

    AdvanceAnimalMovement(Field<u8*>(self, 0xD0) + 0x24, 1);
    SetActorPosition(self + 0x30, Field<u8*>(self, 0xD0) + 0x4C);
    value = Field<u8*>(self, 0xD0);
    Field<f32>(self, 0x58) = Field<f32>(value, 0x58);
    Field<f32>(self, 0x5C) = Field<f32>(value, 0x5C);
    Field<f32>(self, 0x60) = Field<f32>(value, 0x60);
}

void UpdateCompanionExitCrossing(u8* self) {
    u8* value;

    SetAnimalMovementObject(Field<u8*>(self, 0xD0) + 0x24, NULL);
    AdvanceAnimalMovement(Field<u8*>(self, 0xD0) + 0x24, 1);
    SetAnimalMovementObject(Field<u8*>(self, 0xD0) + 0x24, self + 0xDC);
    SetActorPosition(self + 0x30, Field<u8*>(self, 0xD0) + 0x4C);
    value = Field<u8*>(self, 0xD0);
    Field<f32>(self, 0x58) = Field<f32>(value, 0x58);
    Field<f32>(self, 0x5C) = Field<f32>(value, 0x5C);
    Field<f32>(self, 0x60) = Field<f32>(value, 0x60);
}
#endif
}
