#ifndef GAME_SAVED_NAMES_H
#define GAME_SAVED_NAMES_H

#include "game/SaveRecord.h"
#include "dolphin/types.h"

struct SavedNames : virtual SaveRecord {
    enum { Count = 58, Capacity = 15 };
    SavedNames();
    virtual void Transfer(void*);

    u8 names[Count][Capacity];
};

extern "C" {
const u8* GetSavedName(const SavedNames*, s32 index);
void SetSavedName(SavedNames*, s32 index, const u8* src);
}

#endif
