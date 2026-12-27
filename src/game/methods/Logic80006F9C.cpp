#include "game/FrameEvents.h"
#include "game/Memory.h"
#include "dolphin/mtx.h"
#include "dolphin/types.h"

void* operator new(size_t, void*);

extern "C" {
extern u8 mapDropRecordPool[];
void* AllocateRingBufferSlot(void*, const char*, s32);
}

struct MapItemDrop {
    s32 id;
    s32 room;
    Vec position;
    u32 stamp;

    MapItemDrop(s32 id, s32 room, const Vec& position, s32 index)
        : id(id), room(room), position(position), stamp(gClock->ticks * 8 + index % 8) {}
};

extern "C" MapItemDrop* CreateMapDropRecord(void*, s32 id, s32 room, const Vec& position, s32 index) {
    if (!id) {
        return NULL;
    }
    void* data = AllocateRingBufferSlot(mapDropRecordPool, "MapItemDataManager.cpp", 374);
    return new (data) MapItemDrop(id, room, position, index);
}

struct ItemPool {
    u8 state[0x24];

    ItemPool();
    ~ItemPool();
};

static ItemPool items;
static ItemPool drops;
