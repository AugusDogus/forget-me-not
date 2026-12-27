#ifndef WLP1_ALARM_H
#define WLP1_ALARM_H

#include "game/ConsoleItem.h"
#include "game/ConsoleMenu.h"
#include "game/MenuTab.h"
#include "game/RucksackScene.h"

struct CalendarState;

struct AlarmScreen : Task, virtual MenuDialog {
    AlarmScreen();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32) { return 0; }
    virtual void OnStart(const MenuRequest& request) { Open(request.type, 0, 0, 0x70); }
    virtual void OnFinish(const s32&) {}

    void SetEnabled(bool value);
    void UpdateHands();
    void HandleControls();
    void QueueDraw();
    void Finish();

    CalendarState* alarm;
    ConsoleItem background, face;
    MenuTab panel, first, second, optionA, optionB;
    ConsoleItem hourHand, minuteHand, alarmHand, am, pm;
    MenuPhase phase;
    s32 setting;
    bool enabled, isMorning;
    MenuTransition transition;
};

#endif
