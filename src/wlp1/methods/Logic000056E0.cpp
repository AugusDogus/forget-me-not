#ifdef AWL_HOST
#include "game/RuntimeState.h"
#include "game/SoundPlayback.h"
#include "wlp1/SeedMakerMenus.h"

extern "C" {
extern u32 padCopyStatus[];
bool IsPreviewMotionFinished(ModelPreview*);
s32 SetMenuItemSelection(void*, s32, s32);
}

s32 SeedInMenu::SelectSlot() {
    const bool existing = bag->HasItem(item);
    if (!bag->CanChange(item, 1)) {
        Queue(existing ? 0x1000001 : 0x1000002, item, 0);
        return -1;
    }
    const s32 slot = bag->FindPosition(existing ? item : NoItem, group);
    if (slot >= 0) {
        page = slot / 25;
        UpdateItems();
        Select(slot % 25);
    }
    return slot;
}

void SeedInMenu::SelectItem() {
    s32 selectedItem, count;
    position = selected->id + page * 25;
    bag->Read(&selectedItem, &count, group, position);
    if (bag->HasItem(item) || selectedItem != NoItem) {
        position = SelectSlot();
        if (position < 0) {
            PlaySoundEffect(sound, 2, NULL);
            return;
        }
        bag->Read(&selectedItem, &count, group, position);
    }
    const s32 limit = amount < 99 - count ? amount : 99 - count;
    quantity.SetRange(limit, 1, limit);
    quantity.enabled = true;
    Queue(2, 0, 0);
    PlaySoundEffect(sound, 3, NULL);
}

void SeedInMenu::ConfirmQuantity() {
    Close();
    if (bag->ChangeAt(item, quantity.current, -1, group, position)) {
        amount -= quantity.current;
        Queue(3, 0, 0);
    } else {
        Queue(bag->HasItem(item) ? 0x1000001 : 0x1000002, item, 0);
    }
    UpdateItems();
}

s32 SeedInMenu::UpdateSelectionInput() {
    const u32 repeat = padCopyStatus[3], pressed = padCopyStatus[2];
    UpdateTabs(repeat, pressed);
    if (IsPreviewMotionFinished(&model)) PlayStaminaMotion();
    Dispatch();
    switch (quantity.Update(repeat, pressed)) {
    case 0:
        if (!HandleInput(repeat, pressed)) HandleControls(repeat, pressed);
        break;
    case 2:
        UpdateItems();
        break;
    case 3:
        ConfirmQuantity();
        break;
    case 4:
        UpdateItems();
        Close();
        break;
    }
    return 0;
}

void SeedInMenu::FinishRequest(const s32& type, s32 offset) {
    switch (type) {
    case 1: Show(0x5D, 0, 0, offset); break;
    case 2: Show(0x5E, 1, 1, offset); break;
    case 3: Show(0x59, 0, 0, offset); break;
    }
}

void SeedInMenu::FinishClear(const s32& type) {
    if (type == 3) {
        SetMenuItemSelection(gRuntimeState, item, amount);
        ReturnToShelf(10);
    }
}

void SeedInMenu::CancelSelection() {
    SetMenuItemSelection(gRuntimeState, item, amount);
    ReturnToShelf(10);
    PlaySoundEffect(sound, 2, NULL);
}
#else
#include "game/Field.h"
#include "game/Rucksack.h"
#include "game/Task.h"
#include "game/Virtual.h"

struct StorageMenu;

struct StorageIcon {
    u8 data[0x1E8];
    s32 item;
    u8 rest[0x64];
};

struct StorageButton {
    typedef void (*Action)(StorageMenu*, StorageButton*);
    u8 id;
    StorageIcon* icon;
    u8 up;
    u8 down;
    u8 left;
    u8 right;
    Action confirm;
    Action cancel;
    Action buttonX;
    Action buttonY;
    Action buttonZ;
    Action prevPage;
    Action nextPage;
    void (*scroll)(StorageMenu*, s32, StorageButton*);
    Action field2C;
    u8 field30;
    u16 field32;
    u16 field34;
};

struct StorageMenu {
    u8 prefix[0x50];
    StorageButton buttons[35];
    StorageButton* selected;
    StorageButton* entries;
    u32 entryCount;
    StorageIcon inventory[25];
    StorageIcon current;
    StorageIcon preview;
    u8 background[0x154];
    u8 cursor[0x154];
    u8 field491C[0x4A4C - 0x491C];
    u8 left[0x190];
    u8 right[0x190];
    u8 caption[0x158];
    u8 field4EC4[0x150];
    u8 field5014[0x210];
    u8 field5224[0x94];
    u8 field52B8[0xF4];
    u8 field53AC[0xD0];
    Rucksack* rucksack;
    void* field5480;
    u8* audio;
    s32 mode;
    u32 page;
    u32 row;
    u8 field5494[8];
    s32 action;
    s32 choice;
    s32 previous;
    s32 field54A8;
    u8 field54AC[0x5608 - 0x54AC];
    u8 quantity[0x5B3C - 0x5608];
    bool enteringQuantity;
    u8 field5B3D[0x5C80 - 0x5B3D];
    u8 field5C80[0x5F24 - 0x5C80];
    s32 item;
    s32 count;
    s32 position;
};

