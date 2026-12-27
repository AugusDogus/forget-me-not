#ifdef AWL_HOST
#include "game/FacilityMenu.h"

extern "C" {
s32 UpdateRoomLivingMenu(FacilityObject* self) {
    return UpdateFacilityChoice(self);
}

s32 UpdateRoomFacilityOptionsMenu(FacilityObject* self) {
    return UpdateFacilityChoice(self);
}

s32 UpdateRoomItemBoxMenu(FacilityObject* self) {
    return UpdateFacilityChoice(self);
}

s32 UpdateRoomSupplyChoiceMenu(FacilityObject* self) {
    return UpdateFacilityChoice(self);
}

s32 UpdateRoomSupplyQuantityMenu(FacilityObject* self) {
    return UpdateFacilityQuantity(self);
}
}
#else
#include "game/Field.h"

extern "C" {
void UpdateChoiceMenu(s32);
void UpdateQuantityMenu(s32);
void RegisterDrawTask(s32, void*, s32);
extern s32 gTasksAlias;

s32 UpdateRoomLivingMenu(u8* self) {
    u8* value;

    UpdateChoiceMenu(Field<s32>(self, 0xD8));
    value = self;
    if (self != NULL) {
        value = self + 0x9C;
    }
    RegisterDrawTask(gTasksAlias + 0x48, value, 0xD001);
    return 0;
}

s32 UpdateRoomFacilityOptionsMenu(u8* self) {
    u8* value;

    UpdateChoiceMenu(Field<s32>(self, 0xD8));
    value = self;
    if (self != NULL) {
        value = self + 0x9C;
    }
    RegisterDrawTask(gTasksAlias + 0x48, value, 0xD001);
    return 0;
}

s32 UpdateRoomItemBoxMenu(u8* self) {
    u8* value;

    UpdateChoiceMenu(Field<s32>(self, 0xD8));
    value = self;
    if (self != NULL) {
        value = self + 0x9C;
    }
    RegisterDrawTask(gTasksAlias + 0x48, value, 0xD001);
    return 0;
}

s32 UpdateRoomSupplyChoiceMenu(u8* self) {
    u8* value;

    UpdateChoiceMenu(Field<s32>(self, 0xD8));
    value = self;
    if (self != NULL) {
        value = self + 0x9C;
    }
    RegisterDrawTask(gTasksAlias + 0x48, value, 0xD001);
    return 0;
}

s32 UpdateRoomSupplyQuantityMenu(u8* self) {
    u8* value;

    UpdateQuantityMenu(Field<s32>(self, 0xDC));
    value = self;
    if (self != NULL) {
        value = self + 0x9C;
    }
    RegisterDrawTask(gTasksAlias + 0x48, value, 0xD001);
    return 0;
}
}
#endif
