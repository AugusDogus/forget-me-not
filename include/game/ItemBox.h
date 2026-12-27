#ifndef GAME_ITEM_BOX_H
#define GAME_ITEM_BOX_H

#include "game/Item.h"
#include "game/SaveEntry.h"

struct BoxInterface : virtual SaveEntry {
    virtual ~BoxInterface();

    virtual bool CanChange(s32 item, s32 amount) const = 0;
    virtual bool HasItem(s32 item) const = 0;
    virtual s32 Quantity(s32 item) const = 0;
    virtual s32 FindSlot(s32 item) const = 0;
    virtual bool Change(s32 item, s32 amount, s32 slot) = 0;
    virtual void Read(s32* item, s32* quantity, u32 slot) const = 0;
    virtual void Swap(u32 first, u32 second) = 0;
    virtual void Serialize(void*) = 0;
};

struct ItemBox : virtual BoxInterface {
    ItemBox() : entries(NULL) {}

    virtual ~ItemBox();

    virtual void Clear();
    virtual bool Empty() const;
    virtual bool HasSpace() const;
    virtual bool CanChange(s32 item, s32 amount) const;
    virtual bool HasItem(s32 item) const;
    virtual u32 Count() const;
    virtual s32 Quantity(s32 item) const;
    virtual s32 FindSlot(s32 item) const;
    virtual s32 OccupiedSlot(s32 ordinal) const;
    virtual bool Change(s32 item, s32 amount, s32 slot);
    virtual void Read(s32* item, s32* quantity, u32 slot) const;
    virtual void Swap(u32 first, u32 second);
    virtual u32 Limit() const;
    virtual u32 Capacity() const;
    virtual void Serialize(void*);
#ifdef AWL_HOST
    const ItemSlot* Find(s32 item) const;
    s32 TakeRandom();
#endif

    u32 limit;
    u32 capacity;
    ItemSlot* entries;
};

static inline void ReleaseEntries(ItemBox* box) {
    if (box->entries != NULL) {
        delete[] box->entries;
        box->entries = NULL;
    }
}

struct RefrigeratorStorage : ItemBox {
    RefrigeratorStorage();
    virtual ~RefrigeratorStorage();
};

struct FoodStockBox : ItemBox {
    FoodStockBox();
    virtual ~FoodStockBox();
};

struct DigFindBox : ItemBox {
    DigFindBox();
    virtual ~DigFindBox();
};

struct ShelfStorage : ItemBox {
    ShelfStorage();
    virtual ~ShelfStorage();
};

struct BoxOwner : virtual BoxInterface {
    BoxOwner() : box(NULL) {}

    virtual ~BoxOwner();
#ifdef AWL_HOST
    bool CanChange(s32 item, s32 amount) const { return box->CanChange(item, amount); }
    bool HasItem(s32 item) const { return box->HasItem(item); }
    s32 Quantity(s32 item) const { return box->Quantity(item); }
    s32 FindSlot(s32 item) const { return box->FindSlot(item); }
    bool Change(s32 item, s32 amount, s32 slot) { return box->Change(item, amount, slot); }
    void Read(s32* item, s32* quantity, u32 slot) const { box->Read(item, quantity, slot); }
    void Swap(u32 first, u32 second) { box->Swap(first, second); }
    void Serialize(void* stream) { box->Serialize(stream); }
#else
    virtual bool CanChange(s32 item, s32 amount) const;
    virtual bool HasItem(s32 item) const;
    virtual s32 Quantity(s32 item) const;
    virtual s32 FindSlot(s32 item) const;
    virtual bool Change(s32 item, s32 amount, s32 slot);
    virtual void Read(s32* item, s32* quantity, u32 slot) const;
    virtual void Swap(u32 first, u32 second);
    virtual void Serialize(void*);
#endif

    void Release() {
        if (box != NULL) {
            delete box;
            box = NULL;
        }
    }

    ItemBox* box;
};

struct ProductStorage : BoxOwner {
    ProductStorage();
    virtual ~ProductStorage();
};

struct CropStorage : BoxOwner {
    CropStorage();
    virtual ~CropStorage();
};

struct CollectionBox : ItemBox {
    CollectionBox();
    virtual ~CollectionBox();
    virtual bool Change(s32 item, s32 amount, s32 slot);
    virtual void Serialize(void*);
    u8 collected[4];
};

#endif
