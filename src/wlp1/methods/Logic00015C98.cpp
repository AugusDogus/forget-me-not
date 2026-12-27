#ifndef AWL_HOST
#include "dolphin/types.h"

struct LetterSprite {
    u8 data[0x154];
};

struct NameLetters {
    u8 prefix[0x50];
    LetterSprite letters[7];
    u8 field99C[0x110C - 0x99C];
    s16 length;
    u8 field110E[0x113C - 0x110E];
    s32 limit;
};

extern "C" {
void SetConsoleItemSpinZ(LetterSprite*, s32, s32);
void SetConsoleItemAlphaOffset(LetterSprite*, s32);

static inline s32 VisibleLength(s16 length, s32 maxLen) {
    s32 end = length;
    if (maxLen < end) {
        end = maxLen;
    }
    return end;
}

static inline void ClearUnusedLetters(NameLetters* self, s32 end) {
    for (; end < self->limit; ++end) {
        LetterSprite* letter = &self->letters[end];
        SetConsoleItemSpinZ(letter, 0, 0);
        SetConsoleItemAlphaOffset(letter, -192);
    }
}

void RefreshNameEntryLetterSlots(NameLetters* self) {
    s32 length = self->length;
    s32 end = VisibleLength(length, self->limit);
    for (s32 i = 0; i < end; ++i) {
        SetConsoleItemSpinZ(&self->letters[i], 0, 0);
        SetConsoleItemAlphaOffset(&self->letters[i], 0);
    }
    ClearUnusedLetters(self, end);
    if (self->length < self->limit) {
        SetConsoleItemAlphaOffset(&self->letters[self->length], -64);
        SetConsoleItemSpinZ(&self->letters[self->length], 1, 120);
    }
}
}
#endif
