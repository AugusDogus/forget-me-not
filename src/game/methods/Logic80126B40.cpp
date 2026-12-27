#include "game/Field.h"
#include "game/PackedArray.h"
#include "game/ResourceArchive.h"

struct EventField {
    u8 offset;
    u8 width;

    u32 Read(const u8* record) const;
    bool Unspecified(const u8* record) const;
};

struct EventCondition {
    bool (*test)(u32);
    EventField argument;
};

struct EventPair {
    bool (*test)(u32, u32);
    EventField first, second;
};

struct EventComparison {
    bool (*test)(u32, u32, u32, u32);
    EventField first, second, third, fourth;
};

struct EventTables {
    u32 eventConstants[23];
    EventCondition conditions[4];
    EventPair flags[6];
    EventComparison comparisons[3];
    EventPair times[2];
};

struct EventFlagPage {
    u8 field00[0x20A4];
    PackedArray seen;
};

extern "C" {
bool MatchesEventWeather(u32 mask, u32 stable);
bool MatchesEventYearRange(u32 firstYear, u32 duration);
bool MatchesEventSeasonMask(u32 seasons);
bool MatchesEventDayMask(u32 days);
bool MatchesEventHourWindow(u32 hour, u32 duration);
bool MatchesEventSeenFlag(u32 bit, u32 invert);
bool MatchesEventConditionFlag(u32 bit, u32 invert);
bool MatchesEventResidentSchedule(u32 actor, u32 expected);
bool MatchesEventProperty(u32 property, u32 index, u32 comparison, u32 expected);
bool MatchesEventCarryRestriction(u32 allowCarrying);
bool MatchesEventPlayerFlagRestriction(u32 allow);
extern u8* gSaveGame;
bool IsEventGroupEnabled(s32 group);
bool MatchesEventTriggerPair(s32 group, u32 first, u32 requiredFirst, u32 second, u32 requiredSecond);
bool CheckRequiredEventActors(u32 roomA, u32 roomB, u32 actorA, u32 actorB, u32 actorC);
bool CheckEventRoomExclusions(u32 roomA, u32 roomB, u32 actorA, u32 actorB, u32 actorC, u32 exclusive);
#ifdef AWL_HOST
bool CheckEventSpecificConditions(s32 event);
#else
u8 CheckEventSpecificConditions(s32 event);
#endif
}

// Each field is a bit offset and width within a 32-byte event record.
static const EventTables eventTests = {
    {3, 2, 7, 3, 1, 2, 2, 3, 3, 2, 2, 2, 3, 3, 2, 3, 3, 7, 7, 1, 0, 0, 0},
    {
        {MatchesEventSeasonMask, {40, 4}},
        {MatchesEventDayMask, {44, 10}},
        {MatchesEventCarryRestriction, {254, 1}},
        {MatchesEventPlayerFlagRestriction, {255, 1}},
    },
    {
        {MatchesEventWeather, {27, 4}, {31, 1}},
        {MatchesEventSeenFlag, {115, 10}, {125, 1}},
        {MatchesEventSeenFlag, {126, 10}, {136, 1}},
        {MatchesEventConditionFlag, {137, 9}, {146, 1}},
        {MatchesEventConditionFlag, {147, 9}, {156, 1}},
        {MatchesEventConditionFlag, {157, 9}, {166, 1}},
    },
    {
        {MatchesEventProperty, {177, 6}, {183, 7}, {190, 3}, {193, 15}},
        {MatchesEventProperty, {208, 6}, {214, 7}, {221, 3}, {224, 7}},
        {MatchesEventProperty, {231, 6}, {237, 7}, {244, 3}, {247, 7}},
    },
    {
        {MatchesEventYearRange, {32, 4}, {36, 4}},
        {MatchesEventHourWindow, {54, 5}, {59, 5}},
    },
};

static const EventPair residentTests[] = {
    {MatchesEventResidentSchedule, {167, 6}, {173, 4}},
};

// Fields are packed least significant bit first, starting at the bit offset.
static inline u32 ReadBits(const u8* record, u8 offset, u8 width) {
    if (!width) {
        return 0;
    }
    u32 value = 0;
    const u8* input = record + offset / 8;
#ifdef AWL_HOST
    // The last two restrictions are bits 254 and 255 of this record.
    u32 bits = offset % 8;
    for (u32 i = 0; i < (bits + width + 7) / 8; ++i) {
        value |= static_cast<u32>(*input++) << (i * 8);
    }
    value >>= bits;
#else
    for (u32 i = 0; i < 4; ++i) {
        value |= static_cast<u32>(*input++) << (i * 8);
    }
    u8 remainder = offset;
    remainder %= 8;
    if (remainder) {
        value >>= remainder;
        value |= static_cast<u32>(*input) << (32 - remainder);
    }
#endif
    if (width < 32) {
        value &= (1u << width) - 1;
    }
    return value;
}

