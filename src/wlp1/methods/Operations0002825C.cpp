#include "game/Field.h"
#ifdef AWL_HOST
#include "game/ScreenEffect.h"
#include "wlp1/Alarm.h"
#include "wlp1/Calendar.h"
#include "wlp1/StallMenu.h"
#include "wlp1/ToolShelf.h"
#endif

extern "C" {
#ifdef AWL_HOST
void StartSeedShelfFadeIn(SeedShelf*);
bool PollSeedShelfFadeIn(SeedShelf*);
void BeginSeedShelfInput(SeedShelf*);
s32 UpdateSeedShelfInput(SeedShelf*);
void StartSeedShelfFadeOut(SeedShelf*);
s32 FinishSeedShelfExit(SeedShelf*);
void UpdateSeedShelfLabelAnimation(SeedShelf*);
void RegisterSeedShelfWidgets(SeedShelf*);
#else
s32 StartSeedShelfFadeIn(void*);
s32 PollSeedShelfFadeIn(void*);
s32 BeginSeedShelfInput(void*);
s32 UpdateSeedShelfInput(void*);
s32 StartSeedShelfFadeOut(void*);
u8 FinishSeedShelfExit(void*);
void UpdateSeedShelfLabelAnimation(void*);
void RegisterSeedShelfWidgets(void*);
#endif
s32 StartToolShelfFadeIn(void*);
s32 PollToolShelfFadeIn(void*);
s32 BeginToolShelfInput(void*);
s32 UpdateToolShelfInput(void*);
s32 StartToolShelfFadeOut(void*);
u8 PollToolShelfFadeOut(void*);
void UpdateToolShelfArrows(void*);
void DrawToolShelfWidgets(void*);
#ifdef AWL_HOST
void StartStallMenuFadeIn(BarnMenu*);
bool PollStallMenuFadeIn(BarnMenu*);
void BeginStallMenuInput(BarnMenu*);
void StartStallMenuFadeOut(BarnMenu*);
bool PollStallMenuFadeOut(BarnMenu*);
void UpdateStallMenuCursor(BarnMenu*);
#else
s32 StartStallMenuFadeIn(void*);
s32 PollStallMenuFadeIn(void*);
s32 BeginStallMenuInput(void*);
s32 UpdateStallMenuInput(void*);
s32 StartStallMenuFadeOut(void*);
u8 PollStallMenuFadeOut(void*);
void UpdateStallMenuCursor(void*);
void QueueStallMenuDraw(void*);
#endif
#ifdef AWL_HOST
extern const GXColor opaqueBlack, transparentBlack;
#else
void QueueAlarmMenuDraw(void*);
s32 StartAlarmMenuFadeIn(void*);
s32 PollAlarmMenuFadeIn(void*);
s32 BeginAlarmMenuInput(void*);
s32 HandleAlarmMenuInput(void*);
s32 StartAlarmMenuFadeOut(void*);
u8 PollAlarmMenuFadeOut(void*);
#endif
#ifdef AWL_HOST
void StartCalendarFadeIn(CalendarScreen*);
bool PollCalendarFadeIn(CalendarScreen*);
s32 UpdateCalendarInput(CalendarScreen*);
void StartCalendarFadeOut(CalendarScreen*);
bool PollCalendarFadeOut(CalendarScreen*);
void QueueCalendarDraw(CalendarScreen*);
#else
s32 StartCalendarFadeIn(void*);
s32 PollCalendarFadeIn(void*);
s32 BeginCalendarInput(void*);
s32 UpdateCalendarInput(void*);
s32 StartCalendarFadeOut(void*);
u8 PollCalendarFadeOut(void*);
void QueueCalendarDraw(void*);
#endif

#ifdef AWL_HOST
s32 UpdateSeedShelf(SeedShelf* self) {
#else
s32 UpdateSeedShelf(void* self) {
#endif
    u32 value;
    u8 value2;

    value2 = 1;
    UpdateSeedShelfLabelAnimation(self);
#ifdef AWL_HOST
    value = self->state;
#else
    value = Field<u32>(self, 0x21E0);
#endif
    switch (value) {
    case 0:
        StartSeedShelfFadeIn(self);
        value2 = 0;
        /* fallthrough */
    case 1:
        PollSeedShelfFadeIn(self);
        break;
    case 2:
        BeginSeedShelfInput(self);
        /* fallthrough */
    case 3:
        UpdateSeedShelfInput(self);
        break;
    case 4:
        StartSeedShelfFadeOut(self);
        /* fallthrough */
    case 5:
        if (FinishSeedShelfExit(self) != 0) {
            value2 = 0;
        }
        break;
    case 6:
    default:
        value2 = 0;
        break;
    }
    if (value2 != 0) {
        RegisterSeedShelfWidgets(self);
    }
    return 0;
}

s32 UpdateToolShelf(void* self) {
    u32 value;
    u8 value2;

    value2 = 1;
    UpdateToolShelfArrows(self);
#ifdef AWL_HOST
    value = static_cast<ToolShelf*>(self)->state;
#else
    value = Field<u32>(self, 0x190C);
#endif
    switch (value) {
    case 0:
        StartToolShelfFadeIn(self);
        value2 = 0;
        /* fallthrough */
    case 1:
        PollToolShelfFadeIn(self);
        break;
    case 2:
        BeginToolShelfInput(self);
        /* fallthrough */
    case 3:
        UpdateToolShelfInput(self);
        break;
    case 4:
        StartToolShelfFadeOut(self);
        /* fallthrough */
    case 5:
        if (PollToolShelfFadeOut(self) != 0) {
            value2 = 0;
        }
        break;
    case 6:
    default:
        value2 = 0;
        break;
    }
    if (value2 != 0) {
        DrawToolShelfWidgets(self);
    }
    return 0;
}

#ifdef AWL_HOST
}

s32 BarnMenu::BeginUpdate(u32) {
    BarnMenu* self = this;
#else
s32 UpdateStallMenu(void* self) {
#endif
    u32 value;
    u8 value2;

    value2 = 1;
    UpdateStallMenuCursor(self);
#ifdef AWL_HOST
    value = self->mode;
#else
    value = Field<u32>(self, 0x1B80);
#endif
    switch (value) {
    case 0:
        StartStallMenuFadeIn(self);
        value2 = 0;
        /* fallthrough */
    case 1:
        PollStallMenuFadeIn(self);
        break;
    case 2:
        BeginStallMenuInput(self);
        /* fallthrough */
    case 3:
        UpdateStallMenuInput(self);
        break;
    case 4:
        StartStallMenuFadeOut(self);
        /* fallthrough */
    case 5:
        if (PollStallMenuFadeOut(self) != 0) {
            value2 = 0;
        }
        break;
    case 6:
    default:
        value2 = 0;
        break;
    }
    if (value2 != 0) {
        QueueStallMenuDraw(self);
    }
    return 0;
}

#ifdef AWL_HOST
s32 AlarmScreen::BeginUpdate(u32) {
    switch (phase) {
    case StartFadeIn:
        gScreenEffects->fade.Start(opaqueBlack, transparentBlack, 0.25f, false, false);
        phase = FadingIn;
        return 0;
    case FadingIn:
        if (!gScreenEffects->fade.IsFading()) phase = StartInput;
        break;
    case StartInput:
        Queue(0xF0, 0, 0);
        phase = Input;
        /* fallthrough */
    case Input:
        HandleControls();
        break;
    case StartFadeOut:
        gScreenEffects->fade.Start(transparentBlack, opaqueBlack, 0.25f, true, false);
        phase = FadingOut;
        /* fallthrough */
    case FadingOut:
        if (!gScreenEffects->fade.IsFading()) {
            Finish();
            return 0;
        }
        break;
    case Closing:
        return 0;
    }
    QueueDraw();
    return 0;
}
#else
s32 UpdateAlarmMenu(void* self) {
    u32 value;
    u8 value2;

    value2 = 1;
    value = Field<u32>(self, 0xC34);
    switch (value) {
    case 0:
        StartAlarmMenuFadeIn(self);
        value2 = 0;
        /* fallthrough */
    case 1:
        PollAlarmMenuFadeIn(self);
        break;
    case 2:
        BeginAlarmMenuInput(self);
        /* fallthrough */
    case 3:
        HandleAlarmMenuInput(self);
        break;
    case 4:
        StartAlarmMenuFadeOut(self);
        /* fallthrough */
    case 5:
        if (PollAlarmMenuFadeOut(self) != 0) {
            value2 = 0;
        }
        break;
    case 6:
    default:
        value2 = 0;
        break;
    }
    if (value2 != 0) {
        QueueAlarmMenuDraw(self);
    }
    return 0;
}

#endif
#ifdef AWL_HOST
s32 CalendarScreen::BeginUpdate(u32) {
    CalendarScreen* self = this;
#else
s32 UpdateCalendarScreen(void* self) {
#endif
    u32 value;
    u8 value2;

    value2 = 1;
#ifdef AWL_HOST
    value = self->phase;
#else
    value = Field<u32>(self, 0x2EAC);
#endif
    switch (value) {
    case 0:
        StartCalendarFadeIn(self);
        value2 = 0;
        /* fallthrough */
    case 1:
        PollCalendarFadeIn(self);
        break;
    case 2:
#ifdef AWL_HOST
        self->phase = 3;
#else
        BeginCalendarInput(self);
#endif
        /* fallthrough */
    case 3:
        UpdateCalendarInput(self);
        break;
    case 4:
        StartCalendarFadeOut(self);
        /* fallthrough */
    case 5:
        if (PollCalendarFadeOut(self) != 0) {
            value2 = 0;
        }
        break;
    case 6:
    default:
        value2 = 0;
        break;
    }
    if (value2 != 0) {
        QueueCalendarDraw(self);
    }
    return 0;
}
#ifndef AWL_HOST
}
#endif