typedef Method3<0, 0xC, s32, s32, s32, s32> MenuAction;
typedef Method1<4, 0x18, void, TaskManager*> DrawElement;
typedef Method0<0x10, 0x64, void> RefreshStorage;
typedef Method1<0x10, 0x70, void, u32> SelectButton;

struct StoragePrompt : VirtualSlots<0x10, 0xE4> {
    virtual void Show(s32, s32, s32, void*) = 0;
};

extern "C" {
extern u8 padCopyStatus[];
extern void* gRuntimeState;
void SetMenuItemSelection(void*, s32, s32);
void QueueMenuLightingUpdate(TaskManager*);
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
bool IsPreviewMotionFinished(void*);
void SetNumberPickerRange(void*, s32, s32, s32);
s32 HandleNumberPickerInput(void*, u32, u32);
s32 PlaySoundEffect(u8*, s32, s32);
bool HandleSeedInQuantityInput(StorageMenu*, u32, u32);
s32 ConfirmSeedInQuantity(StorageMenu*);

s32 UpdateSeedInSelectionInput(StorageMenu* self) {
    u32 repeat = Field<u32>(padCopyStatus, 0xC);
    u32 pressed = Field<u32>(padCopyStatus, 8);
    reinterpret_cast<Method2<0x10, 0x94, void, u32, u32>*>(self)->Invoke(repeat, pressed);
    if (IsPreviewMotionFinished(self->field53AC)) {
        reinterpret_cast<Method0<0x10, 0x5C, u8>*>(self)->Invoke();
    }
    Field<Method0<0, 0x14, void>*>(self, 0x4C)->Invoke();
    if (HandleSeedInQuantityInput(self, repeat, pressed) &&
        !Field<Method2<0, 0x18, u8, u32, u32>*>(self, 0x4C)->Invoke(repeat, pressed)) {
        reinterpret_cast<Method2<0x10, 0xC8, void, u32, u32>*>(self)->Invoke(repeat, pressed);
    }
    return 0;
}

void HandleSeedInMenuInput(StorageMenu* self, u32 repeat, u32 pressed) {
    u8 left = padCopyStatus[0x1C];
    u8 right = padCopyStatus[0x1D];
    if (pressed & 0x100) {
        self->selected->confirm(self, self->selected);
    } else if (pressed & 0x200) {
        self->selected->cancel(self, self->selected);
    } else if (pressed & 0x400) {
        self->selected->buttonX(self, self->selected);
    } else if (pressed & 0x800) {
        self->selected->buttonY(self, self->selected);
    } else if (pressed & 0x10) {
        self->selected->buttonZ(self, self->selected);
    } else if ((pressed & 0x1000000) || ((repeat & 0x1000000) && left >= 0x91)) {
        PlaySoundEffect(self->audio, 7, 0);
        self->selected->prevPage(self, self->selected);
    } else if ((pressed & 0x2000000) || ((repeat & 0x2000000) && right >= 0x91)) {
        PlaySoundEffect(self->audio, 7, 0);
        self->selected->nextPage(self, self->selected);
    } else if (repeat & 0x400000) {
        self->selected->scroll(self, 2, self->selected);
    } else if (repeat & 0x800000) {
        self->selected->scroll(self, 3, self->selected);
    } else {
        StorageButton* button = self->selected;
        u32 index;
        do {
            if (repeat & 0x10000) {
                index = button->up;
            } else if (repeat & 0x20000) {
                index = button->down;
            } else if (repeat & 0x40000) {
                index = button->left;
            } else if (repeat & 0x80000) {
                index = button->right;
            } else {
                return;
            }
            if (index == 0x25) {
                button = &self->buttons[25 + self->page];
            } else {
                button = &self->buttons[index];
            }
        } while (button->icon == NULL);
        if (index != 0x24) {
            reinterpret_cast<SelectButton*>(self)->Invoke(index);
            PlaySoundEffect(self->audio, 1, 0);
        }
    }
}

void DrawSeedInMenuWidgets(StorageMenu* self) {
    TaskManager* scheduler = TaskManager::Instance();
    QueueMenuLightingUpdate(scheduler);
    reinterpret_cast<DrawElement*>(self->field53AC)->Invoke(scheduler);
    QueueMenuBlending(scheduler);
    QueueMenuAgcPass(scheduler);
    if (!self->enteringQuantity) {
        reinterpret_cast<DrawElement*>(self->cursor)->Invoke(scheduler);
    }
    reinterpret_cast<DrawElement*>(self->quantity)->Invoke(scheduler);
    reinterpret_cast<DrawElement*>(self->field5224)->Invoke(scheduler);
    reinterpret_cast<DrawElement*>(self->field52B8)->Invoke(scheduler);
    reinterpret_cast<DrawElement*>(self->left)->Invoke(scheduler);
    reinterpret_cast<DrawElement*>(self->right)->Invoke(scheduler);
    reinterpret_cast<DrawElement*>(self->caption)->Invoke(scheduler);
    reinterpret_cast<DrawElement*>(self->field4EC4)->Invoke(scheduler);
    reinterpret_cast<DrawElement*>(self->field5014)->Invoke(scheduler);
    if (self->preview.item != 0) {
        reinterpret_cast<DrawElement*>(&self->preview)->Invoke(scheduler);
    }
    for (u32 i = 0; i < 25; ++i) {
        reinterpret_cast<DrawElement*>(&self->inventory[i])->Invoke(scheduler);
    }
    reinterpret_cast<DrawElement*>(&self->current)->Invoke(scheduler);
    reinterpret_cast<DrawElement*>(self->field5C80)->Invoke(scheduler);
    reinterpret_cast<DrawElement*>(self->background)->Invoke(scheduler);
}

s32 SelectSeedInRucksackSlot(StorageMenu* self) {
    s32 position;
    if (self->rucksack->HasItem(self->item)) {
        if (!self->rucksack->CanChange(self->item, 1)) {
            Field<MenuAction*>(self, 0x4C)->Invoke(0x1000001, self->item, 0);
            return -1;
        }
        position = self->rucksack->FindPosition(self->item, self->page);
    } else {
        if (!self->rucksack->HasSpace()) {
            Field<MenuAction*>(self, 0x4C)->Invoke(0x1000002, self->item, 0);
            return -1;
        }
        position = self->rucksack->FindPosition(0, self->page);
    }
    if (position >= 0) {
        self->row = position / 25U;
        reinterpret_cast<RefreshStorage*>(self)->Invoke();
        reinterpret_cast<SelectButton*>(self)->Invoke(position % 25U);
    }
    return position;
}

bool HandleSeedInQuantityInput(StorageMenu* self, u32 repeat, u32 pressed) {
    switch (HandleNumberPickerInput(self->quantity, repeat, pressed)) {
    case 3:
        ConfirmSeedInQuantity(self);
        break;
    case 4:
        reinterpret_cast<RefreshStorage*>(self)->Invoke();
        Field<Method0<0, 0x10, void>*>(self, 0x4C)->Invoke();
        break;
    case 2:
        reinterpret_cast<RefreshStorage*>(self)->Invoke();
        break;
    case 0:
        return true;
    }
    return false;
}

void ShowSeedInMenuMessage(StorageMenu* self, const s32* event, void* context) {
    StoragePrompt* prompt = reinterpret_cast<StoragePrompt*>(self);
    switch (*event) {
    case 1:
        prompt->Show(0x5D, 0, 0, context);
        break;
    case 2:
        prompt->Show(0x5E, 1, 1, context);
        break;
    case 3:
        prompt->Show(0x59, 0, 0, context);
        break;
    }
}

void HandleSeedInMessageClose(StorageMenu* self, const s32* event) {
    switch (*event) {
    case 3:
        SetMenuItemSelection(gRuntimeState, self->item, self->count);
        self->action = 10;
        self->choice = 8;
        self->field54A8 = 0;
        self->mode = 4;
        break;
    }
}

static inline s32 MinQuantity(s32 requested, s32 available) {
    if (available < requested) {
        return available;
    }
    return requested;
}

static inline s32 SelectedPosition(StorageMenu* self) {
    return self->selected->id + self->row * 25;
}

void BeginSeedInQuantitySelection(StorageMenu* self) {
    s32 item;
    s32 quantity;
    s32 position;
    s32 limit;
    if (self->rucksack->HasItem(self->item)) {
        position = SelectSeedInRucksackSlot(self);
        if (position == -1) {
            PlaySoundEffect(self->audio, 2, 0);
            return;
        }
        self->rucksack->Read(&item, &quantity, self->page, position);
        limit = MinQuantity(self->count, 99 - quantity);
    } else {
        position = SelectedPosition(self);
        self->rucksack->Read(&item, &quantity, self->page, position);
        if (item != 0) {
            position = SelectSeedInRucksackSlot(self);
            if (position == -1) {
                PlaySoundEffect(self->audio, 2, 0);
                return;
            }
        }
        limit = self->count;
    }
    self->position = position;
    SetNumberPickerRange(self->quantity, limit, 1, limit);
    self->enteringQuantity = true;
    Field<MenuAction*>(self, 0x4C)->Invoke(2, 0, 0);
    PlaySoundEffect(self->audio, 3, 0);
}
}
#endif
