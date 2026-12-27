#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstring>
#include <new>
#include <set>
#include "game/Field.h"
#include "game/Money.h"
#include "game/ObjectBoxStorage.h"
#include "game/Rucksack.h"
#include "game/Storage.h"
#include "game/ToolRack.h"
#include "save_stream.h"

extern void* gSaveGame;
static_assert(sizeof(ItemSlot) == 4, "item slot stride");

template <size_t N>
static void clearPage(s16 (&page)[N]) {
    std::fill(page, page + N, -1);
}

static void clearBag(Rucksack& bag) {
    std::memset(bag.entries, 0, sizeof(bag.entries));
    clearPage(bag.page0);
    clearPage(bag.page1);
    clearPage(bag.page2);
    clearPage(bag.page3);
    clearPage(bag.page4);
    clearPage(bag.page5);
    clearPage(bag.page6);
    clearPage(bag.page8);
}

static bool onPage(const ItemInfo& info, u32 page) {
    if (page == 0) {
        return (info.group & 1) == 0;
    }
    if (page == 8) {
        return info.field18[1] != 0;
    }
    return (info.group & (1 << page)) != 0;
}

static void pages(Rucksack& bag) {
    const u32 sizes[] = {350, 350, 350, 225, 50, 75, 125, 0, 350};
    for (u32 page = 0; page < 9; ++page) {
        assert(bag.Size(page) == sizes[page]);
        assert(Rucksack::PageForGroup(page) == (page <= 6 ? s32(page) : 0));
    }
    assert(bag.Empty() && bag.HasSpace());
    assert(bag.CanChange(1, 100));
    assert(!bag.Change(1, 100) && !bag.Change(1, -1));

    // Check every item independently. Each insertion must update exactly the
    // pages selected by the item row, and removal must release those slots.
    for (s32 item = 1; item <= LastItem; ++item) {
        assert(bag.Change(item, 98));
        assert(bag.FindSlot(item) == 0 && bag.Quantity(item) == 98);
        assert(bag.CanChange(item, 1) && !bag.CanChange(item, 2));
        assert(bag.Change(item, 1) && !bag.Change(item, 1));
        for (u32 page = 0; page < 9; ++page) {
            if (!sizes[page]) {
                continue;
            }
            const bool shown = onPage(itemTable[item], page);
            assert(bag.Count(page) == (shown ? 1 : 0));
            assert(bag.Slot(page, 0) == (shown ? 0 : -1));
            assert(bag.FindPosition(item, page) == (shown ? 0 : -1));
            assert(bag.FindPosition(NoItem, page) == (shown ? 1 : 0));
            assert(bag.Slot(page, sizes[page]) == -1);
            s32 id = -1;
            s32 amount = -1;
            bag.Read(&id, &amount, page, 0);
            assert(id == (shown ? item : s32(NoItem)) && amount == (shown ? 99 : 0));
        }
        assert(!bag.Change(item, -100));
        assert(bag.Change(item, -99) && !bag.HasItem(item));
    }
    assert(bag.Empty());

    s32 first = 1;
    while (first <= LastItem && !onPage(itemTable[first], 0)) {
        ++first;
    }
    s32 second = first + 1;
    while (second <= LastItem && !onPage(itemTable[second], 0)) {
        ++second;
    }
    assert(second <= LastItem);
    assert(bag.ChangeAt(first, 2, 12, 0, 19));
    assert(bag.ChangeAt(second, 7, 13, 0, 19));
    assert(bag.Slot(0, 19) == 12 && bag.Slot(0, 0) == 13);
    bag.Swap(0, 19, 0);
    assert(bag.Slot(0, 19) == 13 && bag.Slot(0, 0) == 12);
    assert(bag.Quantity(first) == 2 && bag.Quantity(second) == 7);
    clearBag(bag);
    for (s32 i = 1; i <= Rucksack::Capacity; ++i) {
        assert(bag.Change(i, 1));
    }
    assert(!bag.HasSpace());
    assert(!bag.Change(351, 1) && bag.Change(350, 1));
    assert(bag.Change(1, -1) && bag.Change(351, 1));
    assert(bag.FindSlot(351) == 0);
    clearBag(bag);
}

