#include "game/Field.h"
#include "game/ScreenEffect.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "wlp1/OrderScreen.h"

namespace OrderChoices {
extern "C" {
extern u8 padCopyStatus[];
bool HandleOrderChoiceInput(OrderMenu*, u32, u32);
bool HandleOrderQuantityInput(OrderMenu*, u32, u32);
void AdjustEventMoneyBalance(void*, s32);

s32 UpdateOrderMenuInput(OrderMenu* self) {
    const u32 repeat = Field<u32>(padCopyStatus, 0xC);
    const u32 pressed = Field<u32>(padCopyStatus, 8);
    self->Dispatch();
    const bool handled = self->HandleInput(repeat, pressed);
    if ((self->depth || !handled) && HandleOrderQuantityInput(self, repeat, pressed) &&
        HandleOrderChoiceInput(self, repeat, pressed)) {
        HandleOrderMenuNavigation(self, repeat, pressed);
    }
    return 0;
}

s32 FinishOrderMenuExit(OrderMenu* self) {
    if (gScreenEffects->fade.IsFading()) return 0;
    RefreshOrderMenuBalance(self);
    gSaveGame->orderSelection = self->active;
    gSaveGame->money.amount = self->balance.amount;
    gRuntimeState->field04 = self->next.scene;
    gRuntimeState->field08 = self->next.mode;
    gRuntimeState->field0C = self->next.field08;
    gRuntimeState->coordinates.x = self->next.timer;
    gRuntimeState->coordinates.y = self->next.field10;
    gRuntimeState->coordinates.z = self->next.field14;
    self->finished = true;
    self->mode = 6;
    return 1;
}

void InitializeOrderMenuBalance(OrderMenu* self) {
    RefreshOrderMenuSlots(self);
    self->initialBalance.amount = gSaveGame->money.amount;
    // The saved balance already includes deductions for orders still on this form.
    AdjustEventMoneyBalance(&self->initialBalance, -CalculateOrderBalanceDelta(self));
    RefreshOrderMenuBalance(self);
}

s32 CalculateOrderBalanceDelta(OrderMenu* self) {
    s32 total = 0;
    if (self->itemSlot.occupied) total -= self->itemSlot.value;
    if (self->named.occupied) total -= self->named.value;
    for (s32 i = 0; i < 3; ++i) {
        if (self->models[i].occupied) total -= self->models[i].value;
    }
    if (self->product.occupied) total -= self->product.value;
    return total;
}
}
} // namespace OrderChoices
#else
struct InventoryInput : VirtualSlots<0, 0x14> {
    virtual void Update() = 0;
    virtual u8 HandleInput(u32 pressed, u32 buttons) = 0;
};

struct InventoryBalance {
    s32 current, maximum, minimum;

    void Add(s32 delta) {
        if (delta < 0) {
            if (minimum - delta <= current) {
                current += delta;
            } else {
                current = minimum;
            }
        } else if (delta <= maximum - current) {
            current += delta;
        } else {
            current = maximum;
        }
    }
};

struct InventorySave {
    u8 data[0x111DC];
    u8 inventory[0x83C];
    InventoryBalance balance;
};

extern "C" {
extern u32 padCopyStatus[];
extern InventorySave* gSaveGame;
extern u8* gRuntimeState;
void HandleOrderMenuNavigation(u8*, u32, u32);
u8 HandleOrderChoiceInput(u8*, u32, u32);
u8 HandleOrderQuantityInput(u8*, u32, u32);
void RefreshOrderMenuSlots(u8*);
void RefreshOrderMenuBalance(u8*);
s32 CalculateOrderBalanceDelta(u8*);
void CopyOrderSelection(void*, void*);

s32 UpdateOrderMenuInput(u8* self) {
    u32 pressed = padCopyStatus[3];
    u32 buttons = padCopyStatus[2];
    Field<InventoryInput*>(self, 0x4C)->Update();
    u8 handled = Field<InventoryInput*>(self, 0x4C)->HandleInput(pressed, buttons);
    if ((Field<s32>(self, 0x4780) || handled != 1) && HandleOrderQuantityInput(self, pressed, buttons) &&
        HandleOrderChoiceInput(self, pressed, buttons)) {
        HandleOrderMenuNavigation(self, pressed, buttons);
    }
    return 0;
}

s32 FinishOrderMenuExit(u8* self) {
    if (!gScreenEffects->fade.IsFading()) {
        InventorySave* save = gSaveGame;
        u8* inventory = save->inventory;
        InventoryBalance& balance = save->balance;
        RefreshOrderMenuBalance(self);
        CopyOrderSelection(inventory, self + 0x21C);
        balance.current = Field<s32>(self, 0x2F0);
        balance.maximum = Field<s32>(self, 0x2F4);
        balance.minimum = Field<s32>(self, 0x2F8);
        u8* selection = gRuntimeState;
        Field<s32>(selection, 4) = Field<s32>(self, 0x4794);
        Field<s32>(selection, 8) = Field<s32>(self, 0x4798);
        Field<s32>(selection, 0xC) = Field<s32>(self, 0x479C);
        Field<s32>(selection, 0x10) = Field<s32>(self, 0x47A0);
        Field<s32>(selection, 0x14) = Field<s32>(self, 0x47A4);
        Field<s32>(selection, 0x18) = Field<s32>(self, 0x47A8);
        Field<u8>(self, 0x47AC) = 1;
        Field<s32>(self, 0x459C) = 6;
        return 1;
    }
    return 0;
}

void InitializeOrderMenuBalance(u8* self) {
    RefreshOrderMenuSlots(self);
    const InventoryBalance& saved = gSaveGame->balance;
    InventoryBalance& balance = Field<InventoryBalance>(self, 0x30C);
    balance.current = saved.current;
    balance.maximum = saved.maximum;
    balance.minimum = saved.minimum;
    balance.Add(-CalculateOrderBalanceDelta(self));
    RefreshOrderMenuBalance(self);
}

s32 CalculateOrderBalanceDelta(u8* self) {
    s32 total = 0;
    if (Field<u8>(self, 0xA74)) {
        total -= Field<s32>(self, 0xA7C);
    }
    if (Field<u8>(self, 0x11CC)) {
        total -= Field<s32>(self, 0x11D4);
    }
    for (s32 i = 0; i < 3; ++i) {
        if (Field<u8>(self + i * 0x79C, 0x186C)) {
            total -= Field<s32>(self + i * 0x79C, 0x1878);
        }
    }
    if (Field<u8>(self, 0x2F40)) {
        total -= Field<s32>(self, 0x2F48);
    }
    return total;
}
}
#endif
