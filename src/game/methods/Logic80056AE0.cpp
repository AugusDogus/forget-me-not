#include "game/ItemBox.h"
#include "game/FrameEvents.h"
#include "game/Virtual.h"
#include "game/Item.h"
#include "game/Memory.h"
#include "game/ObjectBoxStorage.h"

#ifdef AWL_HOST
#include "game/Ledger.h"

extern "C" void ClearDailyLedgerAtSeasonStart(Ledger* self) {
    if (gClock->Day() == 0) {
        self->ClearDays();
    }
}
#else
struct DailyRecord : VirtualPrefix<0x318> {
    virtual ~DailyRecord();
    virtual void Clear();
    u8 field31C[8];
};

struct DailyLog {
    u8 field00[8];
    DailyRecord days[10];

    void Clear() {
        for (s32 i = 0; i < 10; ++i) {
            days[i].Clear();
        }
    }
};

extern "C" void ClearDailyLedgerAtSeasonStart(DailyLog* self) {
    if (gClock->Day() == 0) {
        self->Clear();
    }
}
#endif

inline BoxInterface::~BoxInterface() {}

inline ItemBox::~ItemBox() {
    ReleaseEntries(this);
}

CollectionBox::CollectionBox() {
    limit = 1;
    capacity = 4;
    entries = new ("ObjectBoxStorage.cpp", 3594) ItemSlot[capacity];
    for (u32 i = 0; i < capacity; ++i) {
        entries[i].item = NoItem;
        entries[i].quantity = 0;
    }
    for (int i = 0; i < 4; ++i) {
        collected[i] = 0;
    }
}

CollectionBox::~CollectionBox() {
    ReleaseEntries(this);
}

#ifdef AWL_HOST
bool CollectionBox::Change(s32 item, s32 amount, s32 slot) {
    CollectionBox* self = this;
#else
extern "C" {
bool ChangeCollectionBoxItem(SpecialItemBox* self, s32 item, s32 amount, s32 slot) {
#endif
    switch (item) {
    case 0x459:
        self->collected[0] = 1;
        break;
    case 0x45A:
    case 0x45B:
    case 0x45C:
    case 0x45D:
        self->collected[1] = 1;
        break;
    case 0x466:
    case 0x467:
        self->collected[3] = 1;
        break;
    case 0x468:
        self->collected[2] = 1;
        break;
    }

#ifdef AWL_HOST
    return ItemBox::Change(item, amount, slot);
}

extern "C" {
#else
    s32 index = self->FindSlot(item);
    if (index < 0) {
        if (slot < 0) {
            index = self->FindSlot(NoItem);
        } else {
            index = slot;
        }
        ItemSlot* entry = &self->entries[index];
        if (entry->item != NoItem || amount <= 0) {
            return false;
        }
        entry->item = item;
        entry->quantity = amount;
    } else {
        ItemSlot* entry = &self->entries[index];
        if (static_cast<u32>(entry->quantity + amount) > self->limit ||
            entry->quantity + amount < 0) {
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
#endif

u8 WasSpecialItemCollected(const SpecialItemBox* self, s32 item) {
    switch (item) {
    case 0x459:
        return self->collected[0];
    case 0x45A:
    case 0x45B:
    case 0x45C:
    case 0x45D:
        return self->collected[1];
    case 0x466:
    case 0x467:
        return self->collected[3];
    case 0x468:
        return self->collected[2];
    }
    return 0;
}
}
