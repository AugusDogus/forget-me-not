#include "game/StoredMapItem.h"
#include "game/SaveDataManager.h"
#include "game/RingBuffer.h"

extern "C" {
void TransferMapItemRecord(StoredMapItem*, SaveStream*);
void TransferMapDropRecord(StoredDrop*, SaveStream*);
extern RingBuffer mapItemRecordPool;
extern RingBuffer mapDropRecordPool;
StoredMapItem* GetMapItemRecord(void*, u32);
StoredDrop* GetMapDropRecord(void*, u32);

void WriteMapItemData(void* self, SaveStream* stream) {
    StoredMapItem empty;
    u32 count = mapItemRecordPool.capacity;
    stream->Transfer(&count, sizeof(count));
    for (s32 i = 0; i < mapItemRecordPool.capacity; ++i) {
        StoredMapItem* item = GetMapItemRecord(self, i);
        if (!item) {
            item = &empty;
        }
        TransferMapItemRecord(item, stream);
    }

    StoredDrop emptyDrop;
    count = mapDropRecordPool.capacity;
    stream->Transfer(&count, sizeof(count));
    for (s32 i = 0; i < mapDropRecordPool.capacity; ++i) {
        StoredDrop* item = GetMapDropRecord(self, i);
        if (!item) {
            item = &emptyDrop;
        }
        TransferMapDropRecord(item, stream);
    }
}
}
