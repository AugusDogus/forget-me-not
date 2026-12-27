#include "game/Task.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "dolphin/mtx.h"
#include "game/GameTime.h"
#include "game/Directions.h"

#ifdef AWL_HOST
#include "game/MapItemEntity.h"
#include "game/MapItemObjectManager.h"
#include "game/SaveGame.h"
#include "game/Scene.h"

extern "C" {
StoredDrop* GetMapDropRecord(MapItemDataManager*, u32);
StoredMapItem* CreateMapItemRecord(void*, s32, s32, const Vec&, const Vec&);
StoredMapItem* CreateTimedMapItemRecord(void*, s32, s32, const Vec&, const Vec&, const GameTime&);
StoredDrop* CreateMapDropRecord(void*, s32, s32, const Vec&, s32);

void SpawnRoomMapDrops() {
    for (u32 i = 0; i < 24; ++i) {
        StoredDrop* data = GetMapDropRecord(&gSaveGame->mapItems, i);
        if (data && data->room == gSceneController->currentMode) {
            SpawnMapDropActor(data);
        }
    }
}

void SpawnMapItem(void*, s32 id, s32 room, const Vec* position, const Vec* rotation) {
    SpawnMapItemActor(CreateMapItemRecord(&gSaveGame->mapItems, id, room, *position, *rotation));
}

void SpawnTimedMapItem(void*, s32 id, s32 room, const Vec* position, const Vec* rotation,
                       const GameTime* expiry) {
    SpawnMapItemActor(CreateTimedMapItemRecord(&gSaveGame->mapItems, id, room, *position, *rotation, *expiry));
}

u32 SpawnMapDrop(void*, s32 id, s32 room, const Vec* position, s32 index) {
    StoredDrop* data = CreateMapDropRecord(&gSaveGame->mapItems, id, room, *position, index);
    SpawnMapDropActor(data);
    return data ? data->stamp : 0;
}
}
#else
struct MapItemBase {
    u8 data[0x88];
};

struct MapItemObject : MapItemBase, Task {};

extern "C" {
extern u8* gSaveGame;
extern void* gSceneController;
extern u8 lbl_802E8E9C[];
void* GetMapDropRecord(void*, u32);
MapItemObject* ConstructStoredItem(void*, s16, void*);
MapItemObject* AllocateRingBufferSlot(void*, const char*, s32);

void SpawnRoomMapDrops() {
    u32 i;
    void* manager = gSaveGame + 0x27E58;
    TaskManager* tasks = gTasks;
    void* data;
    s32 room = Field<s32>(gSceneController, 0x68);
    for (i = 0; i < 24; ++i) {
        data = GetMapDropRecord(manager, i);
        if (data) {
            if (room == Field<s32>(data, 4)) {
                MapItemObject* object = AllocateRingBufferSlot(lbl_802E8E9C, "MapItemObjectManager.cpp", 88);
                if (object) {
                    object = ConstructStoredItem(object, 1, data);
                }
                tasks->Register(object, 0xD000);
            }
        }
    }
}

extern u8 mapItemObjectPool[];
void* CreateMapItemRecord(void*, s32, s32, const Vec*, const Vec*);
MapItemObject* ConstructMapItemEntity(void*, s16, void*);

void SpawnMapItem(void*, s32 id, s32 room, const Vec* position, const Vec* rotation) {
    void* data = CreateMapItemRecord(gSaveGame + 0x27E58, id, room, position, rotation);
    MapItemObject* object = AllocateRingBufferSlot(mapItemObjectPool, "MapItemObjectManager.cpp", 98);
    if (object) {
        object = ConstructMapItemEntity(object, 1, data);
    }
    gTasks->Register(object, 0xD000);
}

void* CreateTimedMapItemRecord(void*, s32, s32, const Vec*, const Vec*, const GameTime*);

void SpawnTimedMapItem(void*, s32 id, s32 room, const Vec* position, const Vec* rotation,
                 const GameTime* expiry) {
    void* data = CreateTimedMapItemRecord(gSaveGame + 0x27E58, id, room, position, rotation, expiry);
    MapItemObject* object = AllocateRingBufferSlot(mapItemObjectPool, "MapItemObjectManager.cpp", 106);
    if (object) {
        object = ConstructMapItemEntity(object, 1, data);
    }
    gTasks->Register(object, 0xD000);
}

void* CreateMapDropRecord(void*, s32, s32, const Vec*, s32);

u32 SpawnMapDrop(void*, s32 id, s32 room, const Vec* position, s32 index) {
    void* data = CreateMapDropRecord(gSaveGame + 0x27E58, id, room, position, index);
    MapItemObject* object = AllocateRingBufferSlot(lbl_802E8E9C, "MapItemObjectManager.cpp", 114);
    if (object) {
        object = ConstructStoredItem(object, 1, data);
    }
    gTasks->Register(object, 0xD000);
    return Field<u32>(data, 0x14);
}
}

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

void RequestMapItemDespawn() {
    MapItemMessage message(38);
    SendActorMessage(&message);
}
}
