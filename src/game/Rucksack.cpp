#include "game/Rucksack.h"
#include "game/Field.h"
#include "game/Item.h"
#include "game/ToolRack.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#else
extern void* gSaveGame;
#endif

bool HasTool(s32 item) {
#ifdef AWL_HOST
    s32 held = gSaveGame->player.item;
    const Rucksack& bag = gSaveGame->rucksack;
    const ToolRack& tools = gSaveGame->toolRack;
#else
    u8* save = static_cast<u8*>(gSaveGame);
    s32& held = Field<s32>(save, 0x11CC4);
    Rucksack& bag = Field<Rucksack>(save, 0x50);
    ToolRack& tools = Field<ToolRack>(save, 0x1550);
#endif
    s32 upgrade = tools.UpgradedItem(item);
    if (item == held) {
        return true;
    }
    if (bag.HasItem(item)) {
        return true;
    }
    if (tools.HasItem(item)) {
        return true;
    }
    if (upgrade != NoItem) {
        if (upgrade == held) {
            return true;
        }
        if (bag.HasItem(upgrade)) {
            return true;
        }
        if (tools.HasItem(upgrade)) {
            return true;
        }
    }
    return false;
}

bool Rucksack::Empty() const {
    const Entry* items = entries;
    for (s32 i = 0; i < Capacity; ++i) {
        if (items[i].item != NoItem) {
            return false;
        }
    }
    return true;
}

bool Rucksack::HasSpace() const {
    return Find(NoItem) != 0;
}

s32 Rucksack::PageForGroup(u32 group) {
    s32 page = 0;
    switch (group) {
    case 0:
        break;
    case 1:
        page = 1;
        break;
    case 2:
        page = 2;
        break;
    case 3:
        page = 3;
        break;
    case 4:
        page = 4;
        break;
    case 5:
        page = 5;
        break;
    case 6:
        page = 6;
        break;
    case 7:
    case 8:
        break;
    }
    return page;
}

// For a new item retail checks only that a slot exists. ChangeAt also
// validates the proposed amount before inserting it.
bool Rucksack::CanChange(s32 item, s32 amount) const {
    const Entry* entry = Find(item);
    if (!entry) {
        return HasSpace();
    }
    if (static_cast<u32>(entry->quantity + amount) > 99U || entry->quantity + amount < 0) {
        return false;
    }
    return true;
}

bool Rucksack::HasItem(s32 item) const {
    return Find(item) != 0;
}

s32 Rucksack::Quantity(s32 item) const {
    const Entry* entry = Find(item);
    if (entry == 0) {
        return 0;
    } else {
        return entry->quantity;
    }
}

bool Rucksack::Change(s32 item, s32 amount, s32 slot) {
    return ChangeAt(item, amount, slot, NoPage, -1);
}

bool Rucksack::ChangeAt(s32 item, s32 amount, s32 slot, s32 page, s32 position) {
#ifdef AWL_HOST
    if (item <= NoItem || item > LastItem || slot >= Capacity ||
        (position >= 0 && page != NoPage && static_cast<u32>(position) >= Size(page))) {
        return false;
    }
#endif
    s32 index = FindSlot(item);
    if (index < 0) {
        if (slot < 0) {
            index = FindSlot(NoItem);
        } else {
            index = slot;
        }
        if (index < 0) {
            return false;
        }
        Entry* entry = &entries[index];
#ifdef AWL_HOST
        if (entry->item != NoItem) {
            return false;
        }
#endif
        if (amount <= 0 || static_cast<u32>(entry->quantity + amount) > 99U) {
            return false;
        }
        entry->item = item;
        entry->quantity = amount;
        Insert(index, page, position);
#ifdef AWL_HOST
        gSaveGame->toolRack.Register(item);
#else
        Field<ToolRack>(gSaveGame, 0x1550).Register(item);
#endif
    } else {
        Entry* entry = &entries[index];
        if (entry->quantity + amount < 0 || static_cast<u32>(entry->quantity + amount) > 99U) {
            return false;
        }
        entry->quantity += amount;
        if (entry->quantity <= 0) {
            Remove(index);
            entry->item = NoItem;
            entry->quantity = 0;
        }
    }
    return true;
}

void Rucksack::Read(s32* item, s32* quantity, u32 page, u32 position) const {
    s32 slot = -1;
    switch (page) {
    case 0:
        if (position < 350) {
            slot = page0[position];
        }
        break;
    case 1:
        if (position < 350) {
            slot = page1[position];
        }
        break;
    case 3:
        if (position < 225) {
            slot = page3[position];
        }
        break;
    case 4:
        if (position < 50) {
            slot = page4[position];
        }
        break;
    case 5:
        if (position < 75) {
            slot = page5[position];
        }
        break;
    case 2:
        if (position < 350) {
            slot = page2[position];
        }
        break;
    case 6:
        if (position < 125) {
            slot = page6[position];
        }
        break;
    case 8:
        if (position < 350) {
            slot = page8[position];
        }
        break;
    }
    if (slot < 0) {
        *item = NoItem;
        *quantity = 0;
        return;
    }
    *item = entries[slot].item;
    *quantity = entries[slot].quantity;
}

