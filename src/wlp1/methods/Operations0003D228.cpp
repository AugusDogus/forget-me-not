#include "game/Field.h"
#ifdef AWL_HOST
#include "game/GameTime.h"
#include "wlp1/SystemScreens.h"
#endif

extern "C" {
#ifndef AWL_HOST
void DestroyConsoleGameTime();
#endif
void UpdateTitleScreenSprite(void*);
s32 BeginTitleScreenFadeIn(void*);
s32 AwaitTitleScreenFadeIn(void*);
s32 BeginTitleMenu(void*);
s32 UpdateTitleScreenInput(void*);
s32 BeginTitleScreenFadeOut(void*);
void QueueTitleScreenDraw(void*);
u8 FinishTitleScreenFadeOut(void*);
#ifdef AWL_HOST
extern GameTime wakeTime;
#else
void RegisterConsoleModuleDestructor(void*, void*, void*);
extern s32 lbl_2_bss_42C[];
extern s32 wakeTime[];
extern s32 lbl_2_data_31EC[];
#endif

s32 UpdateTitleScreen(void* self) {
    u32 value;
    u8 value2;

    value2 = 1;
    UpdateTitleScreenSprite(self);
#ifdef AWL_HOST
    value = static_cast<TitleScreen::Screen*>(self)->state;
#else
    value = Field<u32>(self, 0x5AC);
#endif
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
#ifdef AWL_HOST
    // SceneResources.cpp owns the native lifetime of this GameTime.
    wakeTime.ticks = 0;
#else
    Field<s32*>(wakeTime, 4) = lbl_2_data_31EC;
    Field<s32>(wakeTime, 0) = 0;
    RegisterConsoleModuleDestructor(wakeTime, &DestroyConsoleGameTime, lbl_2_bss_42C);
#endif
}
}

typedef void (*ModuleInitializer)();
__declspec(section ".ctors") extern ModuleInitializer const init_fn_2_3FCF8 = InitializeDreamWakeTime;
