#include "game/SavedNames.h"
#include "game/SaveDataManager.h"

SavedNames::SavedNames() {
    for (s32 i = 0; i < Count; ++i) {
        for (s32 j = 0; j < Capacity; ++j) {
            names[i][j] = 0;
        }
    }
}

extern "C" void SetSavedName(SavedNames* self, s32 index, const u8* src) {
    u8* dst = self->names[index];
    u32 ch;
    while ((ch = *src) != 0) {
        if (ch & 0x80) {
            *reinterpret_cast<u16*>(dst) = *reinterpret_cast<const u16*>(src);
            dst += 2;
            src += 2;
        } else {
            *dst++ = ch;
            ++src;
        }
    }
    *dst = 0;
}

extern "C" const u8* GetSavedName(const SavedNames* self, s32 index) {
    return self->names[index];
}

void SavedNames::Transfer(void* out) {
    for (s32 i = 0; i < SavedNames::Count; ++i) {
        static_cast<SaveStream*>(out)->Transfer(names[i], sizeof(names[i]));
    }
}

extern "C" u8* WriteMessageZeroDigit(u8* dst) {
    dst[0] = 0x80;
    dst[1] = 0;
    return dst + 2;
}