template <u32 N>
static inline void SwapSlots(s16 (&slots)[N], u32 a, u32 b) {
    // Retail callers supply two valid positions. The original clamp
    // passes N through on invalid input, which is one past the page.
#if !defined(__MWERKS__)
    if (a >= N || b >= N) {
        return;
    }
#endif
    u32 i = a < N ? a : N;
    u32 j = b < N ? b : N;
    s16 temp = slots[i];
    slots[i] = slots[j];
    slots[j] = temp;
}

void Rucksack::Swap(u32 page, u32 a, u32 b) {
    switch (page) {
    case 0:
        SwapSlots(page0, a, b);
        break;
    case 1:
        SwapSlots(page1, a, b);
        break;
    case 3:
        SwapSlots(page3, a, b);
        break;
    case 4:
        SwapSlots(page4, a, b);
        break;
    case 5:
        SwapSlots(page5, a, b);
        break;
    case 2:
        SwapSlots(page2, a, b);
        break;
    case 6:
        SwapSlots(page6, a, b);
        break;
    case 8:
        SwapSlots(page8, a, b);
        break;
    }
}

const Rucksack::Entry* Rucksack::Find(s32 item) const {
    const Entry* items = entries;
    for (s32 i = 0; i < Capacity; ++i) {
        if (item == items[i].item) {
            return &items[i];
        }
    }
    return 0;
}

s32 Rucksack::FindSlot(s32 item) const {
    const Entry* items = entries;
    for (s32 i = 0; i < Capacity; ++i) {
        if (item == items[i].item) {
            return i;
        }
    }
    return -1;
}

inline void Rucksack::Page(u32 page, const s16*& slots, s32& size) const {
    switch (page) {
    case 0:
        slots = page0;
        size = 350;
        break;
    case 1:
        slots = page1;
        size = 350;
        break;
    case 3:
        slots = page3;
        size = 225;
        break;
    case 4:
        slots = page4;
        size = 50;
        break;
    case 5:
        slots = page5;
        size = 75;
        break;
    case 2:
        slots = page2;
        size = 350;
        break;
    case 6:
        slots = page6;
        size = 125;
        break;
    case 8:
        slots = page8;
        size = 350;
        break;
#if !defined(__MWERKS__)
    default:
        slots = 0;
        size = 0;
        break;
#endif
    }
}

s32 Rucksack::FindPosition(s32 item, u32 page) const {
    const s16* slots;
    s32 size;
    Page(page, slots, size);
    for (s32 i = 0; i < size; ++i) {
        if (slots[i] < 0) {
            if (item == NoItem) {
                return i;
            }
        } else if (entries[slots[i]].item == item) {
            return i;
        }
    }
    return -1;
}

s32 Rucksack::Slot(u32 page, u32 position) const {
    const s16* slots;
    s32 size;
    Page(page, slots, size);
    if (position < (u32)size) {
        return slots[position];
    }
    return -1;
}

template <u32 N>
static inline void AppendSlot(s16 (&slots)[N], s32 slot) {
    for (u32 i = 0; i < N; ++i) {
        if (slots[i] < 0) {
            slots[i] = slot;
            break;
        }
    }
}

template <u32 N>
static inline void InsertSlot(s16 (&slots)[N], s32 slot, s32 position) {
    if (slots[position] < 0) {
        slots[position] = slot;
    } else {
        AppendSlot(slots, slot);
    }
}

