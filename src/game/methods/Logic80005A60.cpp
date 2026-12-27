#include "dolphin/types.h"

#ifdef AWL_HOST
#include "game/MapItemObjectManager.h"
typedef MapDropSlot Slot;
#else
struct Slot {
    s32 id;
    void* item;
};
#endif

extern "C" void InitializeMapDropSlots(void*, Slot* slots, u32 count, s32 first) {
    for (u32 i = 0; i < count; ++i, ++slots) {
        slots->id = first + i;
        slots->item = 0;
    }
}

extern "C" void ClearMapDropSlotById(void*, Slot* slots, u32 count, s32 id) {
    for (u32 i = 0; i < count; ++i, ++slots) {
        if (slots->id == id) {
            slots->item = 0;
            return;
        }
    }
}
