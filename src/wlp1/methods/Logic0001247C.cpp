#include "game/Field.h"
#include "game/ScreenEffect.h"
#ifdef AWL_HOST
#include "wlp1/CardConsole.h"
#include "wlp1/NameEntry.h"
#include "wlp1/StorageWindow.h"
#endif

#ifdef AWL_HOST
s32 ShelfPage::Label() { return selected->id == 21 ? 0x14B : 0x14C; }
s32 ShelfPage::Description() { return selected->id == 21 ? 0xE9 : 0xEA; }
s32 DairyPage::Label() { return selected->id == 23 ? 0x145 : 0x146; }
s32 DairyPage::Description() { return selected->id == 23 ? 0xE3 : 0xE4; }
#else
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
    return static_cast<s32>(reinterpret_cast<saddr>(self));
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
    return static_cast<s32>(reinterpret_cast<saddr>(self));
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
#endif

extern "C" {
s32 PushMenuSoundGroup(s32);
void FadeOutMenuSequence(void*, s32, s32);

#ifdef AWL_HOST
void StartNameEntryFadeIn(NameEntry* self) {
#else
void StartNameEntryFadeIn(void* self) {
#endif
    PushMenuSoundGroup(0x25);
    GXColor from = {0, 0, 0, 255};
    GXColor to = {0, 0, 0, 0};
    gScreenEffects->fade.Start(from, to, 0.25f, false, false);
#ifdef AWL_HOST
    self->state = NameEntry::FadingIn;
#else
    Field<s32>(self, 0x1150) = 1;
#endif
}

#ifdef AWL_HOST
void StartNameEntryFadeOut(NameEntry* self) {
    FadeOutMenuSequence(self->audio, 0x1A, 500);
#else
void StartNameEntryFadeOut(void* self) {
    FadeOutMenuSequence(Field<void*>(self, 0x10EC), 0x1A, 500);
#endif
    GXColor from = {0, 0, 0, 0};
    GXColor to = {0, 0, 0, 255};
    gScreenEffects->fade.Start(from, to, 0.25f, true, false);
#ifdef AWL_HOST
    self->state = NameEntry::FadingOut;
#else
    Field<s32>(self, 0x1150) = 5;
#endif
}

#ifdef AWL_HOST
void StartCardMenuFadeOut(CardConsole::Menu* self) {
    if (self->mode != 2) {
        FadeOutMenuSequence(self->sound, 0x19, 500);
    }
#else
void StartCardMenuFadeOut(void* self) {
    if (Field<s32>(self, 0x3170) != 2) {
        FadeOutMenuSequence(Field<void*>(self, 0x3168), 0x19, 500);
    }
#endif
    GXColor from = {0, 0, 0, 0};
    GXColor to = {0, 0, 0, 255};
    gScreenEffects->fade.Start(from, to, 0.25f, true, false);
#ifdef AWL_HOST
    self->phase = 5;
#else
    Field<s32>(self, 0x316C) = 5;
#endif
}
}
