#include "game/Singleton.h"
#include "dolphin/types.h"
#include "game/Task.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "dolphin/mtx.h"

#ifdef AWL_HOST
#include "game/MapItemEntity.h"
#include "game/MapItemObjectManager.h"
#include "game/ObjectPool.h"
#include <new>
#include "game/SaveGame.h"
#include "game/Scene.h"
typedef ObjectPool ItemPool;
#else
struct ItemPool {
    u8 state[0x24];

    ItemPool();
    ~ItemPool();
};
#endif

static ItemPool items;
static ItemPool drops;
static ItemPool models;

struct IdStack;
extern "C" {
#ifndef AWL_HOST
void InitializeRingBuffer(void*, void*, u32, u32, u32);
void ReleaseRingBufferStorage(void*);
#endif
s32 GetItemModelSize();
void InitializeMapItemIdStack(IdStack*, u32*);
void FreeMapItemIdStack(IdStack*);
void PushMapItemId(IdStack*, u32);
void InitializeMapDropSlots(void*, void*, u32, s32);
}

#ifndef AWL_HOST
struct IdStack {
    u32* entries;
    u32 count;

    IdStack() : entries(NULL), count(0) {}

    ~IdStack() {
        FreeMapItemIdStack(this);
    }
};

struct MapItemObjectManager;
extern MapItemObjectManager* gMapItemObjects;

struct MapItemObjectManager : Singleton<MapItemObjectManager, &gMapItemObjects> {
    IdStack ids;
    u8 slots[24 * 8];

    MapItemObjectManager();
    ~MapItemObjectManager();
};
#endif

MapItemObjectManager::MapItemObjectManager()
    : Singleton<MapItemObjectManager, &gMapItemObjects>(this) {
#ifdef AWL_HOST
    InitializeRingBuffer(&items, NULL, 300, sizeof(MapItemEntity), NULL);
    InitializeRingBuffer(&drops, NULL, 24, sizeof(StoredItem), NULL);
#else
    InitializeRingBuffer(&items, NULL, 300, 0x12C, 0);
    InitializeRingBuffer(&drops, NULL, 24, 0xF0, 0);
#endif
    InitializeRingBuffer(&models, NULL, 324, GetItemModelSize(), 0);
    InitializeMapItemIdStack(&ids, NULL);
    for (u32 i = 0; i < 300; ++i) {
        PushMapItemId(&ids, i + 0x535);
    }
    InitializeMapDropSlots(this, slots, 24, 0x72A);
}

MapItemObjectManager::~MapItemObjectManager() {
    ReleaseRingBufferStorage(&drops);
    ReleaseRingBufferStorage(&items);
    ReleaseRingBufferStorage(&models);
}

#ifdef AWL_HOST
void SpawnMapItemActor(StoredMapItem* data) {
    if (data) {
        if (void* slot = AllocateRingBufferSlot(&items)) {
            gTasks->Scheduler::Schedule(new (slot) MapItemEntity(data), 0xD000);
        }
    }
}

void SpawnMapDropActor(StoredDrop* data) {
    if (data) {
        if (void* slot = AllocateRingBufferSlot(&drops)) {
            gTasks->Scheduler::Schedule(new (slot) StoredItem(data), 0xD000);
        }
    }
}

extern "C" {
StoredMapItem* GetMapItemRecord(MapItemDataManager*, u32);
void ReleaseMapItemRecord(MapItemDataManager*, StoredMapItem*);

void SpawnRoomMapItems() {
    MapItemDataManager* manager = &gSaveGame->mapItems;
    GameTime now = *gClock;
    for (u32 i = 0; i < items.capacity; ++i) {
        StoredMapItem* item = GetMapItemRecord(manager, i);
        if (item) {
            if (item->expiry <= now) {
                ReleaseMapItemRecord(manager, item);
            } else if (item->room == gSceneController->currentMode) {
                SpawnMapItemActor(item);
            }
        }
    }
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
extern u8 mapItemObjectPool[];
void* GetMapItemRecord(void*, u32);
void ReleaseMapItemRecord(void*, void*);
MapItemObject* ConstructMapItemEntity(void*, s16, void*);
MapItemObject* AllocateRingBufferSlot(void*, const char*, s32);

void SpawnRoomMapItems() {
    void* data;
    void* manager = gSaveGame + 0x27E58;
    TaskManager* tasks = gTasks;
    s32 room = Field<s32>(gSceneController, 0x68);
    u32 i;
    GameTime now = *gClock;
    for (i = 0; i < 300; ++i) {
        data = GetMapItemRecord(manager, i);
        if (data) {
            if (Field<GameTime>(data, 0x20) <= now) {
                ReleaseMapItemRecord(manager, data);
            } else if (room == Field<s32>(data, 4)) {
                MapItemObject* object = AllocateRingBufferSlot(mapItemObjectPool, "MapItemObjectManager.cpp", 70);
                if (object) {
                    object = ConstructMapItemEntity(object, 1, data);
                }
                tasks->Register(object, 0xD000);
            }
        }
    }
}
}
#endif

#ifdef AWL_HOST
#include "game/Memory.h"
#include "sdk/world.h"

MapItemObjectManager* AwlCreateWorldItems() {
    return new ("SceneWorldMap.cpp", 136) MapItemObjectManager;
}

void AwlDestroyWorldItems(MapItemObjectManager* object) {
    delete object;
}
#endif
