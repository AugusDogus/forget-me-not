#include "game/CameraPreset.h"
#include "game/Field.h"

struct Agc;
struct AgcHeader;
struct TexturePalette;
struct FileManager;
struct Barn;
struct CropActor;

#ifdef AWL_HOST
#include "game/states/ObjectFarm.h"
#else
struct CropSave {
    u8 data[4];
    s16 item;
    u8 field06;
    s8 state;
};
#endif

#ifdef AWL_HOST
#include "game/FieldView.h"
#else
struct FieldView {
    CameraPreset settings;
};
#endif

extern "C" {
void __register_global_object(void*, void (*)(void*, s32), void*);
CropSave* GetSavedCropRecord(void*, u32);
void DestroyAgc(void*, s32);
s32 EnterFieldCameraState(FieldView*, s32);
#ifndef AWL_HOST
void ApplyOrbitCameraSettings(FieldView*, const CameraPreset*);
#endif
Agc* ConstructAgcResource(Agc*);
void SetAgcResources(Agc*, AgcHeader*, TexturePalette*);
void* LoadManagedFile(FileManager*, const char*);
void LoadDisplayTexturePalette(TexturePalette**, const char*);
extern const Vec lbl_8024F830[];
extern const Vec lbl_80251154;
extern const Vec lbl_80251160;
extern CameraPreset lbl_802AB940;
extern CameraPreset roomViewPreset;
extern u8 lbl_802F3260[];
extern Agc lbl_802F326C;
extern u8 lbl_802F3280[];
extern Agc shortcutMenuAgc;
extern AgcHeader* lbl_80349110;
extern TexturePalette* lbl_80349114;
extern AgcHeader* lbl_80349118;
extern TexturePalette* lbl_8034911C;
extern FileManager* gFilesAlias;
extern void* gSaveGame;
#ifndef AWL_HOST
extern FieldView* gFieldView;
#endif

void LoadOperationGuideGraphics() {
    lbl_80349110 = static_cast<AgcHeader*>(LoadManagedFile(gFilesAlias, "opguide.agc"));
    LoadDisplayTexturePalette(&lbl_80349114, "opguide.tpl");
    SetAgcResources(&lbl_802F326C, lbl_80349110, lbl_80349114);
}

void InitializeOperationGuideAgc() {
    __register_global_object(ConstructAgcResource(&lbl_802F326C), &DestroyAgc, lbl_802F3260);
}

void LoadShortcutGraphics() {
    lbl_80349118 = static_cast<AgcHeader*>(LoadManagedFile(gFilesAlias, "shortcut.agc"));
    LoadDisplayTexturePalette(&lbl_8034911C, "shortcut.tpl");
    SetAgcResources(&shortcutMenuAgc, lbl_80349118, lbl_8034911C);
}

void InitializeShortcutAgc() {
    __register_global_object(ConstructAgcResource(&shortcutMenuAgc), &DestroyAgc, lbl_802F3280);
}

void StartFieldCameraYawTransition(FieldView* camera, f32 yaw) {
#ifdef AWL_HOST
    camera->yawTimer = 4;
    camera->targetYaw = yaw;
    camera->startYaw = camera->settings.rotation.y;
    if (camera->targetYaw - camera->startYaw > 3.1415927f) {
        camera->targetYaw -= 6.2831855f;
    } else if (camera->targetYaw - camera->startYaw < -3.1415927f) {
        camera->targetYaw += 6.2831855f;
    }
#else
    enum YawField { YawTimer = 0x108, TargetYaw = 0x10C, StartYaw = 0x110 };
    // Interpolate from the current yaw across the shorter arc.
    Field<u32>(camera, YawTimer) = 4;
    Field<f32>(camera, TargetYaw) = yaw;
    Field<f32>(camera, StartYaw) = camera->settings.rotation.y;
    if (Field<f32>(camera, TargetYaw) - Field<f32>(camera, StartYaw) > 3.1415927f) {
        Field<f32>(camera, TargetYaw) -= 6.2831855f;
    } else if (Field<f32>(camera, TargetYaw) - Field<f32>(camera, StartYaw) < -3.1415927f) {
        Field<f32>(camera, TargetYaw) += 6.2831855f;
    }
#endif
    EnterFieldCameraState(camera, 1);
}

void ApplyFieldCameraPreset(FieldView* camera) {
    ApplyOrbitCameraSettings(camera, &lbl_802AB940);
}

void ApplyRoomPresetToFieldCamera() {
    ApplyOrbitCameraSettings(gFieldView, &roomViewPreset);
}

const Vec* GetBarnStallPlacement(Barn*, u32 slot) {
    return &lbl_8024F830[slot];
}

const Vec* GetBarnStallFacing(Barn*, u32 slot) {
    if (slot & 1) {
        return &lbl_80251160;
    }
    return &lbl_80251154;
}

s32 GetCropActorState(CropActor* actor) {
#ifdef AWL_HOST
    return actor->State();
#else
    return GetSavedCropRecord(gSaveGame, Field<u8>(actor, 0x74))->state;
#endif
}
}

typedef void (*ModuleInitializer)();
__declspec(section ".ctors") extern ModuleInitializer const init_fn_80082B10 = InitializeOperationGuideAgc;
__declspec(section ".ctors") extern ModuleInitializer const init_fn_800854F8 = InitializeShortcutAgc;
