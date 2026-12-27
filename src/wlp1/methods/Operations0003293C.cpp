#include "game/Field.h"
#include "game/Virtual.h"
#ifdef AWL_HOST
#include "wlp1/CardConsole.h"
#include "wlp1/StatusBook.h"
#endif

extern "C" {
#ifndef AWL_HOST
s32 StartAssetsMenuFadeIn(void*);
s32 PollAssetsMenuFadeIn(void*);
s32 BeginAssetsMenuInput(void*);
s32 UpdateAssetsMenuInput(void*);
s32 StartAssetsMenuFadeOut(void*);
u8 PollAssetsMenuFadeOut(void*);
void UpdateAssetsMenuWidgets(void*);
void RegisterAssetsMenuControls(void*);
#endif
s32 StartCardMenuFadeIn(void*);
s32 PollCardMenuFadeIn(void*);
s32 BeginCardMenuActions(void*);
s32 UpdateCardMenuActions(void*);
s32 StartCardMenuFadeOut(void*);
u8 PollCardMenuFadeOut(void*);
void UpdateCardMenuCursor(void*);

#ifdef AWL_HOST
s32 UpdateAssetsMenu(StatusBook::Menu* self) {
#else
s32 UpdateAssetsMenu(void* self) {
#endif
    u32 value;
    u8 value2;

    value2 = 1;
#ifdef AWL_HOST
    self->Update();
    value = self->phase;
#else
    UpdateAssetsMenuWidgets(self);
    value = Field<u32>(self, 0x3B5C);
#endif
    switch (value) {
    case 0:
        StartAssetsMenuFadeIn(self);
        value2 = 0;
        /* fallthrough */
    case 1:
        PollAssetsMenuFadeIn(self);
        break;
    case 2:
#ifdef AWL_HOST
        self->phase = 3;
#else
        BeginAssetsMenuInput(self);
#endif
        /* fallthrough */
    case 3:
        UpdateAssetsMenuInput(self);
        break;
    case 4:
        StartAssetsMenuFadeOut(self);
        /* fallthrough */
    case 5:
        if (PollAssetsMenuFadeOut(self) != 0) {
            value2 = 0;
        }
        break;
    case 6:
    default:
        value2 = 0;
        break;
    }
    if (value2 != 0) {
#ifdef AWL_HOST
        self->RegisterControls();
#else
        RegisterAssetsMenuControls(self);
#endif
    }
    return 0;
}

s32 UpdateCardMenu(void* self) {
    u32 value;
    u8 value2;

    value2 = 1;
    UpdateCardMenuCursor(self);
#ifdef AWL_HOST
    value = static_cast<CardConsole::Menu*>(self)->phase;
#else
    value = Field<u32>(self, 0x316C);
#endif
    switch (value) {
    case 0:
        StartCardMenuFadeIn(self);
        value2 = 0;
        /* fallthrough */
    case 1:
        PollCardMenuFadeIn(self);
        break;
    case 2:
        BeginCardMenuActions(self);
        /* fallthrough */
    case 3:
        UpdateCardMenuActions(self);
        break;
    case 4:
        StartCardMenuFadeOut(self);
        /* fallthrough */
    case 5:
        if (PollCardMenuFadeOut(self) != 0) {
            value2 = 0;
        }
        break;
    case 6:
    default:
        value2 = 0;
        break;
    }
    if (value2 != 0) {
#ifdef AWL_HOST
        static_cast<CardConsole::Menu*>(self)->Queue();
#else
        reinterpret_cast<Method0<0x10, 0x54, void>*>(self)->Invoke();
#endif
    }
    return 0;
}
}
