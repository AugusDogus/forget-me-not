#include "game/FrameEvents.h"
#include "game/Field.h"
#include "game/Virtual.h"
#include "dolphin/mtx.h"

struct ClockPrompt : VirtualSlots<0, 0x14> {
    virtual void Update() = 0;
    virtual bool HandleInput(u32 repeat, u32 pressed) = 0;
};

extern "C" {
extern u32 padCopyStatus[];
extern u8* gSoundManager;
s32 PlaySoundEffect(u8*, s32, s32);
void SetConsoleItemRotation(void*, const Vec*);
void SetAlarmTime(void*, u8, u8);
void SetAlarmEnabled(void*, bool);

void UpdateAlarmClockHands(u8* self) {
    GameClock* clock = GameClock::Instance();
    u32 hour = clock->Hour();
    u32 minute = clock->Minute();
    if (hour >= 12) {
        Field<u8>(self, 0xC3E) = 0;
        hour -= 12;
    } else {
        Field<u8>(self, 0xC3E) = 1;
    }

    Vec hours = {0, 0, 0};
    hours.z = 0.017453292f * (5.0f * (minute / 10) + 30.0f * hour);
    SetConsoleItemRotation(self + 0x590, &hours);
    Vec minutes = {0, 0, 0};
    minutes.z = 0.017453292f * (6.0f * minute);
    SetConsoleItemRotation(self + 0x6E4, &minutes);
    Vec alarm = {0, 0, 0};
    alarm.z = 0.017453292f * (6.0f * Field<s32>(self, 0xC38));
    SetConsoleItemRotation(self + 0x838, &alarm);
}

s32 HandleAlarmMenuInput(u8* self) {
    u32 repeat = padCopyStatus[3];
    u32 pressed = padCopyStatus[2];
    Field<ClockPrompt*>(self, 0x4C)->Update();
    if (!Field<ClockPrompt*>(self, 0x4C)->HandleInput(repeat, pressed)) {
        u8 right = Field<u8>(padCopyStatus, 0x1D);
        if ((pressed & 0x100) || (repeat & 0x100)) {
            --Field<s32>(self, 0xC38);
            if (Field<s32>(self, 0xC38) < 0) {
                Field<s32>(self, 0xC38) = 59;
            }
            UpdateAlarmClockHands(self);
            PlaySoundEffect(gSoundManager, 1, 0);
        } else if ((pressed & 0x1000) || (pressed & 0x200)) {
            s32 value = Field<s32>(self, 0xC38);
            SetAlarmTime(Field<void*>(self, 0x50), value / 5, (value % 5) * 12);
            SetAlarmEnabled(Field<void*>(self, 0x50), Field<bool>(self, 0xC3C));
            Field<s32>(self, 0xC34) = 4;
            PlaySoundEffect(gSoundManager, 3, 0);
        } else if ((pressed & 0x2000000) || ((repeat & 0x2000000) && right >= 0x91)) {
            Field<bool>(self, 0xC3C) = !Field<bool>(self, 0xC3C);
            if (Field<bool>(self, 0xC3C)) {
                Field<u8>(self, 0x360) = 1;
                Field<u8>(self, 0x4EC) = 1;
                Field<u8>(self, 0x570) = 0;
            } else {
                Field<u8>(self, 0x360) = 0;
                Field<u8>(self, 0x4EC) = 0;
                Field<u8>(self, 0x570) = 1;
            }
            PlaySoundEffect(gSoundManager, 5, 0);
        }
    }
    return 0;
}
}