// The low bit excludes an item from page 0. Bits 1 through 6 include it
// in the corresponding pages. Page 8 has a separate byte in the item row.
void Rucksack::Insert(s32 slot, s32 page, s32 position) {
    const ItemInfo& info = itemTable[entries[slot].item];
    if (position >= 0 && page != NoPage) {
        if ((info.group & 1) == 0) {
            if (page == 0) {
                InsertSlot(page0, slot, position);
            } else {
                AppendSlot(page0, slot);
            }
        }
        if (info.group & 2) {
            if (page == 1) {
                InsertSlot(page1, slot, position);
            } else {
                AppendSlot(page1, slot);
            }
        }
        if (info.group & 4) {
            if (page == 2) {
                InsertSlot(page2, slot, position);
            } else {
                AppendSlot(page2, slot);
            }
        }
        if (info.group & 8) {
            if (page == 3) {
                InsertSlot(page3, slot, position);
            } else {
                AppendSlot(page3, slot);
            }
        }
        if (info.group & 16) {
            if (page == 4) {
                InsertSlot(page4, slot, position);
            } else {
                AppendSlot(page4, slot);
            }
        }
        if (info.group & 32) {
            if (page == 5) {
                InsertSlot(page5, slot, position);
            } else {
                AppendSlot(page5, slot);
            }
        }
        if (info.group & 64) {
            if (page == 6) {
                InsertSlot(page6, slot, position);
            } else {
                AppendSlot(page6, slot);
            }
        }
        if ((s32)info.field18[1] != 0) {
            if (page == 8) {
                InsertSlot(page8, slot, position);
            } else {
                AppendSlot(page8, slot);
            }
        }
    } else {
        if ((info.group & 1) == 0) {
            AppendSlot(page0, slot);
        }
        if (info.group & 2) {
            AppendSlot(page1, slot);
        }
        if (info.group & 4) {
            AppendSlot(page2, slot);
        }
        if (info.group & 8) {
            AppendSlot(page3, slot);
        }
        if (info.group & 16) {
            AppendSlot(page4, slot);
        }
        if (info.group & 32) {
            AppendSlot(page5, slot);
        }
        if (info.group & 64) {
            AppendSlot(page6, slot);
        }
        if ((s32)info.field18[1] != 0) {
            AppendSlot(page8, slot);
        }
    }
}

void Rucksack::Remove(s32 slot) {
    const ItemInfo& info = itemTable[entries[slot].item];
    if ((info.group & 1) == 0) {
        for (u32 i = 0; i < 350; ++i) {
            if (page0[i] == slot) {
                page0[i] = -1;
            }
        }
    }
    if (info.group & 2) {
        for (u32 i = 0; i < 350; ++i) {
            if (page1[i] == slot) {
                page1[i] = -1;
            }
        }
    }
    if (info.group & 4) {
        for (u32 i = 0; i < 350; ++i) {
            if (page2[i] == slot) {
                page2[i] = -1;
            }
        }
    }
    if (info.group & 8) {
        for (u32 i = 0; i < 225; ++i) {
            if (page3[i] == slot) {
                page3[i] = -1;
            }
        }
    }
    if (info.group & 16) {
        for (u32 i = 0; i < 50; ++i) {
            if (page4[i] == slot) {
                page4[i] = -1;
            }
        }
    }
    if (info.group & 32) {
        for (u32 i = 0; i < 75; ++i) {
            if (page5[i] == slot) {
                page5[i] = -1;
            }
        }
    }
    if (info.group & 64) {
        for (u32 i = 0; i < 125; ++i) {
            if (page6[i] == slot) {
                page6[i] = -1;
            }
        }
    }
    if ((s32)info.field18[1] != 0) {
        for (u32 i = 0; i < 350; ++i) {
            if (page8[i] == slot) {
                page8[i] = -1;
            }
        }
    }
}

u32 Rucksack::Size(u32 page) const {
    switch (page) {
    case 0:
        return 350;
    case 1:
        return 350;
    case 3:
        return 225;
    case 4:
        return 50;
    case 5:
        return 75;
    case 2:
        return 350;
    case 6:
        return 125;
    case 8:
        return 350;
    }
    return 0;
}

s32 Rucksack::Count(u32 page) const {
    const s16* slots;
    s32 size;
    Page(page, slots, size);
    s32 count = 0;
    for (s32 i = 0; i < size; ++i) {
        if (slots[i] >= 0 && entries[slots[i]].item != NoItem) {
            ++count;
        }
    }
    return count;
}

// Replacing IDs in place preserves quantities and page positions.
void Rucksack::UpgradeTools() {
    if (HasItem(1262)) {
        s32 index = FindSlot(1262);
        if (index != -1) {
            entries[index].item = 1265;
        }
    }
    if (HasItem(1276)) {
        s32 index = FindSlot(1276);
        if (index != -1) {
            entries[index].item = 1277;
        }
    }
    if (HasItem(1254)) {
        s32 index = FindSlot(1254);
        if (index != -1) {
            entries[index].item = 1258;
        }
    }
    if (HasItem(1255)) {
        s32 index = FindSlot(1255);
        if (index != -1) {
            entries[index].item = 1259;
        }
    }
    if (HasItem(1247)) {
        s32 index = FindSlot(1247);
        if (index != -1) {
            entries[index].item = 1251;
        }
    }
    if (HasItem(1248)) {
        s32 index = FindSlot(1248);
        if (index != -1) {
            entries[index].item = 1252;
        }
    }
    if (HasItem(1272)) {
        s32 index = FindSlot(1272);
        if (index != -1) {
            entries[index].item = 1273;
        }
    }
    if (HasItem(1270)) {
        s32 index = FindSlot(1270);
        if (index != -1) {
            entries[index].item = 1271;
        }
    }
    if (HasItem(1261)) {
        s32 index = FindSlot(1261);
        if (index != -1) {
            entries[index].item = 1264;
        }
    }
}
