#include "game/Random.h"
#include "game/SaveGame.h"
#include "game/ScheduleController.h"

ChildStatReader childAbilityReaders[6] = {
    &ChildStats::AthleticsAbility,
    &ChildStats::MusicAbility,
    &ChildStats::ArtAbility,
    &ChildStats::RanchingAbility,
    &ChildStats::FarmingAbility,
    &ChildStats::ScholarshipAbility,
};

ChildStatReader childInterestReaders[6] = {
    &ChildStats::AthleticsInterest,
    &ChildStats::MusicInterest,
    &ChildStats::ArtInterest,
    &ChildStats::RanchingInterest,
    &ChildStats::FarmingInterest,
    &ChildStats::ScholarshipInterest,
};

PlayerSkillReader playerSkillReaders[3] = {
    &PlayerStatus::RanchingSkill,
    &PlayerStatus::FarmingSkill,
    &PlayerStatus::CookingSkill,
};

struct EventRange {
    s32 first;
    u8 count;
};

struct ScheduleEvent {
    u32 flag;
    s32 id[3];
};

// Ranges contain one group of choices for each of the three stages.
extern const EventRange scheduleRanges[20] = {
    {5, 3}, {14, 3}, {23, 3}, {32, 3}, {41, 3},
    {50, 3}, {59, 3}, {68, 3}, {77, 3}, {86, 3},
    {95, 3}, {104, 3}, {113, 3}, {122, 5}, {137, 3},
    {146, 3}, {155, 3}, {164, 3}, {173, 3}, {182, 3},
};

extern const ScheduleEvent scheduleEvents[3] = {
    {104, {0, 0, 0}},
    {253, {1, 1, 1}},
    {354, {2, 3, 4}},
};

extern const s8 scheduleStages[8] = {0, 0, 0, 1, 2, 2};

static inline s32 RandomRange(s32 first, s32 last) {
    return first + NextRandom() % (last - first + 1);
}

static inline s8 StageForChapter(const GameTime& time) {
    return scheduleStages[time.Chapter()];
}

static inline u32 NextHalfSeason(u32 day) {
    return (day / 5) * 5 + 5;
}

extern "C" void ChooseHalfSeasonEvent(ScheduleEvents* self, const GameTime& time) {
    typedef s32 (ScheduleEvents::*Reader)(const GameTime&);
    Reader readers[] = {
        &ScheduleEvents::SelectChildAbilityRange,
        &ScheduleEvents::SelectChildInterestRange,
        &ScheduleEvents::SelectWealthOrSkillRange,
        &ScheduleEvents::SelectSpouseScheduleRange,
        &ScheduleEvents::GetFallbackScheduleRange,
    };
    s32 result = -1;
    for (u32 i = 0; i < sizeof(readers) / sizeof(readers[0]); ++i) {
        s32 choice = (self->*readers[i])(time);
        if (choice != ScheduleEvents::NoRange) {
            s8 stage = StageForChapter(time);
            s32 offset = RandomRange(0, scheduleRanges[choice].count - 1);
            s32 count = scheduleRanges[choice].count;
            result = offset + (scheduleRanges[choice].first + count * stage);
            break;
        }
    }
    if (result != -1) {
        self->previous = result;
    }
    self->nextHalfSeason.Set(time.Chapter(), time.YearInChapter(), time.Season(),
                             NextHalfSeason(time.Day()), 0, 0, 0);
}

ScheduleController::ScheduleController() {
    for (s32 i = 0; i < 3; ++i) {
        choices[i].skill = -1;
        choices[i].variant = -1;
    }
    UnsetGameTime(&nextSeason);
}

ScheduleController::~ScheduleController() {}

ScheduleEvents::ScheduleEvents() : active(false), previous(-1) {
    UnsetGameTime(&nextHalfSeason);
    UnsetGameTime(&eventEnd);
    seen.Clear();
}

ScheduleEvents::~ScheduleEvents() {}

static inline void MarkEvent(ScheduleEvents* self, u32 index) {
    self->seen[index].Set();
    CopyCurrentGameTime(&self->eventEnd);
    self->eventEnd.AddDays(5);
}

