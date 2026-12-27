#include <cassert>
#include <cstdlib>

#include "wlp1/StorageMenu.h"
#include "game/ObjectBoxStorage.h"

static StoragePanel panel;
static int positioned, rotated, depthSet;

void StorageIcon::SetPosition(const StoragePoint* point) {
    const f32 columns[] = {11.5f, 65.5f, 119.5f, 173.5f, 227.5f};
    assert(positioned == depthSet && positioned < 10 && this == &panel.icons[positioned]);
    assert(point->x == columns[positioned % 5]);
    assert(point->y == (positioned < 5 ? 27.25f : 75.25f));
    ++positioned;
}

void StorageIcon::GetPosition(StoragePoint*) { std::abort(); }

extern "C" void SetMenuIconRotation(StorageIcon* icon, f32 x, f32 y, f32 z) {
    const f32 pi = 3.14159265f;
    assert(rotated < positioned && icon == &panel.icons[rotated]);
    assert(x == -pi / 6 && y == pi / 12 && z == 0.0f);
    ++rotated;
}

void StorageIcon::SetDepth(f32 depth) {
    assert(depthSet < rotated && this == &panel.icons[depthSet] && depth == 900.0f);
    ++depthSet;
}

static void grid() {
    StoragePoint start = {-12.5f, 3.25f};
    StoragePoint end = {300.5f, 154.75f};
    PositionStorageIcons(nullptr, &panel, &start, &end);
    assert(start.x == 11.5f && start.y == 27.25f);
    assert(end.x == 276.5f && end.y == 130.75f);
    assert(positioned == 10 && rotated == 10 && depthSet == 10);
}

static void transferGroups() {
    assert(IsStorageGroupCompatible(nullptr, NoItem, 3, Rucksack::NoPage));
    assert(IsStorageGroupCompatible(nullptr, FirstSeed, 0, Rucksack::NoPage));
    assert(IsStorageGroupCompatible(nullptr, FirstSeed, 2, Rucksack::NoPage));
    assert(!IsStorageGroupCompatible(nullptr, FirstSeed, 3, Rucksack::NoPage));
    assert(IsStorageGroupCompatible(nullptr, FirstSeed, 3, 2));
    assert(!IsStorageGroupCompatible(nullptr, FirstSeed, 3, 1));
}

StorageBox::~StorageBox() = default;
StorageText::~StorageText() = default;
void StorageCaption::SetPosition(const StoragePoint*) { std::abort(); }

// Route the menu's box interface to the recovered item store.
struct Box : StorageBox {
    ObjectBoxStorage data;
    ItemSlot slots[30] = {};

    Box() {
        data.limit = 99;
        data.capacity = 30;
        data.entries = slots;
    }

    u8 CanChange(s32 id, s32 n) override { return data.CanChange(id, n); }
    bool HasItem(s32 id) override { return data.HasItem(id); }
    s32 Quantity(s32 id) override { return data.Quantity(id); }
    s32 FindPosition(s32 id) override { return data.FindSlot(id); }
    bool Change(s32 id, s32 n, s32 i) override { return data.Change(id, n, i); }
    void Read(s32* id, s32* n, u32 i) override { data.Read(id, n, i); }
    void Swap(u32 a, u32 b) override { data.Swap(a, b); }
};

// Unknown virtual slots must never be reached by a menu transfer.
template <int Slot> struct MenuSlots : MenuSlots<Slot - 4> {
    using MenuSlots<Slot - 4>::Reserved;
    void Reserved(ReservedSlot<Slot>*) override { std::abort(); }
};
template <> struct MenuSlots<8> : StorageMenu {};

struct Menu : MenuSlots<0x78> {
    int dispatched = 0;
    StorageTransfer request = {};

    bool OnHand() override { return selected->id == 20; }
    bool OnBag() override { return selected->id < 10; }
    bool OnBox() override { return selected->id >= 10 && selected->id < 20; }
    bool Accepts(s32 item, s32 group, s32 other) override {
        return IsStorageGroupCompatible(this, item, group, other);
    }
    bool SameItem(s32* a, s32* b) override { return CompareStorageItems(this, a, b); }
    bool Locate(s32 item, bool space, bool message) override {
        return LocateStorageDestination(this, item, space, message);
    }
    bool ExchangeBox(s32 held, s32 item, s32 pos) override {
        return ExchangeStorageHandWithBox(this, held, item, pos);
    }
    bool ChooseQuantity(s32 a, s32 b) override { return ChooseStorageQuantity(this, a, b); }
    // Capture the request before the console-specific save handler runs.
    bool Transfer(StorageTransfer* pending) override {
        request = *pending;
        ++dispatched;
        return true;
    }
    void Select(u32 id) override {
        assert(id < 25);
        selected = &buttons[id];
    }
    void Redraw() override {}
    void UpdatePages() override {}

