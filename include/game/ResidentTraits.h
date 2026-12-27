#ifndef GAME_RESIDENT_TRAITS_H
#define GAME_RESIDENT_TRAITS_H

#include "game/GameTime.h"
#include "game/ResidentLocations.h"
#include "game/ResidentSchedules.h"

// GameTime with the inline calendar constructor used for wake-up schedules.
#ifdef AWL_HOST
#include "game/ResidentRecordData.h"

struct WakeTime : GameTime {
    WakeTime(const GameTime& time) : GameTime(time) {}
    WakeTime(u32 chapter, u32 year, u32 season, u32 day, u32 hour, u32 minute, u32 second) {
        Set(chapter, year, season, day, hour, minute, second);
    }
    virtual ~WakeTime();
};

typedef ResidentRecord TravelSave;
typedef ResidentRecord SleepSave;
#else
struct WakeTime {
    u32 ticks;

    WakeTime(u32 chapter, u32 year, u32 season, u32 day, u32 hour, u32 minute, u32 second)
        : ticks(0) {
        Set(chapter, year, season, day, hour, minute, second);
    }

    virtual ~WakeTime();

    void Set(u32 chapter, u32 year, u32 season, u32 day, u32 hour, u32 minute, u32 second);
    void AddHours(u32);
    void AddSeconds(u32);
    void AddDays(u32);
    u32 Chapter() const;
    u32 YearInChapter() const;
    u32 Season() const;
    u32 Day() const;
    u32 Hour() const;
    u8 operator>=(const WakeTime& other) const;
};

// The sleep and travel routines use different names for the same calendar layout.
template <class Time> struct ResidentScheduleSave {
    u8 field00[7];
    u8 mood;
    u32 energy;
    u8 field0C[0x24 - 0x0C];
    u8 dailySchedule;
    u8 scheduleStep;
    u8 actionSequence;
    u8 actionStep;
    s16 location;
    u8 field2A[0x3C - 0x2A];
    Time sleepTransition;
    Time departure;
    Time scheduleStart;

    u32 ScheduleStep() const { return scheduleStep; }
};

typedef ResidentScheduleSave<GameTime> TravelSave;
typedef ResidentScheduleSave<WakeTime> SleepSave;
#endif

struct ResidentTraits {
    explicit ResidentTraits(s32 id);
    virtual ~ResidentTraits();

    u32 WakeHour() const;
    s32 Baseline() const;
    bool Scheduled(const GameTime&) const;
    bool Scheduled(const WakeTime&) const;
    s32 First() const;
    s32 Second() const;
    s32 Third() const;
    u32 Score() const;

    // The route and schedule routines import First, Third and Score under these names.
    u32 Modifier() const;
    u32 WakeChance() const;
    u32 Activity() const;

    s32 id;
    const ResidentLocationData::Traits* data;
};

struct ScheduleEntry {
    ScheduleEntry(const ScheduleEntry&);
    virtual ~ScheduleEntry();

    bool Empty() const;
    s32 Location() const;
    GameTime Start(const GameTime& start) const;
    GameTime At(const GameTime& start) const;

    const ResidentSchedules::Visit* visit;
};

struct ResidentSchedule {
    ResidentSchedule(const ResidentSchedule&);
    virtual ~ResidentSchedule();

    bool Empty() const;
    u32 Count() const;
    ScheduleEntry Entry(u32 index) const;
    bool AllowsChapter(u32 chapter) const;
    bool HasFlag(s32 bit) const;

    const ResidentSchedules::Day* day;
};

struct ScheduleList {
    explicit ScheduleList(s32 id);
    virtual ~ScheduleList();

    u32 Count() const;
    ResidentSchedule Get(u32 index) const;

    const ResidentSchedules::Schedule* schedule;
};

struct DefaultRoom;

struct Residence {
    explicit Residence(s32 id);
    virtual ~Residence();

    DefaultRoom Default() const;

    const ResidentLocationData::Home* home;
    const ResidentLocationData::List* locations;
};

#endif
