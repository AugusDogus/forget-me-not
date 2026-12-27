#include "game/ConsoleElement.h"
#include "game/GameTime.h"
#include "game/MenuRenderer.h"

#ifdef AWL_HOST
#include "game/ClockLabel.h"
#else
struct ClockLabel : ConsoleElement {
    ClockLabel(s32, s32);
    virtual ~ClockLabel();
    virtual void SetPosition(const Point*);
    virtual void GetPosition(Point*);
    virtual void SetDepth(f32);

    MenuTextLabel periodLabel, hourLabel, minuteLabel;
    Point position;
    f32 depth;
    bool morning;
    u32 hour, minute;
    MenuDrawTask<ClockLabel> task;
    const u8 *am, *pm, *digits;
};
#endif

extern "C" void SetClockLabelTime(ClockLabel* self, const GameTime* time) {
    self->hour = time->Hour();
    self->minute = time->Minute();
    if (self->hour < 12) {
        self->morning = true;
    } else {
        self->morning = false;
        self->hour -= 12;
    }

    u32 tens, units;
    MenuFormatter formatter;
    TemporaryMenuText format, text;
    if (self->morning) {
        self->periodLabel.SetText(self->am);
    } else {
        self->periodLabel.SetText(self->pm);
    }
    AssignTemporaryTextMessage(&format, self->digits);

    tens = self->hour / 10;
    units = self->hour % 10;
    formatter.numbers[0] = tens;
    formatter.numbers[1] = units;
    self->hourLabel.SetText(formatter.Format(text, format));

    tens = self->minute / 10;
    units = self->minute % 10;
    formatter.numbers[0] = tens;
    formatter.numbers[1] = units;
    self->minuteLabel.SetText(formatter.Format(text, format));
}
