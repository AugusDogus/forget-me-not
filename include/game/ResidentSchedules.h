#ifndef GAME_RESIDENT_SCHEDULES_H
#define GAME_RESIDENT_SCHEDULES_H

#include "dolphin/types.h"

namespace ResidentSchedules {

// Schedule times are offsets from midnight, including minutes on the next day.
struct Visit {
    u32 startMinute : 11;
    u32 endMinute : 11;
    u32 location : 10;
};

enum Flag {
    Wet = 1,
    Dry = 2,
    ScheduledDay = 4,
    FreeDay = 8,
    LowMood = 16,
    HighMood = 32,
    // Bits 6 to 11 follow the child stat order used by the daily filters.
    Stat0 = 64,
    Stat1 = 128,
    Stat3 = 256,
    Stat4 = 512,
    Stat2 = 1024,
    Stat5 = 2048,
    LowActivity = 4096,
    NormalActivity = 8192,
    AllFlags = 0x3FFF
};

struct Day {
    u16 flags;
    u8 chapters;
    u8 count;
    const Visit* visits;
};

struct Schedule {
    u32 count;
    const Day* days;
};

} // namespace ResidentSchedules

// Slots 1 through 33 follow RoomActors::Slot. Spouses 2, 3 and 4 use 34, 35 and 36.
extern const ResidentSchedules::Schedule residentSchedules[37];
extern const s8 spouseSleepVariants[2][3];
extern const s8 defaultChildSchedules[2][2];
extern const u8 shipmentMask, animalOrderMask, suppliesMask, animalSaleMask, upgradeMask;

#endif