extern "C" s32 ResolveActiveScheduleEvent(ScheduleEvents* self, const GameTime& time) {
    const EventFlags& flags = gSaveGame->eventFlags;
    u32 i;
    s32 result;
    const ScheduleEvent* event = scheduleEvents;
    result = -1;
    for (i = 0; i < 3; ++i, ++event) {
        bool active = flags.completed.Get(event->flag) != 0;
        if (active) {
            if (result == -1) {
                bool unseen = !self->seen[i].value;
                if (unseen) {
                    result = event->id[scheduleStages[time.Chapter()]];
                    MarkEvent(self, i);
                }
            } else {
                MarkEvent(self, i);
            }
        }
    }
    if (result != -1) {
        return result;
    }
    if (time < self->eventEnd) {
        return self->previous;
    }
    return -1;
}

extern "C" {
extern s32 scheduleChoiceMin;
extern s32 scheduleChoiceMax;
extern s32 scheduleShuffleLast;
}

static inline s32 ReadChildStats(u32* values, const ChildStatReader* readers, const ChildStats* stats) {
    s32 best = 0;
    u32 max = 0;
    for (s32 i = 0; i < 6; ++i) {
        values[i] = (stats->*readers[i])();
        if (max < values[i]) {
            max = values[i];
            best = i;
        }
    }
    return best;
}

static inline void Swap(s32& a, s32& b) {
    s32 temp = a;
    a = b;
    b = temp;
}

extern "C" void SelectSeasonalChildChoices(ScheduleController* self, const GameTime& time) {
    self->nextSeason.Set(time.Chapter(), time.YearInChapter(), time.Season() + 1, 0, 0, 0, 0);

    u32 values[6];
    // Every chapter requires a positive score for this slot. Host optimizers
    // cannot see the threshold table in the other translation unit.
    s32 runnerUp;
#ifndef __MWERKS__
    runnerUp = ScheduleChoice::General;
#endif
    u32 second = 0;
    u32 chapter = time.Chapter();

    const ChildStats* interestStats = &gSaveGame->childStats;
    const ChildStatReader* readers = childInterestReaders;
    u32* interests = values;
    s32 best = ReadChildStats(interests, readers, interestStats);

    for (s32 i = 0; i < 6; ++i) {
        if (i != best && second < values[i]) {
            second = values[i];
            runnerUp = i;
        }
    }

    // A threshold of -1 disables the corresponding choice in the early chapters.
    s8 minInterest, minLead, minRunnerUp, minAbility;
    const ChildRankThreshold& threshold = childRankThresholds[chapter];
    minInterest = threshold.interest;
    minLead = threshold.lead;
    minRunnerUp = threshold.runnerUp;
    minAbility = threshold.ability;

    self->choices[0].skill = best;
    self->choices[0].variant = 0;
    if (values[best] / 10 >= static_cast<u32>(minInterest) &&
        (values[best] - second) / 10 >= static_cast<u32>(minLead)) {
        self->choices[1].skill = best;
        self->choices[1].variant = 1;
    } else if (second / 10 >= static_cast<u32>(minRunnerUp)) {
        self->choices[1].skill = runnerUp;
        self->choices[1].variant = 0;
    } else {
        self->choices[1].skill = ScheduleChoice::General;
        s32 min = scheduleChoiceMin;
        self->choices[1].variant = min + NextRandom() % (scheduleChoiceMax - min + 1);
    }

    u32* abilities = values;
    const ChildStats* abilityStats = &gSaveGame->childStats;
    best = ReadChildStats(abilities, childAbilityReaders, abilityStats);
    if (values[best] / 10 >= static_cast<u32>(minAbility)) {
        self->choices[2].skill = best;
        self->choices[2].variant = 2;
    } else {
        s32 order[3];
        for (s32 i = 0; i < 3; ++i) {
            order[i] = i;
        }
        for (s32 i = 0; i < 2; ++i) {
            s32 j = i + NextRandom() % (scheduleShuffleLast - i + 1);
            Swap(order[i], order[j]);
        }
        s32 choice = order[0];
        if (self->choices[1].skill == ScheduleChoice::General && choice == self->choices[1].variant) {
            choice = order[1];
        }
        self->choices[2].skill = ScheduleChoice::General;
        self->choices[2].variant = choice;
    }
}
