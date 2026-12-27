#include "game/ScreenEffect.h"
#include "game/Field.h"

extern "C" u8* gRuntimeState;

extern "C" s32 PollAlarmMenuFadeOut(u8* self) {
    if (!gScreenEffects->fade.IsFading()) {
        Field<s32>(self, 0xC34) = 6;
        Field<u8>(self, 0xC58) = 1;
        Field<s32>(self, 0xC40) = 17;
        Field<s32>(self, 0xC44) = 32;
        Field<s32>(self, 0xC4C) = Field<s32>(self, 0xC38);
        Field<s32>(gRuntimeState, 0x390) = Field<s32>(self, 0xC38);
        u8* menu = gRuntimeState;
        Field<s32>(menu, 4) = Field<s32>(self, 0xC40);
        Field<s32>(menu, 8) = Field<s32>(self, 0xC44);
        Field<s32>(menu, 0xC) = Field<s32>(self, 0xC48);
        Field<s32>(menu, 0x10) = Field<s32>(self, 0xC4C);
        Field<s32>(menu, 0x14) = Field<s32>(self, 0xC50);
        Field<s32>(menu, 0x18) = Field<s32>(self, 0xC54);
        return 1;
    }
    return 0;
}