inline u32 EventField::Read(const u8* record) const {
    return ReadBits(record, offset, width);
}

// An all-ones field leaves that condition unrestricted.
inline bool EventField::Unspecified(const u8* record) const {
    u32 value = Read(record);
    return value == (1u << width) - 1;
}

static inline u8 EventSeen(const EventFlagPage* save, u32 event) {
    return save->seen.Get(event) ? 1 : 0;
}

#define ARRAY_SIZE(array) (sizeof(array) / sizeof((array)[0]))

extern "C" s32 FindMatchingEventId(ResourceDirectory* archive, s32 group, u32 first, u32 second,
                           u8* output) {
    const EventTables& tables = eventTests;
#ifdef AWL_HOST
    if (!archive || !archive->buffer || group < 0 || u32(group) + 1 >= archive->handle.entryNum) {
        return -1;
    }
#endif
    if (!IsEventGroupEnabled(group)) {
        return -1;
    }
    const u8* record = static_cast<const u8*>(archive->At(group + 1));
    if (!record) {
        return -1;
    }
#ifdef AWL_HOST
    const u32 bytes = archive->Size(group + 1);
    if (bytes < 32 || bytes % 32 || ReadBits(record + bytes - 32, 0, 10) != 1023) return -1;
#else
    const EventFlagPage* save = &Field<EventFlagPage>(gSaveGame, 0x10000);
#endif
    for (;; record += 32) {
        u32 event = ReadBits(record, 0, 10);
        if (event == 1023) {
            break;
        }
#ifdef AWL_HOST
        if (MatchesEventSeenFlag(event, 0)) {
#else
        if (EventSeen(save, event)) {
#endif
            continue;
        }
        if (!MatchesEventTriggerPair(group, first, ReadBits(record, 10, 8), second, ReadBits(record, 18, 8))) {
            continue;
        }

        u32 i;
        const EventCondition* conditions;
        for (i = 0, conditions = tables.conditions; i < ARRAY_SIZE(tables.conditions);
             ++i, ++conditions) {
            if (!conditions->argument.Unspecified(record) &&
                !conditions->test(conditions->argument.Read(record))) {
                goto next;
            }
        }
        const EventPair* resident;
        for (i = 0, resident = residentTests; i < ARRAY_SIZE(residentTests); ++i, ++resident) {
            if (!resident->first.Unspecified(record) && !resident->second.Unspecified(record) &&
                !resident->test(resident->first.Read(record), resident->second.Read(record))) {
                goto next;
            }
        }
        const EventPair* flags;
        for (i = 0, flags = tables.flags; i < ARRAY_SIZE(tables.flags); ++i, ++flags) {
            if (!flags->first.Unspecified(record) &&
                !flags->test(flags->first.Read(record), flags->second.Read(record))) {
                goto next;
            }
        }
        const EventComparison* comparisons;
        for (i = 0, comparisons = tables.comparisons; i < ARRAY_SIZE(tables.comparisons);
             ++i, ++comparisons) {
            if (!comparisons->first.Unspecified(record) &&
                !comparisons->test(
                    comparisons->first.Read(record), comparisons->second.Read(record),
                    comparisons->third.Read(record), comparisons->fourth.Read(record))) {
                goto next;
            }
        }
        const EventPair* times;
        for (i = 0, times = tables.times; i < ARRAY_SIZE(tables.times); ++i, ++times) {
            if (!times->first.Unspecified(record) &&
                !times->test(times->first.Read(record), times->second.Read(record))) {
                goto next;
            }
        }
        if (!CheckRequiredEventActors(ReadBits(record, 64, 7), ReadBits(record, 71, 7), ReadBits(record, 78, 6),
                         ReadBits(record, 84, 6), ReadBits(record, 90, 6))) {
            continue;
        }
        if (!CheckEventRoomExclusions(ReadBits(record, 64, 7), ReadBits(record, 71, 7), ReadBits(record, 96, 6),
                         ReadBits(record, 102, 6), ReadBits(record, 108, 6),
                         ReadBits(record, 114, 1))) {
            continue;
        }
        if (!CheckEventSpecificConditions(event)) {
            continue;
        }
        if (output) {
            *output = ReadBits(record, 26, 1);
        }
        return event;
    next:
        continue;
    }
    return -1;
}
