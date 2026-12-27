#include "game/ItemBox.h"
#include "game/ObjectBoxStorage.h"
#include "game/Memory.h"

BoxInterface::~BoxInterface() {}

ItemBox::~ItemBox() {
    ReleaseEntries(this);
}

RefrigeratorStorage::RefrigeratorStorage() {
    limit = 99;
    capacity = 330;
    entries = new ("ObjectBoxStorage.cpp", 913) ItemSlot[capacity];
    for (u32 i = 0; i < capacity; ++i) {
        entries[i].item = NoItem;
        entries[i].quantity = 0;
    }
}

RefrigeratorStorage::~RefrigeratorStorage() {
    ReleaseEntries(this);
}

FoodStockBox::FoodStockBox() {
    limit = 99;
    capacity = 330;
    entries = new ("ObjectBoxStorage.cpp", 977) ItemSlot[capacity];
    for (u32 i = 0; i < capacity; ++i) {
        entries[i].item = NoItem;
        entries[i].quantity = 0;
    }
}

FoodStockBox::~FoodStockBox() {
    ReleaseEntries(this);
}

DigFindBox::DigFindBox() {
    limit = 99;
    capacity = 50;
    entries = new ("ObjectBoxStorage.cpp", 1004) ItemSlot[capacity];
    for (u32 i = 0; i < capacity; ++i) {
        entries[i].item = NoItem;
        entries[i].quantity = 0;
    }
}

DigFindBox::~DigFindBox() {
    ReleaseEntries(this);
}

struct ItemRecord {
    s32 item;
    u8 data[8];
};

extern "C" {
const ItemRecord* GetDigTablet(s32);

bool HasDigTablet(const ObjectBoxStorage* self) {
    for (s32 i = 0; i < 5; ++i) {
        if (self->HasItem(GetDigTablet(i)->item)) {
            return true;
        }
    }
    return false;
}

s32 CountDigFinds(const ObjectBoxStorage* self) {
    s32 count = 0;
    for (u32 i = 0; i < self->capacity; ++i) {
        count += self->entries[i].quantity;
    }
    return count;
}

s32 GetLastDigFind(const ObjectBoxStorage* self) {
    for (s32 i = self->capacity - 1; i >= 0; --i) {
        s16 item = self->entries[i].item;
        if (item != NoItem) {
            return item;
        }
    }
    return NoItem;
}
}
