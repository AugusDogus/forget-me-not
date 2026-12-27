#include "game/Field.h"

extern "C" {
s32 CountFreeRingBufferSlots(void*);
extern u8 mapItemRecordPool[];
extern u8 mapDropRecordPool[];

bool HasFreeMapItemSlot() {
    return CountFreeRingBufferSlots(mapItemRecordPool) != 0;
}

bool HasFreeMapDropSlot() {
    return CountFreeRingBufferSlots(mapDropRecordPool) != 0;
}
}
