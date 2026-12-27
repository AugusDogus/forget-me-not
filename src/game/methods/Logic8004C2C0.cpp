#include "game/CropItem.h"
#include "game/FrameEvents.h"
#include "game/PlayerStatus.h"
#include "game/RoomActors.h"

extern "C" {
f64 sin(f64);
extern s32 lbl_80346A90;
extern s32 lbl_80346A94;
extern s32 lbl_80346A98;
extern s32 lbl_80346A9C;
extern s32 lbl_80346AA0;
extern s32 lbl_80346AA4;
extern s32 lbl_80346AA8;
extern s32 lbl_80346AAC;
extern s32 lbl_80346AB0;
extern s32 lbl_80346AB4;
extern s32 lbl_80346B08;
extern s32 lbl_80346B0C;
extern s32 lbl_80346B18;
extern s32 lbl_80346B1C;
extern s32 lbl_80346B44;
extern s32 lbl_80346B48;
extern s32 lbl_80346B4C;
}

static inline u32 DaySeconds(const GameTime& time) {
    return time.Second() + (time.Minute() + time.Hour() * 60) * 60;
}

extern "C" {
void ApplyTimedPlayerSleep(PlayerStatus* self) {
    GameTime elapsed;
    elapsed = self->wakeTime - self->sleepTime;
    u32 seconds = DaySeconds(elapsed);
    u32 recovery = self->recoveryRate * seconds / 100;
    self->stamina.Add(recovery * 200 * (GetStaminaRecoveryFullnessFactor(self) + GetStaminaRecoveryMoodFactor(self)) /
                      (200 * GetPlayerAwakeStaminaFactor(self)));

    if (self->mood.value >= lbl_80346A90 && self->mood.value < lbl_80346A94) {
        self->mood.Add(lbl_80346A98);
        if (self->mood.value > lbl_80346A9C) {
            self->mood.Set(lbl_80346AA0);
        }
    } else if (self->mood.value > lbl_80346AA4 && self->mood.value < lbl_80346AA8) {
        self->mood.Subtract(lbl_80346AAC);
        if (self->mood.value < lbl_80346AB0) {
            self->mood.Set(lbl_80346AB4);
        }
    }
    self->fullness.Subtract(seconds * 100 / 100);

    s32 adjustment;
    if (CalculatePlayerSleepSeconds(self) > seconds) {
        elapsed = self->awakeLimit - self->sleepTime;
        s32 remaining = DaySeconds(elapsed);
        if (remaining < 0) {
            remaining = 0;
        }
        adjustment = remaining * 30 / 100;
    } else {
        adjustment = 0;
    }

    self->awakeLimit = self->wakeTime;
    self->awakeLimit.AddSeconds(216000 - adjustment);
    self->sleepinessTime = self->wakeTime;
    self->sleepinessTime.AddSeconds(57600 - adjustment);
}

void DrainPlayerFullness(PlayerStatus* self) {
    s32 amount = 10 * GetFullnessLossStaminaFactor(self);
    self->fullness.Subtract(amount * 20 / 100u / 10u);
}
}

static inline u32 AwakeSeconds(PlayerStatus* self) {
    GameTime remaining;
    remaining = self->awakeLimit - *gClock;
    u32 seconds = remaining.Second() + remaining.TotalMinutes() * 60;
    return seconds < 216000 ? 216000 - seconds : 0;
}

extern "C" s32 GetPlayerAwakeStaminaFactor(PlayerStatus* self) {
    u32 seconds = AwakeSeconds(self);
    if (seconds < 57600) {
        return 100;
    }
    f32 angle = (180.0f * (seconds - 57600) / 21600.0f - 90.0f) * 0.017453292f;
    f32 wave = sin(angle);
    f32 amount = 50.0f * wave;
    f32 scale = 0.5f;
    return 125.0f + amount * scale;
}

static inline s32 FullnessFactor(const PlayerStatus* self) {
    s32 value = self->fullness.value;
    if (value * lbl_80346B18 <= 13500000) {
        return (value * lbl_80346B1C + 10125000) / 135000;
    }
    return 100;
}

static inline s32 MoodFactor(const PlayerStatus* self) {
    s32 value = self->mood.value;
    if (value * lbl_80346B44 <= 6299937) {
        return 100;
    }
    if (value * lbl_80346B48 <= 7499925) {
        return (-value * 2500 + 277497225) / 1199988;
    }
    return value * lbl_80346B4C * 25 / 2499975;
}

