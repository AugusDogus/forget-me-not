#include "game/FrameEvents.h"
#include "game/Weather.h"
#include "game/GrassRecord.h"
#include "game/SaveDataManager.h"
#include "game/Random.h"

extern "C" {
extern void* gSaveGame;
extern u32 lbl_80346F50;
GrassRecord* GetGrassPatchRecord(void*, u32);
void SetGrassVariant(GrassRecord*, s32);
}

GrassRecord::GrassRecord() {
    growth = NextRandom() % (lbl_80346F50 + 1);
    variant = 0;
}

GrassRecord::~GrassRecord() {}

void GrassRecord::Transfer(void* out) {
    SaveStream* stream = static_cast<SaveStream*>(out);
    stream->Transfer(&growth, sizeof(growth));
    stream->Transfer(&variant, sizeof(variant));
}

extern "C" {
void UpdateFallGrassVariants(void*, s32 day) {
    u32 i;
    u32 j;
    void* save;
    u32 remaining;
    save = gSaveGame;
    switch (day) {
    case 4:
    case 5:
    case 6:
    case 7:
        for (i = 0; i < 572; ++i) {
            int distance = 572 - (i + 1) - (day - 4) * 114;
            remaining = distance > 0 ? distance : 0;
            if (100 - remaining * 100 / 572 >= NextRandom() % 100) {
                SetGrassVariant(GetGrassPatchRecord(save, i), 1);
            }
        }
        break;
    case 8:
        for (j = 0; j < 572U; ++j) {
            SetGrassVariant(GetGrassPatchRecord(save, j), 1);
        }
        break;
    }
}

s32 GetDailyGrassGrowth() {
    GameTime* clock = gClock;
    s32 season = clock->Season();
    u32 day = clock->Day();
    switch (season) {
    case 0:
        return (day + 1) * 40 / 10 + 20;
    case 1:
        return 60;
    case 2:
        return 60 - (day + 1) * 40 / 10;
    default:
        return 20;
    }
}

s32 GetAnimalWeatherStress(const s8 table[][3]) {
    u32 period = gClock->HalfSeason();
    int index;
    switch (gWeather->State()) {
    case 3:
    case 4:
        index = 1;
        break;
    case 5:
        index = 2;
        break;
    default:
        index = 0;
        break;
    }
    return table[period][index];
}
}
