#include "game/Field.h"

extern "C" {
void CloseResourceArchive(void*);
void CloseGplResource(void*);
extern u8 wildAnimalModels[];

void ReleaseWildAnimalModels() {
    u8* value;
    u32 value2;

    value2 = 0U;
    value = wildAnimalModels;
    do {
        Field<s32>(value, 0x28) = 0;
        CloseGplResource(value + 0x2C);
        Field<s32>(value, 0x2C) = 0;
        Field<s32>(value, 0x30) = 0;
        Field<s32>(value, 0x34) = 0;
        Field<s32>(value, 0x38) = 0;
        Field<s32>(value, 0x3C) = 0;
        Field<s32>(value, 0x40) = 0;
        CloseResourceArchive(value);
        value2 += 1;
        value += 0x44;
    } while (value2 < 5U);
}
}
