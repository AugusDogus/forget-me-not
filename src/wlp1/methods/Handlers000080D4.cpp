#include "game/Field.h"
#include "game/RucksackNavigation.h"
#include "game/Virtual.h"

struct Rucksack;
struct CropOutMenu;
struct CookingMenu;
struct BreedingMenu;
struct MenuIconPanel;
struct NumberPicker;
struct ScreenFade;
struct SoundManager;

typedef Method3<0, 0xC, s32, s32, s32, s32> MenuAction;

struct StorageInventory : VirtualSlots<4, 0x1C> {
    virtual bool Change(s32 item, s32 amount, s32 slot) = 0;
};

struct StorageWindow : VirtualSlots<0x10, 0x7C> {
    virtual void RefreshPanels() = 0;
    virtual void UpdatePages() = 0;
    virtual void UpdateHand() = 0;
    virtual void UpdateArrows() = 0;
    virtual void UpdateNumbers() = 0;
    virtual void Highlight() = 0;
    virtual void Select(u32 id) = 0;
    virtual void UpdateCaption() = 0;
};

struct CropOutInventory {
    Rucksack* rucksack;
    void* field5480;
    SoundManager* audio;
};

extern "C" {
s32 BeginCookingCategorySelection(CookingMenu*);
s32 BeginFirstCookingIngredient(CookingMenu*);
void BeginSecondCookingIngredient(CookingMenu*);
void BeginThirdCookingIngredient(CookingMenu*);
void CancelCookingStep(CookingMenu*);
void BeginFirstBreedingInput(BreedingMenu*);
void BeginSecondBreedingInput(BreedingMenu*);
bool ChangeRucksackItem(Rucksack*, s32, s32, s32);
bool ChangeRucksackItemAtPosition(Rucksack*, s32, s32, s32, s32, s32);
void ReadRucksackPageSlot(const Rucksack*, s32*, s32*, u32, u32);
void ConstructMenuIconPanel(MenuIconPanel*, f32);
s32 GetNumberPickerValue(NumberPicker*);
s32 PlaySoundEffect(SoundManager*, s32, s32);
void StartScreenFadeBetweenColors(ScreenFade*, const u32*, const u32*, f32, bool, bool);
bool IsScreenFading(const ScreenFade*);
extern u32 lbl_2_rodata_7C8;
extern u32 lbl_2_rodata_7CC;
extern u32 lbl_2_rodata_7D4;
extern u32 lbl_2_rodata_7D8;
extern ScreenFade* gScreenEffectsAlias;

s32 SelectCropOutItem(CropOutMenu* self) {
    CropOutInventory& inventory = Field<CropOutInventory>(self, 0x547C);
    MenuAction*& action = Field<MenuAction*>(self, 0x4C);
    s32 item;
    s32 quantity;
    ReadRucksackPageSlot(inventory.rucksack, &item, &quantity, Field<s32>(self, 0x548C),
                         Field<RucksackButton*>(self, 0x7F8)->id + Field<s32>(self, 0x5490) * 25);
    if (item != 0) {
        PlaySoundEffect(inventory.audio, 3, 0);
        return action->Invoke(1, 0, 0);
    }
    PlaySoundEffect(inventory.audio, 2, 0);
    return action->Invoke(0, 0, 0);
}

void ConstructDefaultConsoleIconPanel(MenuIconPanel* self) {
    ConstructMenuIconPanel(self, 500.0f);
}

s32 RefreshCookingStep(CookingMenu* self) {
    switch (Field<s32>(self, 0x5ED8)) {
    case 0:
        BeginCookingCategorySelection(self);
        break;
    case 1:
        BeginFirstCookingIngredient(self);
        break;
    case 2:
        BeginSecondCookingIngredient(self);
        break;
    case 3:
        BeginThirdCookingIngredient(self);
        break;
    }
    reinterpret_cast<Method0<0x10, 0x64, void>*>(self)->Invoke();
    reinterpret_cast<Method0<0x10, 0x68, void>*>(self)->Invoke();
    s32 result = reinterpret_cast<Method1<0x10, 0x70, s32, u8>*>(self)->Invoke(
        Field<RucksackButton*>(self, 0x7F8)->id);
    if (Field<s32>(self, 0x5ED8) == 0) {
        Field<u8>(self, 0x4A1D) = 0;
    }
    return result;
}

s32 CancelCookingSelection(CookingMenu* self) {
    CancelCookingStep(self);
    return reinterpret_cast<Method0<0x10, 0x64, s32>*>(self)->Invoke();
}

s32 RefreshBreedingStep(BreedingMenu* self) {
    switch (Field<s32>(self, 0x5954)) {
    case 0:
        BeginFirstBreedingInput(self);
        break;
    case 1:
        BeginSecondBreedingInput(self);
        break;
    }
    reinterpret_cast<Method0<0x10, 0x64, void>*>(self)->Invoke();
    return reinterpret_cast<Method0<0x10, 0x68, s32>*>(self)->Invoke();
}

void StartStorageFadeIn(StorageWindow* self) {
    u32 startColor;
    u32 endColor;
    endColor = lbl_2_rodata_7CC;
    startColor = lbl_2_rodata_7C8;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, &startColor, &endColor, 0.25f, false, false);
    Field<s32>(self, 0x4DBC) = 1;
}

