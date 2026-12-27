#include "game/StoredMapItem.h"
#include "game/SaveDataManager.h"
#include "game/RingBuffer.h"
#ifdef AWL_HOST
#include "game/MapItemData.h"
#endif

extern "C" {
#ifdef AWL_HOST
extern RingBuffer mapItemRecordPool;
extern RingBuffer mapDropRecordPool;
#endif
void TransferMapItemRecord(StoredMapItem*, SaveStream*);
void TransferMapDropRecord(StoredDrop*, SaveStream*);
StoredMapItem* CreateMapItemRecord(void*, s32, s32, const Vec&, const Vec&);
StoredDrop* CreateMapDropRecord(void*, s32, s32, const Vec&, s32);

void ReadMapItemData(void* self, SaveStream* stream) {
    StoredMapItem empty;
    u32 count;
    s32 id;
    stream->Transfer(&count, sizeof(count));
#ifdef AWL_HOST
    // Both arrays in the slot have fixed capacity, including their empty records.
    if (count != mapItemRecordPool.capacity) return stream->Reject();
    // A retry after a rejected slot replaces every record from the previous attempt.
    mapItemRecordPool.ResetSlots();
    mapDropRecordPool.ResetSlots();
    static_cast<MapItemDataManager*>(self)->count = 0;
#endif
    for (u32 i = 0; i < count; ++i) {
        stream->Peek(&id, sizeof(id));
        StoredMapItem* item = id == 0 ? &empty : CreateMapItemRecord(self, id, 0, origin, origin);
#ifdef AWL_HOST
        if (!item) return stream->Reject();
#endif
        TransferMapItemRecord(item, stream);
    }

    StoredDrop emptyDrop;
    stream->Transfer(&count, sizeof(count));
#ifdef AWL_HOST
    if (count != mapDropRecordPool.capacity) return stream->Reject();
#endif
    for (u32 i = 0; i < count; ++i) {
        stream->Peek(&id, sizeof(id));
        StoredDrop* item = id == 0 ? &emptyDrop : CreateMapDropRecord(self, id, 0, origin, -1);
#ifdef AWL_HOST
        if (!item) return stream->Reject();
#endif
        TransferMapDropRecord(item, stream);
    }
}
}
