#ifndef GAME_REPORT_RECORD_H
#define GAME_REPORT_RECORD_H

#include "game/SaveEntry.h"
#include "dolphin/types.h"

struct ReportRecord : virtual SaveEntry {
    ReportRecord();
    virtual ~ReportRecord();
    virtual void Serialize(void*);

    s16 counts[128];
    u8 fields[18];
    u8 results[5];
    s16 total;
    s32 value;
    s16 first;
    s16 second;
    u8 field12C;
    u8 field12D;
    u8 field12E;
    u8 field12F;
    u8 field130;
    u8 active;
    u8 locked;
    u8 hasTablet;
    u8 addedAll;
    s32 findCount;
    s32 lastFind;
    s32 result;
};

extern "C" void SerializeDigAttempts(ReportRecord*, struct SaveStream*);

#endif