s32 WaitForStorageFadeIn(StorageWindow* self) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        Field<s32>(self, 0x4DBC) = 2;
        return 1;
    }
    return 0;
}

void StartStorageFadeOut(StorageWindow* self) {
    u32 startColor;
    u32 endColor;
    endColor = lbl_2_rodata_7D8;
    startColor = lbl_2_rodata_7D4;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, &startColor, &endColor, 0.25f, true, false);
    Field<s32>(self, 0x4DBC) = 5;
}

s32 WaitForStorageFadeOut(StorageWindow* self) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        Field<bool>(self, 0x4DF0) = true;
        Field<s32>(self, 0x4DBC) = 6;
        return 1;
    }
    return 0;
}

void RefreshStoragePanels(StorageWindow* self) {
    self->UpdatePages();
    self->UpdateArrows();
    self->Highlight();
    self->UpdateCaption();
}

struct StorageTransfer {
    enum { ToStorage = 1, ToRucksack = 2 };

    s32 item;
    s32 direction;
    s32 quantity;
    s32 position;
};

bool ApplyStorageTransfer(StorageWindow* self, StorageTransfer* transfer) {
    if (transfer->direction == StorageTransfer::ToStorage) {
        StorageInventory* storage = Field<StorageInventory*>(self, 0x5D8);
        storage->Change(transfer->item, transfer->quantity, transfer->position);
        ChangeRucksackItem(Field<Rucksack*>(self, 0x5D4), transfer->item, -transfer->quantity, -1);
    } else if (transfer->direction == StorageTransfer::ToRucksack) {
        ChangeRucksackItemAtPosition(Field<Rucksack*>(self, 0x5D4), transfer->item, transfer->quantity,
                                    -1, Field<s32>(self, 0x2C9C), transfer->position);
        StorageInventory* storage = Field<StorageInventory*>(self, 0x5D8);
        storage->Change(transfer->item, -transfer->quantity, -1);
    }
    return true;
}

void ConfirmStorageQuantity(StorageWindow* self) {
    Field<s32>(self, 0x4DC8) = GetNumberPickerValue(&Field<NumberPicker>(self, 0x484C));
    if (Field<s32>(self, 0x4DC8) != 0) {
        StorageTransfer* transfer = &Field<StorageTransfer>(self, 0x4DC0);
        reinterpret_cast<Method1<0x10, 0xCC, bool, StorageTransfer*>*>(self)->Invoke(transfer);
    }
    Field<s32>(self, 0x4DD0) = 0;
    self->RefreshPanels();
}
}
