#ifndef GAME_PLAYER_STATUS_H
#define GAME_PLAYER_STATUS_H

#include "dolphin/mtx.h"
#include "game/SaveRecord.h"
#include "game/Timestamp.h"

template <typename T> struct Gauge {
    T value;
    T maximum;
    T minimum;

    Gauge() {}

    Gauge(T initial, T max, T min) {
        Reset(initial, max, min);
    }

    void Reset(T initial, T max, T min) {
        minimum = min;
        maximum = max;
        Set(initial);
    }

    void Set(T amount) {
        value = amount;
        if (value < minimum) {
            value = minimum;
        } else if (maximum < value) {
            value = maximum;
        }
    }

    T Get() const {
        return value;
    }

    void Add(T amount) {
        Set(value + amount);
    }

    void Subtract(T amount) {
        Set(value - amount);
    }
};

struct StatusLevel {
    u16 points;
    u8 level;

    StatusLevel() : points(0), level(1) {}
};

struct PlayerStatus : SaveRecord {
    Gauge<s32> stamina;
    s32 maxStamina;
    Gauge<s32> fullness;
    Gauge<s32> mood;
    StatusLevel ranchingSkill, farmingSkill, cookingSkill;
    Gauge<s32> hoePoints, sicklePoints, wateringCanPoints;
    Gauge<s32> cowMilkerPoints, goatMilkerPoints;
    Gauge<s32> shearingTool0Points, shearingTool1Points, shearingTool2Points;
    Gauge<s16> hoeUses[5], sickleUses[5], wateringCanUses[4];
    Gauge<s16> cowMilkerUses, goatMilkerUses;
    Gauge<s16> shearingToolUses[3];
    Gauge<s16> brushUses;
    Gauge<s16> fishingRodUses[2];
    Timestamp wakeTime, sleepTime, awakeLimit, sleepinessTime, nextHungerWarning;
    s32 item;
    s32 carried;
    u8 sleepy;
    s32 recoveryRate;
    u32 staminaCostRate;
    u8 staminaWarning20, staminaWarning40, criticalHungerWarning, hungerWarning, sleepinessWarning;
    s32 skillGroup, dreamFrames, dreamType;
    bool staminaResting;
    Vec position;
    u8 horseStateFlag;
    u8 flag17D;

    PlayerStatus();
    virtual ~PlayerStatus();
    virtual void Transfer(void*);

    void ResetTimers();
    const StatusLevel* RanchingSkill() const;
    const StatusLevel* FarmingSkill() const;
    const StatusLevel* CookingSkill() const;
};

extern "C" {
GameTime* CopyCurrentGameTime(GameTime*);
s32 GetFullnessLossStaminaFactor(PlayerStatus*);
s32 GetStaminaCostFullnessFactor(PlayerStatus*);
s32 GetStaminaRecoveryFullnessFactor(PlayerStatus*);
s32 GetStaminaCostMoodFactor(PlayerStatus*);
s32 GetStaminaRecoveryMoodFactor(PlayerStatus*);
s32 GetPlayerAwakeStaminaFactor(PlayerStatus*);
s32 GetPlayerExpression(PlayerStatus*);
s32 GetPlayerDreamType(const PlayerStatus*);
u32 CalculateDreamFrames(PlayerStatus*, u32 sleepSeconds);
u32 CalculatePlayerSleepSeconds(PlayerStatus*);
s32 SchedulePlayerShortRest(PlayerStatus*);
s32 ScheduleNormalPlayerSleep(PlayerStatus*);
void ScheduleTimedPlayerSleep(PlayerStatus*);
void ApplyPlayerShortRest(PlayerStatus*);
void ApplyNormalPlayerSleep(PlayerStatus*);
void ApplyTimedPlayerSleep(PlayerStatus*);
void UpdatePlayerRestRecovery(PlayerStatus*);
void ApplyItemMoodEffect(PlayerStatus*, s32 item);
void ApplyPlayerMedicineEffects(PlayerStatus*, s32 item);
void AwardPlayerActionSkillPoints(PlayerStatus*, s32 action, s32 item, s32 kind, u8 success);
void ClassifyPlayerActionSkill(PlayerStatus*, s32* skill, s32* rate, f32* scale, s32 action, s32 item, s32 kind,
                               u8 success);
}

#endif
