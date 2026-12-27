#ifndef WLP1_ORDER_PRICES_H
#define WLP1_ORDER_PRICES_H

#include "game/MenuCounters.h"
#include "game/MenuIcon.h"
#include "game/OrderList.h"

namespace OrderChoices {
extern "C" void InitializeOrderSlotOrigins(Agc* resource);

struct InventorySlot : ConsoleElement {
    explicit InventorySlot(s32 emptyId, s32 style = 0);
    virtual ~InventorySlot() {}
    void InitIcon(Agc*, u32 index = 17);
    virtual void Init(Agc*, s32 index);
    virtual void SetPosition(const Point*);
    virtual void GetPosition(Point* point) { *point = origin; }
    virtual void SetDepth(f32);
    virtual bool Register(TaskManager*);
    virtual void Clear(Agc*);

    // The original SetVisible slot schedules the widgets for this frame.
    void SetVisible(TaskManager* tasks) { Register(tasks); }

    ConsoleItem background, overlay;
    MenuTextLabel caption;
    Point origin;
    f32 depth;
    s32 style;
    bool occupied;
    s32 id, value;
    MoneyCounter price;

protected:
    void ShowIcon(Agc*);
    void SetBackground(Agc*);
    void PositionContent(ConsoleElement& picture, ConsoleElement& label, const Point* point);
    const s32 emptyId;
};

struct ItemPriceSlot : InventorySlot {
    ItemPriceSlot();
    virtual void SetPosition(const Point*);
    virtual void SetDepth(f32);
    virtual bool Register(TaskManager*);
    void SetItem(const OrderList*, Agc*);

    ConsoleItem picture, badge;
};

struct TextPriceSlot : InventorySlot {
    explicit TextPriceSlot(s32 emptyId, s32 style = 0);
    virtual void SetPosition(const Point*);
    virtual void SetDepth(f32);
    virtual bool Register(TaskManager*);

    ConsoleItem picture;
    MenuTextLabel name;

protected:
    void SetOrderName(const OrderName& source);
};

struct NamedPriceSlot : TextPriceSlot {
    NamedPriceSlot();
    void SetItem(const OrderList*, Agc*);
    bool hasName;
};

struct ModelPriceSlot : InventorySlot {
    ModelPriceSlot();
    virtual void Init(Agc*, s32 index);
    virtual void SetPosition(const Point*);
    virtual void SetDepth(f32);
    virtual bool Register(TaskManager*);
    virtual void Clear(Agc*);
    void SetItem(s32 id, s16 quantity, Agc*);

    s32 quantity;
    MenuIcon model;
    MenuTextLabel name;
};

struct ProductPriceSlot : TextPriceSlot {
    ProductPriceSlot();
    virtual void Init(Agc*, s32 index);
    void SetItem(s32 id, Agc*);
};

struct AlternatePriceSlot : TextPriceSlot {
    AlternatePriceSlot();
    virtual void Init(Agc*, s32 index);
    void SetItem(const OrderList*, Agc*);
};
} // namespace OrderChoices

#endif
