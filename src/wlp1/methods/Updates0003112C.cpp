#include "game/Field.h"
#include "game/Virtual.h"

extern "C" {
void HandleAssetsMenuInput(void*, s32, s32);
void UpdateAssetsMenuArrows(void*, s32, s32);
void PlayMenuSequence(s32, s32);
void RequestSceneChange(s32, s32, s32);
void ReleaseManagedFile(s32, s32);
void CloseDisplayTexturePalette(void*);
extern u32 diaryHeader;
extern u32 diaryTextures;
extern u32 calendarDayTextures;
extern s32 padCopyStatus;
extern void* gRuntimeState;
extern s32 gFilesAlias;
extern void* gDialogTask;
extern s32 gSceneController;

void ReleaseRecordsScreenGraphics() {
    if ((u32)calendarDayTextures != 0U) {
        CloseDisplayTexturePalette(&calendarDayTextures);
        calendarDayTextures = 0U;
    }
    if ((u32)diaryHeader != 0U) {
        ReleaseManagedFile(gFilesAlias, diaryHeader);
        diaryHeader = 0U;
    }
    if ((u32)diaryTextures != 0U) {
        CloseDisplayTexturePalette(&diaryTextures);
        diaryTextures = 0U;
    }
}

s32 UpdateAssetsMenuInput(void* self) {
    s32 value2;
    s32 value;
    void** value3;
    void** value4;

    value2 = Field<s32>(&padCopyStatus, 0xC);
    value = Field<s32>(&padCopyStatus, 8);
    UpdateAssetsMenuArrows(self, value2, value);
    value3 = Field<void**>(self, 0x4C);
    reinterpret_cast<Method0<0x0, 0x14, void>*>(value3)->Invoke();
    value4 = Field<void**>(self, 0x4C);
    if (reinterpret_cast<Method2<0x0, 0x18, u8, s32, s32>*>(value4)->Invoke(value2, value) == 0) {
        HandleAssetsMenuInput(self, value2, value);
    }
    return 0;
}

void HideAssetsMenuMessage() {
    Field<s32>((void*)gDialogTask, 0x58) = 0;
}

void BeginCardMenuActions(void* self) {
    if (Field<s32>(self, 0x3170) != 2) {
        PlayMenuSequence(Field<s32>(self, 0x3168), 0x19);
    }
    Field<s32>(self, 0x3174) = 0;
    Field<s32>(self, 0x316C) = 3;
}

void FinishCardMenu(void* self) {
    Field<s8>(self, 0x31A0) = 1;
    Field<s32>(self, 0x316C) = 6;
    if (Field<s32>(self, 0x318C) == 0x22) {
        RequestSceneChange(gSceneController, 0x2A, 0);
    }
    Field<s32>((void*)gRuntimeState, 0x394) = Field<s32>(self, 0x317C);
    Field<s32>((void*)gRuntimeState, 0x398) = Field<s32>(self, 0x3180);
}
}