static inline s32 StaminaFactor(const PlayerStatus* self) {
    s32 value = self->stamina.value;
    if (value * lbl_80346B08 <= 4000000) {
        return (-value * 50 + 6000000) / 40000;
    }
    if (value <= lbl_80346B0C) {
        return (-value * 25 + 7000000) / 60000;
    }
    return 75;
}

static inline s32 AwakeFactor(PlayerStatus* self) {
    u32 seconds = AwakeSeconds(self);
    if (seconds <= 57600) {
        return seconds * 25 / 57600 + 75;
    }
    return seconds * 100 / 158400 + 64;
}

extern "C" u32 CalculatePlayerSleepSeconds(PlayerStatus* self) {
    s32 fullnessFactor = FullnessFactor(self);
    s32 moodFactor = MoodFactor(self);
    s32 staminaFactor = StaminaFactor(self);
    s32 awakeFactor = AwakeFactor(self);
    u32 duration =
        (fullnessFactor + moodFactor) * (staminaFactor * (awakeFactor * 10800 / 100) / 100) / 200 + 10800;
    if (duration < 21600) {
        duration = 21600;
    }
    return duration;
}

extern "C" bool HasPlayerBeenAwakeFor16Hours(PlayerStatus* self) {
    s32 seconds = AwakeSeconds(self);
    return seconds >= 57600;
}

extern "C" {
extern s32 lbl_80346B50;
extern s32 lbl_80346B54;
extern s32 lbl_80346B58;
extern s32 lbl_80346B5C;
extern s32 lbl_80346B60;
extern s32 lbl_80346B64;
extern s32 lbl_80346B68;
extern s32 lbl_80346B6C;
extern s32 lbl_80346B70;
extern s32 lbl_80346B74;
extern s32 lbl_80346B78;
extern s32 lbl_80346B7C;
extern s32 lbl_80346B80;
extern s32 lbl_80346B84;
extern s32 lbl_80346B88;
extern s32 lbl_80346B8C;
extern s32 lbl_80346B90;
extern s32 lbl_80346B94;
extern s32 lbl_80346B98;
extern s32 lbl_80346B9C;
extern f32 lbl_80346BA0;
extern f32 lbl_80346BA4;
extern const s32 lbl_8034A398;
}

static inline s32 ItemMoodFactor(const PlayerStatus* self) {
    s32 value = self->mood.value;
    if (value * lbl_80346B54 < 2499975) {
        return -value * 5000 / 2499975 + 100;
    }
    if (value * lbl_80346B58 < 7499925) {
        return value * lbl_80346B5C * 100 / 4999950;
    }
    return (-value * 5000 + 749992500) / 2499975;
}

static inline s32 ItemFullnessFactor(const PlayerStatus* self) {
    s32 value = self->fullness.value;
    if (value <= lbl_80346B50) {
        return -value * 150 / 1350000 + 200;
    }
    return 100;
}

extern "C" s32 GetPlayerConsumeReaction(PlayerStatus* self, s32 item) {
    const ItemInfo& info = itemTable[item];
    u8 base = info.field18[0];
    s32 amount = base;
    s32 moodFactor = ItemMoodFactor(self);
    s32 fullnessFactor = ItemFullnessFactor(self);
    u32 value = moodFactor * (amount * fullnessFactor) / 10000;
    if (value < 15) {
        return 1;
    }
    s32 result = 0;
    if (value < 70) {
        result = 2;
    }
    return result;
}

template <class T> static inline void AdjustGauge(Gauge<s32>& gauge, T amount) {
    if (amount < 0) {
        if (gauge.minimum - amount <= gauge.value) {
            gauge.value += amount;
        } else {
            gauge.value = gauge.minimum;
        }
    } else if (amount <= gauge.maximum - gauge.value) {
        gauge.value += amount;
    } else {
        gauge.value = gauge.maximum;
    }
}

static inline void Increment(Gauge<s16>& gauge) {
    if (gauge.value < gauge.maximum) {
        ++gauge.value;
    }
}

