#include "game/FrameEvents.h"
#include "game/Memory.h"
#include "dolphin/mtx.h"
#include "dolphin/types.h"

void* operator new(size_t, void*);

#ifdef AWL_HOST
#include "game/Item.h"
#include "game/ObjectPool.h"
#include "game/StoredMapItem.h"
static ObjectPool items;
static ObjectPool drops;
#else
extern "C" {
extern u8 mapDropRecordPool[];
void* AllocateRingBufferSlot(void*, const char*, s32);
}
#endif

#ifdef AWL_HOST
typedef StoredDrop MapItemDrop;
#else
struct MapItemDrop {
    s32 id;
    s32 room;
    Vec position;
    u32 stamp;

    MapItemDrop(s32 id, s32 room, const Vec& position, s32 index)
        : id(id), room(room), position(position), stamp(gClock->ticks * 8 + index % 8) {}
};
#endif

extern "C" MapItemDrop* CreateMapDropRecord(void*, s32 id, s32 room, const Vec& position, s32 index) {
    if (!id) {
        return NULL;
    }
#ifdef AWL_HOST
    if (id < 0 || id > LastItem) return NULL;
    void* data = AllocateRingBufferSlot(&drops);
    if (!data) {
        return NULL;
    }
#else
    void* data = AllocateRingBufferSlot(mapDropRecordPool, "MapItemDataManager.cpp", 374);
#endif
    return new (data) MapItemDrop(id, room, position, index);
}

#ifndef AWL_HOST
struct ItemPool {
    u8 state[0x24];

    ItemPool();
    ~ItemPool();
};

static ItemPool items;
static ItemPool drops;
#endif
