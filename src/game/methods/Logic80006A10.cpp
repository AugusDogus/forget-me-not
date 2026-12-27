#include "game/Field.h"
#include "game/RingBuffer.h"
#include "dolphin/mtx.h"

struct ItemPoint {
    s32 id;
    s32 room;
    Vec position;
};

extern "C" {
extern RingBuffer mapDropRecordPool;
ItemPoint* GetMapDropRecord(void*, u32);

bool FindNearestMapDrop(void* self, Vec* out, s32 room, const Vec* point, f32 radius) {
    f32 best = radius * radius;
    bool found = false;
    // Retail leaves the output unspecified on failure. The caller ChooseMovingBirdAction
    // checks the return value before reading it.
#ifdef __MWERKS__
    Vec nearest;
#else
    Vec nearest = {};
#endif
    for (s32 i = 0; i < mapDropRecordPool.capacity; ++i) {
        ItemPoint* item = GetMapDropRecord(self, i);
        if (item && room == item->room) {
            f32 distance = PSVECSquareDistance(point, &item->position);
            if (!(distance > best)) {
                best = distance;
                nearest.x = item->position.x;
                nearest.y = item->position.y;
                nearest.z = item->position.z;
                found = true;
            }
        }
    }
    if (out) {
        out->x = nearest.x;
        out->y = nearest.y;
        out->z = nearest.z;
    }
    return found;
}
}
