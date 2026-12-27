#include "game/Field.h"
#include "game/Virtual.h"

struct InventoryPoint {
    f32 x, y;
};

struct InventoryWidget : VirtualSlots<4, 8> {
    virtual void SetPosition(const InventoryPoint& position);
    virtual void GetPosition(InventoryPoint& position) const;
};

struct InventoryMenu;

struct InventoryEntry {
    u8 id;
    InventoryWidget* widget;
    u8 actions[0x24];
    void (*setFocus)(InventoryMenu* menu, InventoryWidget* widget, bool focused);
    u8 data[8];
};

struct InventoryMenu {
    u8 prefix[0x50];
    InventoryEntry entries[43];
    InventoryEntry* table;
    s32 count;
    InventoryEntry* current;
    u8 data[0x1A50 - 0x9C4];
    InventoryWidget cursor;

    void Select(s32 index, InventoryPoint& position) {
        current = &entries[index];
        current->widget->GetPosition(position);
        cursor.SetPosition(position);
    }
};

extern "C" {
void BuildRegisterRecords(InventoryMenu*, s32, s32, s32);
void RefreshRegisterPageIcons(InventoryMenu*);
void RefreshRegisterCursorDetails(InventoryMenu*);
void* SetMoneyCounterValue(void*, s32);
}

static inline void UpdatePageArrows(InventoryMenu* menu) {
    s32 pages = Field<s32>(menu, 0x798C) / 32;
    if (Field<s32>(menu, 0x7990) == 0) {
        Field<u8>(menu, 0x10B5) = 0;
    } else {
        Field<u8>(menu, 0x10B5) = 1;
    }
    s32 page = Field<s32>(menu, 0x7990);
    if (page == pages - 1) {
        Field<u8>(menu, 0x1245) = 0;
    } else {
        Field<u8>(menu, 0x1245) = 1;
    }
}

extern "C" void CancelRegisterDaySelection(InventoryMenu* menu) {
    BuildRegisterRecords(menu, Field<s32>(menu, 0x79A4), Field<s32>(menu, 0x79A8), Field<s32>(menu, 0x79AC));
    RefreshRegisterPageIcons(menu);
    InventoryEntry* previous = menu->current;
    u32 id = previous->id;
    InventoryPoint position;
    if (id < 43) {
        menu->Select(id, position);
    } else if (id == 44) {
        menu->Select(Field<s32>(menu, 0x7994) + 37, position);
    }
    if (menu->current != previous) {
        if (previous) {
            previous->setFocus(menu, previous->widget, false);
        }
        if (menu->current) {
            menu->current->setFocus(menu, menu->current->widget, true);
        }
    }
    RefreshRegisterCursorDetails(menu);
    u8* self = reinterpret_cast<u8*>(menu);
    if (Field<s32>(menu, 0x7994) == 0) {
        SetMoneyCounterValue(self + 0x1660, Field<s32>(menu, 0x7658));
        SetMoneyCounterValue(self + 0x17B0, Field<s32>(menu, 0x765C));
        SetMoneyCounterValue(self + 0x1900, Field<s32>(menu, 0x7660));
    } else {
        SetMoneyCounterValue(self + 0x1660, Field<s32>(menu, 0x7968));
        SetMoneyCounterValue(self + 0x17B0, Field<s32>(menu, 0x796C));
        SetMoneyCounterValue(self + 0x1900, Field<s32>(menu, 0x7970));
    }
    UpdatePageArrows(menu);
}

extern "C" void ShowPreviousRegisterPage(InventoryMenu* menu) {
    if (Field<s32>(menu, 0x7990) > 0) {
        --Field<s32>(menu, 0x7990);
        RefreshRegisterPageIcons(menu);
        UpdatePageArrows(menu);
        RefreshRegisterCursorDetails(menu);
    }
}

extern "C" void ShowNextRegisterPage(InventoryMenu* menu) {
    if (Field<s32>(menu, 0x7990) < Field<s32>(menu, 0x798C) / 32 - 1) {
        ++Field<s32>(menu, 0x7990);
        RefreshRegisterPageIcons(menu);
        UpdatePageArrows(menu);
        RefreshRegisterCursorDetails(menu);
    }
}

struct InventoryMessage : VirtualSlots<0x10, 0x5C> {
    virtual void Show(u32 id, s32, s32, s32) = 0;
};

