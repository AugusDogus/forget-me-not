#include "game/MapItemData.h"
#include "game/Item.h"
#include "dolphin/mtx.h"

extern "C" {
void ReleaseRingBufferStorage(void*);
void* GetAllocatedRingBufferSlot(void*, u32);
void FreeRingBufferSlot(void*, void*);
extern const ItemInfo itemTableBytes[];
extern u8 mapItemRecordPool[];
extern u8 mapDropRecordPool[];
}

MapItemDataManager::~MapItemDataManager() {
    ReleaseRingBufferStorage(mapDropRecordPool);
    ReleaseRingBufferStorage(mapItemRecordPool);
}

struct MapItemRecord {
    s32 id;
    s32 room;
    Vec position;
};

extern "C" {
MapItemRecord* GetMapItemRecord(MapItemDataManager*, u32 index) {
    return static_cast<MapItemRecord*>(GetAllocatedRingBufferSlot(mapItemRecordPool, index));
}

MapItemRecord* GetMapDropRecord(MapItemDataManager*, u32 index) {
    return static_cast<MapItemRecord*>(GetAllocatedRingBufferSlot(mapDropRecordPool, index));
}

void ReleaseMapItemRecord(MapItemDataManager* self, MapItemRecord* item) {
    if (static_cast<s32>(itemTableBytes[item->id].category) == 19) {
        --self->count;
    }
    FreeRingBufferSlot(mapItemRecordPool, item);
}
}
