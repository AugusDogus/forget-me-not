#include "game/InventorySave.h"
#include "game/OrderList.inl"

SupplyStock::SupplyStock() {
    for (s32 i = 0; i < 3; ++i) {
        counts[i] = 0;
    }
}

SupplyStock::~SupplyStock() {}

OrderList::OrderList() {
    Clear();
}

OrderList::~OrderList() {}

extern "C" {
s32 GetLivestockOrderIndex(s32 kind);
bool CanSellCatalogAnimal(s32 index);

void SetAnimalBreedingOrder(OrderList* self, const char* name, s32 kind, s8 slot, s8 value) {
    memcpy(self->data.service.name.text, name, sizeof(self->data.service.name.text));
    self->data.service.kind = GetLivestockOrderIndex(kind);
    self->data.service.slot = slot;
    self->data.service.partner = value;
}

void AddAnimalSupplyOrder(OrderList* self, s32 item, s32 amount) {
    for (s32 i = 0; i < 3; ++i) {
        if (item == AnimalSupplyIds[i]) {
            self->data.supplies[i] += amount;
        }
    }
}

void AddFarmToolOrder(OrderList* self, s32 item) {
    for (s32 i = 0; i < 8; ++i) {
        if (item == FarmToolIds[i]) {
            self->data.tools |= 1 << i;
        }
    }
}

void SetLivestockSaleOrder(OrderList* self, const char* name, s32 kind, s8 value) {
    if (CanSellCatalogAnimal(kind)) {
        memcpy(self->data.sale.name.text, name, sizeof(self->data.sale.name.text));
        self->data.sale.kind = GetLivestockOrderIndex(kind);
        self->data.sale.slot = value;
    }
}

void RemoveFarmToolOrder(OrderList* self, s32 item) {
    for (s32 i = 0; i < 8; ++i) {
        if (item == FarmToolIds[i]) {
            self->data.tools &= ~(1 << i);
        }
    }
}

void RemoveAnimalSupplyOrder(OrderList* self, s32 item) {
    for (s32 i = 0; i < 3; ++i) {
        if (item == AnimalSupplyIds[i]) {
            self->data.supplies[i] = 0;
        }
    }
}

bool HasAnimalSupplyOrders(const OrderList* self) {
    return self->HasSupplies();
}

bool IsAnimalSupplyOrdered(const OrderList* self, s32 item) {
    for (s32 i = 0; i < 3; ++i) {
        if (item == AnimalSupplyIds[i] && self->data.supplies[i] > 0) {
            return true;
        }
    }
    return false;
}

bool IsFarmToolOrdered(const OrderList* self, s32 item) {
    for (s32 i = 0; i < 8; ++i) {
        if (item == FarmToolIds[i]) {
            return (self->data.tools & (1 << i)) != 0;
        }
    }
    return false;
}

s16 CountFarmOrderEntries(const OrderList* self) {
    s32 i;
    s16 count = 0;
    if (self->data.purchase != OrderList::NoKind) {
        ++count;
    }
    if (self->data.service.kind != OrderList::NoKind) {
        ++count;
    }
    for (i = 0; i < 3; ++i) {
        if (self->data.supplies[i] > 0) {
            ++count;
        }
    }
    for (i = 0; i < 8; ++i) {
        if (self->data.tools & (1 << i)) {
            ++count;
        }
    }
    for (i = 0; i < 4; ++i) {
        if (self->data.flags & (1 << i)) {
            ++count;
        }
    }
    if (self->data.sale.kind != OrderList::NoKind) {
        ++count;
    }
    return count;
}

OrderList* MergeFarmOrders(OrderList* self, const OrderList* other) {
    if (self->data.purchase == OrderList::NoKind) {
        self->data.purchase = other->data.purchase;
    }
    if (self->data.service.slot == -1) {
        self->data.service.Copy(other->data.service);
    }
    for (s32 i = 0; i < 3; ++i) {
        self->data.supplies[i] += other->data.supplies[i];
    }
    if (self->data.sale.kind == OrderList::NoKind) {
        self->data.sale.Copy(other->data.sale);
    }
    self->data.tools |= other->data.tools;
    self->data.flags |= other->data.flags;
    return self;
}
}