extern "C" {
void AwardToolGroupPoints(PlayerStatus* self, s32 item) {
    switch (item) {
    case 0x4DE:
    case 0x4DF:
    case 0x4E0:
    case 0x4E1:
    case 0x4E2:
    case 0x4E3:
    case 0x4E4:
        AdjustGauge(self->hoePoints, lbl_80346B60);
        break;
    case 0x4E5:
    case 0x4E6:
    case 0x4E7:
    case 0x4E8:
    case 0x4E9:
    case 0x4EA:
    case 0x4EB:
        AdjustGauge(self->sicklePoints, lbl_80346B64);
        break;
    case 0x4EC:
    case 0x4ED:
    case 0x4EE:
    case 0x4EF:
    case 0x4F0:
    case 0x4F1:
        AdjustGauge(self->wateringCanPoints, lbl_80346B68);
        break;
    case 0x4F6:
    case 0x4F7:
        AdjustGauge(self->cowMilkerPoints, lbl_80346B6C);
        break;
    case 0x4F8:
    case 0x4F9:
        AdjustGauge(self->goatMilkerPoints, lbl_80346B70);
        break;
    case 0x4FA:
        AdjustGauge(self->shearingTool0Points, lbl_80346B74);
        break;
    case 0x4FB:
        AdjustGauge(self->shearingTool1Points, lbl_80346B78);
        break;
    case 0x4FC:
    case 0x4FD:
        AdjustGauge(self->shearingTool2Points, lbl_80346B7C);
        break;
    }
}

void IncrementToolUseCount(PlayerStatus* self, s32 item) {
    switch (item) {
    case 0x4DE:
    case 0x4DF:
    case 0x4E0:
    case 0x4E1:
    case 0x4E2:
        Increment(self->hoeUses[item - 0x4DE]);
        break;
    case 0x4E3:
        Increment(self->hoeUses[1]);
        break;
    case 0x4E4:
        Increment(self->hoeUses[2]);
        break;
    case 0x4E5:
    case 0x4E6:
    case 0x4E7:
    case 0x4E8:
    case 0x4E9:
        Increment(self->sickleUses[item - 0x4E5]);
        break;
    case 0x4EA:
        Increment(self->sickleUses[1]);
        break;
    case 0x4EB:
        Increment(self->sickleUses[2]);
        break;
    case 0x4EC:
    case 0x4ED:
    case 0x4EE:
    case 0x4EF:
        Increment(self->wateringCanUses[item - 0x4EC]);
        break;
    case 0x4F0:
        Increment(self->wateringCanUses[1]);
        break;
    case 0x4F1:
        Increment(self->wateringCanUses[2]);
        break;
    case 0x4F2:
    case 0x4F3:
        Increment(self->fishingRodUses[item - 0x4F2]);
        break;
    case 0x4F6:
    case 0x4F7:
        Increment(self->cowMilkerUses);
        break;
    case 0x4F8:
    case 0x4F9:
        Increment(self->goatMilkerUses);
        break;
    case 0x4FA:
    case 0x4FB:
    case 0x4FC:
        Increment(self->shearingToolUses[item - 0x4FA]);
        break;
    case 0x4FD:
        Increment(self->shearingToolUses[2]);
        break;
    case 0x4FE:
        Increment(self->brushUses);
        break;
    }
}

s16 GetToolUseCount(PlayerStatus* self, s32 item) {
    switch (item) {
    case 0x4DE:
    case 0x4DF:
    case 0x4E0:
    case 0x4E1:
    case 0x4E2:
        return self->hoeUses[item - 0x4DE].value;
    case 0x4E3:
        return self->hoeUses[1].value;
    case 0x4E4:
        return self->hoeUses[2].value;
    case 0x4E5:
    case 0x4E6:
    case 0x4E7:
    case 0x4E8:
    case 0x4E9:
        return self->sickleUses[item - 0x4E5].value;
    case 0x4EA:
        return self->sickleUses[1].value;
    case 0x4EB:
        return self->sickleUses[2].value;
    case 0x4EC:
    case 0x4ED:
    case 0x4EE:
    case 0x4EF:
        return self->wateringCanUses[item - 0x4EC].value;
    case 0x4F0:
        return self->wateringCanUses[1].value;
    case 0x4F1:
        return self->wateringCanUses[2].value;
    case 0x4F2:
    case 0x4F3:
        return self->fishingRodUses[item - 0x4F2].value;
    case 0x4F6:
    case 0x4F7:
        return self->cowMilkerUses.value;
    case 0x4F8:
    case 0x4F9:
        return self->goatMilkerUses.value;
    case 0x4FA:
    case 0x4FB:
    case 0x4FC:
        return self->shearingToolUses[item - 0x4FA].value;
    case 0x4FD:
        return self->shearingToolUses[2].value;
    case 0x4FE:
        return self->brushUses.value;
    default:
        return 0;
    }
}
}

