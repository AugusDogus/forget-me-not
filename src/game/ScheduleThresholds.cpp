#include "game/RoomActors.h"
#include "game/SaveGame.h"
#include "game/ScheduleController.h"

extern const ChildRankThreshold childRankThresholds[6] = {
    {-1, -1, -1, -1}, {-1, -1, -1, -1}, {20, 10, 10, 20},
    {50, 20, 25, 50}, {80, 40, 40, 80}, {80, 40, 40, 80},
};

extern const ScheduleThreshold chapterThresholds[6] = {
    {-1, -1, -1, -1},   {-1, -1, -1, -1},   {100, 70, 30, 200},
    {220, 70, 30, 450}, {300, 70, 30, 600}, {300, 70, 30, 600},
};

extern "C" u32 ResidentProfileValue(ResidentSave*, s32);

static inline s32 SelectChildRange(u32* values, const ChildStatReader* readers, const GameTime& time,
                                   bool interest) {
    const ChildStats* stats = &gSaveGame->childStats;
    s32 best = 0;
    u32 max = 0;
    for (s32 i = 0; i < 6; ++i) {
        values[i] = (stats->*readers[i])();
        if (max < values[i]) {
            max = values[i];
            best = i;
        }
    }
    if (interest) {
        if (values[best] < static_cast<u32>(chapterThresholds[time.Chapter()].interest)) {
            best = ScheduleEvents::NoRange;
        }
        return best;
    }
    u32 threshold = chapterThresholds[time.Chapter()].ability;
    s32 result = best + 14;
    if (values[best] < threshold) {
        result = ScheduleEvents::NoRange;
    }
    return result;
}

s32 ScheduleEvents::SelectChildInterestRange(const GameTime& time) {
    u32 values[6];
    return SelectChildRange(values, childInterestReaders, time, true);
}

s32 ScheduleEvents::SelectWealthOrSkillRange(const GameTime& time) {
    u32 threshold;
    SaveGame* save = gSaveGame;
    threshold = chapterThresholds[time.Chapter()].friendship;
    if (ResidentProfileValue(SavedResident(save, 1), 0) < threshold) {
        return NoRange;
    }
    s32 money = save->money.amount.value;
    if (money >= 1000000) {
        return 9;
    }
    const PlayerStatus* player = &save->player;
    u32 best = 0;
    u32 max = 0;
    for (u32 i = 0; i < 3; ++i) {
        u32 level = (player->*playerSkillReaders[i])()->level;
        if (max < level) {
            max = level;
            best = i;
        }
    }
    return best + 6;
}

s32 ScheduleEvents::SelectChildAbilityRange(const GameTime& time) {
    u32 values[6];
    return SelectChildRange(values, childAbilityReaders, time, false);
}
