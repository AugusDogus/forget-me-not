#include "game/Memory.h"
#include "wlp1/SaveSlot.h"

extern "C" void* memcpy(void*, const void*, size_t);

void SaveDataManager::Transfer(void* data, u32 length) {
    switch (mode) {
    case Write:
        memcpy(cursor, data, length);
        cursor += length;
        break;
    case Read:
        memcpy(data, cursor, length);
        cursor += length;
        break;
    case Measure:
        size += length;
        break;
#ifdef AWL_HOST
    case Rejected:
        break;
#endif
    }
}

void SaveDataManager::TransferInt(s32* value) {
    s32 copy = *value;
    Transfer(&copy, sizeof(copy));
    *value = copy;
}

extern "C" {
s32 GetSaveSlotIndex(const SaveDataManager*, s32 slot) {
    return slot;
}

s32 GetSaveSlotEntryIndex(const SaveDataManager*, s32 slot) {
    return slot;
}

u32 NextSaveSequence(const SaveDataManager*, u32 sequence) {
    return sequence == 0xFFFFFFFF ? 0 : sequence + 1;
}
}