static inline s32 GroupPoints(PlayerStatus* self, s32 item) {
    switch (item) {
    case 0x4DE:
    case 0x4DF:
    case 0x4E0:
    case 0x4E1:
    case 0x4E2:
    case 0x4E3:
    case 0x4E4:
        return self->hoePoints.value;
    case 0x4E5:
    case 0x4E6:
    case 0x4E7:
    case 0x4E8:
    case 0x4E9:
    case 0x4EA:
    case 0x4EB:
        return self->sicklePoints.value;
    case 0x4EC:
    case 0x4ED:
    case 0x4EE:
    case 0x4EF:
    case 0x4F0:
    case 0x4F1:
        return self->wateringCanPoints.value;
    case 0x4F6:
    case 0x4F7:
        return self->cowMilkerPoints.value;
    case 0x4F8:
    case 0x4F9:
        return self->goatMilkerPoints.value;
    case 0x4FA:
        return self->shearingTool0Points.value;
    case 0x4FB:
        return self->shearingTool1Points.value;
    case 0x4FC:
    case 0x4FD:
        return self->shearingTool2Points.value;
    default:
        return -1;
    }
}

static inline void RestoreStamina(PlayerStatus* self, f32 fraction) {
    if (self->stamina.Get() < self->maxStamina - fraction * self->maxStamina) {
        AdjustGauge(self->stamina, fraction * self->maxStamina);
    } else {
        self->stamina.Set(self->maxStamina);
    }
}

extern "C" {
void ApplyPlayerMedicineEffects(PlayerStatus* self, s32 item) {
    switch (item) {
    case 0x520:
        if (self->mood.Get() < lbl_80346B80) {
            AdjustGauge(self->mood, lbl_80346B84);
        } else {
            self->mood.Set(lbl_8034A398);
        }
        break;
    case 0x521:
        RestoreStamina(self, 0.3f);
        break;
    case 0x522:
        RestoreStamina(self, 0.6f);
        break;
    }
}

void ApplyPurchasedItemMoodGain(PlayerStatus* self, s32 item) {
    switch (item) {
    case 0x527:
        AdjustGauge(self->mood, lbl_80346B88);
        break;
    case 0x528:
        AdjustGauge(self->mood, lbl_80346B8C);
        break;
    case 0x529:
        AdjustGauge(self->mood, lbl_80346B90);
        break;
    case 0x52A:
        AdjustGauge(self->mood, lbl_80346B94);
        break;
    case 0x52B:
        AdjustGauge(self->mood, lbl_80346B98);
        break;
    case 0x52C:
        AdjustGauge(self->mood, lbl_80346B9C);
        break;
    }
}

s32 GetPlayerExpression(PlayerStatus* self) {
    if (self->sleepy) {
        return 0x24;
    }
    if (self->mood.value >= lbl_80346BA0) {
        return 1;
    }
    if (self->mood.value >= lbl_80346BA4) {
        return 0;
    }
    return 7;
}

s32 GetToolSkillGainPercent(s32 item);
void MarkAllResidentStatTopics(RoomActors*);
static const s16 skillRates[] = {
    120, 120, 300, 150, 200, 100, 250, 125, 200, 100, 230, 115, 220, 110, 200, 100,
    120, 250, 50,  200, 50,  25,  200, 100, 50,  25,  200, 120, 120, 120, 120, 230,
};
}

static inline u32 SkillFactor(PlayerStatus* self, s32 action, s32 item, s32 kind) {
    s32 skill;
    u32 level;
    ClassifyPlayerActionSkill(self, &skill, 0, 0, action, item, kind, 1);
    switch (skill) {
    case 0:
        return 5;
    case 1:
        level = self->ranchingSkill.level;
        break;
    case 2:
        level = self->farmingSkill.level;
        break;
    case 3:
        level = self->cookingSkill.level;
        break;
    }
    return (-level * 95 + 495) / 4;
}

static inline s32 GroupFactor(PlayerStatus* self, s32 item) {
    if (item == 0) {
        return 100;
    }
    s32 points = GroupPoints(self, item);
    if (points < 0) {
        return 100;
    }
    if (points < 22500) {
        return -points * 15 / 22500 + 150;
    }
    if (points < 37500) {
        return (-points * 30 + 2700000) / 15000;
    }
    return (-points * 5 + 1500000) / 12500;
}

