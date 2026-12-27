#include "game/MapItemData.h"
#include "game/Field.h"
#include "game/MapItemActor.h"
#include "game/SaveDataManager.h"
#include "game/states/MapItemStates.h"

#ifdef AWL_HOST
#include "game/MapItemEntity.h"
#include "game/MapItemObjectManager.h"
#include "game/RuntimeState.h"
#else
struct ItemMotion {
    Vec position;
    Vec velocity;
    Vec acceleration;
    f32 speed;
    bool stopped;
    s32 frame;
    s32 duration;
};

struct GroundItem;

struct MapItemEntity : MapItemActor, TaskLinks {
    GroundItem* data;
    s32 state;
    s32 fieldD8;
    ItemMotion motion;
};

struct IdStack {
    u32* entries;
    u32 count;
};

struct MapDropSlot {
    s32 actorId;
    s32 dropId;
};

struct MapItemObjectManager {
    IdStack ids;
    MapDropSlot slots[24];
};
#endif

extern "C" {
void WriteMapItemData(void*, SaveStream*);
void ReadMapItemData(void*, SaveStream*);
MapDropSlot* FindFreeMapDropSlot(void*, MapDropSlot*, u32);
s32 BindMapDropSlot(void*, MapDropSlot*, s32);
void ClearMapDropSlotById(void*, MapDropSlot*, u32, s32);
void AdvanceStoredItemState(MapItemStates*);
s32 SetActorPosition(ItemGroup59&, const Vec*);
void StepItemMotionToGround(ItemMotion*);

}

void MapItemDataManager::Transfer(void* out) {
    SaveStream* stream = static_cast<SaveStream*>(out);
    if (stream->mode != SaveStream::Read) {
        WriteMapItemData(this, stream);
    } else {
        ReadMapItemData(this, stream);
    }
}

extern "C" {
void GetMapItemEntityTarget(MapItemEntity* self, TargetId* target) {
    s32 index;
    switch (self->state) {
    default:
    case 2:
        index = 0x2F;
        break;
    case 1:
        index = 0x2E;
        break;
    case 3:
    case 0:
        index = 0x2D;
        break;
    }
    target->kind = 0x19;
    target->index = index;
}

s32 IsCalfKind(s32 kind) {
    switch (kind) {
    case 4:
    case 5:
    case 10:
    case 11:
    case 16:
    case 17:
    case 22:
    case 23:
        return 1;
    default:
        return 0;
    }
}

s32 IsYoungCattleKind(u32 kind) {
    switch (kind) {
    case 2:
    case 3:
    case 8:
    case 9:
    case 14:
    case 15:
    case 20:
    case 21:
        return 1;
    default:
        return 0;
    }
}

s32 SpouseIndex(s32 actor) {
    switch (actor) {
    case 2:
        return 0;
    case 3:
        return 1;
    case 4:
        return 2;
    default:
        return -1;
    }
}

s32 ReserveMapDropActorId(MapItemObjectManager* manager, s32 dropId) {
    return BindMapDropSlot(manager, FindFreeMapDropSlot(manager, manager->slots, 24), dropId);
}

void ReleaseMapDropActorId(MapItemObjectManager* manager, s32 actorId) {
    ClearMapDropSlotById(manager, manager->slots, 24, actorId);
}

void FreeMapItemIdStack(IdStack* stack) {
    delete[] stack->entries;
    stack->entries = NULL;
}

s32 AwaitMapDropDialogueTrigger(MapItemStates* self, const StateEvent* event) {
    if (event->kind != 28) {
        return 3;
    }
    AdvanceStoredItemState(self);
    return 0;
}

s32 UpdateMapItemMotion(MapItemEntity* self, StateEvent*) {
    StepItemMotionToGround(&self->motion);
    SetActorPosition(*self, &self->motion.position);
    return 0;
}

s32 SetMenuItemSelection(void* state, s32 item, s32 quantity) {
#ifdef AWL_HOST
    RuntimeState* menu = static_cast<RuntimeState*>(state);
    menu->field38 = item;
    menu->field30 = quantity;
#else
    Field<s32>(state, 0x38) = item;
    Field<s32>(state, 0x30) = quantity;
#endif
    return 1;
}

void* GetMenuItemSelection(void* state, s32* item, s32* quantity) {
#ifdef AWL_HOST
    const RuntimeState* menu = static_cast<RuntimeState*>(state);
    *item = menu->field38;
    *quantity = menu->field30;
#else
    *item = Field<s32>(state, 0x38);
    *quantity = Field<s32>(state, 0x30);
#endif
    return state;
}
}
