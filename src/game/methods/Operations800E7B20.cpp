#include "game/OrderSlots.h"

struct ClockLabel : VirtualPrefix<4> {
    virtual void SetPosition(const IconOrigin&);
    IconLabel periodLabel, hourLabel, minuteLabel;
};

extern "C" {
void SetClockPeriodPosition(ClockLabel* clock, const IconOrigin& position) {
    clock->periodLabel.SetPosition(position);
}

void SetClockHourPosition(ClockLabel* clock, const IconOrigin& position) {
    clock->hourLabel.SetPosition(position);
}

void SetClockMinutePosition(ClockLabel* clock, const IconOrigin& position) {
    clock->minuteLabel.SetPosition(position);
}
}
