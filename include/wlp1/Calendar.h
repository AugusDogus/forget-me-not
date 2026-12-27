#ifndef WLP1_CALENDAR_H
#define WLP1_CALENDAR_H

#include "game/ConsoleMenu.h"
#include "game/MenuAnchor.h"
#include "game/MenuRenderer.h"

struct CalendarDay {
    CalendarDay() : marker(NULL), holiday(NULL), market(NULL), flags(0) {}

    TemporaryMenuText text;
    ConsoleItem marker, holiday, market;
    u32 flags;
};

struct CalendarResult {
    s32 current, next, status;
    s32 arguments[3];
};

struct CalendarScreen : Task, virtual MenuDialog {
    CalendarScreen();
    virtual ~CalendarScreen();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32) { return 0; }
    virtual void OnStart(const MenuRequest&);
    virtual void OnFinish(const s32&) {}
    Point Position(u32 dayIndex, u32 offsetKey) const;
    void PlaceEvent(ConsoleItem& icon, u32 key, u32 dayIndex, u32 ordinal);

    void WrapDay() {
        if (day < 0) day = 9;
        if (day >= 10) day = 0;
    }

    void CloseCalendar() {
        result.next = 32;
        result.arguments[0] = day;
        phase = 4;
    }

    ConsoleItem background;
    ClippedLabel cursor;
    MenuAnchor anchors[10];
    ConsoleItem today;
    CalendarDay days[10];
    s32 phase, day;
    bool closed;
    CalendarResult result;
};

extern "C" {
void LoadCalendarGraphics(u32 season);
void ReleaseCalendarGraphics();
void InitializeCalendarLayout(CalendarScreen*);
void PopulateCalendarEvents(CalendarScreen*, u32 chapter, u32 year, u32 season);
bool BuildCalendarDayEvents(CalendarScreen*, CalendarDay*, u32 chapter, u32 year, u32 season, u32 day);
void PositionCalendarCursor(CalendarScreen*);
u8 GetCalendarResult(CalendarScreen*, CalendarResult*);
}

#endif
