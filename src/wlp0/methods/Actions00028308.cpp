#ifdef AWL_HOST
#include "game/FacilityMenu.h"

extern "C" {
s32 UpdateMiniSupplyChoiceMenu(FacilityObject* self) {
    return UpdateFacilityChoice(self);
}

s32 DrawMiniSupplyChoiceMenu(FacilityObject* self) {
    return DrawFacilityChoice(self);
}

s32 UpdateMiniSupplyQuantityMenu(FacilityObject* self) {
    return UpdateFacilityQuantity(self);
}

s32 DrawMiniSupplyQuantityMenu(FacilityObject* self) {
    return DrawFacilityQuantity(self);
}

s32 UpdateMiniFacilityTreeMenu(FacilityObject* self) {
    return UpdateFacilityChoice(self);
}

s32 DrawMiniFacilityTreeMenu(FacilityObject* self) {
    return DrawFacilityChoice(self);
}
}
#else
#include "game/Field.h"

extern "C" {
void UpdateChoiceMenu(s32);
void DrawChoiceMenu(s32);
void UpdateQuantityMenu(s32);
void DrawQuantityMenu(s32);
void RegisterDrawTask(s32, void*, s32);
extern s32 gTasksAlias;

s32 UpdateMiniSupplyChoiceMenu(u8* self) {
    u8* value;

    UpdateChoiceMenu(Field<s32>(self, 0xD8));
    value = self;
    if (self != NULL) {
        value = self + 0x9C;
    }
    RegisterDrawTask(gTasksAlias + 0x48, value, 0xD001);
    return 0;
}

s32 DrawMiniSupplyChoiceMenu(void* self) {
    u32 value;

    value = Field<u32>(self, 0xD8);
    if (value == 0U) {
        return 0;
    }
    DrawChoiceMenu(value);
    return 0;
}

s32 UpdateMiniSupplyQuantityMenu(u8* self) {
    u8* value;

    UpdateQuantityMenu(Field<s32>(self, 0xDC));
    value = self;
    if (self != NULL) {
        value = self + 0x9C;
    }
    RegisterDrawTask(gTasksAlias + 0x48, value, 0xD001);
    return 0;
}

s32 DrawMiniSupplyQuantityMenu(void* self) {
    u32 value;

    value = Field<u32>(self, 0xDC);
    if (value == 0U) {
        return 0;
    }
    DrawQuantityMenu(value);
    return 0;
}

s32 UpdateMiniFacilityTreeMenu(u8* self) {
    u8* value;

    UpdateChoiceMenu(Field<s32>(self, 0xD8));
    value = self;
    if (self != NULL) {
        value = self + 0x9C;
    }
    RegisterDrawTask(gTasksAlias + 0x48, value, 0xD001);
    return 0;
}

s32 DrawMiniFacilityTreeMenu(void* self) {
    u32 value;

    value = Field<u32>(self, 0xD8);
    if (value == 0U) {
        return 0;
    }
    DrawChoiceMenu(value);
    return 0;
}
}
#endif
