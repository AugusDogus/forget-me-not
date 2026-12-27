#ifdef AWL_HOST
#include "game/MessagePlayer.h"
#include "game/RuntimeState.h"
#include "game/SoundPlayback.h"
#include "wlp1/SeedMakerMenus.h"

extern "C" {
extern ConversationWindow* gDialogTask;
s32 GetEventMessageAnswer(const ConversationWindow*);
void QueueMenuLightingUpdate(TaskManager*);
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
}

void SeedMakerMenu::DrawGrid(NumberPicker* picker) {
    TaskManager* tasks = TaskManager::Instance();
    QueueMenuLightingUpdate(tasks);
    model.Register(tasks);
    QueueMenuBlending(tasks);
    QueueMenuAgcPass(tasks);
    if (!picker || !picker->enabled) cursor.Register(tasks);
    if (picker) picker->Register(tasks);
    season.Register(tasks);
    day.Register(tasks);
    left.Register(tasks);
    right.Register(tasks);
    pageLabel.Register(tasks);
    money.Register(tasks);
    clock.Register(tasks);
    if (preview.item != NoItem) preview.Register(tasks);
    for (int i = 0; i < 25; ++i) items[i].Register(tasks);
    equipped.Register(tasks);
    tabs[group].Register(tasks);
    panel.Register(tasks);
}

void CropOutMenu::SelectItem() {
    s32 item, count;
    bag->Read(&item, &count, group, selected->id + page * 25);
    PlaySoundEffect(sound, item != NoItem ? 3 : 2, NULL);
    Queue(item != NoItem ? 1 : 0, 0, 0);
}

void CropOutMenu::FinishRequest(const s32& type, s32 offset) {
    switch (type) {
    case 0: Show(0x5C, 0, 0, offset); break;
    case 1: Show(0x5A, 0, 0, offset); break;
    }
}

void CropOutMenu::FinishClear(const s32& type) {
    if (type != 1 || GetEventMessageAnswer(gDialogTask) != 0) return;
    s32 item, count;
    bag->Read(&item, &count, group, selected->id + page * 25);
    if (!bag->Change(item, -1)) {
        Queue(0, 0, 0);
        return;
    }
    gRuntimeState->field34 = item;
    UpdateItems();
    ReturnToShelf(9);
}

void CropOutMenu::CancelSelection() {
    gRuntimeState->field34 = NoItem;
    ReturnToShelf(9);
    PlaySoundEffect(sound, 2, NULL);
}
#else
#include "game/Field.h"
#include "game/Rucksack.h"
#include "game/Task.h"
#include "game/Virtual.h"

struct InventoryMenu;

struct InventorySlot {
    typedef void (*Button)(InventoryMenu*, InventorySlot*);
    u8 id;
    u8 data[3];
    void* icon;
    u8 up, down, left, right;
    Button onA, onB, onX, onY, onZ, onL, onR;
    void (*scroll)(InventoryMenu*, s32, InventorySlot*);
    u8 trailing[0xC];
};

typedef Method1<4, 0x18, void, TaskManager*> MenuWidget;

// Direction entries can refer to the page shortcut (0x25) or stop marker (0x24).
struct InventoryNavigation {
    u8 data[0x50];
    InventorySlot slots[37];
};

struct InventoryMenu {
    u8 data[0x4C];
    void* dialog;
    u8 data50[0x7A8];
    InventorySlot* selection;
    u8 field7FC[8];
    u8 items[25][0x250];
    u8 reserved[0x12A8];
    Rucksack* rucksack;
    void* field5480;
    void* audio;
    s32 state;
    u32 page;
    u32 section;
    u8 field5494[8];
    s32 next;
    s32 previous;
    s32 field54A4;
    s32 timer;

    InventorySlot* Slot(u32 id) {
        if (id == 0x25) {
            return &Field<InventoryNavigation>(this, 0).slots[page + 25];
        }
        return &Field<InventoryNavigation>(this, 0).slots[id];
    }
};

struct MenuPad {
    u32 held;
    u32 previous;
    u32 pressed;
    u32 repeat;
    u8 data[0xC];
    u8 left, right;
};

struct InventoryDialog : VirtualSlots<0x10, 0xE4> {
    virtual void Show(s32, s32, s32, void*) = 0;
};

extern "C" {
extern MenuPad padCopyStatus;
extern void* gRuntimeState;
extern void* gDialogTask;
bool IsPreviewMotionFinished(void*);
void PlaySoundEffect(void*, s32, s32);
void QueueMenuLightingUpdate(TaskManager*);
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);