static void tools(Rucksack& bag, ToolRack& rack) {
    const s32 upgrades[][2] = {
        {1262, 1265}, {1276, 1277}, {1254, 1258}, {1255, 1259}, {1247, 1251},
        {1248, 1252}, {1272, 1273}, {1270, 1271}, {1261, 1264},
    };
    std::memset(rack.flags, 0, sizeof(rack.flags));
    assert(rack.Item(-1) == NoItem && rack.Item(ToolRack::Count) == NoItem);
    assert(!rack.Active(-1) && !rack.Upgraded(ToolRack::Count));
    assert(!rack.HasItem(7) && rack.UpgradedItem(7) == NoItem);
    s32& held = Field<s32>(gSaveGame, 0x11CC4);
    held = NoItem;
    for (s32 i = 0; i < ToolRack::Count; ++i) {
        const s32 original = rack.Item(i);
        assert(!rack.Registered(i) && !HasTool(original));
        rack.Register(original);
        assert(rack.Registered(i) && !rack.HasItem(original));
        rack.ActivateItem(original);
        assert(rack.Active(i) && HasTool(original));
        rack.Deactivate(i);
        assert(!rack.Active(i) && rack.Registered(i));
        held = rack.UpgradedItem(original);
        assert(HasTool(original));
        held = NoItem;
    }
    for (const auto& pair : upgrades) {
        assert(rack.UpgradedItem(pair[0]) == pair[1]);
        assert(bag.Change(pair[0], 1));
    }
    bag.UpgradeTools();
    rack.UpdateUpgrades();
    for (const auto& pair : upgrades) {
        assert(!bag.HasItem(pair[0]) && bag.HasItem(pair[1]));
        assert(HasTool(pair[0]) && HasTool(pair[1]));
        rack.ActivateItem(pair[1]);
        assert(rack.HasItem(pair[0]) && rack.HasItem(pair[1]));
    }
    clearBag(bag);
    for (s32 i = 0; i < ToolRack::Count; ++i) {
        rack.Deactivate(i);
    }
    rack.ClearUpgrades();
    for (s32 i = 0; i < ToolRack::Count; ++i) {
        assert(!rack.Upgraded(i));
    }
}

struct BoxCapture : BoxStream {
    ItemSlot data[4];
    void Transfer(void* source, u32 size) {
        assert(size == sizeof(data));
        std::memcpy(data, source, size);
    }
};

static void boxes() {
    ItemSlot items[4] = {};
    ObjectBoxStorage box;
    box.limit = 99;
    box.capacity = 4;
    box.entries = items;
    assert(box.Empty() && box.HasSpace());
    assert(box.Limit() == 99 && box.Capacity() == 4);
    assert(box.Change(7, 93, 3));
    assert(!box.Change(9, 1, 3) && !box.Change(7, 7, -1));
    assert(box.Change(8, 1, -1) && box.Change(7, 6, -1));
    assert(box.Quantity(7) == 99 && !box.CanChange(7, 1));
    assert(box.OccupiedSlot(0) == 0 && box.OccupiedSlot(1) == 3);
    assert(box.OccupiedSlot(2) == -1 && box.Count() == 2);
    box.Swap(0, 3);
    assert(box.FindSlot(7) == 0 && box.FindSlot(8) == 3);
    s32 item, amount;
    box.Read(&item, &amount, 3);
    assert(item == 8 && amount == 1);
    assert(box.Change(8, -1, -1) && !box.HasItem(8));
    BoxCapture capture;
    box.Transfer(&capture);
    assert(capture.data[0].item == 7 && capture.data[0].quantity == 99);
    assert(capture.data[3].item == NoItem);
    box.Clear();
    assert(box.Empty() && box.Count() == 0);
}

static void stock() {
    Stock a = {};
    Stock b = {};
    assert(a.quantities.count == Stock::Count);
    assert(!a.HasProducts() && !a.HasCrops() && a.CountItems() == 0);
    std::set<s32> ids;
    for (u32 i = 0; i < Stock::Products + Stock::Crops; ++i) {
        a.quantities[i] = i + 1;
        s32 item, quantity;
        assert(a.Read(&item, &quantity, i));
        assert(item > NoItem && item <= LastItem);
        assert(quantity == s32(i + 1));
        assert(ids.insert(item).second);
    }
    assert(a.HasProducts() && a.HasCrops());
    assert(a.CountItems() == Stock::Products + Stock::Crops);
    b.quantities[0] = 1023;
    b.quantities[Stock::Count - 1] = 683;
    a += b;
    assert(a.quantities.Get(0) == 0 && a.quantities.Get(Stock::Count - 1) == 683);
    a.quantities.Clear();
    a.quantities[Stock::Products - 1] = 1;
    assert(a.HasProducts() && !a.HasCrops());
    a.quantities[Stock::Products - 1] = 0;
    a.quantities[Stock::Products] = 1;
    assert(!a.HasProducts() && a.HasCrops());
    a.quantities.Clear();
    a.quantities[Stock::Products + Stock::Crops] = 1;
    assert(a.CountItems() == 1 && !a.HasCrops());

    AnimalSupplies supplies = {};
    for (s32 i = 0; i < 3; ++i) {
        assert(supplies.Empty() && supplies.Depleted(i));
        assert(supplies.Find(supplies.Item(i)) == i);
        assert(FindAnimalSupply(supplies.Item(i)) == i);
        supplies.Add(i, 127);
        assert(supplies.Quantity(i) == 127 && !supplies.Empty());
        supplies.Add(i, 1);
        assert(supplies.Quantity(i) == 99);
        supplies.Add(i, -100);
        assert(supplies.Quantity(i) == 0);
    }
    assert(AnimalSupplyId(3) == NoItem && FarmToolId(8) == NoItem);
}

