#include "game/SaveEntry.h"
#include "game/Storage.h"

struct PackedStock : PackedArray {
    PackedStock() : PackedArray(10, sizeof(storage), storage, 0) {}

    virtual ~PackedStock() {}

    u8 storage[662];
};

struct StoredQuantities : PackedStock {
    StoredQuantities() {
        Clear();
    }

    virtual ~StoredQuantities() {}
};

struct SavedStock : virtual SaveEntry {
    SavedStock();
    virtual ~SavedStock();
    virtual void Serialize(void*);

    StoredQuantities quantities;
};

extern u32 lbl_80346BB8;

SavedStock::SavedStock() {
    quantities.Fill(lbl_80346BB8);
}

SavedStock::~SavedStock() {}

extern "C" s32 CountShipmentStockItems(Stock* self) {
    s32 count = 0;
    s16 quantity;
    for (s32 i = 0; i < Stock::Count; ++i) {
        quantity = self->quantities[i].value;
        if (quantity > 0) {
            ++count;
        }
    }
    return count;
}

extern "C" Stock& AddShipmentStock(Stock* self, Stock* other) {
    s16 quantity;
    s16 amount;
    for (s32 i = 0; i < Stock::Count; ++i) {
        quantity = self->quantities[i].value;
        amount = other->quantities[i].value;
        quantity += amount;
        self->quantities[i] = quantity;
    }
    return *self;
}
