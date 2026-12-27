#include "game/Field.h"

struct ConsoleItem;

extern "C" {
extern s32 consoleFadeFlag;

ConsoleItem* ConfigureConsoleItemFade(ConsoleItem* self, bool enabled, s32 frames, f32 start,
                                      f32 end, bool mode) {
    f32 delta;

    if (enabled != 0) {
        delta = end - start;
        Field<s32>(self, 0x120) |= consoleFadeFlag;
        Field<f32>(self, 0x128) = start;
        if (delta != 0.0f) {
            Field<f32>(self, 0x12C) = delta / frames;
        } else {
            Field<f32>(self, 0x12C) = 0.0f;
        }
        Field<s16>(self, 0x130) = frames;
        Field<bool>(self, 0x135) = mode;
        Field<u8>(self, 0xA0) = enabled;
        Field<s32>(self, 0x9C) = frames;
        Field<f32>(self, 0x94) = start;
        Field<f32>(self, 0x98) = end;
        Field<bool>(self, 0xA1) = mode;
        return self;
    }
    Field<s32>(self, 0x120) &= ~2;
    if (Field<u8>(self, 0x136) != 0) {
        Field<f32>(self, 0x128) = 0.0f;
    }
    Field<f32>(self, 0x12C) = 0.0f;
    Field<s16>(self, 0x130) = 0;
    Field<bool>(self, 0x135) = false;
    return self;
}
}
