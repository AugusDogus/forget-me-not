#include "game/Item.h"
#include "game/GameTime.h"
#include "game/Memory.h"
#include "game/Field.h"
#include "dolphin/mtx.h"

void* operator new(size_t, void*);

#ifdef AWL_HOST
#include "game/MapItemData.h"
#include "game/ObjectPool.h"
#include "game/StoredMapItem.h"
extern "C" RingBuffer mapItemRecordPool;
typedef StoredMapItem MapItemData;
#else
extern "C" {
extern u8 mapItemRecordPool[];
void* AllocateRingBufferSlot(void*, const char*, s32);
void UnsetGameTime(void*);
}

struct MapItemData {
    s32 id;
    s32 room;
    Vec position;
    Vec rotation;
    GameTime expiry;

    MapItemData(s32 id, s32 room, const Vec& position, const Vec& rotation, const GameTime& expiry)
        : id(id), room(room), position(position), rotation(rotation), expiry(expiry) {}

    MapItemData(s32 id, s32 room, const Vec& position, const Vec& rotation)
        : id(id), room(room), position(position), rotation(rotation) {
        UnsetGameTime(&expiry);
    }
};
#endif

extern "C" MapItemData* CreateTimedMapItemRecord(void* self, s32 id, s32 room, const Vec& position,
                                    const Vec& rotation, const GameTime& expiry) {
    if (!id) {
        return NULL;
    }
#ifdef AWL_HOST
    if (id < 0 || id > LastItem) return NULL;
    void* data = AllocateRingBufferSlot(&mapItemRecordPool);
    if (!data) return NULL;
    if (itemTable[id].category == 19) {
        ++static_cast<MapItemDataManager*>(self)->count;
    }
#else
    void* data = AllocateRingBufferSlot(mapItemRecordPool, "MapItemDataManager.cpp", 341);
    if (static_cast<s32>(itemTable[id].category) == 19) {
        ++Field<u32>(self, 4);
    }
#endif
    return new (data) MapItemData(id, room, position, rotation, expiry);
}
