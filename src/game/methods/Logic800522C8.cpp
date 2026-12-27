#include "game/Rucksack.h"
#include "game/Field.h"
#include "game/ObjectBoxStorage.h"
#include "game/ToolRack.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#else
extern void* gSaveGame;

static inline const Rucksack::Entry* Find(const Rucksack& bag, s32 item) {
    const Rucksack::Entry* items = bag.entries;
    for (s32 i = 0; i < Rucksack::Capacity; ++i) {
        if (item == items[i].item) {
            return &items[i];
        }
    }
    return 0;
}

static inline s32 FindSlot(const Rucksack& bag, s32 item) {
    const Rucksack::Entry* items = bag.entries;
    for (s32 i = 0; i < Rucksack::Capacity; ++i) {
        if (item == items[i].item) {
            return i;
        }
    }
    return -1;
}

static inline bool CanChange(const Rucksack& bag, s32 item, s32 amount) {
    const Rucksack::Entry* entry = Find(bag, item);
    if (!entry) {
        return Find(bag, NoItem) != 0;
    }
    if (static_cast<u32>(entry->quantity + amount) > 99U || entry->quantity + amount < 0) {
        return false;
    }
    return true;
}

static inline bool Change(Rucksack& bag, s32 item, s32 amount) {
    s32 index = FindSlot(bag, item);
    if (index < 0) {
        index = FindSlot(bag, NoItem);
        if (index < 0) {
            return false;
        }
        Rucksack::Entry* entry = &bag.entries[index];
        if (amount <= 0 || static_cast<u32>(entry->quantity + amount) > 99U) {
            return false;
        }
        entry->item = item;
        entry->quantity = amount;
        bag.Insert(index, Rucksack::NoPage, -1);
        Field<ToolRack>(gSaveGame, 0x1550).Register(item);
    } else {
        Rucksack::Entry* entry = &bag.entries[index];
        if (entry->quantity + amount < 0 || static_cast<u32>(entry->quantity + amount) > 99U) {
            return false;
        }
        entry->quantity += amount;
        if (entry->quantity <= 0) {
            bag.Remove(index);
            entry->item = NoItem;
            entry->quantity = 0;
        }
    }
    return true;
}

#endif

struct ItemRecord {
    s32 item;
    u8 data[8];
};

extern "C" {
const ItemRecord* GetDigTablet(s32);

bool AddDigFindsToRucksack(ObjectBoxStorage* self) {
#ifdef AWL_HOST
    Rucksack& bag = gSaveGame->rucksack;
#else
    Rucksack& bag = Field<Rucksack>(gSaveGame, 0x50);
#endif
    bool success = true;
    for (s32 i = 0; i < 5; ++i) {
        const ItemRecord* record = GetDigTablet(i);
        if (self->HasItem(record->item)) {
            s32 slot = self->FindSlot(record->item);
            self->entries[slot].item = NoItem;
            self->entries[slot].quantity = 0;
        }
    }
    for (s32 i = 0; i < self->Capacity(); ++i) {
        s32 item, quantity;
        self->Read(&item, &quantity, i);
        if (item != NoItem) {
#ifdef AWL_HOST
            if (!bag.CanChange(item, quantity) || !bag.Change(item, quantity)) {
                success = false;
            }
#else
            if (CanChange(bag, item, quantity)) {
                if (!Change(bag, item, quantity)) {
                    success = false;
                }
            } else {
                success = false;
            }
#endif
        }
    }
    return success;
}
}
