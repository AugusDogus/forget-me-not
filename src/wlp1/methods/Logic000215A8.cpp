#include "game/Field.h"
#include "game/Task.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "wlp1/OrderScreen.h"

namespace OrderChoices {
extern "C" {
extern Agc orderGraphics;
bool IsOrderSelectionSlotActive(const ::OrderSelection*, u16);
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
bool IsDialogueWindowActive();

void RegisterOrderMenuWidgets(OrderMenu* self) {
    TaskManager* tasks = gTasks;
    QueueMenuBlending(tasks);
    QueueMenuAgcPass(tasks);
    self->choices.Register(tasks);
    self->quantity.Register(tasks);
    if (!self->choices.active && !self->quantity.enabled && !IsDialogueWindowActive()) {
        self->cursor.Register(tasks);
    }
    self->itemSlot.Register(tasks);
    self->named.Register(tasks);
    for (s32 i = 0; i < 3; ++i) {
        self->models[i].Register(tasks);
    }
    self->product.Register(tasks);
    self->alternate.Register(tasks);
    self->moneyCounter.Register(tasks);
    self->first.Register(tasks);
    self->second.Register(tasks);
    self->background.Register(tasks);
}

void RefreshOrderMenuSlots(OrderMenu* self) {
    const ::OrderSelection& active = self->active;
    if (active.data.purchase != OrderList::NoKind) {
        self->itemSlot.SetItem(&active, &orderGraphics);
    } else {
        self->itemSlot.Clear(&orderGraphics);
    }
    if (active.data.service.slot != -1) {
        self->named.SetItem(&active, &orderGraphics);
    } else {
        self->named.Clear(&orderGraphics);
    }
    for (u16 i = 0; i < 3; ++i) {
        if (IsOrderSelectionSlotActive(&active, i)) {
            self->models[i].SetItem(active.slots[i].item, active.slots[i].quantity, &orderGraphics);
        } else {
            self->models[i].Clear(&orderGraphics);
        }
    }
    if (active.data.flags) {
        for (s32 i = 0; i < 4; ++i) {
            if (active.data.flags & (1 << i)) {
                self->product.SetItem(i, &orderGraphics);
                break;
            }
        }
    } else {
        self->product.Clear(&orderGraphics);
    }
    if (active.data.sale.slot != -1) {
        self->alternate.SetItem(&active, &orderGraphics);
    } else {
        self->alternate.Clear(&orderGraphics);
    }
}
}
} // namespace OrderChoices
#else
struct Agc;

struct InventoryData {
    u8 data[0x1B];
    s8 alternate;
    u8 name[0x10];
    s8 named;
    u8 flags;
    u8 item;
    u8 state[9];
    u16 products;
    u8 tail[2];
};

struct Inventory : virtual InventoryData {
    u8 state[0x24];
    virtual ~Inventory();
};

struct InventoryWidget : VirtualSlots<4, 0x18> {
    virtual void Register(void* tasks) = 0;
};

struct SlotView : VirtualSlots<0, 0x18> {
    virtual void Register(void* tasks) = 0;
};

struct ItemSlotView : SlotView {
    virtual void Set(InventoryData* item, Agc* resource) = 0;
    virtual void Clear(Agc* resource) = 0;
};

struct ModelSlotView {
    virtual ~ModelSlotView();
    virtual void Init(Agc*, s32 index);
    virtual void SetPosition(const void*);
    virtual void SetDepth(f32);
    virtual void Register(void* tasks);
    virtual void Set(s32 id, s16 quantity, Agc* resource);
    virtual void Clear(Agc* resource);
    u8 data[0x798];
};

struct ProductSlotView : SlotView {
    virtual void Set(s32 id, Agc* resource) = 0;
    virtual void Clear(Agc* resource) = 0;
};

struct InventoryViews {
    u8 prefix[0x21C];
    Inventory inventory;
    u8 data[0x1294];
    ModelSlotView models[3];
};

extern "C" {
extern Agc orderGraphics;
s32 GetOrderSelectionItem(void*, u16);
s16 GetOrderSelectionQuantity(void*, u16);
bool IsOrderSelectionSlotActive(void*, u16);
void QueueMenuBlending(void*);
void QueueMenuAgcPass(void*);
bool IsDialogueWindowActive(void*);
}

extern "C" void RegisterOrderMenuWidgets(InventoryViews* self) {
    void* tasks = gTasks;
    QueueMenuBlending(tasks);
    QueueMenuAgcPass(tasks);
    Field<InventoryWidget>(self, 0x3CF8).Register(tasks);
    Field<InventoryWidget>(self, 0x402C).Register(tasks);
    if (!Field<u8>(self, 0x3FD0) && !Field<u8>(self, 0x4560) &&
        !IsDialogueWindowActive(Field<void*>(self, 0x4C))) {
        Field<InventoryWidget>(self, 0x3924).Register(tasks);
    }
    Field<ItemSlotView>(self, 0x720).Register(tasks);
    Field<ItemSlotView>(self, 0xE78).Register(tasks);
    for (s32 i = 0; i < 3; ++i) {
        self->models[i].Register(tasks);
    }
    Field<ProductSlotView>(self, 0x2BEC).Register(tasks);
    Field<ItemSlotView>(self, 0x3288).Register(tasks);
    Field<InventoryWidget>(self, 0x3BA8).Register(tasks);
    Field<InventoryWidget>(self, 0x478).Register(tasks);
    Field<InventoryWidget>(self, 0x5CC).Register(tasks);
    Field<InventoryWidget>(self, 0x324).Register(tasks);
}

extern "C" void RefreshOrderMenuSlots(InventoryViews* self) {
    if (self->inventory.item != 31) {
        Field<ItemSlotView>(self, 0x720).Set(&self->inventory, &orderGraphics);
    } else {
        Field<ItemSlotView>(self, 0x720).Clear(&orderGraphics);
    }
    if (self->inventory.named != -1) {
        Field<ItemSlotView>(self, 0xE78).Set(&self->inventory, &orderGraphics);
    } else {
        Field<ItemSlotView>(self, 0xE78).Clear(&orderGraphics);
    }
    for (s32 i = 0; i < 3; ++i) {
        if (IsOrderSelectionSlotActive(&self->inventory, i)) {
            self->models[i].Set(GetOrderSelectionItem(&self->inventory, i), GetOrderSelectionQuantity(&self->inventory, i),
                                &orderGraphics);
        } else {
            self->models[i].Clear(&orderGraphics);
        }
    }
    u16 mask = self->inventory.products;
    if (mask) {
        for (s32 i = 0; i < 4; ++i) {
            if (mask & (1 << i)) {
                Field<ProductSlotView>(self, 0x2BEC).Set(i, &orderGraphics);
                break;
            }
        }
    } else {
        Field<ProductSlotView>(self, 0x2BEC).Clear(&orderGraphics);
    }
    if (self->inventory.alternate != -1) {
        Field<ItemSlotView>(self, 0x3288).Set(&self->inventory, &orderGraphics);
    } else {
        Field<ItemSlotView>(self, 0x3288).Clear(&orderGraphics);
    }
}
#endif