static void inventorySave(Rucksack& bag) {
    for (s32 i = 0; i < Rucksack::Capacity; ++i) {
        assert(bag.entries[i].item == NoItem && bag.entries[i].quantity == 0);
        bag.entries[i] = {s16(i + 1), s8(i % 99 + 1), u8(i)};
    }
    // The save file stores page 2 after page 5 and omits page 7.
    for (u32 page = 0; page <= 8; ++page) {
        for (u32 slot = 0; slot < bag.Size(page); ++slot) {
            assert(bag.Slot(page, slot) == -1);
        }
    }
    s16* pages[] = {bag.page0, bag.page1, bag.page3, bag.page4, bag.page5,
                    bag.page2, bag.page6, bag.page8};
    const u32 counts[] = {350, 350, 225, 50, 75, 350, 125, 350};
    for (u32 p = 0; p < 8; ++p) {
        for (u32 i = 0; i < counts[p]; ++i) pages[p][i] = (i + p) % Rucksack::Capacity;
    }

    SaveBuffer<0x141E> stream;
    static_cast<SaveEntry&>(bag).Serialize(&stream);
    assert(stream.calls == 9 && stream.cursor == sizeof(stream.bytes));
    assert(std::memcmp(stream.bytes, bag.entries, sizeof(bag.entries)) == 0);
    u32 offset = sizeof(bag.entries);
    for (u32 p = 0; p < 8; ++p) {
        assert(std::memcmp(stream.bytes + offset, pages[p], counts[p] * sizeof(s16)) == 0);
        offset += counts[p] * sizeof(s16);
    }
    assert(offset == sizeof(stream.bytes));

    Rucksack restored;
    stream.Rewind();
    static_cast<SaveEntry&>(restored).Serialize(&stream);
    assert(stream.calls == 9 && stream.cursor == sizeof(stream.bytes));
    assert(std::memcmp(restored.entries, bag.entries, sizeof(bag.entries)) == 0);
    for (u32 page = 0; page <= 8; ++page) {
        for (u32 slot = 0; slot < bag.Size(page); ++slot) {
            assert(restored.Slot(page, slot) == bag.Slot(page, slot));
        }
    }

    Money money;
    assert(money.amount.value == 0);
    money.amount.Set(-1);
    assert(money.amount.value == 0);
    money.amount.Set(100000000);
    assert(money.amount.value == 99999999);
    money.amount.Set(1234567);
    SaveBuffer<4> balance;
    static_cast<SaveEntry&>(money).Serialize(&balance);
    assert(balance.calls == 1 && balance.cursor == sizeof(s32));
    Money loaded;
    balance.Rewind();
    static_cast<SaveEntry&>(loaded).Serialize(&balance);
    assert(loaded.amount.value == 1234567 && loaded.amount.maximum == 99999999 && loaded.amount.minimum == 0);
}

void testStorage() {
    // The room fixture aligns a different virtual base at 0x120A4.
    alignas(Rucksack) u8 save[0x11CC8] = {};
    void* previous = gSaveGame;
    gSaveGame = save;
    Rucksack* bag = new (save + 0x50) Rucksack();
    ToolRack* rack = new (save + 0x1550) ToolRack();
    // GCC and Clang use one native vptr in place of the two 32-bit game pointers.
    const u8* start = reinterpret_cast<const u8*>(bag) + sizeof(void*);
    assert(reinterpret_cast<const u8*>(bag->entries) == start);
    assert(reinterpret_cast<const u8*>(bag->page8) == start + 0x116A - 8);
    inventorySave(*bag);
    clearBag(*bag);
    pages(*bag);
    tools(*bag, *rack);
    bag->~Rucksack();
    gSaveGame = previous;
    boxes();
    stock();
}
