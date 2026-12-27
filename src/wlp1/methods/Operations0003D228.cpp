#include "game/Field.h"

extern "C" {
void DestroyConsoleGameTime();
void UpdateTitleScreenSprite(void*);
s32 BeginTitleScreenFadeIn(void*);
s32 AwaitTitleScreenFadeIn(void*);
s32 BeginTitleMenu(void*);
s32 UpdateTitleScreenInput(void*);
s32 BeginTitleScreenFadeOut(void*);
void QueueTitleScreenDraw(void*);
u8 FinishTitleScreenFadeOut(void*);
void RegisterConsoleModuleDestructor(void*, void*, void*);
extern s32 lbl_2_bss_42C[];
extern s32 wakeTime[];
extern s32 lbl_2_data_31EC[];

s32 UpdateTitleScreen(void* self) {
    u32 value;
    u8 value2;

    value2 = 1;
    UpdateTitleScreenSprite(self);
    value = Field<u32>(self, 0x5AC);
    switch (value) {
    case 0:
        BeginTitleScreenFadeIn(self);
        value2 = 0;
        /* fallthrough */
    case 1:
        AwaitTitleScreenFadeIn(self);
        break;
    case 2:
        BeginTitleMenu(self);
        /* fallthrough */
    case 3:
        UpdateTitleScreenInput(self);
        break;
    case 4:
        BeginTitleScreenFadeOut(self);
        /* fallthrough */
    case 5:
        if (FinishTitleScreenFadeOut(self) != 0) {
            value2 = 0;
        }
        break;
    case 6:
    default:
        value2 = 0;
        break;
    }
    if (value2 != 0) {
        QueueTitleScreenDraw(self);
    }
    return 0;
}

void InitializeDreamWakeTime() {
    Field<s32*>(wakeTime, 4) = lbl_2_data_31EC;
    Field<s32>(wakeTime, 0) = 0;
    RegisterConsoleModuleDestructor(wakeTime, &DestroyConsoleGameTime, lbl_2_bss_42C);
}
}

typedef void (*ModuleInitializer)();
__declspec(section ".ctors") extern ModuleInitializer const init_fn_2_3FCF8 = InitializeDreamWakeTime;
