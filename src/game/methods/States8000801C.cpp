#include "game/Field.h"
#include "game/State.h"
#include "game/states/MapItemStates.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/FieldEvent.h"
#include "game/MapItemEntity.h"
#include "game/SaveGame.h"

struct ItemMessage : FieldEvent {};

extern "C" {
void ReleaseMapItemRecord(MapItemDataManager*, StoredMapItem*);
void ReleaseMapDropRecord(MapItemDataManager*, StoredDrop*);
s32 HandleMapItemRemovalMessage(MapItemActor*, const StateEvent*);
}

static void ReleaseRecord(MapItemEntity* item) {
    ReleaseMapItemRecord(&gSaveGame->mapItems, item->data);
}

static void ReleaseRecord(StoredItem* item) {
    ReleaseMapDropRecord(&gSaveGame->mapItems, item->data);
}

template <class Item> static bool RemovePendingItem(Item* item) {
    if (!item->field85 && !item->field84) return false;
    if (item->field84 && !item->field85) ReleaseRecord(item);
    delete item;
    return true;
}

template <class Item>
static s32 ReceiveItemMessage(Item* item, ItemMessage* message, StateEntry<MapItemStates, 5>* table) {
    StateEvent event = {static_cast<u32>(message->sender), message->kind};
    s32 result = HandleMapItemRemovalMessage(item, &event);
    if (result == 3) {
        return (item->*table[item->state].handlers[3])(&event);
    }
    if (item->field84) ReleaseRecord(item);
    if (item->field84 || item->field85) delete item;
    return result;
}

s32 MapItemEntity::BeginUpdate(u32) {
    if (RemovePendingItem(this)) return 1;
    if ((this->*mapItemStatesTable0[state].handlers[0])(NULL) == 0) {
        gTasks->UpdateQueue::Register(this, 0x1005);
    }
    return 0;
}

s32 MapItemEntity::Tick(u32) {
    (this->*mapItemStatesTable0[state].handlers[1])(NULL);
    return 0;
}

s32 MapItemEntity::EndUpdate(u32) {
    (this->*mapItemStatesTable0[state].handlers[2])(NULL);
    return 0;
}

s32 MapItemEntity::Receive(ItemMessage* message) {
    return ReceiveItemMessage(this, message, mapItemStatesTable0);
}

s32 StoredItem::BeginUpdate(u32) {
    if (RemovePendingItem(this)) return 1;
    (this->*mapItemStatesTable1[state].handlers[0])(NULL);
    gTasks->UpdateQueue::Register(this, 0x1005);
    return 0;
}

s32 StoredItem::Tick(u32) {
    (this->*mapItemStatesTable1[state].handlers[1])(NULL);
    return 0;
}

s32 StoredItem::EndUpdate(u32) {
    (this->*mapItemStatesTable1[state].handlers[2])(NULL);
    return 0;
}

s32 StoredItem::Receive(ItemMessage* message) {
    return ReceiveItemMessage(this, message, mapItemStatesTable1);
}
#else
extern "C" {
void ReleaseMapItemRecord(s32, s32);
void ReleaseMapDropRecord(s32, s32);
s32 HandleMapItemRemovalMessage(void*, void*);
void RegisterUpdateTask(s32, void*, s32);
extern s32 gSaveGame;
extern s32 gTasksAlias;

s32 TickMapItemEntity(MapItemStates* self, StateEvent* event) {
    (self->*mapItemStatesTable0[self->state].handlers[1])(event);
    return 0;
}

s32 EndMapItemEntityUpdate(MapItemStates* self, StateEvent* event) {
    (self->*mapItemStatesTable0[self->state].handlers[2])(event);
    return 0;
}

s32 BeginMapItemEntityUpdate(MapItemStates* self, StateEvent* event) {
    u8* value;

    if (Field<u8>(self, 0x85) != 0) {
        delete reinterpret_cast<Polymorphic<0x10>*>(self);
        return 1;
    }
    if (Field<u8>(self, 0x84) != 0) {
        ReleaseMapItemRecord(gSaveGame + 0x27E58, Field<s32>(self, 0xD0));
        delete reinterpret_cast<Polymorphic<0x10>*>(self);
        return 1;
    }
    if ((self->*mapItemStatesTable0[self->state].handlers[0])(event) == 0U) {
        value = reinterpret_cast<u8*>(self);
        if (self != NULL) {
            value = reinterpret_cast<u8*>(self) + 0xB8;
        }
        RegisterUpdateTask(gTasksAlias + 0x74, value, 0x1005);
    }
    return 0;
}

s32 ReceiveMapItemEntityMessage(MapItemStates* self, StateEvent* event) {
    s32 value;

    value = HandleMapItemRemovalMessage(self, event);
    if (value == 3) {
        return (self->*mapItemStatesTable0[self->state].handlers[3])(event);
    }
    if (Field<u8>(self, 0x84) != 0) {
        ReleaseMapItemRecord(gSaveGame + 0x27E58, Field<s32>(self, 0xD0));
    }
    if ((Field<u8>(self, 0x85) != 0) || (Field<u8>(self, 0x84) != 0)) {
        delete reinterpret_cast<Polymorphic<0x10>*>(self);
    }
    return value;
}

s32 BeginStoredItemUpdate(MapItemStates* self, StateEvent* event) {
    u8* value;

    if (Field<u8>(self, 0x85) != 0) {
        delete reinterpret_cast<Polymorphic<0x10>*>(self);
        return 1;
    }
    if (Field<u8>(self, 0x84) != 0) {
        ReleaseMapDropRecord(gSaveGame + 0x27E58, Field<s32>(self, 0xD0));
        delete reinterpret_cast<Polymorphic<0x10>*>(self);
        return 1;
    }
    (self->*mapItemStatesTable1[self->state].handlers[0])(event);
    value = reinterpret_cast<u8*>(self);
    if (self != NULL) {
        value = reinterpret_cast<u8*>(self) + 0xB8;
    }
    RegisterUpdateTask(gTasksAlias + 0x74, value, 0x1005);
    return 0;
}

s32 TickStoredItem(MapItemStates* self, StateEvent* event) {
    (self->*mapItemStatesTable1[self->state].handlers[1])(event);
    return 0;
}

s32 EndStoredItemUpdate(MapItemStates* self, StateEvent* event) {
    (self->*mapItemStatesTable1[self->state].handlers[2])(event);
    return 0;
}

s32 ReceiveStoredItemMessage(MapItemStates* self, StateEvent* event) {
    s32 value;

    value = HandleMapItemRemovalMessage(self, event);
    if (value == 3) {
        return (self->*mapItemStatesTable1[self->state].handlers[3])(event);
    }
    if (Field<u8>(self, 0x84) != 0) {
        ReleaseMapDropRecord(gSaveGame + 0x27E58, Field<s32>(self, 0xD0));
    }
    if ((Field<u8>(self, 0x85) != 0) || (Field<u8>(self, 0x84) != 0)) {
        delete reinterpret_cast<Polymorphic<0x10>*>(self);
    }
    return value;
}
}
#endif
