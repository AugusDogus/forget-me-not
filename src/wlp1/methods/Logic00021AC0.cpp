#include "game/Virtual.h"
#include "game/Field.h"

#ifdef AWL_HOST
#include "wlp1/OrderScreen.h"

namespace OrderChoices {
extern "C" {
void AdjustEventMoneyBalance(void*, s32);
MoneyCounter* SetMoneyCounterValue(MoneyCounter*, s32);

void SelectOrderMenuButton(OrderMenu* menu, u32 index) {
    OrderButton* previous = menu->selected;
    if (index < 8) {
        menu->selected = &menu->buttons[index];
        Point position;
        menu->selected->icon->GetPosition(&position);
        menu->cursor.SetPosition(&position);
    }
    if (menu->selected != previous) {
        if (previous) {
            previous->focus(menu, previous->icon, false);
        }
        if (menu->selected) {
            menu->selected->focus(menu, menu->selected->icon, true);
        }
    }
    RefreshOrderMenuCaption(menu);
}

void RefreshOrderMenuBalance(OrderMenu* self) {
    self->balance.amount = self->initialBalance.amount;
    AdjustEventMoneyBalance(&self->balance, CalculateOrderBalanceDelta(self));
    SetMoneyCounterValue(&self->moneyCounter, self->balance.amount.value);
}

void RefreshOrderSlotsAndBalance(OrderMenu* self) {
    RefreshOrderMenuSlots(self);
    RefreshOrderMenuBalance(self);
}
}
} // namespace OrderChoices
#else
struct MenuPoint {
    f32 x;
    f32 y;
};

struct MenuWidget : VirtualSlots<4, 8> {
    virtual void SetPosition(const MenuPoint& position);
    virtual void GetPosition(MenuPoint& position) const;
};

struct SelectionMenu;

struct MenuEntry {
    u8 id;
    MenuWidget* widget;
    u8 actions[0x24];
    void (*setFocus)(SelectionMenu* menu, MenuWidget* widget, bool focused);
    u8 data[8];
};

struct SelectionMenu {
    u8 prefix[0x50];
    MenuEntry entries[8];
    MenuEntry* table;
    s32 count;
    MenuEntry* current;
    u8 data[0x3924 - 0x21C];
    MenuWidget cursor;
};

extern "C" void RefreshOrderMenuCaption(SelectionMenu* menu);

extern "C" void SelectOrderMenuButton(SelectionMenu* menu, u32 index) {
    MenuEntry* previous = menu->current;
    if (index < 8) {
        menu->current = &menu->entries[index];
        MenuPoint position;
        menu->current->widget->GetPosition(position);
        menu->cursor.SetPosition(position);
    }
    if (menu->current != previous) {
        if (previous) {
            previous->setFocus(menu, previous->widget, false);
        }
        if (menu->current) {
            menu->current->setFocus(menu, menu->current->widget, true);
        }
    }
    RefreshOrderMenuCaption(menu);
}

extern "C" {
void RefreshOrderMenuSlots(void* self);
s32 CalculateOrderBalanceDelta(void* self);
void* SetMoneyCounterValue(void* display, s32 value);
}

struct Amount {
    s32 value;
    s32 maximum;
    s32 minimum;

    void Add(s32 delta) {
        if (delta < 0) {
            if (minimum - delta <= value) {
                value += delta;
            } else {
                value = minimum;
            }
        } else if (delta <= maximum - value) {
            value += delta;
        } else {
            value = maximum;
        }
    }
};

static inline void UpdateAmount(u8* self) {
    Amount& amount = Field<Amount>(self, 0x2F0);
    amount = Field<Amount>(self, 0x30C);
    amount.Add(CalculateOrderBalanceDelta(self));
    SetMoneyCounterValue(self + 0x3BA8, amount.value);
}

extern "C" void RefreshOrderMenuBalance(u8* self) {
    UpdateAmount(self);
}

extern "C" void RefreshOrderSlotsAndBalance(u8* self) {
    RefreshOrderMenuSlots(self);
    UpdateAmount(self);
}
#endif
