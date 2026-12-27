#include "game/Field.h"

struct DigItem {
    s32 id;
    s16 value;
    s16 weight;
    u8 chapters;
    u8 repeatable;
    u8 enabled;
};

struct DigRecord {
    u8 fields[8];
    s16 digs[128];
    u8 found[18];
    u8 tablets[5];
    s16 attempts;
    DigItem result;
    u8 foundTablet;
};

extern "C" {
extern u8* gSaveGame;
f32 digChances[18];
f32 totalDigChance;
DigItem* GetDigItem(s32);

void CalculateDigItemChances(s32 chapter) {
    DigRecord& record = Field<DigRecord>(gSaveGame, 0x14C04);
    s32 i;
    f32 total = 0.0f;
    for (i = 0; i < 18; ++i) {
        DigItem* item = GetDigItem(i);
        if ((item->chapters & (1 << chapter)) &&
            (item->repeatable || !record.found[static_cast<s16>(i)])) {
            total += item->weight;
        }
    }
    totalDigChance = 0.0f;
    for (i = 0; i < 18; ++i) {
        DigItem* item = GetDigItem(i);
        digChances[i] = 0.0f;
        if ((item->chapters & (1 << chapter)) &&
            (item->repeatable || !record.found[static_cast<s16>(i)])) {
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
