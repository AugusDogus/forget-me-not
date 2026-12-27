#include "dolphin/types.h"
#include "game/Directions.h"
#include "game/Memory.h"

#ifdef AWL_HOST
#include "game/MapItemObjectManager.h"
#include "game/ObjectPool.h"
extern "C" {
extern ObjectPool lbl_802E8ECC;
void* AllocateMapItemModel() {
    return AllocateRingBufferSlot(&lbl_802E8ECC);
}
}
typedef MapDropSlot Slot;

extern "C" s32 FindMapDropActorId(MapItemObjectManager* self, u32 item) {
    Slot* slot = self->slots;
#else
extern "C" {
void* AllocateRingBufferSlot(void*, const char*, s32);
extern u8 lbl_802E8ECC[];

void* AllocateMapItemModel() {
    return AllocateRingBufferSlot(lbl_802E8ECC, "MapItemObjectManager.cpp", 138);
}
}

struct Slot {
    s32 id;
    void* item;
};

extern "C" s32 FindMapDropActorId(u8* self, void* item) {
    Slot* slot = reinterpret_cast<Slot*>(self + 8);
#endif
    for (u32 i = 0; i < 24; ++i, ++slot) {
        if (slot->item == item) {
            return slot->id;
        }
    }
    return -1;
}

#ifndef AWL_HOST
struct MapItemMessage {
    s32 sender;
    s32 event;
    s32 field08;
    s32 field0C;
    s32 target;
    s32 group;
    s32 field18;
    s32 field1C;
    Vec position;
    f32 radius;

    MapItemMessage(s32 type)
        : sender(0x13B), event(type), field08(0), field0C(0), target(-1), group(5), field18(-1),
          field1C(0), position(origin), radius(0.0f) {}

    virtual ~MapItemMessage() {}
};
#endif

extern "C" {
s32 SendActorMessage(void*);

void RequestRestrictedMapItemDespawn() {
    MapItemMessage message(39);
    SendActorMessage(&message);
}
}

extern "C" Slot* FindFreeMapDropSlot(void*, Slot* slots, u32 count) {
    for (u32 i = 0; i < count; ++i, ++slots) {
        if (!slots->item) {
            return slots;
        }
    }
    return NULL;
}

#ifndef AWL_HOST
struct IdStack {
    u32* entries;
    u32 count;
};
#endif

extern "C" void InitializeMapItemIdStack(IdStack* self, u32* entries) {
    if (!entries) {
        self->entries = new ("Stack.h", 39) u32[300];
    } else {
        self->entries = entries;
    }
    self->count = 0;
}

extern "C" void PushMapItemId(IdStack* self, u32 id) {
    self->entries[self->count] = id;
    ++self->count;
}
