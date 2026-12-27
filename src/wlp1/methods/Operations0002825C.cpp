#include "game/Field.h"

extern "C" {
s32 StartSeedShelfFadeIn(void*);
s32 PollSeedShelfFadeIn(void*);
s32 BeginSeedShelfInput(void*);
s32 UpdateSeedShelfInput(void*);
s32 StartSeedShelfFadeOut(void*);
u8 FinishSeedShelfExit(void*);
void UpdateSeedShelfLabelAnimation(void*);
void RegisterSeedShelfWidgets(void*);
s32 StartToolShelfFadeIn(void*);
s32 PollToolShelfFadeIn(void*);
s32 BeginToolShelfInput(void*);
s32 UpdateToolShelfInput(void*);
s32 StartToolShelfFadeOut(void*);
u8 PollToolShelfFadeOut(void*);
void UpdateToolShelfArrows(void*);
void DrawToolShelfWidgets(void*);
s32 StartStallMenuFadeIn(void*);
s32 PollStallMenuFadeIn(void*);
s32 BeginStallMenuInput(void*);
s32 UpdateStallMenuInput(void*);
s32 StartStallMenuFadeOut(void*);
u8 PollStallMenuFadeOut(void*);
void UpdateStallMenuCursor(void*);
void QueueStallMenuDraw(void*);
void QueueAlarmMenuDraw(void*);
s32 StartAlarmMenuFadeIn(void*);
s32 PollAlarmMenuFadeIn(void*);
s32 BeginAlarmMenuInput(void*);
s32 HandleAlarmMenuInput(void*);
s32 StartAlarmMenuFadeOut(void*);
u8 PollAlarmMenuFadeOut(void*);
s32 StartCalendarFadeIn(void*);
s32 PollCalendarFadeIn(void*);
s32 BeginCalendarInput(void*);
s32 UpdateCalendarInput(void*);
s32 StartCalendarFadeOut(void*);
u8 PollCalendarFadeOut(void*);
void QueueCalendarDraw(void*);

s32 UpdateSeedShelf(void* self) {
    u32 value;
    u8 value2;

    value2 = 1;
    UpdateSeedShelfLabelAnimation(self);
    value = Field<u32>(self, 0x21E0);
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
    value = Field<u32>(self, 0x190C);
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

s32 UpdateStallMenu(void* self) {
    u32 value;
    u8 value2;

    value2 = 1;
    UpdateStallMenuCursor(self);
    value = Field<u32>(self, 0x1B80);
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

s32 UpdateCalendarScreen(void* self) {
    u32 value;
    u8 value2;

    value2 = 1;
    value = Field<u32>(self, 0x2EAC);
    switch (value) {
    case 0:
        StartCalendarFadeIn(self);
        value2 = 0;
        /* fallthrough */
    case 1:
        PollCalendarFadeIn(self);
        break;
    case 2:
        BeginCalendarInput(self);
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
}
