#include "game/Field.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "wlp1/ShopMenu.h"

extern "C" {
extern u8 padCopyStatus[];

void UpdateShopPageArrowInput(ShopMenu* self, u32 held, u32 pressed) {
    u8 left = padCopyStatus[0x1C];
    u8 right = padCopyStatus[0x1D];
    self->left.steady = (pressed & 0x01000000) || ((held & 0x01000000) && left >= 0x91);
    self->right.steady = !self->left.steady &&
                         ((pressed & 0x02000000) || ((held & 0x02000000) && right >= 0x91));
}

void DrawRegisterDateLabels(ShopMenu* self, TaskManager* tasks) {
    switch (self->category) {
    case Register::Daily:
        self->seasonLabel.Register(tasks);
        self->dayLabel.Register(tasks);
        break;
    case Register::Seasonal:
        if (self->current->id != 32 || !self->spinner.enabled) {
            self->yearLabel.Register(tasks);
        }
        if (self->current->id != 33 || !self->spinner.enabled) {
            self->seasonLabel.Register(tasks);
        }
        break;
    case Register::Overall:
        break;
    }
}
}
#else
extern "C" {
extern u8 padCopyStatus[];

void UpdateShopPageArrowInput(void* self, u32 held, u32 pressed) {
    u8 left = padCopyStatus[0x1C];
    u8 right = padCopyStatus[0x1D];
    if ((pressed & 0x01000000) || ((held & 0x01000000) && left >= 0x91)) {
        Field<u8>(self, 0x10B6) = 1;
        Field<u8>(self, 0x1246) = 0;
        return;
    }
    if ((pressed & 0x02000000) || ((held & 0x02000000) && right >= 0x91)) {
        Field<u8>(self, 0x10B6) = 0;
        Field<u8>(self, 0x1246) = 1;
        return;
    }
    Field<u8>(self, 0x10B6) = 0;
    Field<u8>(self, 0x1246) = 0;
}
}

struct InventoryLabel : VirtualSlots<4, 0x18> {
    virtual void Draw(s32) = 0;
};

extern "C" void DrawRegisterDateLabels(u8* self, s32 arg) {
    switch (Field<s32>(self, 0x7994)) {
    case 2:
        break;
    case 0:
        reinterpret_cast<InventoryLabel*>(self + 0x2624)->Draw(arg);
        reinterpret_cast<InventoryLabel*>(self + 0x26B8)->Draw(arg);
        break;
    case 1:
        if (*Field<u8*>(self, 0x9C0) != 32 || Field<u8>(self, 0x1E8C) != 1) {
            reinterpret_cast<InventoryLabel*>(self + 0x258C)->Draw(arg);
        }
        if (*Field<u8*>(self, 0x9C0) != 33 || Field<u8>(self, 0x1E8C) != 1) {
            reinterpret_cast<InventoryLabel*>(self + 0x2624)->Draw(arg);
        }
        break;
    }
}
#endif
