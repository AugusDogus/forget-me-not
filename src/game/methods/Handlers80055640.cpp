#include "game/Field.h"
#include "game/Virtual.h"

extern "C" {
s32 SwapOwnedBoxSlots(void* self) {
    void* value;

    value = Field<void*>(self, 8);
    return reinterpret_cast<Method0<0x4, 0x38, s32>*>(value)->Invoke();
}

s32 ReadOwnedBoxSlot(void* self) {
    void* value;

    value = Field<void*>(self, 8);
    return reinterpret_cast<Method0<0x4, 0x34, s32>*>(value)->Invoke();
}

s32 FindOwnedBoxSlot(void* self) {
    void* value;

    value = Field<void*>(self, 8);
    return reinterpret_cast<Method0<0x4, 0x28, s32>*>(value)->Invoke();
}

s32 GetOwnedBoxItemQuantity(void* self) {
    void* value;

    value = Field<void*>(self, 8);
    return reinterpret_cast<Method0<0x4, 0x24, s32>*>(value)->Invoke();
}

s32 HasOwnedBoxItem(void* self) {
    void* value;

    value = Field<void*>(self, 8);
    return reinterpret_cast<Method0<0x4, 0x1c, s32>*>(value)->Invoke();
}

s32 DispatchResidentBehaviorEvent(u8* self) {
    u8* value;

    value = (u8*)Field<s32>(self, 8) + 0x198;
    return reinterpret_cast<Method0<0x4, 0x18, s32>*>(value)->Invoke();
}

s32 HandleResidentBehaviorUpdate(u8* self) {
    u8* value;

    value = (u8*)Field<s32>(self, 8) + 0x198;
    return reinterpret_cast<Method0<0x4, 0xc, s32>*>(value)->Invoke();
}

s32 CheckResidentBehaviorChange(u8* self) {
    u8* value;

    value = (u8*)Field<s32>(self, 8) + 0x198;
    return reinterpret_cast<Method0<0x4, 0x10, s32>*>(value)->Invoke();
}

s32 InterruptResidentBehavior(u8* self) {
    u8* value;

    value = (u8*)Field<s32>(self, 8) + 0x198;
    return reinterpret_cast<Method0<0x4, 0x14, s32>*>(value)->Invoke();
}
}
