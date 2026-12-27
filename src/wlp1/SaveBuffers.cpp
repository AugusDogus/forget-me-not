#include "game/Memory.h"
#include "wlp1/SaveSlot.h"

extern "C" void* memcpy(void*, const void*, size_t);

SaveDataManager::~SaveDataManager() {
    if (buffer) {
        delete[] buffer;
        buffer = NULL;
    }
}

void SaveDataManager::Peek(void* data, u32 length) {
    switch (mode) {
#ifdef AWL_HOST
    case Rejected:
#endif
    case Measure:
        break;
    case Write:
        memcpy(cursor, data, length);
        break;
    case Read:
        memcpy(data, cursor, length);
        break;
    }
}

extern "C" {
s32 GetSaveSlotWriteOffset(const SaveDataManager* self, s32 slot) {
    s32 index = GetSaveSlotIndex(self, slot);
    return ComputeSaveSlotOffset(self, index);
}

u8* GetSaveSlotWriteBuffer(const SaveDataManager* self, s32 slot) {
    s32 index = GetSaveSlotIndex(self, slot);
    return GetSaveSlotBuffer(self, index);
}

s32 ReadSaveFileHeader(SaveDataManager* self) {
    const u8* header = GetSaveHeaderBlock(self);
    memcpy(&self->header, header, sizeof(self->header));
    return 1;
}

u8* GetSaveSlotBuffer(const SaveDataManager* self, s32 index) {
    return self->buffer + SaveSlot::Offset(self, index);
}
}
