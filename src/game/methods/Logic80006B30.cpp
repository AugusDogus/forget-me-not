#include "game/Field.h"
#include "game/RingBuffer.h"
#include "game/MapWorld.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#include "game/StoredMapItem.h"
#else
struct MapItemRecord {
    s32 id;
    s32 room;
    Vec position;
};
#endif

extern "C" {
extern RingBuffer mapItemRecordPool;
extern RingBuffer mapDropRecordPool;
#ifdef AWL_HOST
StoredMapItem* GetMapItemRecord(MapItemDataManager*, u32);
StoredDrop* GetMapDropRecord(MapItemDataManager*, u32);
void ReleaseMapItemRecord(MapItemDataManager*, StoredMapItem*);
void ReleaseMapDropRecord(MapItemDataManager*, StoredDrop*);

void RemoveMapItemsInRestrictedAreas(MapItemDataManager* self) {
    s32 i;
    u32 flags = 0x80;
    if (gSaveGame->facility0) flags |= 4;
    if (gSaveGame->facility1) flags |= 1;
    if (gSaveGame->facility2) flags |= 2;
    if (gSaveGame->calfAreaActive) flags |= 0x40;
#else
extern void* gSaveGame;
MapItemRecord* GetMapItemRecord(void*, u32);
MapItemRecord* GetMapDropRecord(void*, u32);
void ReleaseMapItemRecord(void*, void*);
void ReleaseMapDropRecord(void*, void*);

void RemoveMapItemsInRestrictedAreas(void* self) {
    s32 i;
    MapItemRecord* item;
    u32 flags = 0x80;
    if (Field<bool>(gSaveGame, 0x299A4)) {
        flags |= 4;
    }
    if (Field<bool>(gSaveGame, 0x299A5)) {
        flags |= 1;
    }
    if (Field<bool>(gSaveGame, 0x299A6)) {
        flags |= 2;
    }
    if (Field<bool>(gSaveGame, 0x299AF)) {
        flags |= 0x40;
    }
#endif
    for (i = 0; i < mapItemRecordPool.capacity; ++i) {
#ifdef AWL_HOST
        StoredMapItem* item = GetMapItemRecord(self, i);
#else
        item = GetMapItemRecord(self, i);
#endif
        if (item && gMapWorld->InArea(item->room, &item->position, flags)) {
            ReleaseMapItemRecord(self, item);
            --i;
        }
    }
    for (i = 0; i < mapDropRecordPool.capacity; ++i) {
#ifdef AWL_HOST
        StoredDrop* item = GetMapDropRecord(self, i);
#else
        item = GetMapDropRecord(self, i);
#endif
        if (item && gMapWorld->InArea(item->room, &item->position, flags)) {
            ReleaseMapDropRecord(self, item);
            --i;
        }
    }
}

void* GetAllocatedRingBufferSlot(void*, u32);

void* FindMapDropByStamp(void*, u32 id) {
    for (s32 i = 0; i < mapDropRecordPool.capacity; ++i) {
        void* item = GetAllocatedRingBufferSlot(&mapDropRecordPool, i);
        if (item && Field<u32>(item, 0x14) == id) {
            return item;
        }
    }
    return NULL;
}
}
