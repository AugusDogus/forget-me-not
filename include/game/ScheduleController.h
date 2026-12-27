#ifndef GAME_SCHEDULE_CONTROLLER_H
#define GAME_SCHEDULE_CONTROLLER_H

#include "game/SaveEntry.h"
#include "game/Task.h"
#include "game/Timestamp.h"

struct ScheduleMask : BitMask<2> {
    ScheduleMask() {
        Clear();
    }

    PriorityBit operator[](u32 index);
};

struct ScheduleEvents {
    enum { NoRange = 21 };

    ScheduleEvents();
    ~ScheduleEvents();

    bool active;
    GameTime nextHalfSeason;
    Timestamp eventEnd;
    ScheduleMask seen;
    s32 previous;

    s32 SelectChildAbilityRange(const GameTime&);
    s32 SelectChildInterestRange(const GameTime&);
    s32 SelectWealthOrSkillRange(const GameTime&);
    s32 SelectSpouseScheduleRange(const GameTime&);
    s32 GetFallbackScheduleRange(const GameTime&);
};

struct ScheduleChoice {
    // Each stage has three variants for each of six skills and a general topic.
    enum { General = 6 };

    s32 skill;
    s32 variant;
};

struct ScheduleController : SaveEntry {
    ScheduleController();
    virtual ~ScheduleController();
    virtual void Serialize(void*);

    ScheduleEvents state;
    ScheduleChoice choices[3];
    GameTime nextSeason;
};

// Seasonal choices compare the top two interests and the best ability in tens.
struct ChildRankThreshold {
    s8 interest;
    s8 lead;
    s8 runnerUp;
    s8 ability;
};

struct ScheduleThreshold {
    s16 interest;
    s16 friendship;
    s16 spouseFriendship;
    s16 ability;
};

struct ChildStats;
struct PlayerStatus;
struct StatusLevel;

typedef u32 (ChildStats::*ChildStatReader)() const;
typedef const StatusLevel* (PlayerStatus::*PlayerSkillReader)() const;

extern ChildStatReader childAbilityReaders[6];
extern ChildStatReader childInterestReaders[6];
extern PlayerSkillReader playerSkillReaders[3];
extern const s8 scheduleStages[8];
extern const ChildRankThreshold childRankThresholds[6];
extern const ScheduleThreshold chapterThresholds[6];

struct SaveStream;

extern "C" {
void InitializeChildSchedule(ScheduleController*, const GameTime&);
s32 UpdateChildScheduleIfDue(ScheduleController*, const GameTime&);
void SelectSeasonalChildChoices(ScheduleController*, const GameTime&);
void InitializeScheduleEvents(ScheduleEvents*, const GameTime&);
void UpdateScheduleEvents(ScheduleEvents*, const GameTime&);
void ChooseHalfSeasonEvent(ScheduleEvents*, const GameTime&);
s32 ResolveActiveScheduleEvent(ScheduleEvents*, const GameTime&);
s32 GetScheduleEventMessageId(const ScheduleController*);
s32 GetChildScheduleOptionId(const ScheduleController*, s32 choice, const GameTime*);
s32 GetChildScheduleMessageId(const ScheduleController*, s32 choice, const GameTime*);
s32 ComputeChildOptionTextId(const ScheduleChoice*, u32 chapter);
s32 ComputeChildChoiceMessageId(const ScheduleChoice*, u32 chapter);
void TransferScheduleEvents(ScheduleEvents*, SaveStream*);
}

#endif
