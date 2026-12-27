#ifdef AWL_HOST
#include "game/CharacterArchive.h"

extern "C" {
extern ArchiveSlot44 wildAnimalModels[5];

void ReleaseWildAnimalModels() {
    for (u32 i = 0; i < 5; ++i) {
        ArchiveSlot44& slot = wildAnimalModels[i];
        slot.skeleton = NULL;
        CloseGpl(&slot.geometry);
        slot.geometry = NULL;
        slot.base = slot.eyes = slot.mouth = slot.extra = NULL;
        slot.animation = NULL;
        slot.archive.Close();
    }
}
}
#else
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
#endif
