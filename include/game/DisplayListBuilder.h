#ifndef GAME_DISPLAY_LIST_BUILDER_H
#define GAME_DISPLAY_LIST_BUILDER_H

#include "game/DisplayList.h"
#include "game/GplModifier.h"
#include "dolphin/gd/GDBase.h"

extern u32 gDisplayListBuffer[64];
extern GDLObj gDisplayListObject;

static inline void BeginList() {
    GDInitGDLObj(&gDisplayListObject, gDisplayListBuffer, sizeof(gDisplayListBuffer));
    __GDCurrentDL = &gDisplayListObject;
}

static inline void EndList(DisplayList* list, DisplayArena* arena) {
    u32 size;
    GDPadCurr32();
    list->length = __GDCurrentDL->ptr - __GDCurrentDL->start;
    if (arena) {
        list->words = static_cast<u32*>(arena->Allocate(list->length));
    }
    u32* source = gDisplayListBuffer;
    u32* dest = list->words;
    size = list->length >> 2;
    while (size--) {
        *dest++ = *source++;
    }
    DCFlushRange(list->words, list->length);
    __GDCurrentDL = 0;
}

#endif
