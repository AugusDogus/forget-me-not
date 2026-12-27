#include "game/Memory.h"
#include "wlp1/SaveSlot.h"

struct MovieAudioBuffer;
struct OSMessageQueue;

extern "C" {
BOOL OSReceiveMessage(OSMessageQueue*, void**, s32);
extern OSMessageQueue decodedAudioQueue;
void* memcpy(void*, const void*, size_t);
void* memset(void*, int, size_t);

s32 WriteSaveFileHeader(SaveDataManager* self) {
    const u8* data = reinterpret_cast<const u8*>(&self->header) + sizeof(u32);
    self->header.checksum = ComputeSaveCrc32(self, data, sizeof(self->header) - sizeof(u32));
    u8* block = self->buffer + SaveSlot::BlockSize;
    memset(block, 0, SaveSlot::BlockSize);
    memcpy(block, &self->header, sizeof(self->header));
    return 1;
}

MovieAudioBuffer* PopDecodedMovieAudioBuffer(s32 flags) {
    void* message;

    if (OSReceiveMessage(&decodedAudioQueue, &message, flags) == TRUE) {
        return static_cast<MovieAudioBuffer*>(message);
    }
    return NULL;
}
}
