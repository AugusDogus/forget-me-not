#include "game/Field.h"
#ifdef AWL_HOST
#include "game/SoundPlayback.h"
#include "wlp1/CookingMenu.h"
#include "wlp1/StorageWindow.h"
#else
#include "game/RucksackMenu.h"
#include "wlp1/StorageMenu.h"
#endif

struct Agc;
struct AgcHeader;
struct DestructorEntry;
struct FileManager;
struct Label;
struct TexturePalette;

#ifndef AWL_HOST
struct RuntimeState {
    u8 data[0x34];
    s32 cropItem;
};
#endif

struct ConsoleResult {
    s32 current, next, status;
    s32 args[3];
};

#ifndef AWL_HOST
struct StorageWindow : StorageMenu {
    ConsoleResult result;
    u8 finished;
};

struct RucksackMenu : RucksackMenuView {
    void UpdateControls();
};

struct CookingMenu : RucksackMenu {
    u8 options[5][0x98];
    u8 labels[5][12];
    ItemIcon ingredients[3];
    s32 step;
};
#endif

extern "C" {
void DestroyConsoleAgc(void*, s32);
void* RegisterConsoleModuleDestructor(void*, void (*)(void*, s32), DestructorEntry*);
s32 RefreshCookingStep(CookingMenu*);
void CancelCookingStep(CookingMenu*);
void ResetCookingStep(CookingMenu*);
s32 RefreshBreedingStep(RucksackMenu*);
void ResetBreedingStep(RucksackMenu*);
void LoadMotionSlot(s32, s32);
void LoadChapterCharacterModel(s32);
u32 GetRucksackPageCapacity(const Rucksack*, u32);
void OnMenuGraphicsLoaded();
void InitializeMenuShadows();
#ifdef AWL_HOST
void UpdateConsoleItemAnimation(ConsoleItem*);
void UpdateMenuArrowAnimation(IconElement*);
void UpdateModelPreviewActors(ModelPreview*);
void ConstructMenuLabel(Label*, s32);
void CacheConsoleDateLabels();
#else
void UpdateConsoleItemAnimation(void*);
void ConstructMenuLabel(Label*, s32);
void UpdateMenuArrowAnimation(void*);
void UpdateModelPreviewActors(RucksackPreview*);
void CacheConsoleDateLabels();
s32 PlaySoundEffect(SoundManager*, s32, s32);
#endif
Agc* ConstructAgcResource(Agc*);
void SetAgcResources(Agc*, AgcHeader*, TexturePalette*);
void* LoadManagedFile(FileManager*, const char*);
void LoadDisplayTexturePalette(TexturePalette**, const char*);
extern DestructorEntry lbl_2_bss_58;
extern Agc cropOutputGraphics;
extern AgcHeader* cookingHeader;
extern TexturePalette* cookingTextures;
extern DestructorEntry lbl_2_bss_80;
extern Agc cookingGraphics;
extern AgcHeader* breedHeader;
extern TexturePalette* breedTextures;
extern DestructorEntry lbl_2_bss_A8;
extern Agc breedGraphics;
#ifndef AWL_HOST
extern RuntimeState* gRuntimeState;
#endif
extern FileManager* gFilesAlias;

#ifndef AWL_HOST
s32 RejectCropOutHeldItemSelection(RucksackMenu* self) {
    return PlaySoundEffect(self->sound, 2, 0);
}

s32 CancelCropOutSelection(RucksackMenu* self) {
    gRuntimeState->cropItem = 0;
    self->transition.current = 9;
    self->transition.destination = 8;
    self->transition.savedCursor = 0;
    self->phase = StartFadeOut;
    return PlaySoundEffect(self->sound, 2, 0);
}
#endif

void InitializeCropOutMenuAgc() {
    RegisterConsoleModuleDestructor(ConstructAgcResource(&cropOutputGraphics), &DestroyConsoleAgc, &lbl_2_bss_58);
}

void ConstructDefaultRucksackLabel(Label* self) {
    ConstructMenuLabel(self, 0);
}

void InitializeCookingMenuAgc() {
    RegisterConsoleModuleDestructor(ConstructAgcResource(&cookingGraphics), &DestroyConsoleAgc, &lbl_2_bss_80);
}

void LoadCookingMenuResources() {
    if (!cookingHeader) {
        cookingHeader = static_cast<AgcHeader*>(LoadManagedFile(gFilesAlias, "cooking2.agc"));
        LoadDisplayTexturePalette(&cookingTextures, "cooking2.tpl");
        SetAgcResources(&cookingGraphics, cookingHeader, cookingTextures);
        CacheConsoleDateLabels();
        OnMenuGraphicsLoaded();
    }
}
}

#ifdef AWL_HOST
static void UpdateControls(RucksackMenu* self) {
    UpdateConsoleItemAnimation(&self->cursor);
    UpdateMenuArrowAnimation(&self->left);
    UpdateMenuArrowAnimation(&self->right);
}
#else
inline void RucksackMenu::UpdateControls() {
    UpdateConsoleItemAnimation(&cursor);
    UpdateMenuArrowAnimation(&left);
    UpdateMenuArrowAnimation(&right);
}
#endif

