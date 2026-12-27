#include "game/Field.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

struct DigItem {
    s32 id;
    s16 value;
    s16 weight;
    u8 chapters;
    u8 repeatable;
    u8 enabled;
};

#ifndef AWL_HOST
struct DigRecord {
    u8 header[8];
    s16 counts[128];
    u8 fields[18];
    u8 results[5];
    s16 total;
    DigItem result;
    u8 field130;
};
#endif

extern "C" {
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif
f32 digChances[18];
f32 totalDigChance;
DigItem* GetDigItem(s32);

void CalculateDigItemChances(s32 chapter) {
#ifdef AWL_HOST
    const ReportRecord& record = gSaveGame->report;
#else
    DigRecord& record = Field<DigRecord>(gSaveGame, 0x14C04);
#endif
    s32 i;
    f32 total = 0.0f;
    for (i = 0; i < 18; ++i) {
        DigItem* item = GetDigItem(i);
        if ((item->chapters & (1 << chapter)) &&
            (item->repeatable || !record.fields[static_cast<s16>(i)])) {
            total += item->weight;
        }
    }
    totalDigChance = 0.0f;
    for (i = 0; i < 18; ++i) {
        DigItem* item = GetDigItem(i);
        digChances[i] = 0.0f;
        if ((item->chapters & (1 << chapter)) &&
            (item->repeatable || !record.fields[static_cast<s16>(i)])) {
            if (item->weight != 0) {
                digChances[i] = 100.0f * (item->weight / total);
            } else {
                digChances[i] = 0.0f;
            }
            totalDigChance += digChances[i];
        }
    }
}
}
