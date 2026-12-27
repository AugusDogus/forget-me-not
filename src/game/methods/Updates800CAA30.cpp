#ifdef AWL_HOST
#include "game/FrameEvents.h"
#include "game/LivestockRecord.h"
#else
#include "game/Field.h"
#endif

extern "C" {
#ifdef AWL_HOST
s32 SetActorPosition(ItemGroup59*, Vec*);
#else
s32 GetGameTimeHour(s32);
s32 GetGameTimeSecond(s32);
void SetActorPosition(void*, void*);
void AdvanceAnimalMovement(void*, s32);
void SetAnimalMovementObject(void*, void*);
#endif
u32 NextRandomWord();
extern s32 lbl_803476E4;
extern s32 lbl_803476E8;
#ifdef AWL_HOST
u8 ShouldCowVisitMilkingStation(Livestock*) {
#else
extern s32 gClockAlias;

s32 ShouldCowVisitMilkingStation() {
#endif
    s32 value;
    s32 value2;
    u32 value3;

#ifdef AWL_HOST
    value3 = gClock->Hour();
    if ((gClock->Second() == 0U) &&
#else
    value3 = GetGameTimeHour(gClockAlias);
    if ((GetGameTimeSecond(gClockAlias) == 0U) &&
#endif
        (value = lbl_803476E4,
         (((s32)(value + (NextRandomWord() % ((lbl_803476E8 - value) + 1))) > 5) == 0))) {
        value2 = 1;
    } else {
        value2 = 0;
    }
    if (value3 >= 6U) {
        if (value3 < 0xCU) {
            return 1;
        }
        if (value3 >= 0xFU) {
            value2 = 1;
        }
        return value2;
    }
    return value2;
}

#ifdef AWL_HOST
void AdvanceGuidedCowExitApproach(CowController* self) {
    AnimalMovement& movement = self->animal->movement;
    SetAnimalMovementObject(&movement, NULL);
    AdvanceAnimalMovement(&movement, true);
    SetAnimalMovementObject(&movement, &self->collision);
    SetActorPosition(self->LocationLink(), &movement.position);
    self->direction = movement.direction;
}

void AdvanceCowExitCrossing(CowController* self) {
    AdvanceGuidedCowExitApproach(self);
}
#else
void AdvanceGuidedCowExitApproach(u8* self) {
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

void AdvanceCowExitCrossing(u8* self) {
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
