#include "game/Field.h"

struct Agc;
struct AgcHeader;
struct TexturePalette;
struct FileManager;
struct TaskManager;
struct Task;
struct UpdateTask;
struct DrawTask;
struct ScheduledTask;
struct EffectManager;
struct DigsiteScene;
struct DestructorEntry;
typedef void (*Destructor)(void*, s32);

struct NameEntryScene {
    u8 state[0x18];
    Task* entry;
    u8 result[0x18];  // ConsoleResult, including three arguments.
};

struct MenuWidgets {
    u8 data[0x47C8];
    u8 cursor[0x154];
};

struct DigsiteWidgets : MenuWidgets {
    u8 field491C[0x53AC - 0x491C];
    u8 prompt[0x5484 - 0x53AC];
};

#ifndef AWL_HOST
struct StorageWidgets : MenuWidgets {
    u8 field491C[0x4A4C - 0x491C];
    u8 left[0x190];
    u8 right[0x190];
};
#endif

extern "C" {
void* __nw__FUlPCcl(u32 size, const char* file, s32 line);
Task* ConstructNameEntryMenu(void*, s32);
void LoadNameEntryMenuResources();
Task* ConstructDigsiteMenu(void*, s32);
void LoadDigsiteMenuResources();
void DestroyConsoleAgc(void*, s32);
void DetachConsoleUpdateTask(UpdateTask*);
void DetachConsoleDrawTask(DrawTask*);
void DetachConsoleScheduledTask(ScheduledTask*);
void* RegisterConsoleModuleDestructor(void*, Destructor, DestructorEntry*);
#ifndef AWL_HOST
s32 SetMenuItemSelection(void*, s32 item, s32 count);
#endif
void ConstructSceneState(void*, s32 scene);
EffectManager* ConstructEffectManager(void*);
void OnMenuGraphicsLoaded();
void ReleaseAlternateMenuGraphics();
void InitializeMenuShadows();
void ReleaseMenuShadows();
void UpdateConsoleItemAnimation(void*);
void UpdateMenuArrowAnimation(void*);
void UpdateModelPreviewActors(void*);
void CacheConsoleDateLabels();
void ReleaseMenuDateLabels();
s32 PlaySoundEffect(void* manager, u16 effect, s32);
void RegisterScheduledTask(TaskManager*, Task*, u32 priority);
Agc* ConstructAgcResource(Agc*);
void SetAgcResources(Agc*, AgcHeader*, TexturePalette*);
AgcHeader* LoadManagedFile(FileManager*, const char*);
void ReleaseManagedFile(FileManager*, void*);
void LoadDisplayTexturePalette(TexturePalette**, const char*);
void CloseDisplayTexturePalette(TexturePalette**);
extern AgcHeader* treasureHeader;
extern Agc treasureGraphics;
extern AgcHeader* seedInputHeader;
extern TexturePalette* lbl_2_bss_2C;
extern DestructorEntry lbl_2_bss_30;
extern Agc seedInputGraphics;
extern TexturePalette* treasureTextures;
extern AgcHeader* cropOutputHeader;
extern TexturePalette* cropOutputTextures;
extern Agc cropOutputGraphics;
extern DestructorEntry lbl_2_bss_8;
extern s32 lbl_2_data_1E0[];
extern s32 lbl_2_data_244[];
#ifndef AWL_HOST
extern void* gRuntimeState;
#endif
extern FileManager* gFilesAlias;
extern TaskManager* gTasksAlias;

#ifndef AWL_HOST
DigsiteScene* ConstructDigsiteScene(DigsiteScene* self, s32 scene) {
    ConstructSceneState(self, scene);
    Field<void*>(self, 0x14) = lbl_2_data_1E0;
    void* effects = __nw__FUlPCcl(0x18, "SceneConsoleDigsite.cpp", 29);
    if (effects) {
        effects = ConstructEffectManager(effects);
    }
    Field<void*>(self, 0x1C) = effects;
    LoadDigsiteMenuResources();
    Task* menu = static_cast<Task*>(__nw__FUlPCcl(0x54DC, "SceneConsoleDigsite.cpp", 33));
    if (menu) {
        menu = ConstructDigsiteMenu(menu, 1);
    }
    Field<Task*>(self, 0x18) = menu;
    RegisterScheduledTask(gTasksAlias, Field<Task*>(self, 0x18), 0xE001);
    return self;
}

NameEntryScene* ConstructNameEntryScene(NameEntryScene* self, s32 scene) {
    ConstructSceneState(self, scene);
    Field<void*>(self, 0x14) = lbl_2_data_244;
    self->entry = NULL;
    Field<s32>(self->result, 0) = 0x20;
    Field<s32>(self->result, 0x4) = 0x20;
    Field<s32>(self->result, 0x8) = 0;
    Field<s32>(self->result, 0x14) = 0;
    Field<s32>(self->result, 0x10) = 0;
    Field<s32>(self->result, 0xC) = 0;
    LoadNameEntryMenuResources();
    Task* menu = static_cast<Task*>(__nw__FUlPCcl(0x1194, "SceneConsoleNameEntry.cpp", 33));
    if (menu) {
        menu = ConstructNameEntryMenu(menu, 1);
    }
    self->entry = menu;
    RegisterScheduledTask(gTasksAlias, self->entry, 0xE001);
    return self;
}
#endif

void LoadDigsiteMenuResources() {
    if (!treasureHeader) {
        treasureHeader = LoadManagedFile(gFilesAlias, "treasure2.agc");
        LoadDisplayTexturePalette(&treasureTextures, "treasure2.tpl");
        SetAgcResources(&treasureGraphics, treasureHeader, treasureTextures);
        CacheConsoleDateLabels();
        OnMenuGraphicsLoaded();
        InitializeMenuShadows();
    }
}

void UpdateDigsiteMenuWidgets(DigsiteWidgets* menu) {
    UpdateConsoleItemAnimation(menu->cursor);
    UpdateModelPreviewActors(menu->prompt);
}

s32 CancelDigsiteSelection(void* menu) {
    Field<s32>(menu, 0x549C) = 0x15;
    Field<s32>(menu, 0x54A0) = 0x20;
    Field<s32>(menu, 0x54A8) = 0;
    Field<s32>(menu, 0x5488) = 4;
    return PlaySoundEffect(Field<void*>(menu, 0x5484), 2, 0);
}

void InitializeDigsiteMenuAgc() {
    RegisterConsoleModuleDestructor(ConstructAgcResource(&treasureGraphics), DestroyConsoleAgc,
                                    &lbl_2_bss_8);
}

void UnlinkConsoleUpdateTask(UpdateTask* task) {
    DetachConsoleUpdateTask(task);
}

void UnlinkConsoleDrawTask(DrawTask* task) {
    DetachConsoleDrawTask(task);
}

void UnlinkConsoleScheduledTask(ScheduledTask* task) {
    DetachConsoleScheduledTask(task);
}

void LoadSeedInMenuResources() {
    if (!seedInputHeader) {
        seedInputHeader = LoadManagedFile(gFilesAlias, "seed_in2.agc");
        LoadDisplayTexturePalette(&lbl_2_bss_2C, "seed_in2.tpl");
        SetAgcResources(&seedInputGraphics, seedInputHeader, lbl_2_bss_2C);
        CacheConsoleDateLabels();
        OnMenuGraphicsLoaded();
        InitializeMenuShadows();
    }
}

void ReleaseSeedInMenuResources() {
    if (seedInputHeader) {
        CloseDisplayTexturePalette(&lbl_2_bss_2C);
        ReleaseManagedFile(gFilesAlias, seedInputHeader);
        seedInputHeader = NULL;
        lbl_2_bss_2C = NULL;
    }
    ReleaseMenuDateLabels();
    ReleaseAlternateMenuGraphics();
    ReleaseMenuShadows();
}

#ifndef AWL_HOST
void UpdateSeedInMenuWidgets(StorageWidgets* menu) {
    UpdateMenuArrowAnimation(menu->left);
    UpdateMenuArrowAnimation(menu->right);
    UpdateConsoleItemAnimation(menu->cursor);
}

s32 RejectSeedInHeldItemSelection(void* menu) {
    return PlaySoundEffect(Field<void*>(menu, 0x5484), 2, 0);
}

s32 CancelSeedInSelection(void* menu) {
    SetMenuItemSelection(gRuntimeState, Field<s32>(menu, 0x5F24), Field<s32>(menu, 0x5F28));
    Field<s32>(menu, 0x549C) = 0xA;
    Field<s32>(menu, 0x54A0) = 8;
    Field<s32>(menu, 0x54A8) = 0;
    Field<s32>(menu, 0x5488) = 4;
    return PlaySoundEffect(Field<void*>(menu, 0x5484), 2, 0);
}
#endif

void InitializeSeedInMenuAgc() {
    RegisterConsoleModuleDestructor(ConstructAgcResource(&seedInputGraphics), DestroyConsoleAgc,
                                    &lbl_2_bss_30);
}

void LoadCropOutMenuResources() {
    if (!cropOutputHeader) {
        cropOutputHeader = LoadManagedFile(gFilesAlias, "crop_out.agc");
        LoadDisplayTexturePalette(&cropOutputTextures, "crop_out.tpl");
        SetAgcResources(&cropOutputGraphics, cropOutputHeader, cropOutputTextures);
        CacheConsoleDateLabels();
        OnMenuGraphicsLoaded();
        InitializeMenuShadows();
    }
}

#ifndef AWL_HOST
void UpdateCropOutMenuWidgets(StorageWidgets* menu) {
    UpdateMenuArrowAnimation(menu->left);
    UpdateMenuArrowAnimation(menu->right);
    UpdateConsoleItemAnimation(menu->cursor);
}
#endif
}

typedef void (*ModuleInitializer)();
__declspec(section ".ctors") extern ModuleInitializer const init_fn_2_402C = InitializeDigsiteMenuAgc;
__declspec(section ".ctors") extern ModuleInitializer const init_fn_2_651C = InitializeSeedInMenuAgc;
