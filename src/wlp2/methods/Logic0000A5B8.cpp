#include "game/Field.h"
#include "game/Random.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#include "wlp2/HybridPlant.h"
#else
struct RoomGauge {
    s32 value;
    s32 maximum;
    s32 minimum;

    void Add(const s32& amount) {
        if (amount < 0) {
            if (minimum - amount <= value) {
                value += amount;
            } else {
                value = minimum;
            }
        } else if (amount <= maximum - value) {
            value += amount;
        } else {
            value = maximum;
        }
    }
};

struct RoomStats {
    RoomGauge first;
    RoomGauge second;
    RoomGauge third;
};
#endif

extern "C" {
#ifndef AWL_HOST
extern void* gSaveGame;
#endif
extern s32 lbl_3_data_42E8;
extern s32 lbl_3_data_42EC;
extern s32 lbl_3_data_42F0;
extern s32 lbl_3_data_42F4;
extern s32 lbl_3_data_42F8;
extern s32 lbl_3_data_42FC;
extern s32 lbl_3_data_4300;
extern s32 lbl_3_data_4304;
bool HasHighCropAppraisalRating(s32);
}

static inline s32 RandomAmount(s32 low, const s32& high) {
    return (low + NextRandom() % (high - low + 1)) * 10000;
}

#ifdef AWL_HOST
extern "C" void ApplyHybridCropInspectionStats(Hybrid::Plant*, const Hybrid::Result* result) {
    CropLedger& ledger = gSaveGame->cropLedger;
    if (result->discovered) {
        ledger.third.Add(-RandomAmount(lbl_3_data_42E8, lbl_3_data_42EC));
        ledger.second.Add(-RandomAmount(lbl_3_data_42F0, lbl_3_data_42F4));
    } else if (HasHighCropAppraisalRating(result->first)) {
        ledger.third.Add(RandomAmount(lbl_3_data_42F8, lbl_3_data_42FC));
        ledger.third.Add(RandomAmount(lbl_3_data_4300, lbl_3_data_4304));
    }
    ledger.fourth.Add(20);
}
#else
extern "C" void ApplyHybridCropInspectionStats(void*, const void* result) {
    RoomStats& data = Field<RoomStats>(gSaveGame, 0x14BD0);
    if (Field<bool>(result, 0x23)) {
        data.second.Add(-RandomAmount(lbl_3_data_42E8, lbl_3_data_42EC));
        data.first.Add(-RandomAmount(lbl_3_data_42F0, lbl_3_data_42F4));
    } else if (HasHighCropAppraisalRating(Field<s32>(result, 0xC))) {
        data.second.Add(RandomAmount(lbl_3_data_42F8, lbl_3_data_42FC));
        data.second.Add(RandomAmount(lbl_3_data_4300, lbl_3_data_4304));
    }
    s32 change = 20;
    data.third.Add(change);
}
#endif
