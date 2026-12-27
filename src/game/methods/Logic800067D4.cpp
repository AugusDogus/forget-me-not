#include "game/Directions.h"
#include "game/FrameEvents.h"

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
StoredMapItem* CreateMapItemRecord(void*, s32, s32, const Vec&, const Vec&);
StoredDrop* CreateMapDropRecord(void*, s32, s32, const Vec&, s32);

void ReadMapItemData(void* self, ItemStream* stream) {
    StoredMapItem empty;
    u32 count;
    s32 id;
    stream->Transfer(&count, sizeof(count));
    for (u32 i = 0; i < count; ++i) {
        stream->Peek(&id, sizeof(id));
        StoredMapItem* item = id == 0 ? &empty : CreateMapItemRecord(self, id, 0, origin, origin);
        TransferMapItemRecord(item, stream);
    }

    StoredDrop emptyDrop;
    stream->Transfer(&count, sizeof(count));
    for (u32 i = 0; i < count; ++i) {
        stream->Peek(&id, sizeof(id));
        StoredDrop* item = id == 0 ? &emptyDrop : CreateMapDropRecord(self, id, 0, origin, -1);
        TransferMapDropRecord(item, stream);
    }
}
}
