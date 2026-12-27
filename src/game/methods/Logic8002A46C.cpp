#include "game/FrameEvents.h"
#include "game/Motion.h"

extern "C" {
#ifdef AWL_HOST
s32 GetChapterMotionBank(s32 actor);
s32 FindResidentMotionBankSlot(s32 actor, s32 state);
#else
extern const u8 residentMotionDataPool[];
#endif
extern const u8 childCondition8Variants[3];
extern const u8 childCondition9Variants[3];
extern const u8 resident13Condition13Variants[4];
extern const u8 childCondition15Variants[3][2];
#ifdef AWL_HOST
extern const u8 resident13Condition18Variants[4];
#else
extern const u8 resident13Condition18Variants[3];
#endif
extern const u8 resident13Condition19Variants[4];
}

#ifndef AWL_HOST
static inline const ResidentMotionSlots* ResidentSlots(const u8* page) {
    return reinterpret_cast<const ResidentMotionSlots*>(page - 0x543C);
}

static inline s32 StateSlot(const u8* page, s32 actor, s32 state) {
    if (actor < 1 || actor > 36) {
        actor = 0;
    }
    const u8* slots = reinterpret_cast<const u8*>(ResidentSlots(page)->banks);
    slots += actor * 6;
    for (s32 i = 0; i < 6; ++i) {
        if (state == slots[i]) {
            return i;
        }
    }
    return -1;
}

static inline s32 ChapterState(const u8* page, s32 actor) {
    s32 offset = actor * 6 + gClock->Chapter();
    const MotionTables* tables = reinterpret_cast<const MotionTables*>(page - 0x5B30);
    const u8* chapters = reinterpret_cast<const u8*>(tables->chapters);
    chapters += offset;
    return *chapters;
}

static inline u8 Variant(const u8* page, s32 slot, s32 column) {
    s32 offset = slot * 7;
    offset += column;
    const u8* table = reinterpret_cast<const u8*>(ResidentSlots(page)->variants);
    table += offset;
    return *table;
}

#endif

extern "C" bool CheckResidentActivityCondition(s32 condition, s32 actor, s32 variant, s32 value) {
#ifdef AWL_HOST
    if (actor < 1 || actor > 36 || gClock->Chapter() >= 6) {
        return false;
    }
    s32 state = GetChapterMotionBank(actor);
    s32 slot = FindResidentMotionBankSlot(actor, state);
    if (slot < 0) {
        return false;
    }
#else
    // These tables share a base in the resident data pool.
    const u8* page = residentMotionDataPool + 0x10000;
    s32 state = ChapterState(page, actor);
    s32 slot = StateSlot(page, actor, state);
#endif
    switch (condition) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
        if (actor == 1 && slot < 3) {
            s32 column = -1;
            for (s32 i = 0; i < 7; ++i) {
#ifdef AWL_HOST
                const ConditionColumn* columns = residentMotionSlots.conditions;
#else
                const ConditionColumn* columns =
                    reinterpret_cast<const ConditionColumn*>(page - 0x535C);
#endif
                columns += i;
                if (condition == columns->condition) {
                    column = columns->column;
                    break;
                }
            }
#ifdef AWL_HOST
            return column != -1 && variant != -1 && variant == residentMotionSlots.variants[slot][column];
#else
            return variant != -1 && variant == Variant(page, slot, column);
#endif
        }
        break;
    case 8:
        if (actor == 1 && slot < 3) {
            return childCondition8Variants[slot] == variant;
        }
        break;
    case 9:
        if (actor == 1 && slot < 3) {
            return childCondition9Variants[slot] == variant;
        }
        break;
    case 10:
        if (actor == 1 && slot == 0) {
            return variant == 38 || variant == 40;
        }
        break;
    case 11:
        switch (actor) {
        case 21:
            return variant == 7;
        case 5:
            return value == 10;
        case 22:
            return variant == 9 || variant == 23 || variant == 24;
        case 23:
            return variant == 8 || variant == 22 || variant == 23;
        case 2:
            return variant == 11;
        case 3:
            return variant == 11;
        case 4:
            return variant == 11;
        }
        break;
    case 12:
        switch (actor) {
        case 9:
            if (value == 7) {
                return true;
            }
            if (state == 10) {
                switch (variant) {
                case 10:
                case 11:
                    return true;
                }
            }
            return false;
        case 20:
            return value == 9;
        }
        break;
    case 13:
        switch (actor) {
        case 13:
            return variant == resident13Condition13Variants[slot];
        case 17:
            return variant == 25;
        }
        break;
    case 14:
        switch (actor) {
        case 8:
            return value == 6;
        case 14:
            return variant == 10 || variant == 11;
        case 17:
            return variant == 22 || variant == 23;
        }
        break;
    case 15:
        switch (actor) {
        case 1:
            // The original tests the first column twice.
            return value != -1 || variant == childCondition15Variants[slot][0] ||
                   variant == childCondition15Variants[slot][0];
        case 26:
            return variant == 7;
        }
        // Fall through.
    case 16:
        return actor == 6 && variant == 8;
    case 17:
        return actor == 30 && variant == 8;
    case 18:
        switch (actor) {
        case 11:
            return variant == 7;
        case 12:
            break;
        case 13:
            return variant == resident13Condition18Variants[slot];
        }
        break;
    case 19:
        switch (actor) {
        case 13:
            return variant == resident13Condition19Variants[slot];
        }
        break;
    }
    return false;
}
