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

extern "C" void UpdateRegisterPageArrows(InventoryMenu* menu) {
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

extern "C" void SelectRegisterButton(InventoryMenu* menu, u32 id) {
    InventoryEntry* previous = menu->current;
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
}

static inline void RefreshPage(InventoryMenu* menu) {
    RefreshRegisterPageIcons(menu);
    SelectRegisterButton(menu, menu->current->id);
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
    UpdateRegisterPageArrows(menu);
}

struct RegisterName {
    u32 data[3];
    RegisterName();
    ~RegisterName();
};

extern "C" {
s32 HandleSpinnerInput(void*, u32, u32);
s32 HandleNumberPickerInput(void*, u32, u32);
s32 GetNumberPickerValue(void*);
void CopyMenuLabelText(void*, RegisterName*);
void SetMenuSeasonLabel(void*, s32);
void SetMenuDayLabel(void*, u16);
RegisterName* CopyConsoleYearLabel(RegisterName*, u16);
void ConfirmRegisterDateListSelection(InventoryMenu*);
void CancelRegisterDateListSelection(InventoryMenu*);
void ConfirmRegisterDaySelection(InventoryMenu*);
void CancelRegisterDaySelection(InventoryMenu*);

u8 HandleRegisterDateListInput(InventoryMenu* menu, u32 repeat, u32 pressed) {
    u8* self = reinterpret_cast<u8*>(menu);
    s32 result = HandleSpinnerInput(self + 0x1CD4, repeat, pressed);
    u8 changed = 0;
    switch (result) {
    case 3:
        ConfirmRegisterDateListSelection(menu);
        break;
    case 4:
        CancelRegisterDateListSelection(menu);
        break;
    case 2:
        changed = 1;
        break;
    case 0:
        return 1;
    }
    if (changed) {
        if (menu->current->id == 32) {
            BuildRegisterRecords(menu, Field<s32>(menu, 0x1CF4), Field<s32>(menu, 0x79A8),
                       Field<s32>(menu, 0x79AC));
        } else if (menu->current->id == 33) {
            BuildRegisterRecords(menu, Field<s32>(menu, 0x79A4), Field<s32>(menu, 0x1CF4),
                       Field<s32>(menu, 0x79AC));
        }
        RefreshPage(menu);
    }
    return 0;
}

void ConfirmRegisterDateListSelection(InventoryMenu* menu) {
    u8* self = reinterpret_cast<u8*>(menu);
    RegisterName name;
    if (menu->current->id == 32) {
        Field<s32>(menu, 0x79A4) = Field<s32>(menu, 0x1CF4);
        CopyMenuLabelText(self + 0x258C, CopyConsoleYearLabel(&name, Field<s32>(menu, 0x79A4)));
    } else if (menu->current->id == 33) {
        Field<s32>(menu, 0x79A8) = Field<s32>(menu, 0x1CF4);
        SetMenuSeasonLabel(self + 0x2624, Field<s32>(menu, 0x79A8));
    }
    BuildRegisterRecords(menu, Field<s32>(menu, 0x79A4), Field<s32>(menu, 0x79A8), Field<s32>(menu, 0x79AC));
    RefreshPage(menu);
}

void CancelRegisterDateListSelection(InventoryMenu* menu) {
    BuildRegisterRecords(menu, Field<s32>(menu, 0x79A4), Field<s32>(menu, 0x79A8), Field<s32>(menu, 0x79AC));
    RefreshPage(menu);
}

u8 HandleRegisterDayInput(InventoryMenu* menu, u32 repeat, u32 pressed) {
    u8* self = reinterpret_cast<u8*>(menu);
    s32 result = HandleNumberPickerInput(self + 0x1EC8, repeat, pressed);
    u8 changed = 0;
    switch (result) {
    case 3:
        ConfirmRegisterDaySelection(menu);
        break;
    case 4:
        CancelRegisterDaySelection(menu);
        break;
    case 2:
        changed = 1;
        break;
    case 0:
        return 1;
    }
    if (changed) {
        s32 index = GetNumberPickerValue(self + 0x1EC8);
        BuildRegisterRecords(menu, Field<s32>(menu, 0x79A4), Field<s32>(menu, 0x79A8), index - 1);
        RefreshPage(menu);
    }
    return 0;
}

void ConfirmRegisterDaySelection(InventoryMenu* menu) {
    u8* self = reinterpret_cast<u8*>(menu);
    RegisterName name;
    Field<s32>(menu, 0x79AC) = GetNumberPickerValue(self + 0x1EC8) - 1;
    SetMenuDayLabel(self + 0x26B8, Field<s32>(menu, 0x79AC));
    BuildRegisterRecords(menu, Field<s32>(menu, 0x79A4), Field<s32>(menu, 0x79A8), Field<s32>(menu, 0x79AC));
    RefreshPage(menu);
}
}
