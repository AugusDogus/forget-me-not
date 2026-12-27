#include "game/GameTime.h"

enum {
    TicksPerSecond = 10,
    TicksPerMinute = TicksPerSecond * 60,
    TicksPerHour = TicksPerMinute * 60,
    TicksPerDay = TicksPerHour * 24,
    TicksPerSeason = TicksPerDay * 10,
    TicksPerYear = TicksPerSeason * 4
};

const u32 chapterYears[6] = { 1, 2, 3, 2, 1, 1 };

void GameTime::Set(u32 chapter, u32 year, u32 season, u32 day, u32 hour, u32 minute, u32 second) {
    u32 years = AbsoluteYear(chapter, year);
    ticks = years * TicksPerYear + season * TicksPerSeason + day * TicksPerDay +
            hour * TicksPerHour + minute * TicksPerMinute + second * TicksPerSecond;
}

u32 GameTime::AbsoluteYear(u32 chapter, u32 year) const {
    u32 elapsed = 0;
    for (u32 i = 0; i < chapter; ++i) {
        elapsed += chapterYears[i];
    }
    elapsed += year;
    return elapsed;
}

static inline u32 FindChapter(u32& year) {
    u32 chapter;
    for (chapter = 0; chapter < 6; ++chapter) {
        if (year < chapterYears[chapter]) {
            break;
        }
        year -= chapterYears[chapter];
    }
    return chapter;
}

u32 GameTime::Chapter() const {
    u32 year = Year();
    u32 chapter = FindChapter(year);
    if (chapter >= 6) {
        chapter = 5;
    }
    return chapter;
}

bool GameTime::PastLastChapter() const {
    u32 year = Year();
    return FindChapter(year) >= 6;
}

u32 GameTime::Year() const {
    return ticks / TicksPerYear;
}

u32 GameTime::YearInChapter() const {
    u32 year = Year();
    FindChapter(year);
    return year;
}

u32 GameTime::Season() const {
    return ticks / TicksPerSeason % 4;
}

u32 GameTime::HalfSeason() const {
    return ticks / (TicksPerSeason / 2) % 8;
}

u32 GameTime::Day() const {
    return ticks / TicksPerDay % 10;
}

u32 GameTime::Hour() const {
    return ticks / TicksPerHour % 24;
}

u32 GameTime::Minute() const {
    return ticks / TicksPerMinute % 60;
}

u32 GameTime::Second() const {
    return ticks / TicksPerSecond % 60;
}

// Odd phases straddle a season boundary, including winter into spring.
int GameTime::SeasonPhase() const {
    int phase = Season() * 2;
    switch (Day()) {
    case 0:
    case 1:
        if (phase == 0) {
            return 7;
        }
        return phase - 1;
    case 8:
    case 9:
        return phase + 1;
    }
    return phase;
}

u32 GameTime::TotalMinutes() const {
    return ticks / TicksPerMinute;
}

u32 GameTime::TotalDays() const {
    return ticks / TicksPerDay;
}

bool GameTime::RoundUpMinute() {
    u32 second = Second();
    if (second != 0) {
        AddSeconds(60 - second);
        return true;
    }
    return false;
}

void GameTime::AddYears(u32 years) {
    ticks += years * TicksPerYear;
}

void GameTime::AddDays(u32 days) {
    ticks += days * TicksPerDay;
}

void GameTime::AddHours(u32 hours) {
    ticks += hours * TicksPerHour;
}

void GameTime::AddMinutes(u32 minutes) {
    ticks += minutes * TicksPerMinute;
}

void GameTime::AddSeconds(u32 seconds) {
    ticks += seconds * TicksPerSecond;
}

u8 GameTime::operator>(const GameTime& other) const {
    return ticks > other.ticks;
}

u8 GameTime::operator>=(const GameTime& other) const {
    return ticks >= other.ticks;
}

u8 GameTime::operator<(const GameTime& other) const {
    return ticks < other.ticks;
}

u8 GameTime::operator<=(const GameTime& other) const {
    return ticks <= other.ticks;
}

GameTime GameTime::operator-(const GameTime& other) const {
    GameTime difference;
    u32 left = ticks;
    u32 right = other.ticks;
    difference.ticks = left - right;
    return difference;
}
