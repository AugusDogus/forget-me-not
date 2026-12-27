#include "game/Field.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "wlp1/Alarm.h"

extern "C" {
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
}

void AlarmScreen::QueueDraw() {
    TaskManager* tasks = TaskManager::Instance();
    QueueMenuBlending(tasks);
    QueueMenuAgcPass(tasks);
    face.Register(tasks);
    optionA.Register(tasks);
    optionB.Register(tasks);
    (isMorning ? am : pm).Register(tasks);
    hourHand.Register(tasks);
    minuteHand.Register(tasks);
    alarmHand.Register(tasks);
    panel.Register(tasks);
    background.Register(tasks);
}
#else
extern "C" {
void QueueMenuBlending(s32);
void QueueMenuAgcPass(s32);
extern s32 gTasksAlias;

s32 QueueAlarmMenuDraw(u8* self) {
    u32 value;

    value = gTasksAlias;
    QueueMenuBlending(value);
    QueueMenuAgcPass(value);
    reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x1A8)->Invoke(value);
    reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x488)->Invoke(value);
    reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x50C)->Invoke(value);
    if (Field<u8>(self, 0xC3E) != 0) {
        reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x98C)->Invoke(value);
    } else {
        reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0xAE0)->Invoke(value);
    }
    reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x590)->Invoke(value);
    reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x6E4)->Invoke(value);
    reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x838)->Invoke(value);
    reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x2FC)->Invoke(value);
    return reinterpret_cast<Method1<0x4, 0x18, s32, s32>*>(self + 0x54)->Invoke(value);
}
}
#endif
