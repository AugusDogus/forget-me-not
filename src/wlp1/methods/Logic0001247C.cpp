#include "game/Field.h"
#include "game/ScreenEffect.h"

// The original lookups return the receiver unchanged for unhandled selections.
template <s32 first, s32 second> static inline s32 ShelfId(void** self) {
    switch (*Field<u8*>(*self, 0x5C8)) {
    case 21:
        return first;
    case 22:
        return second;
    case 23:
    case 24:
        break;
    }
    return reinterpret_cast<s32>(self);
}

template <s32 first, s32 second> static inline s32 DairyId(void** self) {
    switch (*Field<u8*>(*self, 0x5C8)) {
    case 21:
    case 22:
        break;
    case 23:
        return first;
    case 24:
        return second;
    }
    return reinterpret_cast<s32>(self);
}

extern "C" s32 GetShelfPageLabelId(void** self) {
    return ShelfId<0x14B, 0x14C>(self);
}

extern "C" s32 GetShelfPageDescriptionId(void** self) {
    return ShelfId<0xE9, 0xEA>(self);
}

extern "C" s32 GetDairyPageLabelId(void** self) {
    return DairyId<0x145, 0x146>(self);
}

extern "C" s32 GetDairyPageDescriptionId(void** self) {
    return DairyId<0xE3, 0xE4>(self);
}

extern "C" {
s32 PushMenuSoundGroup(s32);
void FadeOutMenuSequence(void*, s32, s32);

void StartNameEntryFadeIn(void* self) {
    PushMenuSoundGroup(0x25);
    GXColor from = {0, 0, 0, 255};
    GXColor to = {0, 0, 0, 0};
    gScreenEffects->fade.Start(from, to, 0.25f, false, false);
    Field<s32>(self, 0x1150) = 1;
}

void StartNameEntryFadeOut(void* self) {
    FadeOutMenuSequence(Field<void*>(self, 0x10EC), 0x1A, 500);
    GXColor from = {0, 0, 0, 0};
    GXColor to = {0, 0, 0, 255};
    gScreenEffects->fade.Start(from, to, 0.25f, true, false);
    Field<s32>(self, 0x1150) = 5;
}

void StartCardMenuFadeOut(void* self) {
    if (Field<s32>(self, 0x3170) != 2) {
        FadeOutMenuSequence(Field<void*>(self, 0x3168), 0x19, 500);
    }
    GXColor from = {0, 0, 0, 0};
    GXColor to = {0, 0, 0, 255};
    gScreenEffects->fade.Start(from, to, 0.25f, true, false);
    Field<s32>(self, 0x316C) = 5;
}
}
