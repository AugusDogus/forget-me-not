#include "dolphin/types.h"

extern "C" s32 GetBirdSlotType(const void*, s32 type) {
    switch (type) {
    case 0:
    case 1:
    case 2:
    default:
        return 0;
    case 3:
    case 4:
        return 1;
    }
}

namespace {
struct Entry {
    u8 data[0x1AC];
    s32 type;
    s32 id;
};
} // namespace

extern "C" {
void ResetAnimalSlot(void*, Entry*);

void ClearAnimalSlotById(void* self, Entry* entry, u32 count, s32 id) {
    for (u32 i = 0; i < count; ++i, ++entry) {
        if (entry->id == id) {
            ResetAnimalSlot(self, entry);
            return;
        }
    }
}
}

namespace {
struct Slot {
    s32 id;
    s32 occupant;
};
} // namespace

extern "C" void InitializeAnimalActorLinks(void*, Slot* slots, u32 count, s32 firstId) {
    for (u32 i = 0; i < count; ++i, ++slots) {
        slots->id = firstId + i;
        slots->occupant = -1;
    }
}
