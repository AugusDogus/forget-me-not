#include "game/Field.h"
#include "game/Virtual.h"

extern "C" {
void HandleShopMenuControls(void*, s32, s32);
void UpdateShopPageArrowInput(void*, s32, s32);
u8 HandleRegisterDateListInput(void*, s32, s32);
u8 HandleRegisterDayInput(void*, s32, s32);
void ReleaseManagedFile(s32, s32);
void CloseDisplayTexturePalette(void*);
extern u32 commonIconHeader;
extern u32 commonIconTextures;
extern s32 padCopyStatus;
extern s32 gFilesAlias;

s32 UpdateRegisterMenuInput(void* self) {
    s32 value2;
    s32 value;
    void** value3;

    value2 = Field<s32>(&padCopyStatus, 0xC);
    value = Field<s32>(&padCopyStatus, 8);
    UpdateShopPageArrowInput(self, value2, value);
    value3 = Field<void**>(self, 0x4C);
    reinterpret_cast<Method0<0x0, 0x14, void>*>(value3)->Invoke();
    if ((reinterpret_cast<Method2<0x10, 0x60, u8, s32, s32>*>(self)->Invoke(value2, value) == 0) &&
        (HandleRegisterDayInput(self, value2, value) != 0) && (HandleRegisterDateListInput(self, value2, value) != 0)) {
        HandleShopMenuControls(self, value2, value);
    }
    return 0;
}

void ReleaseOrderIconResources() {
    if ((u32)commonIconTextures != 0U) {
        CloseDisplayTexturePalette(&commonIconTextures);
        commonIconTextures = 0U;
    }
    if ((u32)commonIconHeader != 0U) {
        ReleaseManagedFile(gFilesAlias, commonIconHeader);
        commonIconHeader = 0U;
    }
}
}
