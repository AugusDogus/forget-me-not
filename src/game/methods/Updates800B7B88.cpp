#include "game/Field.h"
#include "game/Virtual.h"

extern "C" {
u8 IsGameTimeUnset(void*);
void SetActorPosition(void*, void*);
void AdvanceAnimalMovement(void*, s32);
void SetAnimalMovementObject(void*, void*);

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
}
