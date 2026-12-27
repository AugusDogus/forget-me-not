#include "game/FrameSelection.h"

struct CalendarEvent {
    enum Kind { Market = 4, Holiday = 8 };
    enum Match {
        SameChapter = 1,
        SameYear = 2,
        SameSeason = 4,
        SameDay = 8,
        AfterFirstChapter = 16
    };
    u32 chapter;
    u32 year;
    u32 season;
    u32 day;
    u32 message;
    Kind kind;
    u32 mask;
};

struct CalendarFiles {
    struct Pair {
        const char* graphics;
        const char* textures;
    } season[4];
};

struct CardChannelLayout {
    u32 icon;
    u32 anchor;
    u32 label;
    u32 message;
};

struct CardSlotLayout {
    u32 panel;
    u32 text;
};

extern "C" {
// Calendar seasons and days use zero-based indices.
extern const CalendarEvent calendarEvents[] = {
    {0, 0, 0, 2, 264, CalendarEvent::Market, CalendarEvent::SameDay},
    {0, 0, 0, 7, 264, CalendarEvent::Market, CalendarEvent::SameDay},
    {0, 0, 0, 0, 265, CalendarEvent::Holiday,
     CalendarEvent::SameDay | CalendarEvent::SameSeason | CalendarEvent::AfterFirstChapter},
    {0, 0, 2, 4, 267, CalendarEvent::Holiday, CalendarEvent::SameDay | CalendarEvent::SameSeason},
};

extern const CalendarFiles calendarFiles = {{
    {"calender_sp.agc", "calender_sp.tpl"},
    {"calender_su.agc", "calender_su.tpl"},
    {"calender_or.agc", "calender_or.tpl"},
    {"calender_wi.agc", "calender_wi.tpl"},
}};

// Static rows are shown before the dated entries on the assets screen.
extern const s32 assetRowIcons[] = {33, 34, 35, 69, 36};
extern const u8 assetRowMessageGroups[] = {0x41, 0x42, 0x42, 0x42, 0x42};
extern const s32 assetRowMessages[] = {292, 20, 21, 24, 23};

extern const CardChannelLayout cardChannelLayouts[] = {
    {2, 4, 12, 288},
    {3, 5, 12, 289},
};
extern const CardSlotLayout cardSlotLayouts[] = {{7, 10}, {8, 10}, {9, 10}};
extern const u16 cardRemoved = 2;
extern const u16 cardInserted = 1;
extern const u32 sleepFrameEventA __attribute__((aligned(8))) = 0x200;
extern const u32 sleepFrameEventB = 0x400;
extern const u8 savedSlotFlag = 0x20;
extern const s8 savedResidentIds[] = {
    1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16,
    17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 35, 36,
};

AgcKeys<9> titleFrames = {{
    {0, 0, 0}, {0, 1, 0}, {1, 0, 0}, {1, 1, 0}, {1, 2, 0},
    {1, 3, 0}, {2, 0, 0}, {2, 1, 0}, {3, 0, 0},
}};
AgcKeys<3> logoFrames = {{{0, 2, 0}, {0, 1, 0}, {0, 0, 0}}};
s64 logoDurationMs[3] = {5000, 5000, 5000};

u32 maxSleepRandomOffset = 4;

const char* saveChapterNames[] = {
    "The beginning\n",
    "Happy Birthday\n",
    "Happy Harvesting\n",
    "Happy Farm Life\n",
    "To the Journey\n",
    "The Twilight\n",
};
const char* saveFileName = "bokujyoA.dat";
const char* saveTitle = "Harvest Moon:AWL\n";
}
