#include "dolphin/types.h"

struct Slot {
    s32 id;
    void* item;
};

extern "C" void InitializeMapDropSlots(void*, Slot* slots, u32 count, s32 first) {
    for (u32 i = 0; i < count; ++i, ++slots) {
        slots->id = first + i;
        slots->item = NULL;
    }
}

extern "C" void ClearMapDropSlotById(void*, Slot* slots, u32 count, s32 id) {
    for (u32 i = 0; i < count; ++i, ++slots) {
        if (slots->id == id) {
            slots->item = NULL;
            return;
        }
    }
}
