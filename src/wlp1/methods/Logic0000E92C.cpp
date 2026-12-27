#ifdef AWL_HOST
#include "wlp1/StorageWindow.h"

static inline void NotifyStorage(StorageMenu* menu, StorageNotice notice, s32 item) {
    menu->Queue(notice, item, 0);
}

static inline bool AcceptsStorageItem(StorageMenu* menu, s32 item, const StoragePanel& panel) {
    return menu->AcceptsGroup(item, panel.group, panel.alternateGroup);
}

static inline void RefreshStorage(StorageMenu* menu) {
    menu->RefreshPanels();
}

extern "C" {
void SetMenuIconActor(StorageIcon*, s32);
StorageIcon* SetMenuIconOverlayVisible(StorageIcon*, bool);
s32 GetMenuActorPreviewIndex(s32);
void SetMenuPageCount(PairLabel*, s32);
void SetMenuPageNumber(PairLabel*, s32);
void SetClippedLabelItem(ClippedLabel*, s32);
MenuTextBuffer* GetMenuSlotName(MenuTextBuffer*, s32);
s32 PlaySoundEffect(SoundManager*, u16, u32*);
#else
#include "wlp1/StorageMenu.h"

#define NotifyStorage(menu, notice, item) menu->notifier->Invoke(notice, item, 0)
#define AcceptsStorageItem(menu, item, panel) menu->Accepts(item, panel.group, panel.alternateGroup)
#define RefreshStorage(menu) menu->Redraw()

extern "C" {
void SetMenuIconItem(StorageIcon*, s32);
void SetMenuIconActor(StorageIcon*, s32);
void SetMenuIconRotation(StorageIcon*, f32, f32, f32);
void SetMenuIconQuantity(StorageIcon*, s32);
void SetMenuIconOverlayVisible(StorageIcon*, bool);
s32 GetMenuActorPreviewIndex(s32);
void SetMenuPageCount(void*, s32);
void SetMenuPageNumber(void*, s32);
s32 SetClippedLabelItem(StorageCaption*, s32);
StorageText* GetMenuSlotName(StorageText*, s32);
extern void* gMessageBank;
const u8* GetMessageText(void*, u8, u32);
StorageText* AssignTemporaryTextMessage(StorageText*, const u8*);
void SetNumberPickerRange(void*, s32, s32, s32);
s32 PlaySoundEffect(void*, s32, s32);
#endif

void UpdateStoragePages(StorageMenu* self) {
    s32 item, quantity;
    StorageIcon* icon;
    u32 start;
    int i;
    start = self->bagPanel.page * 10;
    for (i = 0; i < 10; ++i) {
        self->bag->Read(&item, &quantity, self->bagPanel.group, start + i);
        icon = &self->bagPanel.icons[i];
        SetMenuIconItem(icon, item);
        SetMenuIconQuantity(icon, quantity);
    }
    int j;
    u32 base;
    StorageIcon* boxIcon;
    base = self->boxPanel.page * 10;
    for (j = 0; j < 10; ++j) {
        self->box->Read(&item, &quantity, base + j);
        boxIcon = &self->boxPanel.icons[j];
        SetMenuIconItem(boxIcon, item);
        SetMenuIconQuantity(boxIcon, quantity);
    }
    self->UpdateHand();
    self->Highlight();
}

void UpdateStorageHandIcon(StorageMenu* self) {
    s32 item = self->hand->item;
    SetMenuIconItem(&self->held, item);
    if (item == NoItem) {
#ifdef AWL_HOST
        s32 tool = self->hand->carried;
#else
        s32 tool = self->hand->tool;
#endif
        if (tool) {
            SetMenuIconActor(&self->held, GetMenuActorPreviewIndex(tool));
            SetMenuIconRotation(&self->held, 0.0f, 0.0f, 0.0f);
        }
    } else {
        SetMenuIconRotation(&self->held, -0.5235988f, 0.2617994f, 0.0f);
    }
}

void UpdateStoragePageNumbers(StorageMenu* self) {
    s32 pages = self->BagPages();
#ifdef AWL_HOST
    SetMenuPageCount(&self->bagPanel.caption, pages);
    SetMenuPageNumber(&self->bagPanel.caption, self->bagPanel.page + 1);
    SetMenuPageCount(&self->boxPanel.caption, self->PageCount());
    SetMenuPageNumber(&self->boxPanel.caption, self->boxPanel.page + 1);
#else
    SetMenuPageCount(self->bagPanel.caption, pages);
    SetMenuPageNumber(self->bagPanel.caption, self->bagPanel.page + 1);
    SetMenuPageCount(self->boxPanel.caption,
                reinterpret_cast<Method0<0x10, 0x140, s32>*>(self)->Invoke());
    SetMenuPageNumber(self->boxPanel.caption, self->boxPanel.page + 1);
#endif
}

void HighlightStorageSelection(StorageMenu* self) {
    for (int i = 0; i < 10; ++i) {
        SetMenuIconOverlayVisible(&self->bagPanel.icons[i], false);
        SetMenuIconOverlayVisible(&self->boxPanel.icons[i], false);
    }
    SetMenuIconOverlayVisible(&self->held, false);
    if (self->selection.source == StorageSelection::None) {
        return;
    }
    u32 position;
    StoragePanel* panel;
    if (self->selection.source == StorageSelection::Bag) {
        panel = &self->bagPanel;
    } else if (self->selection.source == StorageSelection::Box) {
        panel = &self->boxPanel;
    } else {
        if (self->selection.source == StorageSelection::Hand) {
            SetMenuIconOverlayVisible(&self->held, true);
            return;
        }
        return;
    }
    position = self->selection.position;
    if (position / 10 == panel->page) {
        SetMenuIconOverlayVisible(&panel->icons[position - panel->page * 10], true);
    }
}

void SelectStorageButton(StorageMenu* self, u32 id) {
    StorageButton* previous = self->selected;
    if (id < 25 && self->buttons[id].icon) {
        self->selected = &self->buttons[id];
        StoragePoint point;
        self->selected->icon->GetPosition(&point);
        self->caption.SetPosition(&point);
    }
    if (self->selected != previous) {
        if (previous) {
            previous->onFocus(self, previous->icon, false);
        }
        if (self->selected) {
            self->selected->onFocus(self, self->selected->icon, true);
        }
    }
}

bool LocateStorageSelection(StorageMenu* self, bool message) {
    s32 item = NoItem, quantity;
    if (self->selection.source == StorageSelection::Bag) {
        self->bag->Read(&item, &quantity, self->bagPanel.group, self->selection.position);
    } else if (self->selection.source == StorageSelection::Box) {
        self->box->Read(&item, &quantity, self->selection.position);
    } else if (self->selection.source == StorageSelection::Hand) {
        item = self->hand->item;
    }
    if (item != NoItem) {
#ifdef AWL_HOST
        if (!self->SelectItem(item)) {
#else
        if (!self->CanTransfer(item)) {
#endif
            return false;
        }
        self->Locate(item, true, message);
        RefreshStorage(self);
    }
    return true;
}

bool IsStorageGroupCompatible(StorageMenu*, s32 item, s32 group, s32 alternate) {
    if (item != NoItem) {
        const ItemInfo& info = itemTable[item];
        if (group != 0) {
            s32 page = Rucksack::PageForGroup(group);
            u8 mask = 1 << page;
            bool invalid = (info.group & mask) == 0;
            if (invalid && alternate != Rucksack::NoPage) {
                page = Rucksack::PageForGroup(alternate);
                mask = 1 << page;
                invalid = (info.group & mask) == 0;
            }
            if (invalid) {
                return false;
            }
        }
    }
    return true;
}

bool CompareStorageItems(StorageMenu* self, s32* bag, s32* box) {
    u32 bagPos, boxPos;
    if (self->OnBag()) {
        boxPos = self->selection.position;
        bagPos = self->BagPosition();
    } else if (self->OnBox()) {
        bagPos = self->selection.position;
        boxPos = self->BoxPosition();
    } else {
        *bag = 0;
        *box = 0;
        return false;
    }
    s32 first, second, quantity;
    self->bag->Read(&first, &quantity, self->bagPanel.group, bagPos);
    self->box->Read(&second, &quantity, boxPos);
    *bag = first;
    *box = second;
    if (first == second) {
        return true;
    }
    return false;
}

bool LocateStorageDestination(StorageMenu* self, s32 item, bool findSpace, bool message) {
    s32 pos;
    if (self->OnBag()) {
        if (self->bag->HasItem(item)) {
            if (!self->bag->CanChange(item, 1)) {
                if (message) {
                    NotifyStorage(self, StackFull, item);
                }
                return false;
            }
            pos = self->bag->FindPosition(item, self->bagPanel.group);
        } else if (findSpace) {
            if (!self->bag->HasSpace()) {
                if (message) {
                    NotifyStorage(self, NoSpace, item);
                }
                return false;
            }
            pos = self->bag->FindPosition(NoItem, self->bagPanel.group);
        } else {
            pos = self->BagPosition();
        }
        if (!AcceptsStorageItem(self, item, self->bagPanel)) {
            NotifyStorage(self, WrongGroup, item);
            return false;
        }
        if (pos < 0) {
            if (message) {
                NotifyStorage(self, NoSpace, item);
            }
            return false;
        }
        self->bagPanel.page = pos / 10;
        self->UpdatePages();
        self->Select(pos % 10);
    } else if (self->OnBox()) {
        if (self->box->HasItem(item)) {
            if (!self->box->CanChange(item, 1)) {
                if (message) {
                    NotifyStorage(self, StackFull, item);
                }
                return false;
            }
#ifdef AWL_HOST
            pos = self->box->FindSlot(item);
#else
            pos = self->box->FindPosition(item);
#endif
        } else if (findSpace) {
            if (!self->box->CanChange(item, 1)) {
                if (message) {
                    NotifyStorage(self, NoSpace, item);
                }
                return false;
            }
#ifdef AWL_HOST
            pos = self->box->FindSlot(NoItem);
#else
            pos = self->box->FindPosition(NoItem);
#endif
        } else {
            pos = self->BoxPosition();
        }
        if (!AcceptsStorageItem(self, item, self->boxPanel)) {
            NotifyStorage(self, WrongGroup, item);
            return false;
        }
        if (pos < 0) {
            if (message) {
                NotifyStorage(self, NoSpace, item);
            }
            return false;
        }
        self->boxPanel.page = pos / 10;
        self->UpdatePages();
        self->Select(pos % 10 + 10);
    }
    return true;
}

bool ExchangeStorageHandWithBag(StorageMenu* self, s32 held, s32 item, s32 position) {
    s32 added, removed;
    if (held == NoItem) {
        added = 0;
        removed = -1;
    } else if (self->bag->CanChange(held, 1)) {
        added = 1;
        removed = -1;
    } else {
        if (self->bag->HasItem(held)) {
            NotifyStorage(self, StackFull, held);
        } else {
            NotifyStorage(self, NoSpace, held);
        }
        return false;
    }
    if (!AcceptsStorageItem(self, held, self->bagPanel)) {
        NotifyStorage(self, WrongGroup, held);
        return false;
    }
    s32 newHeld;
    if (item != NoItem) {
        self->bag->ChangeAt(item, removed, -1, self->bagPanel.group, position);
        newHeld = item;
    } else {
        newHeld = NoItem;
    }
    if (held != NoItem) {
        s32 current, quantity;
        self->bag->Read(&current, &quantity, self->bagPanel.group, position);
        self->bag->ChangeAt(held, added, -1, self->bagPanel.group,
                            current == NoItem ? position : -1);
    }
    self->hand->item = newHeld;
    return true;
}

bool ExchangeStorageHandWithBox(StorageMenu* self, s32 held, s32 item, s32 position) {
    s32 added, removed;
    if (held == NoItem) {
        added = 0;
        removed = -1;
    } else if (self->box->CanChange(held, 1) == 1) {
        added = 1;
        removed = -1;
    } else {
        if (self->box->HasItem(held)) {
            NotifyStorage(self, StackFull, held);
        } else {
            NotifyStorage(self, NoSpace, held);
        }
        return false;
    }
    if (!AcceptsStorageItem(self, held, self->boxPanel)) {
        NotifyStorage(self, WrongGroup, held);
        return false;
    }
    s32 newHeld;
    if (item != NoItem) {
        self->box->Change(item, removed, position);
        newHeld = item;
    } else {
        newHeld = NoItem;
    }
    if (held != NoItem) {
        s32 current, quantity;
        self->box->Read(&current, &quantity, position);
        self->box->Change(held, added, current == NoItem ? position : -1);
    }
    self->hand->item = newHeld;
    return true;
}

void ReverseStorageSelection(StorageMenu* self) {
    StorageSelection swap;
    swap.source = StorageSelection::None;
    swap.position = 0;
    if (self->selection.source == StorageSelection::None) {
        return;
    }
    if (self->OnBag() && self->selection.source == StorageSelection::Bag) {
        return;
    }
    if (self->OnBox() && self->selection.source == StorageSelection::Box) {
        return;
    }
    if (self->OnBag()) {
        swap.source = StorageSelection::Bag;
        swap.position = self->BagPosition();
        self->Select(self->selection.position % 10 + 10);
        self->selection = swap;
    } else if (self->OnBox()) {
        swap.source = StorageSelection::Box;
        swap.position = self->BoxPosition();
        self->Select(self->selection.position % 10);
        self->selection = swap;
    }
}

// Cross-panel transfers are entered with the cursor on either the bag or the box.
bool ChooseStorageQuantity(StorageMenu* self, s32 bagItem, s32 boxItem) {
    s32 item, available, current;
    if (self->OnBag()) {
        available = self->box->Quantity(boxItem);
        current = self->bag->Quantity(boxItem);
        self->transfer.item = item = boxItem;
        self->transfer.direction = 2;
        self->transfer.position = self->bag->Slot(self->bagPanel.group, self->BagPosition());
        if (self->transfer.position < 0) {
            self->transfer.position = self->BagPosition();
        }
    } else if (self->OnBox()) {
        available = self->bag->Quantity(bagItem);
        current = self->box->Quantity(bagItem);
        self->transfer.item = item = bagItem;
        self->transfer.direction = 1;
        self->transfer.position = self->BoxPosition();
#ifndef __MWERKS__
    } else {
        return false;
#endif
    }
    s32 limit = 99 - current < available ? 99 - current : available;
    if (limit >= 1 && available == 1) {
        self->transfer.quantity = 1;
        self->Transfer(&self->transfer);
        self->selection.source = StorageSelection::None;
    } else if (limit >= 1) {
#ifdef AWL_HOST
        self->amount.SetRange(limit, 1, limit);
        self->amount.enabled = true;
#else
        SetNumberPickerRange(self->amount, limit, 1, limit);
        self->choosing = true;
#endif
    } else {
        self->selection.source = StorageSelection::None;
        NotifyStorage(self, StackFull, item);
        return false;
    }
    return true;
}

bool BeginStorageSelection(StorageMenu* self) {
    if (self->OnHand()) {
        self->selection.source = StorageSelection::Hand;
        self->selection.position = 0;
        self->Highlight();
    } else if (self->OnBag()) {
        u8 id = self->selected->id;
        self->selection.source = StorageSelection::Bag;
        self->selection.position = id + self->bagPanel.page * 10;
        self->Highlight();
        self->Select(10);
        self->LocateSelection(true);
    } else if (self->OnBox()) {
        s32 id = self->selected->id - 10;
        self->selection.source = StorageSelection::Box;
        self->selection.position = id + self->boxPanel.page * 10;
        self->Highlight();
        self->Select(0);
        self->LocateSelection(true);
    } else {
        return false;
    }
    PlaySoundEffect(self->sound, 3, 0);
    return true;
}

// The first selection is active when confirming a destination.
bool CompleteStorageSelection(StorageMenu* self) {
    bool success = true;
    s32 bagItem, boxItem, quantity;
    if (!self->OnBag() && !self->OnBox() && !self->OnHand()) {
        return false;
    }
    if (self->OnHand() || self->selection.source == StorageSelection::Hand) {
        s32 held = self->hand->item;
#ifdef AWL_HOST
        if (self->hand->carried != 0) {
#else
        if (self->hand->tool != 0) {
#endif
            self->selection.source = StorageSelection::None;
            PlaySoundEffect(self->sound, 2, 0);
            success = false;
        } else if (self->OnHand() && self->selection.source == StorageSelection::Hand) {
            self->selection.source = StorageSelection::None;
            PlaySoundEffect(self->sound, 2, 0);
            success = false;
        } else if (self->OnBag()) {
            u32 pos = self->BagPosition();
            self->bag->Read(&bagItem, &quantity, self->bagPanel.group, pos);
            if (!self->ExchangeBag(held, bagItem, pos)) {
                self->selection.source = StorageSelection::None;
                PlaySoundEffect(self->sound, 2, 0);
                success = false;
            }
        } else if (self->selection.source == StorageSelection::Bag) {
            u32 pos = self->selection.position;
            self->bag->Read(&bagItem, &quantity, self->bagPanel.group, pos);
            if (!self->ExchangeBag(held, bagItem, pos)) {
                self->selection.source = StorageSelection::None;
                PlaySoundEffect(self->sound, 2, 0);
                success = false;
            }
        } else if (self->OnBox()) {
            u32 pos = self->BoxPosition();
            self->box->Read(&boxItem, &quantity, pos);
            if (!self->ExchangeBox(held, boxItem, pos)) {
                self->selection.source = StorageSelection::None;
                PlaySoundEffect(self->sound, 2, 0);
                success = false;
            }
        } else if (self->selection.source == StorageSelection::Box) {
            u32 pos = self->selection.position;
            self->box->Read(&boxItem, &quantity, pos);
            if (!self->ExchangeBox(held, boxItem, pos)) {
                self->selection.source = StorageSelection::None;
                PlaySoundEffect(self->sound, 2, 0);
                success = false;
            }
        }
        self->selection.source = StorageSelection::None;
    } else if (self->OnBag() && self->selection.source == StorageSelection::Bag) {
        u32 pos = self->BagPosition();
        if (static_cast<u32>(self->selection.position) != pos) {
            self->bag->Swap(self->bagPanel.group, self->selection.position, pos);
        }
        self->selection.source = StorageSelection::None;
    } else if (self->OnBox() && self->selection.source == StorageSelection::Box) {
        u32 pos = self->BoxPosition();
        if (static_cast<u32>(self->selection.position) != pos) {
            self->box->Swap(self->selection.position, pos);
        }
        self->selection.source = StorageSelection::None;
    } else {
        if (self->SameItem(&bagItem, &boxItem)) {
            if (bagItem == NoItem && boxItem == NoItem) {
                self->selection.source = StorageSelection::None;
                RefreshStorage(self);
                PlaySoundEffect(self->sound, 2, 0);
                return true;
            }
        } else {
            if ((bagItem == NoItem && self->selection.source == StorageSelection::Bag) ||
                (boxItem == NoItem && self->selection.source == StorageSelection::Box)) {
                self->Reverse();
            }
            s32 item;
            bool findSpace = true;
            if (self->selection.source == StorageSelection::Bag) {
                item = bagItem;
                if (boxItem == NoItem) {
                    findSpace = false;
                }
            } else if (self->selection.source == StorageSelection::Box) {
                item = boxItem;
                if (bagItem == NoItem) {
                    findSpace = false;
                }
#ifndef __MWERKS__
            } else {
                return false;
#endif
            }
            if (!self->Locate(item, findSpace, true)) {
                self->selection.source = StorageSelection::None;
                RefreshStorage(self);
                PlaySoundEffect(self->sound, 2, 0);
                return false;
            }
        }
        if (!self->ChooseQuantity(bagItem, boxItem)) {
            PlaySoundEffect(self->sound, 2, 0);
            success = false;
        }
    }
    if (success) {
        PlaySoundEffect(self->sound, 3, 0);
    }
    RefreshStorage(self);
    return true;
}

void UpdateStorageCaption(StorageMenu* self) {
    StorageText text;
    void* messages = gMessageBank;
    u32 id = self->selected->id;
    StorageButton* button = self->Find(id);
    s32 type = button->type;
    if (type != 1) {
        // The hand is slot 20. The bag and box occupy slots 0 through 19.
        if (id == 20 || id <= 19) {
#ifdef AWL_HOST
            StorageIcon* icon = static_cast<StorageIcon*>(button->icon);
#else
            StorageIcon* icon = self->Find(id)->icon;
#endif
            SetClippedLabelItem(&self->caption, icon->item);
            if (icon->item != NoItem) {
                self->ShowCaption();
#ifdef AWL_HOST
            } else if (icon->actor != -1) {
                GetMenuSlotName(&text, icon->actor);
#else
            } else if (icon->slot != -1) {
                GetMenuSlotName(&text, icon->slot);
#endif
                self->ShowCaption(text);
            } else {
                self->HideCaption();
            }
        }
    } else if (button->key == 1) {
#ifdef AWL_HOST
        AssignTemporaryTextMessage(&text, GetMessageText(messages, 0x41, self->Label()));
#else
        AssignTemporaryTextMessage(&text,
                    GetMessageText(messages, 0x41,
                                reinterpret_cast<Method0<0x10, 0x130, s32>*>(self)->Invoke()));
#endif
        self->ShowCaption(text);
    } else {
        self->HideCaption();
    }
}
}

struct StorageBounds {
    StoragePoint& upperLeft;
    StoragePoint& lowerRight;

    StorageBounds(StoragePoint& first, StoragePoint& last) : upperLeft(first), lowerRight(last) {}

    static f32& X(StoragePoint& p) { return p.x; }
    static f32& Y(StoragePoint& p) { return p.y; }

    void Inset(f32 margin) {
        X(upperLeft) += margin;
        Y(upperLeft) += margin;
        X(lowerRight) -= margin;
        Y(lowerRight) -= margin;
    }
};

#ifdef __MWERKS__
#pragma push
#pragma opt_propagation off
#endif
#ifdef AWL_HOST
extern "C" void PositionStorageIcons(StorageMenu*, StorageIcon* icons, StoragePoint* start, StoragePoint* end) {
#else
extern "C" void PositionStorageIcons(StorageMenu*, StoragePanel* panel, StoragePoint* start, StoragePoint* end) {
#endif
    StorageBounds bounds(*start, *end);
    bounds.Inset(24.0f);

    StoragePoint point;
    StorageIcon* icon;
    for (s32 row = 0; row < 2; ++row) {
        point.y = start->y + row * 48;
        for (s32 col = 0; col < 5; ++col) {
            point.x = start->x + col * 54;
#ifdef AWL_HOST
            icon = &icons[col + row * 5];
#else
            icon = &panel->icons[col + row * 5];
#endif
            icon->SetPosition(&point);
            SetMenuIconRotation(icon, -0.5235988f, 0.2617994f, 0.0f);
            icon->SetDepth(900.0f);
        }
    }
}
#ifdef __MWERKS__
#pragma pop
#endif
