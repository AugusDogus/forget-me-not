#include "dolphin/mtx.h"
#include "game/Field.h"
#ifdef AWL_HOST
#include "game/MenuIcon.h"
#endif

struct Agc;
struct AgcHeader;
struct TexturePalette;
struct FileManager;
struct Light;
struct DrawTask;
struct UpdateTask;
struct MenuText;

struct MenuClearColor {
    virtual ~MenuClearColor();
    u8 color[4];
};

extern "C" {
void __destroy_new_array(void*, void (*)(void*, s16));
#ifdef AWL_HOST
void ConfigureConsoleItemScaling(ConsoleItem*, bool, s32, f32, f32, bool);
#else
void ConfigureConsoleItemScaling(void*, s32, s32, s32, f32, f32);
#endif
void ConstructClippedLabel(void*);
void ConstructTextBuffer(void*);
void DestroyTextBuffer(void*, s16);
void RegisterDrawTask(void*, DrawTask*, u32);
void RegisterUpdateTask(void*, UpdateTask*, u32);
void SetAgcResources(Agc*, AgcHeader*, TexturePalette*);
AgcHeader* LoadManagedFile(FileManager*, const char*);
void ReleaseManagedFile(FileManager*, void*);
void SetLightSpotParameters(Light*, s32, f32);
void SetLightDistanceAttenuation(Light*, s32, f32, f32);
void SetLightPosition(Light*, f32, f32, f32);
void SetLightDirection(Light*, f32, f32, f32);
void SetLightColor(Light*, void*);
void LoadDisplayTexturePalette(TexturePalette**, const char*);
void CloseDisplayTexturePalette(TexturePalette**);
extern u8 consoleIconKeys[][3];
extern s32 lbl_802BB018[];
extern Agc lbl_802F35F4;
extern Light menuLight;
extern DrawTask lbl_802F3738;
extern DrawTask lbl_802F3760;
extern DrawTask lbl_802F3788;
extern DrawTask lbl_802F37B0;
extern DrawTask lbl_802F37D8;
extern DrawTask lbl_802F3800;
extern UpdateTask lbl_802F3828;
extern u32 menuDiffuseLightColor;
extern FileManager* gFilesAlias;
extern AgcHeader* lbl_80349288;
extern TexturePalette* lbl_8034928C;
extern AgcHeader* lbl_80349290;
extern TexturePalette* lbl_80349294;
extern Agc* activeMenu;
extern MenuClearColor lbl_803492A8;
extern MenuText* menuSeasonLabels;
extern MenuText* menuYearLabels;

void LoadCommonMenuGraphics() {
    if (!lbl_80349288) {
        lbl_80349288 = LoadManagedFile(gFilesAlias, "2dcommon2.agc");
        LoadDisplayTexturePalette(&lbl_8034928C, "2dcommon2.tpl");
        SetAgcResources(&lbl_802F35F4, lbl_80349288, lbl_8034928C);
        activeMenu = &lbl_802F35F4;
    }
}

void ReleaseAlternateMenuGraphics() {
    if (lbl_80349294) {
        CloseDisplayTexturePalette(&lbl_80349294);
        lbl_80349294 = NULL;
    }
    if (lbl_80349290) {
        ReleaseManagedFile(gFilesAlias, lbl_80349290);
        lbl_80349290 = NULL;
        activeMenu = &lbl_802F35F4;
    }
}

#ifdef AWL_HOST
u8 GetConsoleIconRootIndex(const ConsoleIcon* icon) {
    return menuIconKeys[icon->id].root;
}
#else
u8 GetConsoleIconRootIndex(void* icon) {
    return consoleIconKeys[Field<s32>(icon, 4)][0];
}
#endif

#ifndef AWL_HOST
void QueueMenuClearColor(u8* tasks, u8 red, u8 green, u8 blue, u8 alpha) {
    if (Field<void*>(&lbl_802F3788, 8) == NULL) {
        Field<s8>(&lbl_803492A8, 4) = red;
        Field<s8>(&lbl_803492A8, 5) = green;
        Field<s8>(&lbl_803492A8, 6) = blue;
        Field<s8>(&lbl_803492A8, 7) = alpha;
        RegisterDrawTask(tasks + 0x48, &lbl_802F3788, 0xC002);
    }
}

void QueueMenuBlending(u8* tasks) {
    if (Field<void*>(&lbl_802F37B0, 8) == NULL) {
        RegisterDrawTask(tasks + 0x48, &lbl_802F37B0, 0xC001);
    }
}

void QueueMenuDepthTests(u8* tasks) {
    if (Field<void*>(&lbl_802F3738, 8) == NULL) {
        RegisterDrawTask(tasks + 0x48, &lbl_802F3738, 0xC002);
    }
    if (Field<void*>(&lbl_802F3760, 8) == NULL) {
        RegisterDrawTask(tasks + 0x48, &lbl_802F3760, 0xDFFE);
    }
}

void QueueMenuAgcPass(u8* tasks) {
    if (Field<void*>(&lbl_802F37D8, 8) == NULL) {
        RegisterDrawTask(tasks + 0x48, &lbl_802F37D8, 0xC012);
    }
    if (Field<void*>(&lbl_802F3800, 8) == NULL) {
        RegisterDrawTask(tasks + 0x48, &lbl_802F3800, 0xC501);
    }
}

void QueueMenuLightingUpdate(u8* tasks) {
    if (Field<void*>(&lbl_802F3828, 8) == NULL) {
        RegisterUpdateTask(tasks + 0x74, &lbl_802F3828, 0x1000);
    }
}
#endif

void InitializeMenuLight() {
    SetLightPosition(&menuLight, 20.0f, 20.0f, 100.0f);
    SetLightDirection(&menuLight, 0.0f, 0.0f, 0.0f);
    SetLightSpotParameters(&menuLight, 0, 0.0f);
    SetLightDistanceAttenuation(&menuLight, 0, 0.0f, 0.0f);
    u32 diffuse = menuDiffuseLightColor;
    SetLightColor(&menuLight, &diffuse);
}

#ifdef AWL_HOST
void SetConsoleItemScale(ConsoleItem* item, const Vec* scale) {
    if (item->flags & 4) {
        ConfigureConsoleItemScaling(item, false, 0, 0.1f, 2.0f, false);
    }
    item->scale = *scale;
    item->savedScale = *scale;
}
#else
void SetConsoleItemScale(void* item, Vec* scale) {
    if (Field<s32>(item, 0x120) & 4) {
        ConfigureConsoleItemScaling(item, 0, 0, 0, 0.1f, 2.0f);
    }
    Field<f32>(item, 0xCC) = Field<f32>(scale, 0);
    Field<f32>(item, 0xD0) = Field<f32>(scale, 4);
    Field<f32>(item, 0xD4) = Field<f32>(scale, 8);
    Field<f32>(item, 0xD8) = Field<f32>(scale, 0);
    Field<f32>(item, 0xDC) = Field<f32>(scale, 4);
    Field<f32>(item, 0xE0) = Field<f32>(scale, 8);
}
#endif

#ifndef AWL_HOST
u8* ConstructNamedLabel(u8* self) {
    ConstructClippedLabel(self);
    Field<s32*>(self, 4) = lbl_802BB018;
    ConstructTextBuffer(self + 0x274);
    Field<s32>(self, 0x280) = 0;
    return self;
}
#endif

#ifdef AWL_HOST
void UpdateMenuIconSpin(MenuIcon* icon) {
    if (icon->showOverlay || icon->spinning) {
        icon->spin.y += 0.034906585f;
        if (57.29578f * icon->spin.y > 360.0f) icon->spin.y -= 6.2831855f;
    }
}
#else
void UpdateMenuIconSpin(void* icon) {
    if (Field<u8>(icon, 0x1F7) || Field<u8>(icon, 0x1F5)) {
        Field<f32>(icon, 0x1E0) += 0.034906585f;
        f32 angle = Field<f32>(icon, 0x1E0);
        if (57.29578f * angle > 360.0f) {
            Field<f32>(icon, 0x1E0) = angle - 6.2831855f;
        }
    }
}

#endif

#ifdef AWL_HOST
void DeleteMenuDateLabels(MenuText*);
#endif

void ReleaseMenuDateLabels() {
    if (menuSeasonLabels) {
#ifdef AWL_HOST
        DeleteMenuDateLabels(menuSeasonLabels);
#else
        __destroy_new_array(menuSeasonLabels, &DestroyTextBuffer);
#endif
        menuSeasonLabels = NULL;
    }
    if (menuYearLabels) {
#ifdef AWL_HOST
        DeleteMenuDateLabels(menuYearLabels);
#else
        __destroy_new_array(menuYearLabels, &DestroyTextBuffer);
#endif
        menuYearLabels = NULL;
    }
}
}
