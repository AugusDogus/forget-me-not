#include "game/ItemBox.h"
#include "game/ObjectBoxStorage.h"
#include "game/Memory.h"
#include "game/Storage.h"
#ifdef AWL_HOST
#include "game/Ledger.h"
typedef ReportStock ShipmentStock;
#else
typedef Stock ShipmentStock;
#endif

inline BoxInterface::~BoxInterface() {}

inline ItemBox::~ItemBox() {
    ReleaseEntries(this);
}

ShelfStorage::ShelfStorage() {
    limit = 99;
    capacity = 1080;
    entries = new ("ObjectBoxStorage.cpp", 1138) ItemSlot[capacity];
    for (u32 i = 0; i < capacity; ++i) {
        entries[i].item = NoItem;
        entries[i].quantity = 0;
    }
}

ShelfStorage::~ShelfStorage() {
    ReleaseEntries(this);
}

struct ProductBox : ItemBox {
    ProductBox() {
        limit = 99;
        capacity = 50;
        entries = new ("ObjectBoxStorage.cpp", 1409) ItemSlot[capacity];
        for (u32 i = 0; i < capacity; ++i) {
            entries[i].item = NoItem;
            entries[i].quantity = 0;
        }
    }

    virtual ~ProductBox();
};

ProductBox::~ProductBox() {
    ReleaseEntries(this);
}

struct CropBox : ItemBox {
    CropBox() {
        limit = 99;
        capacity = 510;
        entries = new ("ObjectBoxStorage.cpp", 1436) ItemSlot[capacity];
        for (u32 i = 0; i < capacity; ++i) {
            entries[i].item = NoItem;
            entries[i].quantity = 0;
        }
    }

    virtual ~CropBox();
};

CropBox::~CropBox() {
    ReleaseEntries(this);
}

BoxOwner::~BoxOwner() {
    Release();
}

ProductStorage::ProductStorage() {
    box = new ("ObjectBoxStorage.cpp", 1534) ProductBox;
}

ProductStorage::~ProductStorage() {
    Release();
}

CropStorage::CropStorage() {
    box = new ("ObjectBoxStorage.cpp", 1555) CropBox;
}

CropStorage::~CropStorage() {
    Release();
}

static inline s32 FindStockSlot(s32 item) {
    for (s32 i = 0; i < Stock::Products; ++i) {
        if (item == ProductId(i)) {
            return i;
        }
    }
    for (s32 i = 0; i < Stock::Crops; ++i) {
        if (item == CropId(i)) {
            return i + Stock::Products;
        }
    }
    return -1;
}

static inline bool AddToStock(ShipmentStock* stock, s32 item, s32 quantity) {
    s32 index = FindStockSlot(item);
    if (index == -1) {
        return false;
    }
    s16 current = stock->quantities[index];
    current += quantity;
    stock->quantities[index] = current;
    return true;
}

extern "C" bool HasShippableBoxItems(const BoxOwner* self) {
    u32 capacity = self->box->Capacity();
    for (s32 i = 0; i < capacity; ++i) {
        s32 item, quantity;
        self->box->Read(&item, &quantity, i);
        if (item != NoItem && FindStockSlot(item) != -1) {
            return true;
        }
    }
    return false;
}

extern "C" void TransferBoxItemsToStock(BoxOwner* self, ShipmentStock* stock) {
    u32 capacity = self->box->Capacity();
    for (s32 i = 0; i < capacity; ++i) {
        s32 item, quantity;
        self->box->Read(&item, &quantity, i);
        if (item != NoItem && AddToStock(stock, item, quantity)) {
            self->box->Change(item, -quantity, i);
        }
    }
}
