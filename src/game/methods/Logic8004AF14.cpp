#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/states/ObjectSyosakuState.h"

extern "C" {
s32 ChangePlayerState(void*, s32);
u8 IsCurrentMotionFinished(s32);

void ResumeHoldingChildAfterHunger(ObjectSyosakuState* self, StateEvent*) {
    if (IsCurrentMotionFinished(Field<s32>(self, 0xBC) + 0x54)) {
        ChangePlayerState(self, 0xB0);
        gClock->running = true;
    }
}

s32 GetStaminaCostFullnessFactor(void*);
s32 GetStaminaCostMoodFactor(void*);
s32 GetPlayerAwakeStaminaFactor(void*);
}

namespace {
inline u32 AdjustRate(u32 rate, u8 level) {
    u32 scale = -level * 650 + 3450;
    return rate * (scale / 4) / 100;
}
} // namespace

extern "C" void ApplyPlayerActionStaminaCost(void* self) {
    u32 first = GetStaminaCostMoodFactor(self);
    u32 second = GetStaminaCostFullnessFactor(self);
    u32 time = GetPlayerAwakeStaminaFactor(self);
    u32 rate = second + first + time;
    switch (Field<s32>(self, 0x160)) {
    case 1:
        rate = AdjustRate(rate, Field<u8>(self, 0x2E));
        break;
    case 2:
        rate = AdjustRate(rate, Field<u8>(self, 0x32));
        break;
    }

    Field<s32>(self, 4) -= rate * (Field<u32>(self, 0x154) * 400) / 3000000;
    s32 value = Field<s32>(self, 4);
    if (value < Field<s32>(self, 0xC)) {
        Field<s32>(self, 4) = Field<s32>(self, 0xC);
    } else if (Field<s32>(self, 8) < value) {
        Field<s32>(self, 4) = Field<s32>(self, 8);
    }
}

extern "C" {
extern s32 lbl_80346BB0;
extern s32 lbl_80346BB4;

s32 GetPlayerDreamType(const void* self) {
    s32 value = Field<s32>(self, 0x20);
    if (value < lbl_80346BB0) {
        return 0;
    }
    s32 result = 1;
    if (value >= lbl_80346BB4) {
        result = 2;
    }
    return result;
}
}
