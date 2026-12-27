#include "game/Field.h"
#include "game/Item.h"
#include "dolphin/types.h"

extern "C" s32 GetEventCounter(const void* self, s32 index) {
    return Field<s32[]>(self, 0x11C)[index];
}

extern "C" void PushEventFloat(void* self, f32 value) {
    s32 fixed = value * (1 << Field<s32>(self, 0x1B4));
    u8& depth = Field<u8>(self, 0x1B0);
    if (depth < 100) {
        Field<s32[]>(self, 0x20)[++depth] = fixed;
    }
}

extern "C" s32 GetEventTriggerArgument(const void* self, s32 index) {
    return Field<s32[]>(self, 0x456C)[index];
}

extern "C" s32 GetSavedActorRoom(const void* self, s32 index) {
    return Field<s32[]>(self, 0x2A290)[index];
}

extern "C" const ItemInfo** ConstructDialogueItem(const ItemInfo** self, s32 index) {
    *self = itemTable;
    *self = &itemTable[index];
    return self;
}

extern "C" void AdjustEventMoneyBalance(void* self, s32 delta) {
    s32& value = Field<s32>(self, 4);
    if (delta < 0) {
        s32 minimum = Field<s32>(self, 0xC);
        if (minimum - delta <= value) {
            value += delta;
        } else {
            value = minimum;
        }
    } else if (delta <= Field<s32>(self, 8) - value) {
        value += delta;
    } else {
        value = Field<s32>(self, 8);
    }
}

extern "C" u8 TestEventLinkCategory(const u8* self, s32 index) {
    return self[index + 0x68];
}
