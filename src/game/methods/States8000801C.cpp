#include "game/Field.h"
#include "game/State.h"
#include "game/states/MapItemStates.h"
#include "game/Virtual.h"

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
