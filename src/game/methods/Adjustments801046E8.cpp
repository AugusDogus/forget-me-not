#include "game/Field.h"
#include "game/Virtual.h"

extern "C" {
void PlaySoundEffect(void*, s32, s32);
void ReleaseSoundEffectVoice(s32);
s32 FindNextSoundEffectVoice(s32, s32, s32);
extern u8* gSoundManager;

s32 RevealWideMessageGlyph(u8* self) {
    u32 value;
    u8* value2;

    if (reinterpret_cast<Method0<0x0, 0xc, u8>*>(self)->Invoke() == 0) {
        Field<u32>(self, 0x24) = (u32)(Field<u32>(self, 0x24) + 1);
        if (Field<u8>(self, 0x36) != 0) {
            Field<s8>(self, 0x35) = (s8)(Field<u32>(self, 0x24) >= Field<u32>(self, 0x28));
        } else {
            Field<s8>(self, 0x35) = 1;
            value2 = gSoundManager;
            value = FindNextSoundEffectVoice(Field<s32>(value2, 0x54), 6, 0);
            if (value != 0U) {
                ReleaseSoundEffectVoice(value);
            }
            PlaySoundEffect(value2, 6, 0);
        }
        return 0;
    }
    return 1;
}
}
