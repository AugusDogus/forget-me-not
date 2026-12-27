#include "dolphin/types.h"

struct RingBuffer;
struct MapItemDataManager;

extern "C" {
bool FreeRingBufferSlot(RingBuffer*, u8*);
extern RingBuffer mapDropRecordPool;

void ReleaseMapDropRecord(MapItemDataManager*, u8* record) {
    FreeRingBufferSlot(&mapDropRecordPool, record);
}
}
