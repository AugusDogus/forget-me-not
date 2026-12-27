#include "game/Directions.h"
#include "game/FrameEvents.h"
#include "game/Field.h"

struct ItemStream {
    virtual ~ItemStream();
    virtual void Transfer(void* data, u32 length) = 0;
    virtual void Reserved10() = 0;
    virtual void Reserved14() = 0;
    virtual void Peek(void* data, u32 length) = 0;
};

extern "C" void UnsetGameTime(void*);

struct StoredMapItem {
    s32 id;
    s32 room;
    Vec position;
    Vec rotation;
    GameTime expiry;

    StoredMapItem() : id(0), room(0), position(origin), rotation(origin) {
        UnsetGameTime(&expiry);
    }

    ~StoredMapItem() {
        id = 0;
        room = 0;
        position = origin;
        rotation = origin;
        UnsetGameTime(&expiry);
    }
};

struct StoredDrop {
    s32 id;
    s32 room;
    Vec position;
    u32 stamp;

    StoredDrop() : id(0), room(0), position(origin), stamp(gClock->ticks * 8 - 1) {}

    ~StoredDrop() {
        id = 0;
        room = 0;
        position = origin;
        stamp = 0;
    }
};

extern "C" {
void TransferMapItemRecord(StoredMapItem*, ItemStream*);
void TransferMapDropRecord(StoredDrop*, ItemStream*);
extern u8 mapItemRecordPool[];
extern u8 mapDropRecordPool[];
StoredMapItem* GetMapItemRecord(void*, u32);
StoredDrop* GetMapDropRecord(void*, u32);

void WriteMapItemData(void* self, ItemStream* stream) {
    StoredMapItem empty;
    u32 count = Field<u32>(mapItemRecordPool, 4);
    stream->Transfer(&count, sizeof(count));
    for (s32 i = 0; i < Field<u32>(mapItemRecordPool, 4); ++i) {
        StoredMapItem* item = GetMapItemRecord(self, i);
        if (!item) {
            item = &empty;
        }
        TransferMapItemRecord(item, stream);
    }

    StoredDrop emptyDrop;
    count = Field<u32>(mapDropRecordPool, 4);
    stream->Transfer(&count, sizeof(count));
    for (s32 i = 0; i < Field<u32>(mapDropRecordPool, 4); ++i) {
        StoredDrop* item = GetMapDropRecord(self, i);
        if (!item) {
            item = &emptyDrop;
        }
        TransferMapDropRecord(item, stream);
    }
}
}
