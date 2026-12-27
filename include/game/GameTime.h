#ifndef GAME_GAME_TIME_H
#define GAME_GAME_TIME_H

#include "dolphin/types.h"

// Dates are zero-based. Each season lasts ten days, with ten ticks per second.
class GameTime {
public:
    u32 ticks;

    GameTime() : ticks(0) {}
    virtual ~GameTime() {}

    void Set(u32 chapter, u32 year, u32 season, u32 day, u32 hour, u32 minute, u32 second);
    u32 AbsoluteYear(u32 chapter, u32 year) const;
    u32 Chapter() const;
    bool PastLastChapter() const;
    u32 Year() const;
    u32 YearInChapter() const;
    u32 Season() const;
    u32 HalfSeason() const;
    u32 Day() const;
    u32 Hour() const;
    u32 Minute() const;
    u32 Second() const;
    int SeasonPhase() const;
    u32 TotalMinutes() const;
    u32 TotalDays() const;
    bool RoundUpMinute();

    void AddYears(u32 years);
    void AddDays(u32 days);
    void AddHours(u32 hours);
    void AddMinutes(u32 minutes);
    void AddSeconds(u32 seconds);
    u8 operator>(const GameTime& other) const;
    u8 operator>=(const GameTime& other) const;
    u8 operator<(const GameTime& other) const;
    u8 operator<=(const GameTime& other) const;
    GameTime operator-(const GameTime& other) const;
};

extern const u32 chapterYears[6];

#endif
