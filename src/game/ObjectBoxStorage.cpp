#include "game/ObjectBoxStorage.h"
#include "game/Random.h"
#ifdef AWL_HOST
#include "game/SaveDataManager.h"
#endif

void ObjectBoxStorage::Clear() {
    for (u32 i = 0; i < capacity; ++i) {
        entries[i].item = NoItem;
        entries[i].quantity = 0;
    }
}

bool ObjectBoxStorage::Empty() const {
    const ItemSlot* items = entries;
    s32 size = capacity;
    for (s32 i = 0; i < size; ++i) {
        if (items[i].item != NoItem) {
            return false;
        }
    }
    return true;
}

bool ObjectBoxStorage::HasSpace() const {
    return Find(NoItem) != 0;
}

bool ObjectBoxStorage::CanChange(s32 item, s32 amount) const {
    const ItemSlot* entry = Find(item);
    if (!entry) {
        return HasSpace();
    }
    if (static_cast<u32>(entry->quantity + amount) > limit || entry->quantity + amount < 0) {
        return false;
    }
    return true;
}

bool ObjectBoxStorage::HasItem(s32 item) const {
    return Find(item) != 0;
}

u32 ObjectBoxStorage::Count() const {
    u32 count = 0;
    for (u32 i = 0; i < capacity; ++i) {
        if (entries[i].item != NoItem && entries[i].quantity > 0) {
            ++count;
        }
    }
    return count;
}

s32 ObjectBoxStorage::Quantity(s32 item) const {
    const ItemSlot* entry = Find(item);
    if (entry == 0) {
        return 0;
    } else {
        return entry->quantity;
    }
}

bool ObjectBoxStorage::Change(s32 item, s32 amount, s32 slot) {
    s32 index = FindSlot(item);
    if (index < 0) {
        if (slot < 0) {
            index = FindSlot(NoItem);
        } else {
            index = slot;
        }
#if !defined(__MWERKS__)
        if (index < 0 || static_cast<u32>(index) >= capacity) {
            return false;
        }
#endif
        ItemSlot* entry = &entries[index];
        if (entry->item != NoItem || amount <= 0) {
            return false;
        }
        entry->item = item;
        entry->quantity = amount;
    } else {
        ItemSlot* entry = &entries[index];
        if (static_cast<u32>(entry->quantity + amount) > limit || entry->quantity + amount < 0) {
            return false;
        }
        entry->quantity += amount;
        if (entry->quantity == 0) {
            entry->item = NoItem;
            entry->quantity = 0;
        }
    }
    return true;
}

void ObjectBoxStorage::Read(s32* item, s32* quantity, u32 slot) const {
    *item = entries[slot].item;
    *quantity = entries[slot].quantity;
}

void ObjectBoxStorage::Swap(u32 first, u32 second) {
    ItemSlot& b = entries[second];
    ItemSlot& a = entries[first];
    s16 item = a.item;
    s8 quantity = a.quantity;
    a.item = b.item;
    a.quantity = b.quantity;
    b.item = item;
    b.quantity = quantity;
}

const ItemSlot* ObjectBoxStorage::Find(s32 item) const {
    s32 size = capacity;
    const ItemSlot* items = entries;
    for (s32 i = 0; i < size; ++i) {
        if (item == items[i].item) {
            return &items[i];
        }
    }
    return 0;
}

s32 ObjectBoxStorage::FindSlot(s32 item) const {
    for (u32 i = 0; i < capacity; ++i) {
        if (item == entries[i].item) {
            return i;
        }
    }
    return -1;
}

s32 ObjectBoxStorage::OccupiedSlot(s32 ordinal) const {
    s32 count = 0;
    for (u32 i = 0; i < capacity; ++i) {
        if (entries[i].item != NoItem && entries[i].quantity > 0) {
            if (ordinal == count) {
                return i;
            }
            ++count;
        }
    }
    return -1;
}

u32 ObjectBoxStorage::Limit() const {
    return limit;
}

u32 ObjectBoxStorage::Capacity() const {
    return capacity;
}

#ifdef AWL_HOST
void ItemBox::Serialize(void* data) {
    SaveStream* stream = static_cast<SaveStream*>(data);
#else
void ObjectBoxStorage::Transfer(BoxStream* stream) {
#endif
    stream->Transfer(entries, capacity * sizeof(ItemSlot));
}

s32 ObjectBoxStorage::TakeRandom() {
    u32 count = Count();
    s32 slot = OccupiedSlot(NextRandom() % (count + 1));
#if !defined(__MWERKS__)
    // Retail can select the extra ordinal, which has no corresponding slot.
    if (slot < 0) {
        return NoItem;
    }
#endif
    s32 item = entries[slot].item;
    Change(item, -1, -1);
    return item;
}
