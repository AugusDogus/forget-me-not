#include "game/Item.h"
#include "game/PlayerStatus.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

extern "C" {
void GetNextAlarmTime(void*, GameTime*);
extern s32 lbl_80346A60;
extern s32 lbl_80346A64;
extern s32 lbl_80346A68;
extern s32 lbl_80346A6C;
extern s32 lbl_80346A70;
extern s32 lbl_80346A74;
extern s32 lbl_80346A78;
extern s32 lbl_80346A7C;
extern s32 lbl_80346A80;
extern s32 lbl_80346A84;
extern s32 lbl_80346A88;
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif
}

inline void PlayerStatus::ResetTimers() {
    CopyCurrentGameTime(&wakeTime);
    CopyCurrentGameTime(&sleepTime);
    CopyCurrentGameTime(&nextHungerWarning);
    CopyCurrentGameTime(&awakeLimit);
    awakeLimit.AddSeconds(216000);
    CopyCurrentGameTime(&sleepinessTime);
    sleepinessTime.AddSeconds(57600);
}

PlayerStatus::PlayerStatus()
    : stamina(100000, 100000, 1), maxStamina(100000), fullness(1350000, 1350000, 100),
      mood(50000, 99999, 0), hoePoints(0, 50000, 0), sicklePoints(0, 50000, 0),
      wateringCanPoints(0, 50000, 0), cowMilkerPoints(0, 50000, 0), goatMilkerPoints(0, 50000, 0),
      shearingTool0Points(0, 50000, 0), shearingTool1Points(0, 50000, 0), shearingTool2Points(0, 50000, 0),
      cowMilkerUses(0, 9999, 0), goatMilkerUses(0, 9999, 0), brushUses(0, 9999, 0), item(0), carried(0),
      sleepy(0), recoveryRate(100), staminaCostRate(100), staminaWarning20(0), staminaWarning40(0),
      criticalHungerWarning(0), hungerWarning(0), sleepinessWarning(0), skillGroup(0), dreamFrames(0),
      dreamType(1), staminaResting(false), horseStateFlag(1), flag17D(1) {
    for (s32 i = 0; i < 5; ++i) {
        hoeUses[i].Reset(0, 9999, 0);
    }
    for (s32 i = 0; i < 5; ++i) {
        sickleUses[i].Reset(0, 9999, 0);
    }
    for (s32 i = 0; i < 4; ++i) {
        wateringCanUses[i].Reset(0, 9999, 0);
    }
    for (s32 i = 0; i < 3; ++i) {
        shearingToolUses[i].Reset(0, 9999, 0);
    }
    for (s32 i = 0; i < 2; ++i) {
        fishingRodUses[i].Reset(0, 9999, 0);
    }
    // The constructor refreshes all five timers twice.
    ResetTimers();
    ResetTimers();
}

extern "C" {
void ApplyPlayerShortRest(PlayerStatus* self) {
    self->awakeLimit = self->wakeTime;
    self->awakeLimit.AddSeconds(108000);
    self->sleepinessTime = self->wakeTime;
    self->sleepinessTime.AddSeconds(-50400);
    s32 seconds = 10800 * (GetStaminaRecoveryFullnessFactor(self) + GetStaminaRecoveryMoodFactor(self)) / (2 * GetPlayerAwakeStaminaFactor(self));
    seconds = seconds * self->recoveryRate / 100u;
    self->stamina.Add(seconds * 200 / 100u);
    self->fullness.Subtract(lbl_80346A60);
    if (self->mood.value >= lbl_80346A64 && self->mood.value < lbl_80346A68) {
        self->mood.Add(lbl_80346A6C);
        if (self->mood.value > lbl_80346A70) {
            self->mood.Set(lbl_80346A74);
        }
    } else if (self->mood.value > lbl_80346A78 && self->mood.value < lbl_80346A7C) {
        self->mood.Subtract(lbl_80346A80);
        if (self->mood.value < lbl_80346A84) {
            self->mood.Set(lbl_80346A88);
        }
    }
    self->criticalHungerWarning = 0;
    self->sleepy = 0;
}

void UpdatePlayerRestRecovery(PlayerStatus* self) {
    self->stamina.Add(self->recoveryRate * 200 * (GetStaminaRecoveryFullnessFactor(self) + GetStaminaRecoveryMoodFactor(self)) /
                      (20000 * GetPlayerAwakeStaminaFactor(self)));
    s32 amount = 10 * GetFullnessLossStaminaFactor(self);
    self->fullness.Subtract(amount * 20 / 100u / 10u);
}

void ApplyItemMoodEffect(PlayerStatus* self, s32 item) {
    s32 divisor;
    s32 rate;
    s32 amount;
    const ItemInfo& info = itemTable[item];
    s32 effect = info.field10;
    if (effect >= 0) {
        divisor = GetStaminaCostMoodFactor(self) * 2;
        rate = GetStaminaCostFullnessFactor(self);
        amount = 300 * effect;
        amount = rate * amount / divisor;
        self->mood.Add(amount);
    } else {
        amount = 300;
        amount *= effect;
        amount *= 2;
        amount *= GetStaminaCostMoodFactor(self);
        amount /= GetStaminaCostFullnessFactor(self);
        self->mood.Add(amount);
    }
}

void ScheduleTimedPlayerSleep(PlayerStatus* self) {
    GameTime elapsed;
    CopyCurrentGameTime(&self->sleepTime);
#ifdef AWL_HOST
    GetNextAlarmTime(&gSaveGame->calendar, &self->wakeTime);
#else
    GetNextAlarmTime(gSaveGame + 0x27DDC, &self->wakeTime);
#endif
    elapsed = self->wakeTime - self->sleepTime;
    self->dreamFrames = CalculateDreamFrames(self, elapsed.TotalMinutes() * 60);
    self->dreamType = GetPlayerDreamType(self);
}
}
