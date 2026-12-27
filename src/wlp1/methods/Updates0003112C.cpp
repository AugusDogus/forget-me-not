#include "game/Field.h"
#include "game/Virtual.h"
#ifdef AWL_HOST
#include "game/FileManager.h"
#include "game/Gpl.h"
#include "game/Scene.h"
#include "sdk/modules.h"
#include "wlp1/CardConsole.h"
#include "wlp1/StatusBook.h"
#endif

extern "C" {
#ifdef AWL_HOST
extern u8 padCopyStatus[];
void PlayMenuSequence(void*, u16);
#else
extern s32 padCopyStatus;
void HandleAssetsMenuInput(void*, s32, s32);
void UpdateAssetsMenuArrows(void*, s32, s32);
void PlayMenuSequence(s32, s32);
void RequestSceneChange(s32, s32, s32);
#endif
#ifdef AWL_HOST
extern AgcHeader* diaryHeader;
extern TexturePalette* diaryTextures;
extern TexturePalette* calendarDayTextures;
#else
void ReleaseManagedFile(s32, s32);
void CloseDisplayTexturePalette(void*);
extern u32 diaryHeader;
extern u32 diaryTextures;
extern u32 calendarDayTextures;
#endif
extern void* gRuntimeState;
#ifndef AWL_HOST
extern s32 gFilesAlias;
#endif
extern void* gDialogTask;
#ifndef AWL_HOST
extern s32 gSceneController;
#endif

void ReleaseRecordsScreenGraphics() {
#ifdef AWL_HOST
    if (calendarDayTextures) CloseTexturePalette(&calendarDayTextures);
    if (diaryHeader) {
        gFiles->Release(diaryHeader);
        diaryHeader = NULL;
    }
    if (diaryTextures) CloseTexturePalette(&diaryTextures);
#else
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
#endif
}

#ifdef AWL_HOST
s32 UpdateAssetsMenuInput(StatusBook::Menu* self) {
    const u32 repeat = Field<u32>(padCopyStatus, 0xC);
    const u32 pressed = Field<u32>(padCopyStatus, 8);
    self->UpdateArrows(repeat, pressed);
    self->Dispatch();
    if (!self->HandleInput(repeat, pressed)) self->HandleControls(repeat, pressed);
    return 0;
}
#else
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
#endif

#ifdef AWL_HOST
void BeginCardMenuActions(CardConsole::Menu* self) {
    if (self->mode != 2) {
        PlayMenuSequence(self->sound, 0x19);
    }
    self->state = 0;
    self->phase = 3;
}

void FinishCardMenu(CardConsole::Menu* self) {
    self->finished = true;
    self->phase = 6;
    if (self->transition.mode == 0x22) {
        gSceneController->Request(0x2A, false);
    }
    AwlRememberCardSelection(self->channel, self->slot);
}
#else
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
#endif
}
