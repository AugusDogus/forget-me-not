#include "game/SaveGame.h"

struct RingBuffer;
struct GplInstance;
struct MapItemObjectManager;

extern "C" {
void InitializeRingBuffer(RingBuffer*, u8**, u32, u32, u8*);
bool FreeRingBufferSlot(RingBuffer*, void*);
extern RingBuffer mapItemRecordPool;
extern RingBuffer mapDropRecordPool;
extern RingBuffer lbl_802E8ECC;

}

MapItemDataManager::MapItemDataManager() : count(0) {
    InitializeRingBuffer(&mapItemRecordPool, NULL, 300, 0x28, NULL);
    InitializeRingBuffer(&mapDropRecordPool, NULL, 24, 0x18, NULL);
}

extern "C" {
void ReleaseMapItemModel(MapItemObjectManager*, GplInstance* model) {
    FreeRingBufferSlot(&lbl_802E8ECC, model);
}

void ReleaseMapDropModel(MapItemObjectManager*, GplInstance* model) {
    FreeRingBufferSlot(&lbl_802E8ECC, model);
}

}

SavedFlag::SavedFlag() : value(false) {}

extern "C" {
s32 IsFemaleAnimalKind(s32 kind) {
    switch (kind) {
    case 27:
    default:
        return 0;
    case 1:
    case 3:
    case 5:
    case 7:
    case 9:
    case 11:
    case 13:
    case 15:
    case 17:
    case 19:
    case 21:
    case 23:
    case 26:
        return 1;
    }
}
}