s32 UpdateCropOutSelectionInput(InventoryMenu* self) {
    u32 repeat = padCopyStatus.repeat;
    u32 pressed = padCopyStatus.pressed;
    reinterpret_cast<Method2<0x10, 0x94, void, u32, u32>*>(self)->Invoke(repeat, pressed);
    if (IsPreviewMotionFinished(&Field<u8>(self, 0x53AC))) {
        reinterpret_cast<Method0<0x10, 0x5C, void>*>(self)->Invoke();
    }
    static_cast<Method0<0, 0x14, void>*>(self->dialog)->Invoke();
    if (!static_cast<Method2<0, 0x18, bool, u32, u32>*>(self->dialog)->Invoke(repeat, pressed)) {
        reinterpret_cast<Method2<0x10, 0xC8, void, u32, u32>*>(self)->Invoke(repeat, pressed);
    }
    return 0;
}

void HandleCropOutMenuInput(InventoryMenu* self, u32 repeat, u32 pressed) {
    u8 left = padCopyStatus.left;
    u8 right = padCopyStatus.right;
    if (pressed & 0x100) {
        self->selection->onA(self, self->selection);
    } else if (pressed & 0x200) {
        self->selection->onB(self, self->selection);
    } else if (pressed & 0x400) {
        self->selection->onX(self, self->selection);
    } else if (pressed & 0x800) {
        self->selection->onY(self, self->selection);
    } else if (pressed & 0x10) {
        self->selection->onZ(self, self->selection);
    } else if ((pressed & 0x1000000) || ((repeat & 0x1000000) && left >= 145)) {
        PlaySoundEffect(self->audio, 7, 0);
        self->selection->onL(self, self->selection);
    } else if ((pressed & 0x2000000) || ((repeat & 0x2000000) && right >= 145)) {
        PlaySoundEffect(self->audio, 7, 0);
        self->selection->onR(self, self->selection);
    } else if (repeat & 0x400000) {
        self->selection->scroll(self, 2, self->selection);
    } else if (repeat & 0x800000) {
        self->selection->scroll(self, 3, self->selection);
    } else {
        InventorySlot* slot = self->selection;
        u32 id;
        do {
            if (repeat & 0x10000) {
                id = slot->up;
            } else if (repeat & 0x20000) {
                id = slot->down;
            } else if (repeat & 0x40000) {
                id = slot->left;
            } else if (repeat & 0x80000) {
                id = slot->right;
            } else {
                return;
            }
            slot = self->Slot(id);
        } while (slot->icon == NULL);
        if (id != 0x24) {
            reinterpret_cast<Method1<0x10, 0x70, void, u32>*>(self)->Invoke(id);
            PlaySoundEffect(self->audio, 1, 0);
        }
    }
}

void DrawCropOutMenuWidgets(InventoryMenu* self) {
    TaskManager* tasks = TaskManager::Instance();
    QueueMenuLightingUpdate(tasks);
    Field<MenuWidget>(self, 0x53AC).Invoke(tasks);
    QueueMenuBlending(tasks);
    QueueMenuAgcPass(tasks);
    Field<MenuWidget>(self, 0x47C8).Invoke(tasks);
    Field<MenuWidget>(self, 0x5224).Invoke(tasks);
    Field<MenuWidget>(self, 0x52B8).Invoke(tasks);
    Field<MenuWidget>(self, 0x4A4C).Invoke(tasks);
    Field<MenuWidget>(self, 0x4BDC).Invoke(tasks);
    Field<MenuWidget>(self, 0x4D6C).Invoke(tasks);
    Field<MenuWidget>(self, 0x4EC4).Invoke(tasks);
    Field<MenuWidget>(self, 0x5014).Invoke(tasks);
    if (Field<s32>(self, 0x460C) != 0) {
        Field<MenuWidget>(self, 0x4424).Invoke(tasks);
    }
    for (u32 i = 0; i < 25; ++i) {
        Field<MenuWidget>(self->items[i], 0).Invoke(tasks);
    }
    Field<MenuWidget>(self, 0x41D4).Invoke(tasks);
    Field<MenuWidget>(self, 0x5640).Invoke(tasks);
    Field<MenuWidget>(self, 0x4674).Invoke(tasks);
}

void ShowCropOutMenuMessage(InventoryDialog* self, const s32* event, void* argument) {
    switch (*event) {
    case 0:
        self->Show(0x5C, 0, 0, argument);
        break;
    case 1:
        self->Show(0x5A, 0, 0, argument);
        break;
    }
}

void HandleCropOutMessageClose(InventoryMenu* self, const s32* event) {
    void* dialog = gDialogTask;
    switch (*event) {
    case 1:
        switch (Field<s32>(dialog, 0x1C0)) {
        case 0: {
            s32 item, quantity;
            self->rucksack->Read(&item, &quantity, self->page,
                                 self->selection->id + self->section * 25);
            Field<s32>(gRuntimeState, 0x34) = item;
            self->rucksack->Change(item, -1);
            reinterpret_cast<Method0<0x10, 0x64, void>*>(self)->Invoke();
            self->next = 9;
            self->previous = 8;
            self->timer = 0;
            self->state = 4;
            break;
        }
        case 1:
            break;
        }
        break;
    }
}
}
#endif
