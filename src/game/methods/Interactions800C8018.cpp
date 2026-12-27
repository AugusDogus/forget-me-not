#include "game/Field.h"

struct LivestockData;

extern "C" {
extern s32 lbl_80347528;
extern s32 lbl_8034752C;
extern s32 lbl_80347530;
extern s32 lbl_80347534;
extern s32 lbl_80347538;

u32 GetCowMilkQuantity(LivestockData* cow) {
    s32 stress = Field<s32>(cow, 0x88);
    u32 percent;
    if (stress >= lbl_80347528) {
        percent = 50;
    } else if (stress >= lbl_8034752C) {
        percent = 60;
    } else if (stress >= lbl_80347530) {
        percent = 70;
    } else if (stress >= lbl_80347534) {
        percent = 80;
    } else if (stress >= lbl_80347538) {
        percent = 90;
    } else {
        percent = 100;
    }
    s32 milk = Field<s32>(cow, 0x14C);
    milk = milk * percent / 100;
    if (milk <= 80) {
        return 1;
    }
    if (milk <= 180) {
        return 2;
    }
    if (milk <= 300) {
        return 3;
    }
    if (milk <= 400) {
        return 4;
    }
    return 5;
}
}
