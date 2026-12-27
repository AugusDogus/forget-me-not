#include "game/Field.h"

extern "C" {
void UpdateChoiceMenu(s32);
void RegisterDrawTask(s32, void*, s32);
extern s32 gTasksAlias;

s32 UpdateMiniLivingMenu(u8* self) {
    u8* value;

    UpdateChoiceMenu(Field<s32>(self, 0xD8));
    value = self;
    if (self != NULL) {
        value = self + 0x9C;
    }
    RegisterDrawTask(gTasksAlias + 0x48, value, 0xD001);
    return 0;
}

s32 UpdateMiniFacilityOptionsMenu(u8* self) {
    u8* value;

    UpdateChoiceMenu(Field<s32>(self, 0xD8));
    value = self;
    if (self != NULL) {
        value = self + 0x9C;
    }
    RegisterDrawTask(gTasksAlias + 0x48, value, 0xD001);
    return 0;
}

s32 UpdateMiniItemBoxMenu(u8* self) {
    u8* value;

    UpdateChoiceMenu(Field<s32>(self, 0xD8));
    value = self;
    if (self != NULL) {
        value = self + 0x9C;
    }
    RegisterDrawTask(gTasksAlias + 0x48, value, 0xD001);
    return 0;
}
}
