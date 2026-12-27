#ifndef GAME_MAP_ITEM_OBJECT_MANAGER_H
#define GAME_MAP_ITEM_OBJECT_MANAGER_H

#include "dolphin/types.h"
#include "game/FieldEvent.h"
#include "game/Singleton.h"

struct IdStack;
extern "C" void FreeMapItemIdStack(IdStack*);

struct IdStack {
    u32* entries;
    u32 count;

    IdStack() : entries(NULL), count(0) {}
    ~IdStack() { FreeMapItemIdStack(this); }
};

// Drops are identified by their 32-bit save stamps.
struct MapDropSlot {
    s32 id;
    u32 item;
};

struct MapItemMessage : FieldEvent {
    explicit MapItemMessage(s32 kind) : FieldEvent(-1, kind, 0x13B) { type = 5; }
};

struct MapItemObjectManager;
extern MapItemObjectManager* gMapItemObjects;

struct MapItemObjectManager : Singleton<MapItemObjectManager, &gMapItemObjects> {
    IdStack ids;
    MapDropSlot slots[24];

    MapItemObjectManager();
    ~MapItemObjectManager();
};

#endif