extern "C" {
void AwardPlayerActionSkillPoints(PlayerStatus* self, s32 action, s32 item, s32 kind, u8 success) {
    s32 skill;
    s32 rate;
    u32 base;
    StatusLevel* target;
    // The action classifier only returns 0, 1 or 2.
    ClassifyPlayerActionSkill(self, &skill, &rate, 0, action, item, kind, success);
    switch (skill) {
    case 0:
        return;
    case 1:
        target = &self->ranchingSkill;
        base = 3;
        break;
    case 2:
        base = 3;
        target = &self->farmingSkill;
        break;
    }
    u32 skillFactor = SkillFactor(self, action, item, kind);
    u32 groupFactor = GroupFactor(self, item);
    u32 amount = base * rate * GetToolSkillGainPercent(item);
    amount = amount * (skillFactor + groupFactor) / 2 / 1000000;
    u8 oldLevel = target->level;
    target->points += u16(amount);
    target->level = target->points / 1000 + 1;
    if (target->level > 5) {
        target->level = 5;
    }
    if (oldLevel < target->level) {
        MarkAllResidentStatTopics(roomActors);
    }
}

f32 GetPlayerActionSpeedScale(PlayerStatus* self, s32 action, s32 item) {
    s32 skill;
    f32 scale;
    StatusLevel* target;
    ClassifyPlayerActionSkill(self, &skill, 0, &scale, action, item, 0x35, 1);
    switch (skill) {
    case 1:
        target = &self->ranchingSkill;
        break;
    case 2:
        target = &self->farmingSkill;
        break;
    default:
        return 1.0f;
    }
    f32 adjustment = (scale - 1.0f) * (target->level - 1u);
    f32 step = 0.25f;
    return 1.0f + adjustment * step;
}

void ClassifyPlayerActionSkill(PlayerStatus*, s32* skill, s32* rate, f32* scale, s32 action, s32 item, s32 kind,
                 u8 success) {
    s32 category = itemTable[item].category;
    s32 failed = success ? 0 : 1;
    s32 index = 33;
    f32 multiplier = 1.0f;
    switch (action) {
    case 15:
        if (category == Seed) {
            index = 27;
            multiplier = 2.0f;
            break;
        }
        switch (item) {
        case 0x4F6:
        case 0x4F7:
            index = 4 + failed;
            multiplier = 2.0f;
            break;
        case 0x4F8:
        case 0x4F9:
            index = 8 + failed;
            multiplier = 2.0f;
            break;
        case 0x4FA:
            index = 10 + failed;
            multiplier = 2.0f;
            break;
        case 0x4FB:
            index = 12 + failed;
            multiplier = 2.0f;
            break;
        case 0x4FC:
        case 0x4FD:
            index = 14 + failed;
            multiplier = 2.0f;
            break;
        case 0x4DE:
        case 0x4DF:
        case 0x4E0:
        case 0x4E3:
        case 0x4E4:
            index = 18;
            multiplier = 2.0f;
            break;
        case 0x4E1:
        case 0x4E2:
            index = 19;
            multiplier = 2.0f;
            break;
        case 0x4E5:
        case 0x4E6:
        case 0x4E7:
        case 0x4EA:
        case 0x4EB:
            index = 20 + failed;
            multiplier = 2.45f;
            break;
        case 0x4E8:
        case 0x4E9:
            index = 22 + failed;
            multiplier = 2.45f;
            break;
        case 0x4EC:
        case 0x4ED:
        case 0x4EE:
        case 0x4EF:
        case 0x4F0:
        case 0x4F1:
            index = 24 + failed;
            multiplier = 2.0f;
            break;
        case 1:
            index = 28;
            multiplier = 2.0f;
            break;
        }
        break;
    case 38:
        index = 26;
        multiplier = 2.0f;
        break;
    case 19:
        switch (kind) {
        case 2:
            index = 2 + failed;
            break;
        case 8:
            index = 6 + failed;
            break;
        }
        multiplier = 2.0f;
        break;
    case 25:
        switch (kind) {
        case 1:
        case 2:
        case 3:
            index = 17;
            break;
        }
        multiplier = 2.0f;
        break;
    case 26:
        index = 31;
        multiplier = 2.0f;
        break;
    case 35:
        if (category == 18) {
            switch (kind) {
            case 41:
                index = 0;
                break;
            case 48:
                index = 1;
                break;
            }
            multiplier = 2.0f;
        }
        break;
    case 27:
        if (item == 0x503) {
            index = 16;
            multiplier = 2.0f;
        }
        break;
    case 28:
        if (category == Produce) {
            switch (CropItem(item).Kind()) {
            case 0:
                index = 29;
                multiplier = 2.0f;
                break;
            case 1:
                index = 30;
                multiplier = 2.0f;
                break;
            }
        }
        break;
    }
    s32 group;
    switch (index) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
        group = 1;
        break;
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
    case 26:
    case 27:
    case 28:
    case 29:
    case 30:
    case 31:
        group = 2;
        break;
    default:
        group = 0;
        break;
    }
    if (skill) {
        *skill = group;
    }
    if (rate) {
        // Retail also reads the fallback index 33. Its caller discards the rate for group 0.
#ifdef AWL_HOST
        *rate = group ? skillRates[index] : 0;
#else
        *rate = skillRates[index];
#endif
    }
    if (scale) {
        *scale = multiplier;
    }
}
}