    s32 BagPages() override { std::abort(); }
    void UpdateHand() override { std::abort(); }
    void UpdateArrows() override { std::abort(); }
    void UpdateNumbers() override { std::abort(); }
    void Highlight() override { std::abort(); }
    void UpdateCaption() override { std::abort(); }
    bool CanSelect() override { std::abort(); }
    bool LocateSelection(bool) override { std::abort(); }
    bool CanTransfer(s32) override { std::abort(); }
    bool ExchangeBag(s32, s32, s32) override { std::abort(); }
    void Reverse() override { std::abort(); }
};

struct Notice : Method3<0, 0xC, void, u32, s32, s32> {
    u32 code = 0;
    void Reserved(ReservedSlot<0xC>*) override { std::abort(); }
    void Invoke(u32 id, s32 item, s32 arg) override {
        assert(item == FirstSeed && arg == 0);
        code = id;
    }
};

static s32 sound;
extern "C" s32 PlaySoundEffect(void*, s32 cue, s32) {
    sound = cue;
    return 0;
}

static s32 quantityLimit;
extern "C" void SetNumberPickerRange(void*, s32 limit, s32 minimum, s32 initial) {
    assert(minimum == 1 && initial == limit);
    quantityLimit = limit;
}

static void transfers() {
    Rucksack bag;
    bag.entries[7] = {FirstSeed, 1, 0};
    bag.page2[14] = 7;
    Box box;
    StorageHand hand = {};
    Notice notice;
    Menu menu = {};
    menu.bag = &bag;
    menu.box = &box;
    menu.hand = &hand;
    menu.notifier = &notice;
    menu.bagPanel.group = menu.boxPanel.group = 2;
    menu.boxPanel.alternateGroup = Rucksack::NoPage;
    menu.bagPanel.page = 1;
    menu.boxPanel.page = 2;
    for (u8 id = 0; id < 25; ++id) {
        menu.buttons[id].id = id;
    }

    // Host builds reject an inactive source or a cursor outside the two panels.
    menu.Select(20);
    assert(!menu.ChooseQuantity(FirstSeed, NoItem));
    menu.Select(13);
    menu.selection = {StorageSelection::None, 14};
    assert(!CompleteStorageSelection(&menu));
    assert(menu.dispatched == 0 && !menu.choosing && notice.code == 0);

    // A single seed dispatches immediately to the chosen box slot.
    menu.Select(13);
    menu.selection = {StorageSelection::Bag, 14};
    assert(CompleteStorageSelection(&menu));
    assert(menu.dispatched == 1 && !menu.choosing);
    assert(menu.selection.source == StorageSelection::None);
    assert(menu.request.item == FirstSeed && menu.request.direction == 1);
    assert(menu.request.position == 23 && menu.request.quantity == 1 && sound == 3);

    // Six seeds in the box, but only two more fit in the bag's existing stack.
    menu.Select(4);
    menu.selection = {StorageSelection::Box, 23};
    assert(box.Change(FirstSeed, 6, 23));
    bag.entries[7].quantity = 97;
    assert(CompleteStorageSelection(&menu));
    assert(menu.dispatched == 1 && menu.choosing && quantityLimit == 2);
    assert(menu.transfer.item == FirstSeed && menu.transfer.direction == 2);
    assert(menu.transfer.position == 7 && notice.code == 0);
    assert(menu.selection.source == StorageSelection::Box);

    // The input is handled even when the request fails.
    menu.choosing = false;
    bag.entries[7].quantity = 99;
    assert(CompleteStorageSelection(&menu));
    assert(menu.dispatched == 1 && !menu.choosing);
    assert(menu.selection.source == StorageSelection::None);
    assert(notice.code == StackFull && sound == 2);

    // An occupied stack stays put when swapping a held item for one seed.
    menu.Select(13);
    menu.selection = {StorageSelection::Hand, 0};
    hand.item = FirstTreeSeed;
    assert(CompleteStorageSelection(&menu));
    assert(hand.item == FirstSeed && box.Quantity(FirstSeed) == 5 && sound == 3);
    assert(box.FindPosition(FirstSeed) == 23 && box.FindPosition(FirstTreeSeed) == 0);

    menu.Select(10);
    menu.selection = {StorageSelection::Hand, 0};
    menu.boxPanel.group = 3;
    assert(CompleteStorageSelection(&menu));
    assert(notice.code == WrongGroup && hand.item == FirstSeed && sound == 2);
    assert(box.Quantity(FirstSeed) == 5 && box.Quantity(FirstTreeSeed) == 1);
}

int main() {
    grid();
    transferGroups();
    transfers();
}
