#include "game/Rucksack.h"
#ifdef AWL_HOST
#include "game/RucksackWindow.h"
#include "game/RuntimeState.h"

typedef TemporaryMenuText HoverText;
typedef MenuIcon ItemIcon;
extern "C" {
void SetClippedLabelItem(ClippedLabel*, s32);
s32 ShowClippedLabel(ClippedLabel*);
void HideClippedLabel(ClippedLabel*);
MenuTextBuffer* GetMenuSlotName(MenuTextBuffer*, s32);
void SetMenuCaptionName(NamedLabel*, const MenuTextBuffer*);
void ApplyMenuCaptionName(NamedLabel*);
#else
#include "game/RucksackMenu.h"
#include "game/Task.h"

// The window vtable uses the SlotMessage names for the inherited dialog callbacks.
struct SlotMessage {
    SlotMessage();
    virtual ~SlotMessage();
    virtual void Open(s32, s32, s32);
    virtual void Close();
    virtual void Begin();
    virtual bool End();
    virtual void Show(s32, s32, s32, s32);
    virtual void Notify(MessageRequest*);
    virtual void ClearRequest(MessageRequest*);
    DialogState state;
    MessageRequest request;
};

struct RucksackTask : Task, virtual SlotMessage {};

struct RucksackMenu : RucksackTask, RucksackMenuData {
    RucksackMenu();
    virtual ~RucksackMenu();
    s32 BeginUpdate(u32 events);
    s32 Draw(u32 events);
    virtual u8 Slot54();
    virtual s32 Slot58();
    virtual u8 Slot5C();
    virtual u32 Pages();
    virtual void UpdateItems();
    virtual void UpdatePage();
    virtual void Slot6C();
    virtual void Select(s32 index);
    virtual void UpdateSelection();
    virtual void UpdatePreview();
    virtual void Exchange();
    virtual void Slot80();
    virtual s32 Slot84();
    virtual void Slot88();
    virtual u8 Slot8C();
    virtual void Slot90();
    virtual void Slot94();
    virtual void SelectTab() = 0;
    virtual void ScrollTabs(s32 direction) = 0;
    virtual void SelectItem() = 0;
    virtual void SelectHeldItem() = 0;
    virtual void CancelSelection() = 0;
    virtual void SlotAC();
    virtual void PreviousPage();
    virtual void NextPage();
    virtual void Focus(SlotWidget*, bool);
    virtual void SlotBC();
    virtual void BuildSlots() = 0;
    virtual void UpdateWidgets() = 0;
    virtual void HandleInput(u32 repeat, u32 pressed) = 0;
    virtual void DrawWidgets() = 0;
    virtual u8 BeginSelection() = 0;
    virtual s32 UpdateSelectionInput() = 0;
    virtual void UpdateFocus() = 0;
    void Notify(MessageRequest*);
    void ClearRequest(MessageRequest*);
    void Show(s32, s32, s32, s32);
    virtual void FinishRequest(MessageRequest*, s32);
    virtual void FinishClear(MessageRequest*);

    // The selected slot and hand slot are both present in the active menu.
    RucksackButton* Find(u8 index) {
        for (u32 i = 0; i < count; ++i) {
            RucksackButton* entry = &entries[i];
            if (index == entry->id)
                return entry;
        }
        return NULL;
    }

    void Refresh() {
        UpdateItems();
        UpdatePage();
        UpdateFocus();
        Select(selected->id);
        if (selected->icon) {
            selected->focus(this, selected->icon, true);
        }
    }
};

struct PlayerHands {
    u8 fields[0x3F2];
    bool locked;
};

struct HoverText {
    HoverText();
    virtual ~HoverText();
    u32 capacity;
    u8* text;
};

extern "C" {
extern PlayerHands* gRuntimeState;
extern void* gMessageBank;
void SetClippedLabelItem(RucksackCaption*, s32);
void ShowClippedLabel(RucksackCaption*);
void HideClippedLabel(RucksackCaption*);
HoverText* GetMenuSlotName(HoverText*, s32);
void SetMenuCaptionName(RucksackCaption*, const HoverText*);
void ApplyMenuCaptionName(RucksackCaption*);
HoverText* AssignTemporaryTextMessage(HoverText*, const u8*);
#endif
const u8* GetMessageText(void*, u32, u32);
}

void RucksackMenu::Select(s32 index) {
    RucksackButton* previous = selected;
#ifdef AWL_HOST
    if (index == RucksackButton::CurrentTab) index = 25 + group;
    if (index >= 0 && index < RucksackButton::Count) {
        Point point;
        selected = &slots[index];
        static_cast<ConsoleElement*>(selected->icon)->GetPosition(&point);
        if (index < 25) point.y += 8.0f;
        cursor.SetPosition(&point);
    }
#else
    if (index < RucksackButton::Count) {
        MenuPoint point;
        selected = &slots[index];
        static_cast<SlotWidget*>(selected->icon)->GetPosition(point);
        if (index < 25) {
            point.y += 8.0f;
        }
        cursor.SetPosition(point);
    } else if (index == RucksackButton::CurrentTab) {
        MenuPoint point;
        selected = &slots[25 + group];
        static_cast<SlotWidget*>(selected->icon)->GetPosition(point);
        cursor.SetPosition(point);
    }
#endif
    if (selected != previous) {
        if (previous) {
            previous->focus(this, previous->icon, false);
        }
        if (selected) {
            selected->focus(this, selected->icon, true);
        }
    }
    UpdateSelection();
}

void RucksackMenu::UpdateSelection() {
    HoverText text;
    void* messages = gMessageBank;
    u8 index = selected->id;
    RucksackButton* entry = Find(index);
    if (int(entry->labelKind) != RucksackButton::FixedLabel) {
        if (index == RucksackButton::Hand || index <= 24) {
            ItemIcon* widget = static_cast<ItemIcon*>(entry->icon);
            SetClippedLabelItem(&cursor, widget->item);
            if (widget->item != 0) {
#ifdef AWL_HOST
                cursor.enabled = true;
#else
                cursor.visible = true;
#endif
                ShowClippedLabel(&cursor);
            } else if (widget->actor != -1) {
                GetMenuSlotName(&text, widget->actor);
                SetMenuCaptionName(&cursor, &text);
                ApplyMenuCaptionName(&cursor);
#ifdef AWL_HOST
                cursor.enabled = true;
#else
                cursor.visible = true;
#endif
                ShowClippedLabel(&cursor);
            } else {
#ifdef AWL_HOST
                cursor.enabled = false;
#else
                cursor.visible = false;
#endif
                HideClippedLabel(&cursor);
            }
        }
    } else if (entry->label != 0) {
        AssignTemporaryTextMessage(&text, GetMessageText(messages, 0x41, entry->label));
        SetMenuCaptionName(&cursor, &text);
        ApplyMenuCaptionName(&cursor);
#ifdef AWL_HOST
        cursor.enabled = true;
#else
        cursor.visible = true;
#endif
        ShowClippedLabel(&cursor);
    } else {
#ifdef AWL_HOST
        cursor.enabled = false;
#else
        cursor.visible = false;
#endif
        HideClippedLabel(&cursor);
    }
}

static inline void ShowGroupChange(RucksackMenu* self, s32 held, const ItemInfo& item) {
    if (self->group != 0) {
        s32 page = Rucksack::PageForGroup(self->group);
        if (!(item.group & static_cast<u8>(1 << page))) {
#ifdef AWL_HOST
            self->Queue(0x1000000, held, 0);
#else
            self->Open(0x1000000, held, 0);
#endif
        }
    }
}

static inline void ShowFull(RucksackMenu* self, s32 held) {
    if (self->bag->HasItem(held)) {
#ifdef AWL_HOST
        self->Queue(0x1000001, held, 0);
#else
        self->Open(0x1000001, held, 0);
#endif
    } else {
#ifdef AWL_HOST
        self->Queue(0x1000002, held, 0);
#else
        self->Open(0x1000002, held, 0);
#endif
    }
}

static inline void ExchangeHand(RucksackMenu* self, s32 held, const s32& item) {
    self->bag->Change(held, 1);
    if (item == 0) {
        self->player->item = 0;
    } else {
        self->bag->Change(item, -1);
        self->player->item = item;
    }
}

void RucksackMenu::Exchange() {
    s32 held;
    const ItemInfo* info;
    s32 item, quantity;
#ifdef AWL_HOST
    u8 locked = gRuntimeState->field3F2;
#else
    u8 locked = gRuntimeState->locked;
#endif
    if (locked && (source == 1 || selected->id == RucksackButton::Hand)) {
#ifdef AWL_HOST
        Queue(0x1000003, 0, 0);
#else
        Open(0x1000003, 0, 0);
#endif
        return;
    }
    s32 originSlot = source;
    u8 index;
    if (originSlot == 1 && selected->id == RucksackButton::Hand) {
        held = player->item;
        if (held == 0)
            return;
        if (bag->CanChange(held, 1)) {
            info = &itemTable[held];
            bag->Change(held, 1);
            player->item = 0;
            ShowGroupChange(this, held, *info);
        } else {
            ShowFull(this, held);
        }
        return;
    }
    if (originSlot == 1) {
        bag->Read(&item, &quantity, group, selected->id + page * 25);
        held = player->item;
    } else if ((index = selected->id) == RucksackButton::Hand) {
        bag->Read(&item, &quantity, group, originSlot - 2);
        held = player->item;
    } else {
        RucksackButton* handSlot = Find(RucksackButton::Hand);
        u32 from = originSlot - 2;
        u32 to = index + page * 25;
        bool swap = true;
        if (handSlot->icon && from == to) {
            if (locked) {
#ifdef AWL_HOST
                Queue(0x1000003, 0, 0);
#else
                Open(0x1000003, 0, 0);
#endif
                return;
            }
            bag->Read(&item, &quantity, group, from);
            held = player->item;
            Select(RucksackButton::Hand);
            swap = false;
        }
        if (swap) {
            bag->Swap(group, from, to);
            return;
        }
    }
    if (player->carried != 0)
        return;
    if (!held && !item)
        return;
    if (held == item)
        return;
    if (!held) {
        bag->Change(item, -1);
        player->item = item;
    } else if (bag->CanChange(held, 1)) {
        info = &itemTable[held];
        // Both retail branches exchange the item after checking the stack.
        if (bag->HasItem(held)) {
            ExchangeHand(this, held, item);
        } else {
            ExchangeHand(this, held, item);
        }
        ShowGroupChange(this, held, *info);
    } else {
        ShowFull(this, held);
    }
}

void RucksackMenu::PreviousPage() {
    if (page != 0) {
        --page;
        Refresh();
    }
}

void RucksackMenu::NextPage() {
    if (page < Pages() - 1) {
        ++page;
        Refresh();
    }
}

#ifndef AWL_HOST
inline TabSet::TabSet(RucksackTab* tabs, s32 count) : tabs(tabs), count(count), current(0) {
    SelectMenuTab(this, current);
}

inline TabSet::~TabSet() {}

struct RucksackWindow : RucksackMenu {
    RucksackWindow();
    virtual ~RucksackWindow();
    virtual void SelectTab();
    virtual void ScrollTabs(s32 direction);
    virtual void SelectItem();
    virtual void SelectHeldItem();
    virtual void CancelSelection();
    virtual void BuildSlots();
    virtual void UpdateWidgets();
    virtual void HandleInput(u32 repeat, u32 pressed);
    virtual void DrawWidgets();
    virtual u8 BeginSelection();
    virtual s32 UpdateSelectionInput();
    virtual void UpdateFocus();

    RucksackPanel left, right;
    RucksackTab tabs[7];
    TabSet selection;
};

RucksackWindow::RucksackWindow() : left(0, 0, 0, 0, 0), right(0, 0, 0, 0, 0), selection(tabs, 7) {
    BuildSlots();
    UpdateItems();
    UpdatePage();
    UpdateFocus();
    Select(selected->id);
    Focus(static_cast<SlotWidget*>(selected->icon), true);
}

RucksackWindow::~RucksackWindow() {}
#endif