struct ItemName {
    u32 data[3];
};

extern "C" {
extern u8* gDialogTask;
extern u8* gSaveGame;
void ConstructTemporaryTextBuffer(ItemName*);
void DestroyTemporaryTextBuffer(ItemName*, s16);
void FormatFarmOrderNotice(void*, ItemName*);
u32 GetTextBufferData(const void*);
void SetDialogueString(void*, s32, u32);
void TryOpenDialogueWindow(void*, s32, s32, u32, s32, s32, s32, void (*)(s32));
void CollectOrderBalance(s32);

void StartShopMenuDialog(InventoryMessage* self, const u32* id) {
    u8* message = gDialogTask;
    ItemName name;
    ConstructTemporaryTextBuffer(&name);
    if (*id & 0x20000000) {
        self->Show(*id, 0, 0, 0x70);
    }
    switch (*id) {
    case 0:
        FormatFarmOrderNotice(gSaveGame + 0x11A9C, &name);
        SetDialogueString(message, 0, GetTextBufferData(&name));
        self->Show(0xC6, 0, 1, 0x70);
        break;
    }
    DestroyTemporaryTextBuffer(&name, -1);
}

void FinishShopMenuDialog(void*, const s32* id) {
    switch (*id) {
    case 0:
        Field<s32>(gSaveGame, 0x11AFC) = 0;
        break;
    }
    Field<s32>(gDialogTask, 0x58) = 0;
}

void OpenShopMenuDialog(void* self, u32 id, s32 arg, s32 state, s32 flags) {
    u8* message = gDialogTask;
    if (id & 0x20000000) {
        id &= ~0x20000000;
    }
    TryOpenDialogueWindow(message, 1, 0x29, id, -1, flags, arg, CollectOrderBalance);
    Field<s32>(Field<void*>(self, 0x4C), 0xC) = state;
}
}

struct MessageState;
typedef void (MessageState::*StateHandler)();

extern "C" {
extern StateHandler messagePlaybackHandlers[];
void SetMessagePlaybackState(void* state, s32 index);
s32 TickMenuDialog(void* handler, s32 arg, u32 events);

s32 HandleShopMenuDialogInput(void* self, s32 arg, u32 events) {
    u8* message = gDialogTask;
    // The original checks the active handler twice.
    if (Field<StateHandler>(message, 0x308) == messagePlaybackHandlers[4] &&
        Field<StateHandler>(message, 0x308) == messagePlaybackHandlers[4]) {
        SetMessagePlaybackState(message + 0xCC, 0);
    }
    return TickMenuDialog(Field<void*>(self, 0x4C), arg, events);
}

extern void* gSoundManager;
void SelectMenuTab(void* control, s32 index);
void ShowDailyRegisterTab(void*);
void ShowSeasonalRegisterTab(void*);
void ShowOverallRegisterTab(void*);
s32 PlaySoundEffect(void*, s32, s32);
}

static inline void RefreshCategory(void* self) {
    switch (Field<s32>(self, 0x7994)) {
    case 0:
        ShowDailyRegisterTab(self);
        break;
    case 1:
        ShowSeasonalRegisterTab(self);
        break;
    case 2:
    default:
        ShowOverallRegisterTab(self);
        break;
    }
}

extern "C" void SelectRegisterTab(u8* self) {
    s32 previous = Field<s32>(self, 0x7994);
    SelectMenuTab(self + 0x7338, *Field<u8*>(self, 0x9C0) - 37);
    Field<s32>(self, 0x7994) = Field<s32>(self, 0x7344);
    if (previous != Field<s32>(self, 0x7994)) {
        RefreshCategory(self);
    }
    PlaySoundEffect(gSoundManager, 5, 0);
}

extern "C" void ChangeRegisterTab(u8* self, s32 direction) {
    if (direction == 2) {
        SelectMenuTab(self + 0x7338, Field<s32>(self, 0x7344) - 1);
    } else if (direction == 3) {
        SelectMenuTab(self + 0x7338, Field<s32>(self, 0x7344) + 1);
    } else {
        return;
    }
    Field<s32>(self, 0x7994) = Field<s32>(self, 0x7344);
    RefreshCategory(self);
    PlaySoundEffect(gSoundManager, 5, 0);
}
