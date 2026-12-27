#ifndef GAME_ORDERMENU_H
#define GAME_ORDERMENU_H

#include "game/ConsoleMenu.h"

struct MenuBalanceBase {
    virtual ~MenuBalanceBase() {}
    virtual s32 Value() const = 0;
};

struct MenuBalance : virtual MenuBalanceBase {
    s32 current;
    s32 maximum;
    s32 minimum;

    virtual ~MenuBalance() {}
    virtual s32 Value() const;

    MenuBalance() {
        minimum = 0;
        maximum = 99999999;
        current = 0;
        if (current < minimum) {
            current = minimum;
        } else if (maximum < current) {
            current = maximum;
        }
    }
};

struct InventoryEntry {
    u8 data[0x38];
};

struct InventoryList {
    InventoryEntry storage[8];
    InventoryEntry* entries;
    s32 count;
    s32 state;

    InventoryList() : entries(storage), count(8) {}
};

struct MenuGaugeBase {
    virtual ~MenuGaugeBase();
};

struct MenuGauge : virtual MenuGaugeBase {
    MenuGauge();
    virtual ~MenuGauge();
    u8 data[0x58];
};

struct MenuPanel {
    MenuPanel();
    ~MenuPanel();
    u8 data[0x334];
};

struct MenuCursor {
    MenuCursor();
    ~MenuCursor();
    u8 data[0x570];
};

struct InventoryScreen : Task, virtual MenuDialog {
    InventoryScreen();
    virtual ~InventoryScreen();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32);
    virtual void OnStart(const MenuRequest&);
    virtual void OnFinish(const s32&);

    InventoryList list;
    MenuGauge left;
    MenuGauge right;
    MenuBalance before;
    MenuBalance after;
    IconPicture background;
    IconPicture first;
    IconPicture second;
    ItemPriceSlot item;
    NamedPriceSlot named;
    ModelPriceSlot models[3];
    ProductPriceSlot product;
    AlternatePriceSlot alternate;
    MenuLabel label;
    IconCounter counter;
    MenuPanel panel;
    MenuCursor cursor;
    s32 index;
    s32 count;
    u8 reserved[0xC];
    MenuText names[8];
    MenuText values[8];
    u8 state[0x110];
    s32 page;
    u8 reserved2[8];
    s32 x, y;
    s32 width, height;
    s32 selection;
    s32 offsets[3];
    u8 active;
};

#endif
