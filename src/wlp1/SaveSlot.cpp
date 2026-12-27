#include "game/FrameEvents.h"
#include "game/Memory.h"
#include "game/SavedNames.h"
#include "wlp1/SaveSlot.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

static inline s32 SlotSize(const SaveDataManager* self) {
    return self->size / SaveSlot::BlockSize * SaveSlot::BlockSize + SaveSlot::BlockSize;
}

extern "C" {
void* memset(void*, int, size_t);
void* memcpy(void*, const void*, size_t);
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif

static inline void CopyHeader(const SaveDataManager* self, u8* data) {
    // WriteChecksum replaces the first word after the payload has been written.
    SaveSlot::Header header;
    SaveSlot::Name* dest;
    GameClock* clock;
#ifdef AWL_HOST
    // The checksum includes the two alignment bytes between names and ticks.
    memset(&header, 0, sizeof(header));
    const SavedNames* names = &gSaveGame->names;
#else
    const SavedNames* names = reinterpret_cast<const SavedNames*>(gSaveGame + 0x11D00);
#endif
    clock = gClock;
    memcpy(dest = header.names, GetSavedName(names, 0), sizeof(*dest));
    memcpy(dest + 1, GetSavedName(names, 3), sizeof(*dest));
    header.ticks = clock->ticks;
    header.sequence = self->header.sequence;
    memcpy(data, &header, sizeof(header));
}

static inline void WriteChecksum(SaveDataManager* self, s32 slot) {
    u8* saved = self->buffer + SaveSlot::Offset(self, slot);
    u32 checksum = ComputeSaveCrc32(self, saved + 4, SlotSize(self) - 4);
    memcpy(saved, &checksum, sizeof(checksum));
}

s32 SerializeSaveSlot(SaveDataManager* self, s32 slot) {
    u8* data = self->buffer + SaveSlot::Offset(self, slot);
    memset(data, 0, SlotSize(self));
    CopyHeader(self, data);
    self->cursor = data + sizeof(SaveSlot::Header);
    TransferGameSaveSections(self, SaveStream::Write);
    WriteChecksum(self, slot);
    return 1;
}
}
