#include "game/Field.h"
#ifdef AWL_HOST
#include "wlp1/NameEntry.h"
#endif

struct Agc;
struct AgcFrame;
struct AgcHeader;
struct ConsoleItem;
struct DestructorEntry;
struct FileManager;
#ifdef AWL_HOST
struct ShopMenu;
typedef ShopMenu InventoryMenu;
typedef ConsoleElement InventoryWidget;
#else
struct InventoryMenu;
struct InventoryWidget;
#endif
struct NameEntry;
struct StorageMenu;
struct TexturePalette;

#ifndef AWL_HOST
struct NameEntryResult {
    s32 action;
    s32 choice;
    s32 field08;
    s32 button;
    s32 field10, field14;
};
#endif

struct StorageButton {
    u8 id;
};

extern "C" {
void DrawNameEntryKeyboard(NameEntry*);
void DrawEnteredName(NameEntry*);
void SelectRegisterTab(InventoryMenu*);
void ChangeRegisterTab(InventoryMenu*, s32);
void ActivateRegisterDateField(InventoryMenu*);
void ShowPreviousRegisterPage(InventoryMenu*);
void ShowNextRegisterPage(InventoryMenu*);
void SetRegisterCellFocus(InventoryMenu*, InventoryWidget*, bool);
void RequestRegisterCropShipment(InventoryMenu*);
void RequestRegisterDairyShipment(InventoryMenu*);
void RequestRegisterOrderMenu(InventoryMenu*);
void ShowRegisterButtonHelp(InventoryMenu*);
void DestroyConsoleAgc(void*, s32);
void* RegisterConsoleModuleDestructor(void*, void (*)(void*, s32), DestructorEntry*);
void RegisterStorageControls(StorageMenu*);
void OnMenuGraphicsLoaded();
void PlayMenuSequence(void*, s32);
void ConstructConsoleItem(ConsoleItem*, Agc*, u16, u16, u8, AgcFrame*);
void CacheConsoleDateLabels();
s32 PlaySoundEffect(u8*, s32, s32);
Agc* ConstructAgcResource(Agc*);
void SetAgcResources(Agc*, AgcHeader*, TexturePalette*);
u32 GetPackedArrayValue(const void*, u32);
void* LoadManagedFile(FileManager*, const char*);
void LoadDisplayTexturePalette(TexturePalette**, const char*);
extern AgcHeader* foodStorageHeader;
extern TexturePalette* foodStorageTextures;
extern DestructorEntry lbl_2_bss_118;
extern Agc storeShelfGraphics;
extern AgcHeader* storeShelfHeader;
extern TexturePalette* storeShelfTextures;
extern DestructorEntry lbl_2_bss_140;
extern Agc lbl_2_bss_14C;
extern AgcHeader* dairyShipmentHeader;
extern TexturePalette* dairyShipmentTextures;
extern DestructorEntry lbl_2_bss_168;
extern Agc lbl_2_bss_174;
extern AgcHeader* cropShipmentHeader;
extern TexturePalette* cropShipmentTextures;
extern AgcHeader* nameEntryHeader;
extern DestructorEntry lbl_2_bss_194;
extern Agc nameEntryGraphics;
extern TexturePalette* nameEntryTextures;
extern AgcHeader* registerHeader;
extern Agc registerGraphics;
extern TexturePalette* registerTextures;
extern AgcHeader* registerIconHeader;
extern Agc registerIconGraphics;
extern TexturePalette* registerIconTextures;
extern DestructorEntry lbl_2_bss_C8;
extern Agc lbl_2_bss_D4;
extern AgcHeader* refrigeratorHeader;
extern TexturePalette* refrigeratorTextures;
extern DestructorEntry lbl_2_bss_F0;
extern Agc lbl_2_bss_FC;
extern FileManager* gFilesAlias;
extern u8* gSaveGame;
extern u8* gSoundManager;
void* memset(void*, int, u32);

void LoadRefrigeratorMenuResources() {
    if (refrigeratorHeader == NULL) {
        refrigeratorHeader = static_cast<AgcHeader*>(LoadManagedFile(gFilesAlias, "refrigerator.agc"));
        LoadDisplayTexturePalette(&refrigeratorTextures, "refrigerator.tpl");
        SetAgcResources(&lbl_2_bss_D4, refrigeratorHeader, refrigeratorTextures);
        OnMenuGraphicsLoaded();
    }
}

void RegisterRefrigeratorControls(StorageMenu** self) {
    RegisterStorageControls(*self);
}

void InitializeRefrigeratorMenuAgc() {
    RegisterConsoleModuleDestructor(ConstructAgcResource(&lbl_2_bss_D4), &DestroyConsoleAgc, &lbl_2_bss_C8);
}

void LoadFoodStorageMenuResources() {
    if (foodStorageHeader == NULL) {
        foodStorageHeader = static_cast<AgcHeader*>(LoadManagedFile(gFilesAlias, "foodstorage.agc"));
        LoadDisplayTexturePalette(&foodStorageTextures, "foodstorage.tpl");
        SetAgcResources(&lbl_2_bss_FC, foodStorageHeader, foodStorageTextures);
        OnMenuGraphicsLoaded();
    }
}

void RegisterFoodStockControls(StorageMenu** self) {
    RegisterStorageControls(*self);
}

void InitializeFoodStorageMenuAgc() {
    RegisterConsoleModuleDestructor(ConstructAgcResource(&lbl_2_bss_FC), &DestroyConsoleAgc, &lbl_2_bss_F0);
}

void LoadStoreShelfMenuResources() {
    if (storeShelfHeader == NULL) {
        storeShelfHeader = static_cast<AgcHeader*>(LoadManagedFile(gFilesAlias, "storeshelf.agc"));
        LoadDisplayTexturePalette(&storeShelfTextures, "storeshelf.tpl");
        SetAgcResources(&storeShelfGraphics, storeShelfHeader, storeShelfTextures);
        OnMenuGraphicsLoaded();
    }
}

void SetShelfPageGroup(StorageMenu** self, s32 index) {
    if (index == 0) {
        Field<s32>(*self, 0x2C9C) = 2;
        Field<s32>(*self, 0x2CA0) = 6;
    } else {
        Field<s32>(*self, 0x2C9C) = 6;
        Field<s32>(*self, 0x2CA0) = 2;
    }
    StorageMenu* menu = *self;
    Field<s32>(menu, 0x2CA4) = 0;
}

void InitializeStoreShelfMenuAgc() {
    RegisterConsoleModuleDestructor(ConstructAgcResource(&storeShelfGraphics), &DestroyConsoleAgc, &lbl_2_bss_118);
}

void LoadDairyShipmentMenuResources() {
    if (dairyShipmentHeader == NULL) {
        dairyShipmentHeader = static_cast<AgcHeader*>(LoadManagedFile(gFilesAlias, "dairyshipment.agc"));
        LoadDisplayTexturePalette(&dairyShipmentTextures, "dairyshipment.tpl");
        SetAgcResources(&lbl_2_bss_14C, dairyShipmentHeader, dairyShipmentTextures);
        OnMenuGraphicsLoaded();
    }
}

s32 RequestDairyPageTransition(StorageMenu** self) {
    StorageMenu* menu = *self;
    u8 buttonId = Field<StorageButton*>(menu, 0x5C8)->id;
    switch (buttonId) {
    case 23:
        Field<s32>(menu, 0x4DDC) = 3;
        Field<s32>(*self, 0x4DE4) = 0;
        Field<s32>(*self, 0x4DBC) = 4;
        break;
    case 24:
        Field<s32>(menu, 0x4DDC) = 4;
        Field<s32>(*self, 0x4DE4) = 0;
        Field<s32>(*self, 0x4DBC) = 4;
        break;
    }
    return PlaySoundEffect(gSoundManager, 3, 0);
}

s32 OnDairyPageZButton(StorageMenu** self) {
    if (GetPackedArrayValue(gSaveGame + 0x120A4, 0x135) != 0U) {
        Field<s32>(*self, 0x4DDC) = 4;
        Field<s32>(*self, 0x4DE4) = 0;
        Field<s32>(*self, 0x4DBC) = 4;
    } else {
        Field<s32>(*self, 0x4DDC) = 3;
        Field<s32>(*self, 0x4DE4) = 0;
        Field<s32>(*self, 0x4DBC) = 4;
    }
    return PlaySoundEffect(gSoundManager, 5, 0);
}

void InitializeDairyShipmentMenuAgc() {
    RegisterConsoleModuleDestructor(ConstructAgcResource(&lbl_2_bss_14C), &DestroyConsoleAgc, &lbl_2_bss_140);
}

void LoadCropShipmentMenuResources() {
    if (cropShipmentHeader == NULL) {
        cropShipmentHeader = static_cast<AgcHeader*>(LoadManagedFile(gFilesAlias, "cropshipment.agc"));
        LoadDisplayTexturePalette(&cropShipmentTextures, "cropshipment.tpl");
        SetAgcResources(&lbl_2_bss_174, cropShipmentHeader, cropShipmentTextures);
        OnMenuGraphicsLoaded();
    }
}

void SetCropPageGroup(StorageMenu** self, s32 index) {
    if (index == 0) {
        Field<s32>(*self, 0x2C9C) = 3;
    } else {
        Field<s32>(*self, 0x2C9C) = 2;
    }
    StorageMenu* menu = *self;
    Field<s32>(menu, 0x2CA4) = 0;
}

s32 RequestCropPageTransition(StorageMenu** self) {
    StorageMenu* menu = *self;
    u8 buttonId = Field<StorageButton*>(menu, 0x5C8)->id;
    switch (buttonId) {
    case 23:
        Field<s32>(menu, 0x4DDC) = 3;
        Field<s32>(*self, 0x4DE4) = 0;
        Field<s32>(*self, 0x4DBC) = 4;
        break;
    case 24:
        Field<s32>(menu, 0x4DDC) = 5;
        Field<s32>(*self, 0x4DE4) = 0;
        Field<s32>(*self, 0x4DBC) = 4;
        break;
    }
    return PlaySoundEffect(gSoundManager, 3, 0);
}

s32 OnCropPageZButton(StorageMenu** self) {
    Field<s32>(*self, 0x4DDC) = 3;
    Field<s32>(*self, 0x4DE4) = 0;
    Field<s32>(*self, 0x4DBC) = 4;
    return PlaySoundEffect(gSoundManager, 5, 0);
}

void InitializeCropShipmentMenuAgc() {
    RegisterConsoleModuleDestructor(ConstructAgcResource(&lbl_2_bss_174), &DestroyConsoleAgc, &lbl_2_bss_168);
}

void LoadNameEntryMenuResources() {
    if (nameEntryHeader == NULL) {
        nameEntryHeader = static_cast<AgcHeader*>(LoadManagedFile(gFilesAlias, "nameentry2.agc"));
        LoadDisplayTexturePalette(&nameEntryTextures, "nameentry2.tpl");
        SetAgcResources(&nameEntryGraphics, nameEntryHeader, nameEntryTextures);
        OnMenuGraphicsLoaded();
    }
}

#ifdef AWL_HOST
s32 DrawNameEntryText(NameTextTask* self) {
    NameEntry* owner = self->owner;
#else
s32 DrawNameEntryText(void* self) {
    NameEntry* owner = Field<NameEntry*>(self, 0x18);
#endif
    DrawNameEntryKeyboard(owner);
    DrawEnteredName(owner);
    return 0;
}

void BeginNameEntryInput(NameEntry* self) {
#ifdef AWL_HOST
    PlayMenuSequence(self->audio, 0x1A);
    self->state = NameEntry::ReadingInput;
#else
    PlayMenuSequence(Field<u8*>(self, 0x10EC), 0x1A);
    Field<s32>(self, 0x1150) = 3;
#endif
}

bool PollNameEntryResult(NameEntry* self, NameEntryResult* output) {
#ifdef AWL_HOST
    if (output) *output = self->result;
    return self->finished;
#else
    if (output != NULL) {
        output->action = Field<s32>(self, 0x1158);
        output->choice = Field<s32>(self, 0x115C);
        output->field08 = Field<s32>(self, 0x1160);
        output->button = Field<s32>(self, 0x1164);
        output->field10 = Field<s32>(self, 0x1168);
        output->field14 = Field<s32>(self, 0x116C);
    }
    return Field<bool>(self, 0x1154);
#endif
}

#ifdef AWL_HOST
void ResetNameEntryBuffer(NameEntry* self) {
    self->input = NameInput();
    self->input.end = self->input.text;
}
#else
void ResetNameEntryBuffer(u8* self) {
    Field<s16>(self, 0x110C) = 0;
    u8* name = self + 0x10F0;
    Field<u8*>(self, 0x1108) = name;
    memset(name, 0, 15);
    memset(self + 0x10FF, 0, 7);
}
#endif

void ConstructDefaultMenuPicture(ConsoleItem* picture) {
    ConstructConsoleItem(picture, NULL, 0, 0, 0, NULL);
}

void InitializeNameEntryMenuAgc() {
    RegisterConsoleModuleDestructor(ConstructAgcResource(&nameEntryGraphics), &DestroyConsoleAgc, &lbl_2_bss_194);
}

void OnRegisterTabButton(InventoryMenu* menu) {
    SelectRegisterTab(menu);
}

void OnRegisterTabScroll(InventoryMenu* menu, s32 direction) {
    ChangeRegisterTab(menu, direction);
}

void OnRegisterCellFocus(InventoryMenu* menu, InventoryWidget* widget, bool focused) {
    SetRegisterCellFocus(menu, widget, focused);
}

void OnRegisterDateButton(InventoryMenu* menu) {
    ActivateRegisterDateField(menu);
}

void OnRegisterPreviousPageButton(InventoryMenu* menu) {
    ShowPreviousRegisterPage(menu);
}

void OnRegisterNextPageButton(InventoryMenu* menu) {
    ShowNextRegisterPage(menu);
}

void OnRegisterCropShipmentButton(InventoryMenu* menu) {
    RequestRegisterCropShipment(menu);
}

void OnRegisterDairyShipmentButton(InventoryMenu* menu) {
    RequestRegisterDairyShipment(menu);
}

void OnRegisterOrderButton(InventoryMenu* menu) {
    RequestRegisterOrderMenu(menu);
}

void OnRegisterHelpButton(InventoryMenu* menu) {
    ShowRegisterButtonHelp(menu);
}

void LoadShopMenuResources() {
    if (registerHeader == NULL) {
        registerHeader = static_cast<AgcHeader*>(LoadManagedFile(gFilesAlias, "register2.agc"));
        LoadDisplayTexturePalette(&registerTextures, "register2.tpl");
        SetAgcResources(&registerGraphics, registerHeader, registerTextures);
        registerIconHeader = static_cast<AgcHeader*>(LoadManagedFile(gFilesAlias, "commonicon_ro.agc"));
        LoadDisplayTexturePalette(&registerIconTextures, "commonicon_ro.tpl");
        SetAgcResources(&registerIconGraphics, registerIconHeader, registerIconTextures);
        CacheConsoleDateLabels();
        OnMenuGraphicsLoaded();
    }
}
}

typedef void (*ModuleInitializer)();
__declspec(section ".ctors") extern ModuleInitializer const init_fn_2_115A8 = InitializeRefrigeratorMenuAgc;
__declspec(section ".ctors") extern ModuleInitializer const init_fn_2_11AB0 = InitializeFoodStorageMenuAgc;
__declspec(section ".ctors") extern ModuleInitializer const init_fn_2_12618 = InitializeStoreShelfMenuAgc;
__declspec(section ".ctors") extern ModuleInitializer const init_fn_2_12FFC = InitializeDairyShipmentMenuAgc;
__declspec(section ".ctors") extern ModuleInitializer const init_fn_2_13E00 = InitializeCropShipmentMenuAgc;
__declspec(section ".ctors") extern ModuleInitializer const init_fn_2_168B8 = InitializeNameEntryMenuAgc;