extern "C" {
void UpdateCookingMenuWidgets(CookingMenu* self) {
#ifdef AWL_HOST
    UpdateControls(self);
#else
    self->UpdateControls();
#endif
}

void BeginCookingSelection(CookingMenu* self) {
    ResetCookingStep(self);
    RefreshCookingStep(self);
    self->phase = Input;
}

void CancelCookingCategorySelection(CookingMenu* self) {
    CancelCookingStep(self);
}

s32 AdvanceCookingStep(CookingMenu* self) {
    ++self->step;
    if (self->step >= 4) {
        --self->step;
        return 0;
    } else {
        RefreshCookingStep(self);
        return 1;
    }
}

s32 RewindCookingStep(CookingMenu* self) {
    --self->step;
    if (self->step < 0) {
        ++self->step;
        return 0;
    } else {
        RefreshCookingStep(self);
        return 1;
    }
}

void ResetCookingStep(CookingMenu* self) {
    self->step = 0;
    RefreshCookingStep(self);
}

void InitializeBreedingMenuAgc() {
    RegisterConsoleModuleDestructor(ConstructAgcResource(&breedGraphics), &DestroyConsoleAgc, &lbl_2_bss_A8);
}

#ifndef AWL_HOST
void UpdateBreedingWidgets(RucksackMenu* self) {
    self->UpdateControls();
    UpdateModelPreviewActors(&self->model);
}

void BeginBreedingSelection(RucksackMenu* self) {
    ResetBreedingStep(self);
    RefreshBreedingStep(self);
    self->phase = Input;
}
#endif

void LoadBreedingMenuResources() {
    if (!breedHeader) {
        breedHeader = static_cast<AgcHeader*>(LoadManagedFile(gFilesAlias, "breed.agc"));
        LoadDisplayTexturePalette(&breedTextures, "breed.tpl");
        SetAgcResources(&breedGraphics, breedHeader, breedTextures);
        CacheConsoleDateLabels();
        OnMenuGraphicsLoaded();
        LoadChapterCharacterModel(0x26);
        LoadMotionSlot(0x39, 0);
        InitializeMenuShadows();
    }
}

u8 PollStorageWindowResult(StorageWindow* self, ConsoleResult* result) {
    if (result) {
#ifdef AWL_HOST
        const StorageResult& current = self->result;
#else
        const ConsoleResult& current = self->result;
#endif
        result->current = current.current;
        result->next = current.next;
        result->status = current.status;
        result->args[0] = current.args[0];
        result->args[1] = current.args[1];
        result->args[2] = current.args[2];
    }
    return self->finished;
}

StorageWindow* CloseStorageWindow(StorageWindow* self) {
    self->result.next = 0x20;
    self->result.args[0] = 0;
#ifdef AWL_HOST
    self->state = 4;
#else
    Field<s32>(self, 0x4DBC) = 4;
#endif
    return self;
}

void UpdateStorageAnimations(StorageMenu* self) {
#ifdef AWL_HOST
    UpdateConsoleItemAnimation(&self->left);
    UpdateConsoleItemAnimation(&self->right);
    UpdateMenuArrowAnimation(&self->bagPanel.left);
    UpdateMenuArrowAnimation(&self->bagPanel.right);
    UpdateMenuArrowAnimation(&self->boxPanel.left);
    UpdateMenuArrowAnimation(&self->boxPanel.right);
#else
    UpdateConsoleItemAnimation(&Field<u8>(self, 0x9BC));
    UpdateConsoleItemAnimation(&Field<u8>(self, 0xB10));
    UpdateMenuArrowAnimation(self->bagPanel.controls);
    UpdateMenuArrowAnimation(self->bagPanel.controls + 0x190);
    UpdateMenuArrowAnimation(self->boxPanel.controls);
    UpdateMenuArrowAnimation(self->boxPanel.controls + 0x190);
#endif
    UpdateConsoleItemAnimation(&self->caption);
}

s32 GetStorageBagCapacity(StorageMenu* self) {
    return GetRucksackPageCapacity(self->bag, self->bagPanel.group);
}

u32 GetStorageBagPageCount(StorageMenu* self) {
    return (GetRucksackPageCapacity(self->bag, self->bagPanel.group) + 9) / 10U;
}

u8 IsStorageHandSelected(StorageMenu* self) {
    return self->selected->id == 20;
}

u8 IsStorageBagSelected(StorageMenu* self) {
    return self->selected->id <= 9;
}

s32 IsStorageBoxSelected(StorageMenu* self) {
    u8 id = self->selected->id;
    if (id >= 10 && id <= 19) {
        return 1;
    }
    return 0;
}

s32 IsStorageTabSelected(StorageMenu* self) {
    u8 id = self->selected->id;
    if (id >= 21 && id <= 22) {
        return 1;
    }
    return 0;
}
}

typedef void (*ModuleInitializer)();
__declspec(section ".ctors") extern ModuleInitializer const init_fn_2_826C = InitializeCropOutMenuAgc;
__declspec(section ".ctors") extern ModuleInitializer const init_fn_2_A46C = InitializeCookingMenuAgc;
__declspec(section ".ctors") extern ModuleInitializer const init_fn_2_C458 = InitializeBreedingMenuAgc;
