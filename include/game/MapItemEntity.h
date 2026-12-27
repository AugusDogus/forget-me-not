#ifndef GAME_MAP_ITEM_ENTITY_H
#define GAME_MAP_ITEM_ENTITY_H

#include "game/StoredMapItem.h"
#include "game/states/MapItemStates.h"

struct GplInstance;

struct ItemMotion {
    Vec position;
    Vec velocity;
    Vec offset;
    f32 speed;
    bool active;
    s32 field2C, field30;

    ItemMotion()
        : position(origin), velocity(origin), offset(origin), speed(0.2f), active(true),
          field2C(0), field30(0) {}
};

struct MapItemEntity : MapItemStates {
    StoredMapItem* data;
    s32 blinkFrames;
    ItemMotion motion;
    GplInstance* model;
    bool hidden;

    explicit MapItemEntity(StoredMapItem*);
    virtual ~MapItemEntity();
    virtual s32 LateUpdate(u32);
    virtual s32 Draw(u32);
    virtual s32 BeginUpdate(u32);
    virtual s32 Tick(u32);
    virtual s32 EndUpdate(u32);
    virtual void GetTarget(TargetId*);
    virtual s32 Receive(ItemMessage*);
    static void operator delete(void*);
};

struct StoredItem : MapItemStates {
    StoredDrop* data;
    GplInstance* model;

    explicit StoredItem(StoredDrop*);
    virtual ~StoredItem();
    virtual s32 LateUpdate(u32);
    virtual s32 Draw(u32);
    virtual s32 BeginUpdate(u32);
    virtual s32 Tick(u32);
    virtual s32 EndUpdate(u32);
    virtual void GetTarget(TargetId*);
    virtual s32 Receive(ItemMessage*);
    static void operator delete(void*);
};

void SpawnMapItemActor(StoredMapItem*);
void SpawnMapDropActor(StoredDrop*);

#endif
