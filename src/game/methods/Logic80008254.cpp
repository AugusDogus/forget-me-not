#include "game/State.h"
#include "game/FrameEvents.h"
#include "game/Directions.h"

#ifdef AWL_HOST
#include "game/FieldEvent.h"
#include "game/MapItemEntity.h"
#include "game/MessagePlayer.h"

extern "C" {
extern ConversationWindow* gDialogTask;
s32 SendActorMessage(FieldEvent*);

void EnterMapItemState(MapItemEntity* self, s32 state) {
    self->state = state;
    (self->*mapItemStatesTable0[state].enter)();
}

void EnterStoredItemState(StoredItem* self, s32 state) {
    self->state = state;
    (self->*mapItemStatesTable1[state].enter)();
}
}

s32 MapItemStates::CheckMapItemLanding(StateEvent*) {
    MapItemEntity* item = static_cast<MapItemEntity*>(this);
    if (item->motion.active) EnterMapItemState(item, 0);
    return 0;
}

s32 MapItemStates::CheckMapItemExpiry(StateEvent*) {
    MapItemEntity* item = static_cast<MapItemEntity*>(this);
    if (item->data->expiry <= *gClock) EnterMapItemState(item, 2);
    return 0;
}

s32 MapItemStates::FinishMapItemDialogue(StateEvent*) {
    if (gDialogTask->dialog.status == DialogContents::Idle) {
        FieldEvent reply(1, 28, id);
        SendActorMessage(&reply);
        EnterMapItemState(static_cast<MapItemEntity*>(this), 0);
    }
    return 0;
}

s32 MapItemStates::FinishMapDropDialogue(StateEvent*) {
    if (gDialogTask->dialog.status == DialogContents::Idle) {
        FieldEvent reply(1, 28, id);
        SendActorMessage(&reply);
        EnterStoredItemState(static_cast<StoredItem*>(this), 0);
    }
    return 0;
}
#else
struct ItemHandle {
    u32 field00;
    s32 id;
};

struct ItemData {
    s32 id;
    u8 field04[0x1C];
    GameTime time;
};

struct ItemDialog {
    u8 field00[0x48];
    s32 status;
};

struct ItemMessage {
    s32 sender;
    s32 kind;
    void* data;
    s32 item;
    s32 target;
    s32 group;
    s32 field18;
    s32 field1C;
    Vec position;
    f32 radius;

    ItemMessage(s32 sender, s32 kind, s32 item, s32 target)
        : sender(sender), kind(kind), data(NULL), item(item), target(target), group(-1),
          field18(-1), field1C(0), position(origin), radius(0.0f) {}

    virtual ~ItemMessage() {}
};

struct ItemStates {
    u8 field00[0x14];
    ItemHandle* handle;
    u8 field18[0xB8];
    ItemData* data;
    s32 state;
    u8 fieldD8[0x2C];
    bool active;
};

extern "C" {
extern StateEntry<ItemStates, 5> lbl_802973B0[];
extern StateEntry<ItemStates, 5> lbl_80297608[];
extern ItemDialog* gDialogTask;
s32 SendActorMessage(ItemMessage*);

void EnterMapItemState(ItemStates* self, s32 state) {
    self->state = state;
    (self->*lbl_802973B0[state].enter)();
}

void CheckMapItemLanding(ItemStates* self) {
    if (self->active) {
        self->state = 0;
        (self->*lbl_802973B0[0].enter)();
    }
}

void CheckMapItemExpiry(ItemStates* self) {
    if (self->data->time <= *gClock) {
        self->state = 2;
        (self->*lbl_802973B0[2].enter)();
    }
}

void FinishMapItemDialogue(ItemStates* self) {
    if (gDialogTask->status == 0) {
        {
            ItemMessage reply(self->handle->id, 28, 0, 1);
            SendActorMessage(&reply);
        }
        self->state = 0;
        (self->*lbl_802973B0[0].enter)();
    }
}

void EnterStoredItemState(ItemStates* self, s32 state) {
    self->state = state;
    (self->*lbl_80297608[state].enter)();
}

void FinishMapDropDialogue(ItemStates* self) {
    if (gDialogTask->status == 0) {
        {
            ItemMessage reply(self->handle->id, 28, 0, 1);
            SendActorMessage(&reply);
        }
        self->state = 0;
        (self->*lbl_80297608[0].enter)();
    }
}
}
#endif
