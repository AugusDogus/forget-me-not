#include "game/Task.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/SoundPlayback.h"
#include "wlp1/Calendar.h"
typedef CalendarScreen CalendarMenu;
#else
struct CalendarPrompt : VirtualSlots<0, 0xC> {
    virtual void Show(s32 id, s32 value, s32 flags) = 0;
    virtual void Reset() = 0;
    virtual void Update() = 0;
    virtual bool HandleInput(u32 repeat, u32 pressed) = 0;
};

struct CalendarWidget : VirtualSlots<4, 0x18> {
    virtual void Register(TaskManager*) = 0;
};

struct CalendarDay {
    u8 data[0xC];
    u8 marker[0x154];
    u8 first[0x154];
    u8 second[0x154];
    u32 flags;
};

struct CalendarMenu {
    u8 prefix[0x4C];
    CalendarPrompt* prompt;
    u8 background[0x154];
    u8 cursor[0x274];
    u8 positions[10][0x14];
    u8 heading[0x154];
    CalendarDay days[10];
    s32 mode;
    s32 day;
    u8 closed;
    s32 destination;
    s32 page;
    s32 action;
    s32 arguments[3];

    void WrapDay() {
        if (day < 0) {
            day = 9;
        }
        if (day >= 10u) {
            day = 0;
        }
    }

    void Close() {
        page = 32;
        arguments[0] = day;
        mode = 4;
    }
};
#endif

extern "C" {
extern u32 padCopyStatus[];
#ifndef AWL_HOST
extern u8* gSoundManager;
s32 PlaySoundEffect(u8*, s32, s32);
#endif
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
void HandleCalendarNavigation(CalendarMenu*, u32, u32);
#ifndef AWL_HOST
void PositionCalendarCursor(CalendarMenu*);
void BuildCalendarDayEvents(CalendarMenu*, CalendarDay*, u32, u32, u32, u32);
#endif

s32 UpdateCalendarInput(CalendarMenu* self) {
    u32 repeat = padCopyStatus[3];
    u32 pressed = padCopyStatus[2];
#ifdef AWL_HOST
    self->Dispatch();
    if (!self->HandleInput(repeat, pressed)) {
#else
    self->prompt->Update();
    if (!self->prompt->HandleInput(repeat, pressed)) {
#endif
        HandleCalendarNavigation(self, repeat, pressed);
    }
    return 0;
}

void HandleCalendarNavigation(CalendarMenu* self, u32 repeat, u32 pressed) {
    if ((repeat & 0x40000) || (repeat & 1)) {
        --self->day;
        if (self->day < 0) {
            self->day = 9;
        }
        PlaySoundEffect(gSoundManager, 1, 0);
    } else if ((repeat & 0x80000) || (repeat & 2)) {
        ++self->day;
        if (self->day >= 10u) {
            self->day = 0;
        }
        PlaySoundEffect(gSoundManager, 1, 0);
    }
    if ((repeat & 0x10000) || (repeat & 8)) {
        switch (self->day) {
        case 0:
        case 1:
            self->day += 8;
            break;
        case 2:
        case 3:
            self->day += 4;
            break;
        default:
            self->day -= 4;
            break;
        }
        self->WrapDay();
        PlaySoundEffect(gSoundManager, 1, 0);
    }
    if ((repeat & 0x20000) || (repeat & 4)) {
        switch (self->day) {
        case 6:
        case 7:
            self->day -= 4;
            break;
        case 8:
        case 9:
            self->day -= 8;
            break;
        default:
            self->day += 4;
            break;
        }
        self->WrapDay();
        PlaySoundEffect(gSoundManager, 1, 0);
    }

    if (pressed & 0x100) {
        PlaySoundEffect(gSoundManager, 3, 0);
#ifdef AWL_HOST
        self->Queue(1, self->day, 0);
    } else if (pressed & (0x1000 | 0x200)) {
        PlaySoundEffect(gSoundManager, (pressed & 0x1000) ? 3 : 2, 0);
        self->CloseCalendar();
#else
        self->prompt->Show(1, self->day, 0);
    } else if (pressed & 0x1000) {
        PlaySoundEffect(gSoundManager, 3, 0);
        self->Close();
    } else if (pressed & 0x200) {
        PlaySoundEffect(gSoundManager, 2, 0);
        self->Close();
#endif
    } else {
        PositionCalendarCursor(self);
    }
}

void QueueCalendarDraw(CalendarMenu* self) {
    TaskManager* tasks = TaskManager::Instance();
    QueueMenuBlending(tasks);
    QueueMenuAgcPass(tasks);
#ifdef AWL_HOST
    self->cursor.Register(tasks);
    self->today.Register(tasks);
    for (u32 i = 0; i < 10; ++i) {
        CalendarDay& day = self->days[i];
        if (day.flags & 1) day.marker.Register(tasks);
        if (day.flags & 4) day.market.Register(tasks);
        if (day.flags & 8) day.holiday.Register(tasks);
    }
    self->background.Register(tasks);
#else
    reinterpret_cast<CalendarWidget*>(self->cursor)->Register(tasks);
    reinterpret_cast<CalendarWidget*>(self->heading)->Register(tasks);
    for (u32 i = 0; i < 10; ++i) {
        if (self->days[i].flags & 1) {
            reinterpret_cast<CalendarWidget*>(self->days[i].marker)->Register(tasks);
        }
        if (self->days[i].flags & 4) {
            reinterpret_cast<CalendarWidget*>(self->days[i].second)->Register(tasks);
        }
        if (self->days[i].flags & 8) {
            reinterpret_cast<CalendarWidget*>(self->days[i].first)->Register(tasks);
        }
    }
    reinterpret_cast<CalendarWidget*>(self->background)->Register(tasks);
#endif
}

void PopulateCalendarEvents(CalendarMenu* self, u32 chapter, u32 year, u32 season) {
    for (s32 i = 0; i < 10u; ++i) {
        BuildCalendarDayEvents(self, &self->days[i], chapter, year, season, i);
    }
}
}
